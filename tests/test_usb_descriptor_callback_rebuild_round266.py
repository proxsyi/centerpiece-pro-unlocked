from __future__ import annotations

import csv
import hashlib
import struct
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
IMAGE = ROOT / "firmware/cp-pro-mcu-0.6.2-362dfdd.bin"
IMAGE_SHA256 = "9f36ad17ed901307c21ffc349042e837a161085f9f14b003dbd41a3bef896b43"
SPANS = {
    "descriptor_walker": (0xAB78, 0xAD34, "18bc05be4e713c50e291d9619aceb1a0fc2ce8ebc95ae5d1dc1043c84c004682"),
    "descriptor_walker_literals": (0xAD34, 0xAD50, "799dfe8bfb817765fb1259fecce30beaadf30c460d909183234a42de979441cd"),
    "endpoint_capability": (0x1880C, 0x18832, "87c369d3a4bc4450d648340b1b71c53f0cc946eca461df71bdd54dffee519e49"),
    "descriptor_template": (0x25304, 0x253E7, "8bfba74e9e6faccc17b33e6e5f6c2e8d6218902c0271181ffd0a14d86da790e6"),
    "interface_rows": (0x253E8, 0x25430, "f2a3a3471448f0135fcdd2406078d43b75e6ce160439a58b9383a983ef11dd72"),
    "cdc_endpoint_table": (0x248D0, 0x248E8, "a98b5841d1af0984f30c503ec69c437fe63411cbe59a7ed11823cddf9ed2387b"),
    "hid_endpoint_table": (0x24910, 0x24920, "e964f9d550b7e8230bd7747f4cb9ccd28a1e2ca6b3322851b0e05fa4e541c51b"),
    "cdc_interface_callback": (0x17CEE, 0x17D02, "6e982e07cfd751a08effec4a18936e2ca938680db5466a22f39768e8c8e2b8c0"),
    "hid_interface_callback": (0x18780, 0x18786, "17fe135bdb4a067088e153f422e4e451e12a59f62bd6f3d2fa922dc72b4df277"),
}
CALLBACK_NAMES = {
    0x17CEE: ("patch_cdc_composite_interface_numbers", 20, "src/module_00016000_00017fff.c"),
    0x18780: ("patch_hid_interface_number_and_endpoint_count", 6, "src/module_00018000_00019fff.c"),
}


def parse_descriptors(image: bytes, start: int, end: int) -> list[tuple[int, bytes]]:
    result = []
    cursor = start
    while cursor < end:
        length = image[cursor]
        if length < 2 or cursor + length > end:
            raise AssertionError(f"invalid descriptor length at {cursor:#x}: {length}")
        result.append((cursor, image[cursor : cursor + length]))
        cursor += length
    if cursor != end:
        raise AssertionError(f"descriptor walk ended at {cursor:#x}, expected {end:#x}")
    return result


def capability_row(address: int) -> int | None:
    row = ((address >> 7) + 2 * address) & 0xFF
    return row if row < 12 else None


def allocate_candidate_endpoints(image: bytes, endpoint_offsets: list[int]) -> list[int]:
    used_rows = {0, 1}  # candidate bitset reserves endpoint zero OUT/IN
    assigned = []
    for offset in endpoint_offsets:
        direction = image[offset + 2] & 0x80
        for number in range(1, 16):
            address = direction | number
            row = capability_row(address)
            attributes = image[offset + 3] & 0x03
            if row is not None and row not in used_rows and attributes != 0:
                used_rows.add(row)
                assigned.append(address)
                break
        else:
            raise AssertionError(f"candidate allocator found no endpoint for descriptor {offset:#x}")
    return assigned


class DescriptorCallbackReconstructionRound266Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.image = IMAGE.read_bytes()
        cls.protocol = (ROOT / "docs/PROTOCOL.md").read_text()

    def test_candidate_image_and_bounded_spans_are_pinned(self) -> None:
        self.assertEqual(len(self.image), 153_296)
        self.assertEqual(hashlib.sha256(self.image).hexdigest(), IMAGE_SHA256)
        for name, (start, end, expected_hash) in SPANS.items():
            with self.subTest(span=name):
                self.assertEqual(hashlib.sha256(self.image[start:end]).hexdigest(), expected_hash)

    def test_interface_rows_point_to_the_two_raw_callbacks(self) -> None:
        self.assertEqual(struct.unpack_from("<I", self.image, 0x253F0)[0], 0x00017CEF)
        self.assertEqual(struct.unpack_from("<I", self.image, 0x25414)[0], 0x00018781)
        self.assertEqual(self.image[0x253E8 + 0x1C], 3)
        self.assertEqual(self.image[0x2540C + 0x1C], 2)
        self.assertEqual(struct.unpack_from("<I", self.image, 0x253E8 + 0x20)[0], 0x20000C94)
        self.assertEqual(struct.unpack_from("<I", self.image, 0x2540C + 0x20)[0], 0x20000CD4)

    def test_walker_indirectly_calls_a_nonnull_row_callback_with_descriptor_and_index(self) -> None:
        # ldr r3,[r5,#8]; cmp r3,#0; beq; mov r1,r8; mov r0,r4; blx r3
        self.assertEqual(self.image[0xAC12:0xAC1E], bytes.fromhex("ab68002bead0414620469847"))
        round_line = next((line for line in self.protocol.splitlines() if "Round 266" in line), "")
        self.assertIn("0xac1c", round_line)

    def test_reconstructed_callbacks_match_the_candidate_abi_and_raw_entries(self) -> None:
        with (ROOT / "MANIFEST.csv").open(newline="") as handle:
            manifest = {int(row["address"], 0): row for row in csv.DictReader(handle)}
        self.assertEqual(int(manifest[0x17CD8]["size_bytes"]), 0x17CEE - 0x17CD8)
        self.assertEqual(int(manifest[0x1872A]["size_bytes"]), 0x18780 - 0x1872A)
        for address, (name, size, source_path) in CALLBACK_NAMES.items():
            with self.subTest(address=hex(address)):
                row = manifest.get(address)
                if row is None:
                    self.fail(f"manifest entry missing for {address:#x}")
                self.assertEqual(row["name"], name)
                self.assertEqual(int(row["size_bytes"]), size)
                self.assertEqual(row["decompile_status"], "raw-reconstructed")
                source = (ROOT / source_path).read_text()
                address_text = f"address:  0x{address:08x}"
                if address_text not in source:
                    self.fail(f"source header missing for {address:#x}")
                if f"* name:     {name}" not in source or name + "(" not in source:
                    self.fail(f"reconstructed source definition missing for {address:#x}")
                if f"* size:     {size} bytes" not in source:
                    self.fail(f"source size header mismatch for {address:#x}")
                signature = source.find(f"void {name}(")
                brace = source.find("{", signature) if signature >= 0 else -1
                close = source.find("\n}", brace + 1) if brace >= 0 else -1
                if signature < 0 or brace < 0 or close < 0:
                    self.fail(f"bounded source body missing for {address:#x}")
                body = source[brace + 1 : close]
                expected_stores = (
                    ("param_1[2] = param_2;", "param_1[26] = param_2;", "param_1[37] = bVar1;", "param_1[27] = bVar1;", "param_1[-6] = param_2;")
                    if address == 0x17CEE
                    else ("param_1[2] = param_2;", "param_1[4] = 2;")
                )
                for store in expected_stores:
                    self.assertIn(store, body)
        cdc_source = (ROOT / CALLBACK_NAMES[0x17CEE][2]).read_text()
        cdc_headers = ("address:  0x00017cd8", "address:  0x00017cee", "address:  0x00017d64")
        if not all(header in cdc_source for header in cdc_headers):
            self.fail("CDC callback source headers are incomplete")
        self.assertLess(cdc_source.index(cdc_headers[0]), cdc_source.index(cdc_headers[1]))
        self.assertLess(cdc_source.index(cdc_headers[1]), cdc_source.index(cdc_headers[2]))
        hid_source = (ROOT / CALLBACK_NAMES[0x18780][2]).read_text()
        hid_headers = ("address:  0x0001872a", "address:  0x00018780", "address:  0x000187ce")
        if not all(header in hid_source for header in hid_headers):
            self.fail("HID callback source headers are incomplete")
        self.assertLess(hid_source.index(hid_headers[0]), hid_source.index(hid_headers[1]))
        self.assertLess(hid_source.index(hid_headers[1]), hid_source.index(hid_headers[2]))

    def test_candidate_template_walk_patches_interfaces_and_allocates_endpoint_addresses(self) -> None:
        template = bytearray(self.image[0x25304:0x253E7])
        absolute_descriptors = parse_descriptors(self.image, 0x25316, 0x25381)
        interface_offsets = [offset for offset, desc in absolute_descriptors if desc[1] == 4 and desc[3] == 0]
        endpoint_offsets = [offset for offset, desc in absolute_descriptors if desc[1] == 5]
        self.assertEqual(interface_offsets, [0x25327, 0x2534A, 0x25361])
        self.assertEqual(endpoint_offsets, [0x25343, 0x25353, 0x2535A, 0x25373, 0x2537A])
        self.assertEqual(self.image[0x25318:0x2531B], bytes(3))

        cdc = 0x25327 - 0x25304
        template[cdc + 2] = 0
        template[cdc + 26] = 0
        template[cdc + 37] = 1
        template[cdc + 27] = 1
        template[cdc - 6] = 0
        hid = 0x25361 - 0x25304
        template[hid + 2] = 2
        template[hid + 4] = 2
        template[0x25318 - 0x25304 : 0x2531B - 0x25304] = (107).to_bytes(2, "little") + b"\x03"

        self.assertEqual(template[0x25321 - 0x25304], 0)  # IAD bFirstInterface
        self.assertEqual(template[0x25329 - 0x25304], 0)  # CDC control bInterfaceNumber
        self.assertEqual(template[0x25341 - 0x25304], 0)  # Union master interface
        self.assertEqual(template[0x25342 - 0x25304], 1)  # Union slave interface
        self.assertEqual(template[0x2534C - 0x25304], 1)  # CDC data bInterfaceNumber
        self.assertEqual(template[0x25363 - 0x25304], 2)  # HID bInterfaceNumber
        self.assertEqual(template[0x25365 - 0x25304], 2)  # HID bNumEndpoints
        self.assertEqual(int.from_bytes(template[0x25318 - 0x25304 : 0x2531A - 0x25304], "little"), 107)
        self.assertEqual(template[0x2531A - 0x25304], 3)
        self.assertEqual(allocate_candidate_endpoints(self.image, endpoint_offsets), [0x81, 0x82, 0x01, 0x83, 0x02])

    def test_protocol_keeps_candidate_template_distinct_from_live_usb_configuration(self) -> None:
        round_line = next((line for line in self.protocol.splitlines() if "Round 266" in line), "")
        self.assertTrue(round_line, "Round 266 protocol note is missing")
        self.assertIn("candidate-static", round_line)
        self.assertIn("host-visible", round_line)
        self.assertIn("not a runtime descriptor capture", round_line)


if __name__ == "__main__":
    unittest.main()
