/* PLACEHOLDER memory map -- NOT confirmed against the physical device's
 * exact silicon part number, which `docs/HARDWARE-SOFTWARE-MAP.md` §2
 * explicitly lists as still unknown ("family-level only": NXP LPC55-
 * family, self-confirmed via the bootloader's own USB manufacturer
 * string). Do NOT flash a binary linked against this script onto real
 * hardware without first re-deriving these numbers from the confirmed
 * part number.
 *
 * FLASH length is the one number that *is* live-confirmed: the device's
 * own bootloader GetProperty(FlashSizeInBytes) returned 0x00040000 (256
 * KiB) -- see HARDWARE-SOFTWARE-MAP.md §2 and §5.3.
 *
 * RAM length is an unverified conservative placeholder (128 KiB), picked
 * to be safely smaller than every publicly documented LPC55xxx SRAM size
 * rather than guessing the real one; it exists only so this crate links
 * and runs under host-side cross-build verification, not to size a real
 * device image.
 */
MEMORY
{
    FLASH : ORIGIN = 0x00000000, LENGTH = 256K
    RAM   : ORIGIN = 0x20000000, LENGTH = 128K
}
