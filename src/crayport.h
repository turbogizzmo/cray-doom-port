// CRAY: helpers for running Doom on a word-addressed 64-bit Cray (Cray Standard C 6,
// UNICOS 10, simulated CRAY SV1). Added for the Cray port; not in id's release.
//
// On these machines char is 8 bits but short, int and long are all 64-bit words, and a
// struct is laid out in whole words. Doom's WAD file holds packed little-endian 16- and
// 32-bit fields, so every WAD structure is read here byte by byte instead of through a
// struct pointer. Cray C also fills a negative signed value's right shift with zeros
// (Cray C reference manual, "Shift operators"), so every right shift in the game goes
// through SRA(), which keeps the sign as Doom expects.

#ifndef __CRAYPORT__
#define __CRAYPORT__

// Arithmetic shift right. x is evaluated twice; no operand in Doom has side effects.
#if defined(_CRAY) || defined(__cray)	// Cray C on UNICOS, ACK C on COS
#define SRA(x, n)	((x) < 0 ? ~(~(x) >> (n)) : (x) >> (n))
#else
#define SRA(x, n)	((x) >> (n))
#endif

// Little-endian WAD fields, read from a byte pointer.
#define RD8(p)		(((const unsigned char *)(p))[0])
#define RD16U(p)	((int)RD8(p) | ((int)RD8((const unsigned char *)(p) + 1) << 8))
#define RD16S(p)	((RD16U(p) ^ 0x8000) - 0x8000)
#define RD32U(p)	((unsigned long)RD16U(p) | ((unsigned long)RD16U((const unsigned char *)(p) + 2) << 16))
#define RD32S(p)	((int)((long)(RD32U(p) ^ 0x80000000UL) - 0x80000000L))

// Wrap a value to 32 bits, signed: what a 32-bit int would hold after overflow.
#define WRAP32(x)	((int)((long)(((unsigned long)(x) & 0xffffffffUL) ^ 0x80000000UL) - 0x80000000L))

// A patch (picture) lump, used in place, as bytes:
//   short width, height, leftoffset, topoffset; int columnofs[width];
// followed by the posts.
#define PATCH_WIDTH(p)		RD16S((const byte *)(p))
#define PATCH_HEIGHT(p)		RD16S((const byte *)(p) + 2)
#define PATCH_LEFTOFS(p)	RD16S((const byte *)(p) + 4)
#define PATCH_TOPOFS(p)		RD16S((const byte *)(p) + 6)
#define PATCH_COLOFS(p, c)	RD32S((const byte *)(p) + 8 + 4 * (c))
#define PATCH_COLUMN(p, c)	((column_t *)((byte *)(p) + PATCH_COLOFS(p, c)))

// A post (column_t) is two bytes, topdelta and length, then a pad byte, the pixels and
// another pad byte. Posts start at any byte, so they are byte pointers here.
#define COL_TOPDELTA(c)		(((const byte *)(c))[0])
#define COL_LENGTH(c)		(((const byte *)(c))[1])

#endif
