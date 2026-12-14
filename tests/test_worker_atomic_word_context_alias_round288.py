from __future__ import annotations

import hashlib
import re
import struct
import subprocess
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
MODE6_START = 0x10AA0
MODE6_END = 0x10B32
MODE6_SHA256 = "944c2dde446e93784512b67ff6cc62b2bb07b9918d9bbf4d8d1bcbe3f2bc0599"
WORKER_START = 0x13A54
WORKER_END = 0x13AB8
WORKER_SHA256 = "ee017c3cb6c4b13630312aae1ba8f03b6974ffe0e5d386eee69b7b748c43f54a"
IDLE_START = 0x1D3CC
IDLE_END = 0x1D3E4
ARCH_IDLE_START = 0xC17C
ARCH_IDLE_END = 0xC196
Z_CSTART_START = 0x13AD0
Z_CSTART_END = 0x13B88
SETUP_NEW_THREAD_START = 0x13C48
SETUP_NEW_THREAD_END = 0x13CC6
ARCH_NEW_THREAD_START = 0xC09C
ARCH_NEW_THREAD_END = 0xC0D8
Z_ARM_RESET_START = 0xBE8C
Z_ARM_RESET_END = 0xBEBC
Z_ARM_PREP_C_START = 0xC040
Z_ARM_PREP_C_END = 0xC094
ZERO_RAM_START = 0x13A3C
ZERO_RAM_END = 0x13A54
FILL_THUNK_START = 0x1D24E
FILL_THUNK_END = 0x1D252
FILL_BYTES_START = 0x1DED6
FILL_BYTES_END = 0x1DEE6
Z_DATA_COPY_START = 0x149D8
Z_DATA_COPY_END = 0x14A0C
COPY_THUNK_START = 0x1D252
COPY_THUNK_END = 0x1D256
COPY_BYTES_START = 0x1DE88
COPY_BYTES_END = 0x1DEA2
Z_ARM_INTERRUPT_INIT_START = 0xBE74
Z_ARM_INTERRUPT_INIT_END = 0xBE88


def disassemble(start: int, stop: int) -> str:
    return subprocess.check_output(
        [
            "arm-none-eabi-objdump",
            "-D",
            "-b",
            "binary",
            "-m",
            "arm",
            "-M",
            "force-thumb",
            "--adjust-vma=0",
            f"--start-address={start:#x}",
            f"--stop-address={stop:#x}",
            str(IMAGE),
        ],
        text=True,
    )


def instructions(raw: str) -> dict[int, tuple[str, str]]:
    parsed: dict[int, tuple[str, str]] = {}
    pattern = re.compile(
        r"^\s*([0-9a-fA-F]+):\s+(?:[0-9a-fA-F]{4}\s+){1,2}"
        r"([A-Za-z][A-Za-z0-9.]*)\s*(.*?)\s*$",
        re.MULTILINE,
    )
    for match in pattern.finditer(raw):
        parsed[int(match.group(1), 16)] = (
            match.group(2).lower(),
            match.group(3).split("\t")[0].strip(),
        )
    return parsed


class WorkerAtomicWordContextAliasRound288Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()

    def test_worker_atomic_word_equals_mode6_context_plus_0x16c(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        mode6 = self.image[MODE6_START:MODE6_END]
        worker = self.image[WORKER_START:WORKER_END]
        self.assertEqual(hashlib.sha256(mode6).hexdigest(), MODE6_SHA256)
        self.assertEqual(hashlib.sha256(worker).hexdigest(), WORKER_SHA256)

        mode6_words = instructions(disassemble(MODE6_START, MODE6_END))
        worker_words = instructions(disassemble(WORKER_START, WORKER_END))
        self.assertEqual(mode6_words[0x10ABE], ("add.w", "r4, r4, #364"))
        self.assertEqual(mode6_words[0x10AC2], ("str.w", "r3, [r4, #352]"))
        self.assertEqual(mode6_words[0x10AC8], ("strb.w", "r3, [r4, #363]"))
        self.assertEqual(worker_words[0x13AA6], ("ldaex", "r1, [r3]"))
        self.assertEqual(worker_words[0x13AAC], ("stlex", "r2, r1, [r3]"))

        context_root = struct.unpack_from("<I", self.image, 0x10B34)[0]
        atomic_word = struct.unpack_from("<I", self.image, 0x13ACC)[0]
        worker_records = struct.unpack_from("<I", self.image, 0x13ABC)[0]
        self.assertEqual(context_root, 0x20007A34)
        context_base = context_root + 364
        self.assertEqual(context_base, 0x20007BA0)
        self.assertEqual(context_base + 0x16C, atomic_word)
        self.assertEqual(atomic_word, 0x20007D0C)
        self.assertEqual(worker_records, 0x20007D10)
        self.assertEqual(context_base + 0x170, worker_records)
        self.assertEqual(atomic_word + 4, worker_records)

    def test_candidate_has_one_exact_literal_word_for_atomic_address(self) -> None:
        encoded = struct.pack("<I", 0x20007D0C)
        offsets = []
        offset = 0
        while (offset := self.image.find(encoded, offset)) >= 0:
            offsets.append(offset)
            offset += 1
        self.assertEqual(offsets, [0x13ACC])

        mode6 = instructions(disassemble(MODE6_START, MODE6_END))
        self.assertFalse(
            any(
                mnemonic.startswith("str")
                and re.search(r"\[r4,\s*#(?:364|0x16c)\]", operands, re.I)
                for mnemonic, operands in mode6.values()
            )
        )

        # Exact literal and bounded initializer evidence do not exclude aliases,
        # computed addresses, indirect writes, or prove that either path runs.


    def test_indexed_worker_setup_targets_the_idle_thread_path(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)

        worker_records = struct.unpack_from("<I", self.image, 0x13ABC)[0]
        idle_entry = struct.unpack_from("<I", self.image, 0x13AC4)[0]
        self.assertEqual(worker_records, 0x20007D10)
        self.assertEqual(idle_entry, 0x0001D3CD)

        startup = instructions(disassemble(Z_CSTART_START, Z_CSTART_END))
        worker = instructions(disassemble(WORKER_START, WORKER_END))
        idle = instructions(disassemble(IDLE_START, IDLE_END))
        arch_idle = instructions(disassemble(ARCH_IDLE_START, ARCH_IDLE_END))
        setup_new_thread = instructions(
            disassemble(SETUP_NEW_THREAD_START, SETUP_NEW_THREAD_END)
        )
        arch_new_thread = instructions(
            disassemble(ARCH_NEW_THREAD_START, ARCH_NEW_THREAD_END)
        )

        # The bounded startup path carries index zero into the worker setup.
        self.assertEqual(startup[0x13AE0], ("movs", "r4, #0"))
        self.assertEqual(startup[0x13B76], ("mov", "r0, r4"))
        self.assertEqual(startup[0x13B78], ("bl", "0x13a54"))
        self.assertEqual(worker[0x13A7C], ("mla", "r5, r3, r0, r5"))
        self.assertEqual(worker[0x13A84], ("ldr", "r3, [pc, #60]"))
        self.assertEqual(setup_new_thread[0x13C4C], ("mov", "r8, r3"))
        self.assertEqual(setup_new_thread[0x13CA2], ("mov", "r3, r8"))
        self.assertEqual(setup_new_thread[0x13CA6], ("bl", "0xc09c"))
        self.assertEqual(arch_new_thread[0xC09C], ("str.w", "r3, [r2, #-32]"))

        # The worker entry is the candidate's idle routine, which loops through
        # arch_cpu_idle; that routine contains WFI.
        self.assertEqual(idle[0x1D3DE], ("bl", "0xc17c"))
        self.assertEqual(idle[0x1D3E2], ("b.n", "0x1d3ce"))
        self.assertEqual(arch_idle[0xC18C][0], "wfi")

        # This is static call/argument evidence, not proof these paths execute.

    def test_reset_path_clears_the_atomic_word_range_before_startup(self) -> None:
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)

        reset = instructions(disassemble(Z_ARM_RESET_START, Z_ARM_RESET_END))
        prep_c = instructions(disassemble(Z_ARM_PREP_C_START, Z_ARM_PREP_C_END))
        zero_ram = instructions(disassemble(ZERO_RAM_START, ZERO_RAM_END))
        fill_thunk = instructions(disassemble(FILL_THUNK_START, FILL_THUNK_END))
        fill_bytes = instructions(disassemble(FILL_BYTES_START, FILL_BYTES_END))

        self.assertEqual(reset[0xBEB2], ("bl", "0xc040"))
        self.assertEqual(prep_c[0xC082], ("bl", "0x13a3c"))
        self.assertEqual(prep_c[0xC08E], ("bl", "0x13ad0"))
        self.assertEqual(zero_ram[0x13A42], ("movs", "r1, #0"))
        self.assertEqual(zero_ram[0x13A44], ("subs", "r2, r2, r0"))
        self.assertEqual(zero_ram[0x13A46], ("bl", "0x1d24e"))
        self.assertEqual(fill_thunk[0x1D24E], ("b.w", "0x1ded6"))
        self.assertEqual(fill_bytes[0x1DED6], ("add", "r2, r0"))
        self.assertEqual(fill_bytes[0x1DEE0], ("strb.w", "r1, [r3], #1"))
        self.assertEqual(fill_bytes[0x1DEE4], ("b.n", "0x1deda"))

        clear_start = struct.unpack_from("<I", self.image, 0x13A4C)[0]
        clear_end = struct.unpack_from("<I", self.image, 0x13A50)[0]
        atomic_word = 0x20007D0C
        worker_records = struct.unpack_from("<I", self.image, 0x13ABC)[0]
        self.assertEqual(clear_start, 0x20001A00)
        self.assertEqual(clear_end, 0x20009C94)
        self.assertLessEqual(clear_start, atomic_word)
        self.assertLessEqual(atomic_word + 4, clear_end)
        self.assertLessEqual(clear_start, worker_records)
        self.assertLess(worker_records, clear_end)

        # The reset path clears this address before z_cstart, but other
        # initializers and computed writers between these operations remain
        # outside this bounded screen.

    def test_pre_cstart_initializers_copy_elsewhere_and_write_nvic(self) -> None:
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)

        prep_c = instructions(disassemble(Z_ARM_PREP_C_START, Z_ARM_PREP_C_END))
        data_copy = instructions(disassemble(Z_DATA_COPY_START, Z_DATA_COPY_END))
        copy_thunk = instructions(disassemble(COPY_THUNK_START, COPY_THUNK_END))
        copy_bytes = instructions(disassemble(COPY_BYTES_START, COPY_BYTES_END))
        interrupt_init = instructions(
            disassemble(Z_ARM_INTERRUPT_INIT_START, Z_ARM_INTERRUPT_INIT_END)
        )

        self.assertEqual(prep_c[0xC086], ("bl", "0x149d8"))
        self.assertEqual(prep_c[0xC08A], ("bl", "0xbe74"))
        self.assertEqual(data_copy[0x149DA], ("ldr", "r0, [pc, #24]"))
        self.assertEqual(data_copy[0x149DC], ("ldr", "r2, [pc, #24]"))
        self.assertEqual(data_copy[0x149DE], ("ldr", "r1, [pc, #28]"))
        self.assertEqual(data_copy[0x149E0], ("subs", "r2, r2, r0"))
        self.assertEqual(data_copy[0x149E2], ("bl", "0x1d252"))
        self.assertEqual(data_copy[0x149EA], ("ldr", "r2, [pc, #20]"))
        self.assertEqual(data_copy[0x149EC], ("ldr", "r1, [pc, #20]"))
        self.assertEqual(data_copy[0x149EE], ("ldr", "r0, [pc, #24]"))
        self.assertEqual(data_copy[0x149F0], ("b.w", "0x1d252"))
        self.assertEqual(copy_thunk[0x1D252], ("b.w", "0x1de88"))
        self.assertEqual(copy_bytes[0x1DE88], ("add", "r2, r1"))
        self.assertEqual(copy_bytes[0x1DE8C], ("cmp", "r1, r2"))
        self.assertEqual(copy_bytes[0x1DE8E], ("bne.n", "0x1de92"))
        self.assertEqual(copy_bytes[0x1DE90], ("bx", "lr"))
        self.assertEqual(copy_bytes[0x1DE94], ("ldrb.w", "r4, [r1], #1"))
        self.assertEqual(copy_bytes[0x1DE9A], ("strb.w", "r4, [r3, #1]!"))

        copy_start = struct.unpack_from("<I", self.image, 0x149F4)[0]
        copy_limit = struct.unpack_from("<I", self.image, 0x149F8)[0]
        copy_source = struct.unpack_from("<I", self.image, 0x149FC)[0]
        empty_copy_len = struct.unpack_from("<I", self.image, 0x14A00)[0]
        empty_copy_source = struct.unpack_from("<I", self.image, 0x14A04)[0]
        empty_copy_dest = struct.unpack_from("<I", self.image, 0x14A08)[0]
        self.assertEqual((copy_start, copy_limit, copy_source), (0x20000000, 0x20001900, 0x23C3C))
        self.assertEqual((empty_copy_len, empty_copy_source, empty_copy_dest), (0, 0x23C3C, 0x20000000))
        self.assertFalse(copy_start <= 0x20007D0C < copy_limit)

        self.assertEqual(interrupt_init[0xBE74], ("movs", "r3, #0"))
        self.assertEqual(interrupt_init[0xBE76], ("movs", "r1, #32"))
        self.assertEqual(interrupt_init[0xBE78], ("ldr", "r0, [pc, #12]"))
        self.assertEqual(interrupt_init[0xBE7A], ("adds", "r2, r0, r3"))
        self.assertEqual(interrupt_init[0xBE7C], ("adds", "r3, #1"))
        self.assertEqual(interrupt_init[0xBE7E], ("cmp", "r3, #60"))
        self.assertEqual(interrupt_init[0xBE80], ("strb.w", "r1, [r2, #768]"))
        self.assertEqual(interrupt_init[0xBE84], ("bne.n", "0xbe7a"))
        interrupt_base = struct.unpack_from("<I", self.image, 0xBE88)[0]
        interrupt_start = interrupt_base + 0x300
        interrupt_end = interrupt_start + 60
        self.assertEqual(interrupt_base, 0xE000E100)
        self.assertFalse(interrupt_start <= 0x20007D0C < interrupt_end)

        # These bounded direct callees do not write the atomic word after the
        # clear. This is not a complete computed/indirect writer census.


if __name__ == "__main__":
    unittest.main()
