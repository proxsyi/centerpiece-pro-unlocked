import unittest

from tools.progress_lib import count_functions_in_text


class CountFunctionsTests(unittest.TestCase):
    def test_counts_signature_with_return_type_name_and_params_on_separate_lines(self):
        source = """\
undefined4
usb_normal_mode_receive_validate
          (undefined4 param_1,undefined4 param_2,
           undefined4 param_3,undefined4 param_4)

{
  return 0;
}
"""
        self.assertEqual(count_functions_in_text(source), (1, 0, 1))


if __name__ == "__main__":
    unittest.main()
