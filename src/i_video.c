// Emacs style mode select   -*- C++ -*-
//-----------------------------------------------------------------------------
//
// CRAY: replaces id's X11 i_video.c. A simulated Cray has no frame buffer, so a frame
// goes to a PPM picture file, to text on the terminal, or both.
//
// Copyright (C) 1993-1996 by id Software, Inc.; this file 2026, for the Cray port.
// Distributed under the GNU General Public License, version 2 (see LICENSE.TXT).
//
// Options:
//   -ppm DIR       write frames as DIR/fNNNNN.ppm (320x200, colour)
//   -every N       only every Nth frame is written or printed (default 1)
//   -from N        nothing is written or printed before frame N
//   -ascii         print frames as 80x24 text on the terminal
//   -noesc         with -ascii: no cursor-homing escapes; each frame is a header line and
//                  24 plain lines (for a terminal that does not take ANSI codes)
//   -ansi          as -ascii, with ANSI colours
//   -frames N      quit after N frames, printing the time taken
//   -norender      draw the 3-D view only on frames that are written or printed
//                  (game logic still runs every tic); see d_main.c
//
//-----------------------------------------------------------------------------

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "doomstat.h"
#include "i_system.h"
#include "v_video.h"
#include "m_argv.h"
#include "d_main.h"
#include "doomdef.h"
#include "i_video.h"

static byte	curpal[768];
static char	*ppmdir;
static int	every = 1;
static int	fromframe;
static int	ascii;
static int	maxframes;
static int	frameno;
static int	starttime;

int		i_writing_frame;
static int	noesc;		// -noesc: plain lines, no terminal escapes (COS station)	// read by d_main.c: is the next frame wanted?

void I_ShutdownGraphics(void)
{
}

void I_StartFrame (void)
{
}

// No keyboard or mouse: the demo plays itself.
void I_StartTic (void)
{
}

void I_UpdateNoBlit (void)
{
}

static int Wanted (int n)
{
    return n >= fromframe && (n - fromframe) % every == 0;
}

static void WritePPM (void)
{
    char	name[256];
    FILE	*f;
    byte	*line;
    int		i, x, y;

    sprintf (name, "%s/f%05d.ppm", ppmdir, frameno);
    f = fopen (name, "wb");
    if (!f)
	I_Error ("cannot write %s", name);
    fprintf (f, "P6\n%d %d\n255\n", SCREENWIDTH, SCREENHEIGHT);
    line = (byte *) malloc (SCREENWIDTH * 3);
    for (y = 0; y < SCREENHEIGHT; y++)
    {
	for (x = 0; x < SCREENWIDTH; x++)
	{
	    i = screens[0][y * SCREENWIDTH + x] * 3;
	    line[x * 3] = curpal[i];
	    line[x * 3 + 1] = curpal[i + 1];
	    line[x * 3 + 2] = curpal[i + 2];
	}
	fwrite (line, 1, SCREENWIDTH * 3, f);
    }
    free (line);
    fclose (f);
}

// 80 columns by 24 rows; each character covers a 4 x 8 or 9 block of pixels.
static void PrintText (void)
{
    static const char	ramp[] = " .,:;-=+*%#@";
    static char		out[80 * 24 * 12 + 64];
    char		*o = out;
    int			row, col, x, y, y0, y1, r, g, b, n, lum, colour, lastcolour;

    if (noesc)
	o += sprintf (o, "frame %d, gametic %d\n", frameno, gametic);
    else
	o += sprintf (o, "\033[H");
    lastcolour = -1;
    for (row = 0; row < 24; row++)
    {
	y0 = row * SCREENHEIGHT / 24;
	y1 = (row + 1) * SCREENHEIGHT / 24;
	for (col = 0; col < 80; col++)
	{
	    r = g = b = n = 0;
	    for (y = y0; y < y1; y++)
		for (x = col * 4; x < col * 4 + 4; x++)
		{
		    int i = screens[0][y * SCREENWIDTH + x] * 3;
		    r += curpal[i]; g += curpal[i + 1]; b += curpal[i + 2]; n++;
		}
	    r /= n; g /= n; b /= n;
	    lum = (r * 30 + g * 59 + b * 11) / 100;
	    lum = lum * 2 > 255 ? 255 : lum * 2;	// Doom is dark: double the brightness
	    if (ascii == 2)
	    {
		// nearest of the 8 ANSI colours, by which channels are strong
		int m = r > g ? (r > b ? r : b) : (g > b ? g : b);
		colour = 7;
		if (m > 24)
		    colour = (r * 2 > m ? 1 : 0) | (g * 2 > m ? 2 : 0) | (b * 2 > m ? 4 : 0);
		if (colour != lastcolour)
		{
		    o += sprintf (o, "\033[%dm", 30 + colour);
		    lastcolour = colour;
		}
	    }
	    *o++ = ramp[lum * (int)(sizeof(ramp) - 2) / 255];
	}
	if (noesc)
	    *o++ = '\n';
	else if (row < 23)
	{
	    *o++ = '\r';
	    *o++ = '\n';
	}
    }
    if (ascii == 2)
	o += sprintf (o, "\033[0m");
    fwrite (out, 1, o - out, stdout);
    fflush (stdout);
}

void I_FinishUpdate (void)
{
    int		now;

    if (ppmdir && Wanted (frameno))
	WritePPM ();
    if (ascii && Wanted (frameno))
	PrintText ();
    frameno++;
    i_writing_frame = Wanted (frameno);
    if (maxframes && frameno >= maxframes)
    {
	now = I_GetTime ();
	printf ("\n%d frames, gametic %d, in %d tics (%d.%02d seconds)\n",
		frameno, gametic, now - starttime,
		(now - starttime) / TICRATE, (now - starttime) % TICRATE * 100 / TICRATE);
	I_Quit ();
    }
}

void I_ReadScreen (byte* scr)
{
    memcpy (scr, screens[0], SCREENWIDTH * SCREENHEIGHT);
}

void I_SetPalette (byte* palette)
{
    int		i;

    for (i = 0; i < 768; i++)
	curpal[i] = gammatable[usegamma][palette[i]];
}

void I_InitGraphics(void)
{
    int		p;

    p = M_CheckParm ("-ppm");
    if (p && p < myargc - 1)
	ppmdir = myargv[p + 1];
    p = M_CheckParm ("-every");
    if (p && p < myargc - 1)
	every = atoi (myargv[p + 1]);
    if (every < 1)
	every = 1;
    p = M_CheckParm ("-from");
    if (p && p < myargc - 1)
	fromframe = atoi (myargv[p + 1]);
    if (M_CheckParm ("-ascii"))
	ascii = 1;
    if (M_CheckParm ("-noesc"))
	noesc = 1;
#ifdef __cos
    // CRAY (COS): frames are always printed as plain text. The station is not an ANSI
    // terminal, and its input line holds about 72 characters, room for few arguments.
    noesc = 1;
    if (!ppmdir)
	ascii = 1;
#endif
    if (M_CheckParm ("-ansi"))
	ascii = 2;
    p = M_CheckParm ("-frames");
    if (p && p < myargc - 1)
	maxframes = atoi (myargv[p + 1]);
    starttime = I_GetTime ();
    i_writing_frame = Wanted (0);
    if (ascii && !noesc)
	printf ("\033[2J");
}
