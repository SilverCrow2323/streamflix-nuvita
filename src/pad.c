/*
 * Reserved layout padding for the Vita ELF-to-VELF converter.
 * tools/fix-vita-elf-padding.sh grows this array when the SCE metadata
 * cannot fit between the first and second PT_LOAD segments.
 */
const unsigned char streamflix_pad[16] __attribute__((used, aligned(16))) = { 0 };
