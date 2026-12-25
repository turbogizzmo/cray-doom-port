/* c1wad.c: CRAY port of Doom, bare CRAY-1. This is src/w_wad.c, unchanged, with one
   substitution. On COS, w_wad.c opens the dataset DOOMWAD, allocates a buffer the size
   of the WAD and reads the whole dataset into it. A CRAY-1 with 1 M words has room for
   the WAD once, not twice, and mkc1doom.py has already put it in memory. So when
   w_wad.c asks for a buffer of exactly the WAD's size it is given the WAD itself, and
   c1lib.c's read() then finds it has nothing to copy. */
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
extern void *c1wadbase (void);
extern long c1wadsize (void);
static void *c1wadmalloc (unsigned long n)
{
    if ((long)n == c1wadsize ())
	return c1wadbase ();
    return malloc (n);
}
#define malloc c1wadmalloc
#include "../../src/w_wad.c"
