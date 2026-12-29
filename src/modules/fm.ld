/* The overlay RAM (ckcpu.ld __update_area_start) as far as the APRS receiver's state (__aprs_ram_start), which goes on */
MEMORY
{
    RAM (rwx) : ORIGIN = 0x00044400, LENGTH = 0x00010300
}
INCLUDE module.ld
