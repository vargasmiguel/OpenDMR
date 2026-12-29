/* The add-ons' RAM of the DM-32: the overlay RAM of src/ckcpu.ld, __update_area_start to __update_area_end. The
   firmware refuses an add-on linked for another address (src/services/addon.c) */
MEMORY
{
    RAM (rwx) : ORIGIN = 0x00044400, LENGTH = 0x00012B24
}
INCLUDE addon.ld
