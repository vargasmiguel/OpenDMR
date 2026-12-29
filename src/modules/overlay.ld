/* The overlay RAM (ckcpu.ld __update_area_start), instead of the vocoder or another receiver */
MEMORY
{
    RAM (rwx) : ORIGIN = 0x00044400, LENGTH = 0x00012B24
}
INCLUDE module.ld
