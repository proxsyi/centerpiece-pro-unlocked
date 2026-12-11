/* Memory map for the confirmed exact part, `LPC5526JBD100`
 * (`docs/HARDWARE-SOFTWARE-MAP.md` §2.1: read directly off the chip
 * package in a user-supplied photo of the physically disassembled
 * board, cross-checked against NXP's own LPC55S2x/LPC552x datasheet).
 *
 * FLASH length is independently confirmed twice: the device's own
 * bootloader GetProperty(FlashSizeInBytes) returned 0x00040000 (256
 * KiB) live over USB (HARDWARE-SOFTWARE-MAP.md §2/§5.3), and NXP's
 * datasheet declares 256 KiB on-chip flash for this exact part number
 * -- not a placeholder, two independent sources agreeing.
 *
 * RAM origin/length (0x20000000, 96 KiB) is taken directly from NXP's
 * own official GCC linker script for this exact part
 * (`vendor/nxp-lpc5526-sdk/gcc/LPC5526_flash.ld`'s `m_data` region),
 * not re-derived or guessed. This is the "System Bus" SRAM a normal
 * flash-resident application uses; it deliberately excludes the
 * additional 32 KiB "Code Bus" SRAMX region at 0x04000000 (used by
 * NXP's RAM-resident/bootloader-loaded linker variant, not relevant to
 * a flash-resident app like this one) and the separate 16 KiB USB SRAM
 * region at 0x40100000 (reserved for a future real USB stack, not
 * general-purpose RAM).
 *
 * This replaces the prior placeholder map (256 KiB flash + an
 * unverified conservative 128 KiB RAM guess, deliberately smaller than
 * every publicly documented LPC55xxx SRAM size) now that the exact
 * part is confirmed rather than family-level only. Still NOT confirmed
 * by this: board revision beyond the carrier's own silkscreened
 * identity, debug-protection state, or write/erase-command acceptance
 * -- do not flash a binary linked against this script onto real
 * hardware without separate explicit authorization regardless.
 */
MEMORY
{
    FLASH : ORIGIN = 0x00000000, LENGTH = 256K
    RAM   : ORIGIN = 0x20000000, LENGTH = 96K
}
