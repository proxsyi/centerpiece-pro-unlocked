import hashlib
import struct
import subprocess
import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
EXPECTED_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
MANAGER_OBJECT = 0x1E608
MANAGER_DESCRIPTOR = 0x22494
MANAGER_TABLE = 0x224AC
CHILD_ARRAY = 0x2249C
PWM_CHILD = 0x1E5D8
PWM_TABLE = 0x22518
DISPATCHER = 0x1858


def words(image: bytes, address: int, count: int) -> tuple[int, ...]:
    return tuple(struct.unpack_from("<I", image, address + 4 * i)[0] for i in range(count))


def word_occurrences(image: bytes, value: int) -> tuple[int, ...]:
    needle = struct.pack("<I", value)
    return tuple(i for i in range(len(image) - 3) if image[i : i + 4] == needle)


def disassemble(start: int, stop: int) -> str:
    return subprocess.check_output(
        [
            "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
            "-M", "force-thumb", "--adjust-vma=0",
            f"--start-address={start:#x}", f"--stop-address={stop:#x}", str(IMAGE),
        ],
        text=True,
    )


class LpadcManagerMethodArgumentProvenanceRound235Tests(unittest.TestCase):
    """Pin one candidate-static caller's manager object and child selection."""

    def test_clamp_helper_tail_dispatches_manager_index_zero_to_pwm_child(self):
        image = IMAGE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)

        # Exact byte-offset scan, including the three distinct stored forms.
        self.assertEqual(word_occurrences(image, MANAGER_OBJECT), (0x6534, 0x66E8, 0x1E19C))
        self.assertEqual(words(image, 0x6534, 1), (MANAGER_OBJECT,))
        self.assertEqual(words(image, 0x66E8, 1), (MANAGER_OBJECT,))
        self.assertEqual(words(image, 0x1E198, 2), (0x192F3, MANAGER_OBJECT))

        # The bounded caller loads 0x1e608, selects method-table slot +16,
        # sets index r1=0, and tail-branches through that method pointer.
        self.assertEqual(words(image, MANAGER_OBJECT, 4),
                         (0x23B49, MANAGER_DESCRIPTOR, MANAGER_TABLE, 0x20001472))
        self.assertEqual(words(image, MANAGER_TABLE, 5),
                         (0x192C5, 0x192CB, 0x19239, 0, 0x1927D))
        caller = disassemble(0x650C, 0x6530)
        for instruction in (
            "651e:\t4805      \tldr\tr0, [pc, #20]",
            "6520:\t6883      \tldr\tr3, [r0, #8]",
            "6522:\t691b      \tldr\tr3, [r3, #16]",
            "6524:\tb10b      \tcbz\tr3, 0x652a",
            "6526:\t2100      \tmovs\tr1, #0",
            "6528:\t4718      \tbx\tr3",
        ):
            self.assertIn(instruction, caller)

        # Entry 0x1927c checks the one-element descriptor, selects child 0,
        # and calls the generic dispatcher with that child in r0.
        self.assertEqual(words(image, MANAGER_DESCRIPTOR, 3), (1, CHILD_ARRAY, PWM_CHILD))
        self.assertEqual(words(image, CHILD_ARRAY, 1), (PWM_CHILD,))
        self.assertEqual(words(image, PWM_CHILD + 8, 1), (PWM_TABLE,))
        method = disassemble(0x1927C, 0x192B8)
        for instruction in (
            "19280:\t6843      \tldr\tr3, [r0, #4]",
            "19284:\t681a      \tldr\tr2, [r3, #0]",
            "19286:\t428a      \tcmp\tr2, r1",
            "19288:\td919      \tbls.n\t0x192be",
            "1928e:\t685f      \tldr\tr7, [r3, #4]",
            "1929a:\tea4f 1801 \tmov.w\tr8, r1, lsl #4",
            "192b0:\tf857 0008 \tldr.w\tr0, [r7, r8]",
            "192b4:\tf7e8 fad0 \tbl\t0x1858",
        ):
            self.assertIn(instruction, method)
        self.assertEqual(words(image, PWM_TABLE, 2), (0x19565, 0x1952F))
        self.assertNotEqual(words(image, PWM_TABLE, 2), (0x1889F, 0x18A05))

        # Separate exact occurrences at 0x66e8 and 0x1e19c are not classified
        # as routes into this dispatcher by this bounded trace.


if __name__ == "__main__":
    unittest.main()
