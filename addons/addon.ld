/* An add-on's image: code, constants and initialized variables, then the variables the firmware clears */
ENTRY(addon_main)
SECTIONS
{
    .image : {
        __image_start = .;
        *(.text .text.*)
        . = ALIGN(4);
        KEEP(*(.rodata.addon_icon))
        *(.rodata .rodata.*)
        . = ALIGN(4);
        *(.data .data.*)
        . = ALIGN(4);
        __image_end = .;
    } > RAM
    .bss (NOLOAD) : {
        *(.bss .bss.*) *(COMMON)
        . = ALIGN(4);
        __memory_end = .;
    } > RAM
}
