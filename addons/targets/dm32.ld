/* The add-ons' RAM of the DM-32: the add-on area of src/ckcpu.ld, __addon_area_start to __addon_area_end. The
   firmware refuses an add-on linked for another address (src/services/addon.c) */
MEMORY
{
    RAM (rwx) : ORIGIN = 0x0003F400, LENGTH = 0x00005000
}
INCLUDE addon.ld
