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
MANAGER_CHILD_ARRAY = 0x2249C
PWM_METHOD_TABLE = 0x224AC
PWM_CHILD_OBJECT = 0x1E5D8
PWM_OPERATION_TABLE = 0x22518
ADC_ROW = 0x1E590
ADC_OPERATION_TABLE = 0x223B0


def words(image: bytes, address: int, count: int) -> tuple[int, ...]:
    return tuple(struct.unpack_from("<I", image, address + 4 * i)[0] for i in range(count))


def disassemble(start: int, stop: int) -> str:
    return subprocess.check_output(
        [
            "arm-none-eabi-objdump", "-D", "-b", "binary", "-m", "arm",
            "-M", "force-thumb", "--adjust-vma=0",
            f"--start-address={start:#x}", f"--stop-address={stop:#x}", str(IMAGE),
        ],
        text=True,
    )


class LpadcDispatcherKnownPwmCallerRound234Tests(unittest.TestCase):
    """Conditionally resolve the two known direct dispatcher arguments."""

    def test_manager_index_zero_path_passes_pwm_child_not_adc_registry_row(self):
        image = IMAGE.read_bytes()
        self.assertEqual(hashlib.sha256(image).hexdigest(), EXPECTED_SHA256)

        # Candidate-static manager object -> one-element child list, plus its
        # method table containing both direct callers of dispatcher 0x1858.
        self.assertEqual(words(image, MANAGER_OBJECT, 4),
                         (0x23B49, MANAGER_DESCRIPTOR, PWM_METHOD_TABLE, 0x20001472))
        self.assertEqual(words(image, MANAGER_DESCRIPTOR, 3),
                         (1, MANAGER_CHILD_ARRAY, PWM_CHILD_OBJECT))
        self.assertEqual(words(image, MANAGER_CHILD_ARRAY, 1), (PWM_CHILD_OBJECT,))
        self.assertEqual(words(image, PWM_METHOD_TABLE, 5),
                         (0x192C5, 0x192CB, 0x19239, 0, 0x1927D))
        self.assertEqual(words(image, PWM_CHILD_OBJECT, 3),
                         (0x23B5B, 0x224EC, PWM_OPERATION_TABLE))
        self.assertEqual(words(image, ADC_ROW, 3), (0x23ADD, 0x22358, ADC_OPERATION_TABLE))
        self.assertNotEqual(PWM_CHILD_OBJECT, ADC_ROW)
        self.assertNotEqual(PWM_OPERATION_TABLE, ADC_OPERATION_TABLE)

        period = disassemble(0x19238, 0x1927C)
        for instruction in (
            "1923a:\t6845      \tldr\tr5, [r0, #4]",
            "1923c:\t6828      \tldr\tr0, [r5, #0]",
            "1923e:\t4288      \tcmp\tr0, r1",
            "19240:\td906      \tbls.n\t0x19250",
            "1925e:\t686d      \tldr\tr5, [r5, #4]",
            "19260:\t010e      \tlsls\tr6, r1, #4",
            "19272:\t59a8      \tldr\tr0, [r5, r6]",
            "19274:\tf7e8 faf0 \tbl\t0x1858",
        ):
            self.assertIn(instruction, period)

        duty = disassemble(0x1927C, 0x192C4)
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
            self.assertIn(instruction, duty)

        # If the incoming object is 0x1e608, count=1 permits only index 0;
        # both known call paths then load r0=0x1e5d8, whose +8 table is 0x22518.
        self.assertEqual(words(image, MANAGER_DESCRIPTOR, 1), (1,))
        self.assertEqual(words(image, MANAGER_CHILD_ARRAY, 1), (PWM_CHILD_OBJECT,))
        self.assertEqual(words(image, PWM_CHILD_OBJECT + 8, 1), (PWM_OPERATION_TABLE,))
        self.assertNotEqual(words(image, PWM_CHILD_OBJECT + 8, 1), (ADC_OPERATION_TABLE,))


if __name__ == "__main__":
    unittest.main()
