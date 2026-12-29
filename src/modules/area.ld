/* The add-on area (ckcpu.ld __addon_area_start): the receivers go on beside it */
MEMORY
{
    RAM (rwx) : ORIGIN = 0x0003F400, LENGTH = 0x00005000
}
INCLUDE module.ld
