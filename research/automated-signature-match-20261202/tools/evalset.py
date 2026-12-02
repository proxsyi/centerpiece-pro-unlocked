"""Ground truth (from the manually verified *-MATCH.md reports) and known-different negatives."""
import re, os, sys, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sigmatch as S

MD = sorted(glob.glob(os.path.join(S.ROOT, "firmware_src", "*-MATCH.md")))
ROW = re.compile(r"^\|\s*`0x([0-9a-f]+)`\s*\|\s*`(\w+)`\s*\|")


def positives():
    """addr -> (upstream name, source md). FREERTOS-QUEUE-MATCH deliberately names nothing -> no rows."""
    out = {}
    for p in MD:
        for ln in open(p):
            m = ROW.match(ln)
            if m:
                out[int(m.group(1), 16)] = (m.group(2), os.path.basename(p))
    return out


# Manifest names assigned by earlier analysis for PROJECT-specific code (not upstream library symbols).
NEG_PREFIXES = ("settings_", "storage_", "vfs_", "keymap_", "dispatch_", "usb_normal", "kv_record")


def known_different(manifest, pos):
    neg = []
    for a, n, s in manifest:
        if a in pos:
            continue
        if n.startswith(NEG_PREFIXES):
            neg.append(a)
    return neg
