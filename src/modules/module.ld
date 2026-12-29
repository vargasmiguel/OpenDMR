/* A native add-on's image (docs/addons.md): code, constants and initialized variables, then the variables the firmware
   clears. The firmware's symbols come from its ELF (-R, src/Makefile) */
ENTRY(module_main)
SECTIONS
{
    .image : {
        __image_start = .;
        *(.text .text.* .staticcode*)
        . = ALIGN(4);
        KEEP(*(.rodata.addon_icon))
        *(.rodata .rodata.*)
        . = ALIGN(4);
        *(.data .data.*)
        . = ALIGN(4);
        __image_end = .;
    } > RAM
    .bss (NOLOAD) : {
        *(.bss .bss.*) *(COMMON) *(.tetra_bss*)
        . = ALIGN(4);
        __memory_end = .;
    } > RAM
}
