"""Normalized Thumb-2 signature extraction + similarity scoring.

Token stream per function: one token per instruction (mnemonic, flag/width/cond-normalised) followed by
"constant" tokens: immediates (except stack-frame offsets and branch targets), shift kinds+amounts,
and literal-pool / movw+movt constants (`=0x...`, with `=ADDR` for relocated / SRAM / code-pointer values).
Register numbers are discarded entirely.
"""
import os, re, subprocess, csv, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", ".."))
FW_BIN = os.path.join(ROOT, "firmware_src", "cp-pro-mcu-0.6.2-362dfdd.bin")
MANIFEST = os.path.join(ROOT, "firmware_src", "MANIFEST.csv")
OBJDUMP = "arm-none-eabi-objdump"

LINE = re.compile(r"^\s*([0-9a-f]+):\t([0-9a-f ]+?)\s*\t(.*)$")
RELOC = re.compile(r"^\s+([0-9a-f]+):\s+(R_ARM_\w+)\s+(\S+)")
SECT = re.compile(r"^Disassembly of section (\S+):")
FUNC = re.compile(r"^([0-9a-f]+) <([^>]+)>:$")
IMM = re.compile(r"#(-?(?:0x[0-9a-fA-F]+|\d+))")
SHIFT = re.compile(r"\b(lsl|lsr|asr|ror)\s+#(\d+)")
PCREL = re.compile(r"\[pc, #(-?\d+)\]")
CONDS = ["eq", "ne", "cs", "hs", "cc", "lo", "mi", "pl", "vs", "vc", "hi", "ls", "ge", "lt", "gt", "le", "al"]
INV = {"eq": "ne", "ne": "eq", "cs": "cc", "hs": "lo", "cc": "cs", "lo": "hs", "mi": "pl", "pl": "mi", "vs": "vc",
       "vc": "vs", "hi": "ls", "ls": "hi", "ge": "lt", "lt": "ge", "gt": "le", "le": "gt"}
SFLAG = {"adds", "subs", "movs", "lsls", "lsrs", "asrs", "rors", "ands", "orrs", "eors", "bics", "mvns", "adcs",
         "sbcs", "muls", "rsbs", "orns"}
BRANCH = {"b", "bl", "blx", "bx", "cbz", "cbnz"} | {"b" + c for c in CONDS if c != "al"}


class Insn:
    __slots__ = ("addr", "mn", "ops", "reloc", "size")

    def __init__(self, addr, mn, ops, size):
        self.addr, self.mn, self.ops, self.size, self.reloc = addr, mn, ops, size, None


def parse_objdump(text):
    """-> dict funcname -> {"insns":[Insn], "data":{addr:(value,size,reloc)}} (also handles binary: one pseudo-func)."""
    funcs, cur, last, secname = {}, None, None, None
    for ln in text.splitlines():
        ms = SECT.match(ln)
        if ms:
            secname = ms.group(1)
            continue
        m = FUNC.match(ln)
        if m:
            # with -ffunction-sections the section name is the authoritative symbol (a data symbol can share addr 0)
            nm = secname[len(".text."):] if secname and secname.startswith(".text.") else m.group(2)
            cur = funcs.setdefault(nm, {"insns": [], "data": {}, "base": int(m.group(1), 16)})
            last = None
            continue
        m = RELOC.match(ln)
        if m and cur is not None:
            a = int(m.group(1), 16)
            if last is not None and last[0] == a:
                last[1](m.group(3))
            continue
        m = LINE.match(ln)
        if not m or cur is None:
            continue
        addr, raw, rest = int(m.group(1), 16), m.group(2).strip(), m.group(3)
        rest = rest.split("@")[0].split(";")[0].strip()
        size = len(raw.replace(" ", "")) // 2
        if not rest or "UNDEFINED" in rest:
            rest = ".undef"
        parts = rest.split(None, 1)
        mn, ops = parts[0], (parts[1] if len(parts) > 1 else "")
        if mn in (".word", ".short", ".byte", ".inst", ".2byte", ".4byte"):
            v = int(ops.split(",")[0].strip(), 0) if ops else 0
            cur["data"][addr] = [v, size, None]
            d = cur["data"][addr]
            last = (addr, lambda sym, d=d: d.__setitem__(2, sym))
            continue
        ins = Insn(addr, mn, ops, size)
        cur["insns"].append(ins)
        last = (addr, lambda sym, i=ins: setattr(i, "reloc", sym))
    return funcs


def disasm_object(path):
    out = subprocess.run([OBJDUMP, "-d", "-r", path], capture_output=True, text=True, check=True).stdout
    return parse_objdump(out)


_fw_bytes = None


def fw_bytes():
    global _fw_bytes
    if _fw_bytes is None:
        _fw_bytes = open(FW_BIN, "rb").read()
    return _fw_bytes


def disasm_fw_range(addr, size, workdir):
    """Slice [addr,addr+size) of the raw binary and disassemble it as Thumb at its real VMA.
    (--adjust-vma shifts the *whole input*, so the slice must be cut first.)"""
    p = os.path.join(workdir, f"slice_{addr:08x}.bin")
    open(p, "wb").write(fw_bytes()[addr:addr + size])
    out = subprocess.run([OBJDUMP, "-D", "-b", "binary", "-m", "arm", "-Mforce-thumb",
                          f"--adjust-vma=0x{addr:x}", p], capture_output=True, text=True, check=True).stdout
    # binary section header is "00012fdc <.data>:" -> reuse function parser
    return parse_objdump(out).get(".data", {"insns": [], "data": {}})


def load_manifest():
    rows = []
    with open(MANIFEST) as f:
        for r in csv.DictReader(f):
            rows.append((int(r["address"], 16), r["name"], int(r["size_bytes"])))
    return rows


# ------------------------------------------------------------------ normalisation
def canon_mn(mn):
    mn = mn.split(".")[0]
    if mn in SFLAG:
        mn = mn[:-1]
    if mn == "negs" or mn == "neg":
        mn = "rsb"
    return mn


def tokenize(insns, data, lit_value, fn_starts=None):
    """insns: list[Insn]; data: {addr:(v,size,reloc)} (ref objects); lit_value(slot, data)->token string."""
    # 1. literal slots referenced pc-relative
    slots = set()
    for i in insns:
        if i.mn.split(".")[0] in ("ldr", "ldrd", "vldr"):
            m = PCREL.search(i.ops)
            if m:
                slots.add(((i.addr + 4) & ~3) + int(m.group(1)))
    skip_ranges = [(s, s + 4) for s in slots]
    # 2. tbb/tbh inline tables (only needed where data isn't marked, i.e. firmware)
    for k, i in enumerate(insns):
        b = i.mn.split(".")[0]
        if b in ("tbb", "tbh"):
            n = None
            for j in range(k - 1, max(k - 6, -1), -1):
                if insns[j].mn.split(".")[0] == "cmp":
                    mm = IMM.search(insns[j].ops)
                    if mm:
                        n = int(mm.group(1), 0) + 1
                    break
            end = i.addr + i.size + (0 if n is None else ((n * (1 if b == "tbb" else 2) + 1) & ~1))
            skip_ranges.append((i.addr + i.size, end if n is not None else 1 << 40))
    toks = []
    live = []
    for i in insns:
        if i.mn.startswith(".") or any(a <= i.addr < b for a, b in skip_ranges):
            continue
        live.append(i)
    it_conds = []  # pending conditions for IT block
    k = 0
    n = len(live)
    while k < n:
        i = live[k]
        k += 1
        raw = i.mn.split(".")[0]
        if raw == "nop":
            continue
        ops = i.ops
        if raw.startswith("it") and len(raw) <= 4 and ops.strip() in CONDS:
            base = ops.strip()
            it_conds = [base] + [base if c == "t" else INV[base] for c in raw[2:]]
            toks.append("it")
            continue
        mn = raw
        if it_conds:
            c = it_conds.pop(0)
            if mn.endswith(c) and len(mn) > len(c):
                mn = mn[: -len(c)]
        mn = canon_mn(mn)
        # branches / returns
        if mn in BRANCH or (mn.startswith("b") and mn[1:] in CONDS):
            if mn == "bx" and ops.strip() == "lr":
                toks.append("ret")
            elif mn in ("bl", "blx"):
                toks.append("bl")
            elif mn == "b" or mn.startswith("b") and mn[1:] in CONDS:
                toks.append(mn)
            else:
                toks.append(mn)
            continue
        if mn == "pop":
            toks.append("ret" if "pc" in ops else "pop")
            continue
        if mn == "push":
            toks.append("push")
            continue
        # literal pool load
        m = PCREL.search(ops)
        if m and mn in ("ldr", "ldrd"):
            slot = ((i.addr + 4) & ~3) + int(m.group(1))
            toks.append("ldr")
            toks.append(lit_value(slot))
            continue
        # movw/movt pair -> constant
        if mn == "movw":
            mm = IMM.search(ops)
            lo = int(mm.group(1), 0) if mm else 0
            relo = i.reloc
            if k < n and canon_mn(live[k].mn) == "movt":
                j = live[k]
                mt = IMM.search(j.ops)
                hi = int(mt.group(1), 0) if mt else 0
                k += 1
                toks.append("ldr")
                toks.append("=ADDR" if (relo or j.reloc) else f"={(hi << 16 | lo) & 0xffffffff:#x}")
                continue
            toks.append("ldr")
            toks.append("=ADDR" if relo else f"={lo:#x}")
            continue
        # sp-relative frame ops: mnemonic only
        sp_rel = ("[sp" in ops) or re.search(r"\bsp\b", ops)
        toks.append(mn)
        sh = SHIFT.findall(ops)
        ops_ns = SHIFT.sub("", ops)
        for kind, amt in sh:
            toks.append(f"{kind}{amt}")
        if sp_rel:
            continue
        for v in IMM.findall(ops_ns):
            val = int(v, 0)
            if mn in ("mov", "movw", "mvn") and val >= 0x100 and len(IMM.findall(ops_ns)) == 1 and mn != "mvn":
                toks[-1] = "ldr"
                toks.append(f"={val & 0xffffffff:#x}")
            else:
                toks.append(f"#{val}")
    return toks


def ref_lit(data):
    def f(slot):
        d = data.get(slot)
        if d is None:
            return "=?"
        v, size, sym = d
        if sym:
            return "=ADDR"
        return f"={v & 0xffffffff:#x}"
    return f


def fw_lit(fn_starts):
    b = fw_bytes()

    def f(slot):
        if slot + 4 > len(b):
            return "=?"
        v = int.from_bytes(b[slot:slot + 4], "little")
        if 0x20000000 <= v < 0x20050000 or ((v & 1) and (v - 1) in fn_starts) or v in fn_starts:
            return "=ADDR"
        if 0x1000 <= v < len(b) and (v & 0xff):
            return "=ADDR"
        return f"={v:#x}"
    return f


# ------------------------------------------------------------------ similarity
def lcs_len(a, b):
    """Bit-parallel LCS length (Hyyro). a,b: lists of ints."""
    if not a or not b:
        return 0
    n = len(a)
    masks = {}
    for i, x in enumerate(a):
        masks[x] = masks.get(x, 0) | (1 << i)
    full = (1 << n) - 1
    V = full
    for y in b:
        M = masks.get(y)
        if M is None:
            continue
        U = V & M
        V = ((V + U) | (V - U)) & full
    return n - bin(V).count("1")


def dice(a, b):
    if not a or not b:
        return 0.0
    return 2.0 * lcs_len(a, b) / (len(a) + len(b))


def align(a, b):
    """DP alignment of two token lists for display: list of (a_tok|None, b_tok|None)."""
    n, m = len(a), len(b)
    L = [[0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            L[i][j] = L[i + 1][j + 1] + 1 if a[i] == b[j] else max(L[i + 1][j], L[i][j + 1])
    i = j = 0
    out = []
    while i < n and j < m:
        if a[i] == b[j]:
            out.append((a[i], b[j])); i += 1; j += 1
        elif L[i + 1][j] >= L[i][j + 1]:
            out.append((a[i], None)); i += 1
        else:
            out.append((None, b[j])); j += 1
    out += [(x, None) for x in a[i:]] + [(None, y) for y in b[j:]]
    return out
