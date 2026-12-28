#include "loader.h"

/* The system image on the CompactFlash card: the MBR, the active partition
 * of the type Minix (0x81), its Minix V2 file system (1 KiB blocks, 64-byte
 * inodes, 16-byte directory entries, as mkminixfs.py makes it), the file
 * /boot/image. The sectors are read as words: the fields are little-endian,
 * as the memory of the Stackette. */

#define MINIX_PART	0x81
#define MAGIC		0x2468
#define BLK_WORDS	512
#define IMAGE_PATH_1	"boot"
#define IMAGE_PATH_2	"image"
#define TOP_PAGE	0x2000		/* the end of the RAM */
#define LOW_PAGE	0x200		/* the image goes no lower */
#define IMAGE_MAX	0x1000		/* pages */
#define MODE_FMT	0xf000
#define MODE_DIR	0x4000
#define MODE_REG	0x8000

unsigned image_page;

static unsigned long part;		/* the first sector of the partition */
static unsigned blk[BLK_WORDS];		/* a block of a file */
static unsigned ind1[BLK_WORDS];	/* an indirect block */
static unsigned ind2[BLK_WORDS];	/* the double indirect block */
static unsigned long ind1_no, ind2_no;	/* their block numbers (0: none) */

static unsigned imap_blocks, zmap_blocks;
static unsigned izn[20];		/* the zones of the inode: 10 of 32 bits */
static unsigned imode;
static unsigned long isize;

static unsigned long zone_of(w)
unsigned *w;
{
  return ((unsigned long) w[1] << 16) | w[0];
}

/* a block of the file system: two sectors */
static int rd_block(b, buf)
unsigned long b;
unsigned *buf;
{
  unsigned long s;

  s = part + b * 2;
  if (ide_read(s, buf) || ide_read(s + 1, buf + 256)) return -1;
  return 0;
}

static int rd_inode(n)
unsigned n;
{
  unsigned *p;
  unsigned i;

  if (n == 0) return -1;
  if (rd_block((unsigned long) (2 + imap_blocks + zmap_blocks + (n - 1) / 16), blk)) return -1;
  p = blk + ((n - 1) % 16) * 32;
  imode = p[0];
  isize = ((unsigned long) p[5] << 16) | p[4];
  for (i = 0; i < 20; i++) izn[i] = p[12 + i];
  ind1_no = ind2_no = 0;
  return 0;
}

/* the zone of the block n of the file */
static unsigned long bmap(n)
unsigned n;
{
  unsigned long z;
  unsigned i;

  if (n < 7) return zone_of(izn + 2 * n);
  n -= 7;
  if (n < 256) {
	z = zone_of(izn + 14);
  } else {
	n -= 256;
	z = zone_of(izn + 16);
	if (z == 0) return 0;
	if (ind2_no != z) {
		if (rd_block(z, ind2)) return 0;
		ind2_no = z;
	}
	i = n / 256;
	n %= 256;
	z = zone_of(ind2 + 2 * i);
  }
  if (z == 0) return 0;
  if (ind1_no != z) {
	if (rd_block(z, ind1)) return 0;
	ind1_no = z;
  }
  return zone_of(ind1 + 2 * n);
}

/* the block n of the file into blk */
static int rd_file_block(n)
unsigned n;
{
  unsigned long z;

  if ((z = bmap(n)) == 0) return -1;
  return rd_block(z, blk);
}

/* the inode of the name in the directory (the inode in izn...), or 0 */
static unsigned lookup(name)
char *name;
{
  unsigned n, i, j, nblocks;
  unsigned char *e;

  if ((imode & MODE_FMT) != MODE_DIR) return 0;
  nblocks = (unsigned) ((isize + 1023) / 1024);
  for (n = 0; n < nblocks; n++) {
	if (rd_file_block(n)) return 0;
	for (i = 0; i < 64; i++) {
		e = (unsigned char *) (blk + i * 8);
		if (e[0] == 0 && e[1] == 0) continue;
		for (j = 0; j < 14; j++) {
			if (e[2 + j] != (unsigned char) name[j]) break;
			if (name[j] == 0) {
				j = 14;
				break;
			}
		}
		if (j == 14)
			return blk[i * 8];
	}
  }
  return 0;
}

static int fail(msg)
char *msg;
{
  puts(msg);
  puts("\n");
  return -1;
}

/* the MBR and the superblock: the file system is ready to read */
static int open_fs()
{
  unsigned i;
  unsigned char *e;

  if (ide_read(0L, blk)) return fail("Cannot read the card.");
  e = (unsigned char *) blk;
  if (e[510] != 0x55 || e[511] != 0xaa) return fail("No partition table on the card.");
  part = 0;
  for (i = 0; i < 4; i++) {
	e = (unsigned char *) blk + 446 + 16 * i;
	if (e[0] == 0x80 && e[4] == MINIX_PART) {
		part = (unsigned long) ((unsigned) e[8] | (unsigned) e[9] << 8) |
		  ((unsigned long) ((unsigned) e[10] | (unsigned) e[11] << 8) << 16);
		break;
	}
  }
  if (part == 0) return fail("No active Minix partition.");
  if (rd_block(1L, blk)) return fail("Cannot read the file system.");
  if (blk[8] != MAGIC) return fail("The partition is not a Minix V2 file system.");
  imap_blocks = blk[2];
  zmap_blocks = blk[3];
  return 0;
}

/* /boot/image: the inode is read, its size is the result */
static int find_image()
{
  unsigned n;

  if (rd_inode(1)) return fail("Cannot read the root directory.");
  if ((n = lookup(IMAGE_PATH_1)) == 0 || rd_inode(n))
	return fail("No /boot on the card.");
  if ((n = lookup(IMAGE_PATH_2)) == 0 || rd_inode(n))
	return fail("No /boot/image on the card.");
  if ((imode & MODE_FMT) != MODE_REG) return fail("/boot/image is not a file.");
  return 0;
}

void boot_cf()
{
  unsigned pages, n, k, i;
  unsigned *s, *d;

  puts("Reading the card...\n");
  if (ide_init()) {
	puts("No card.\n");
	return;
  }
  if (open_fs() || find_image()) return;
  pages = (unsigned) ((isize + 4095) / 4096);
  if (pages == 0 || pages > IMAGE_MAX || TOP_PAGE - pages < LOW_PAGE) {
	puts("/boot/image has a wrong size.\n");
	return;
  }
  image_page = TOP_PAGE - pages;
  puts("Loading /boot/image: ");
  put_dec((unsigned) ((isize + 1023) / 1024));
  puts(" KiB\n");
  for (n = 0; n < pages; n++) {
	d = (unsigned *) ram_abs(image_page + n);
	for (k = 0; k < 4; k++) {
		if (n * 4 + k < (isize + 1023) / 1024) {
			if (rd_file_block(n * 4 + k)) {
				puts("Cannot read /boot/image.\n");
				return;
			}
		} else {
			for (i = 0; i < BLK_WORDS; i++) blk[i] = 0;
		}
		s = blk;
		for (i = 0; i < BLK_WORDS; i++) *d++ = *s++;
	}
	if (n % 16 == 15) putc('.');
  }
  puts("\n");
  TIMER_CONTROL = 0;
  enter();
}
