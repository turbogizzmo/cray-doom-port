/* c1video.c: CRAY port of Doom, bare CRAY-1 (and the Mac reference build made by
   host-ref.sh). This is src/i_video.c, unchanged, with a check added to every frame.
   With -cksum, each finished frame prints one line before anything else is done with it:
       C <frame> <gametic> <s1> <s2> <palette sum>
   s1 and s2 are sums over the 64,000 bytes of the frame buffer taken as 8,000
   big-endian 64-bit words w: s1 += w; s2 += s1 (both modulo 2^64). s2 depends on where
   each word is, so two frames have the same line only if every pixel is the same,
   barring a coincidence in 128 bits. The palette sum is over the 768 bytes of the
   current palette, each times its position + 1. The same file compiled on the Mac
   prints the same lines, so the two outputs are compared with diff.

   Five more options, for recording a walk through a level:
     -dump      each frame that -every and -from select is written out whole: a line
                "D <frame> <gametic> <align>", then, starting at the next multiple of
                <align> bytes in the output, the 64,000 bytes of the frame buffer and
                the 768 bytes of the palette. On the CRAY-1 they leave on the channel a
                word at a time (align 8); on the Mac they go to stdout (align 1).
     -noweapon  the weapon in the player's hand is put away before every tic, so it is
                neither drawn nor able to fire
     -nobar     the view fills the screen and the status bar is not drawn (the game's
                own largest screen size)
     -nomsg     the game's one-line messages ("Picked up a clip.") are not shown
     -pos       prints "P <frame> <x> <y> <angle> <health>" for the player, in map
                units and degrees, for planning a walk */
#define I_FinishUpdate c1_FinishUpdate
#define I_InitGraphics c1_InitGraphics
#define I_StartFrame c1_StartFrame
#include "../../src/i_video.c"
#undef I_FinishUpdate
#undef I_InitGraphics
#undef I_StartFrame
#include "r_main.h"

static int cksum, dump, noweapon, showpos;
extern int detailLevel, showMessages;
#ifdef C1BARE
extern void c1progress (long frames, long tic);
extern void c1rawout (void *p, long n);
#endif

void I_InitGraphics (void)
{
    cksum = M_CheckParm ("-cksum");
    dump = M_CheckParm ("-dump");
    noweapon = M_CheckParm ("-noweapon");
    showpos = M_CheckParm ("-pos");
    if (M_CheckParm ("-nomsg"))
	showMessages = 0;
    if (M_CheckParm ("-nobar"))
	R_SetViewSize (11, detailLevel);
    c1_InitGraphics ();
}

void I_StartFrame (void)
{
    if (noweapon)
	players[consoleplayer].psprites[ps_weapon].state = NULL;
}

void I_FinishUpdate (void)
{
    if (cksum)
    {
	unsigned long	s1 = 0, s2 = 0, w, pal = 0;
	byte		*p = screens[0];
	int		i;
#ifdef C1BARE
	if (((long)p & 7) == 0)
	{
	    unsigned long *q = (unsigned long *)p;	/* a CRAY word is 8 bytes, first byte highest */
	    for (i = 0; i < SCREENWIDTH * SCREENHEIGHT / 8; i++)
	    {
		s1 += q[i];
		s2 += s1;
	    }
	}
	else
#endif
	for (i = 0; i < SCREENWIDTH * SCREENHEIGHT / 8; i++, p += 8)
	{
	    w = (unsigned long)p[0] << 56 | (unsigned long)p[1] << 48
	      | (unsigned long)p[2] << 40 | (unsigned long)p[3] << 32
	      | (unsigned long)p[4] << 24 | (unsigned long)p[5] << 16
	      | (unsigned long)p[6] << 8 | (unsigned long)p[7];
	    s1 += w;
	    s2 += s1;
	}
	for (i = 0; i < 768; i++)
	    pal += (unsigned long)curpal[i] * (i + 1);
	/* printed in 16-bit pieces: no library is asked to format a 64-bit number */
	printf ("C %d %d %04x%04x%04x%04x %04x%04x%04x%04x %d\n", frameno, (int)gametic,
		(int)(s1 >> 48 & 0xffff), (int)(s1 >> 32 & 0xffff), (int)(s1 >> 16 & 0xffff), (int)(s1 & 0xffff),
		(int)(s2 >> 48 & 0xffff), (int)(s2 >> 32 & 0xffff), (int)(s2 >> 16 & 0xffff), (int)(s2 & 0xffff),
		(int)pal);
    }
    if (showpos && players[consoleplayer].mo)
	printf ("P %d %d %d %d %d\n", frameno, (int)(players[consoleplayer].mo->x >> 16),
		(int)(players[consoleplayer].mo->y >> 16),
		(int)((players[consoleplayer].mo->angle >> 16 & 0xffff) * 360 / 65536),
		players[consoleplayer].health);
    if (dump && Wanted (frameno))
    {
#ifdef C1BARE
	printf ("D %d %d 8\n", frameno, (int)gametic);
	fflush (stdout);
	c1rawout (screens[0], SCREENWIDTH * SCREENHEIGHT);
	c1rawout (curpal, 768);
#else
	printf ("D %d %d 1\n", frameno, (int)gametic);
	fwrite (screens[0], 1, SCREENWIDTH * SCREENHEIGHT, stdout);
	fwrite (curpal, 1, 768, stdout);
#endif
    }
#ifdef C1BARE
    c1progress (frameno + 1, gametic);
#endif
    c1_FinishUpdate ();
}
