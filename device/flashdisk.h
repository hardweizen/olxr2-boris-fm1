/* A small compressed disk in the FM-1's flash, for the LXR's files (flashdisk.c)
 * SPDX-License-Identifier: GPL-3.0-only */
#ifndef FLASHDISK_H
#define FLASHDISK_H
#include <stdint.h>

#define FLASHDISK_SECTOR	512
#define FLASHDISK_SECTORS	4080		/* what the file system sees: 2 MB, a little less than FAT12 can count. How much of it fits depends on the content */
#define FLASHDISK_BLOCKS	63			/* of 4 KB in the flash; at most 63 (map[] counts in 4 bytes) */

/* looks for the disk's content in the flash. Sectors that were never written are 0 */
void flashdisk_open(void);
/* 1: done */
int flashdisk_read(uint32_t sector, uint8_t* data);
/* 1: done, 0: full or the flash is broken; then the old content is still there */
int flashdisk_write(uint32_t sector, const uint8_t* data);
/* the file system doesn't need this sector any more. Its old content can be back after the next start */
void flashdisk_forget(uint32_t sector);
/* erases one block that will be needed, if there is one: 1. An erase interrupts the sound */
int flashdisk_tidy(void);
/* blocks that are erased and free: 4 KB that can be written without an erase, each */
uint32_t flashdisk_numErased(void);
/* how full it is, in percent */
uint32_t flashdisk_used(void);

/* given by the platform. offset: from the start of the disk's part of the flash */
const uint8_t* flashdisk_flash(uint32_t offset);
int flashdisk_flashErase(uint32_t offset);
int flashdisk_flashWrite(uint32_t offset, const void* data, uint32_t size);
#endif
