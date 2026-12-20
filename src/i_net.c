// Emacs style mode select   -*- C++ -*-
//-----------------------------------------------------------------------------
//
// CRAY: replaces id's BSD-socket i_net.c. Single player only: the network setup is
// the part of id's I_InitNetwork that runs when -net is not given.
//
// Copyright (C) 1993-1996 by id Software, Inc.; this file 2026, for the Cray port.
// Distributed under the GNU General Public License, version 2 (see LICENSE.TXT).
//
//-----------------------------------------------------------------------------

#include <stdlib.h>
#include <string.h>

#include "i_system.h"
#include "d_event.h"
#include "d_net.h"
#include "m_argv.h"
#include "doomstat.h"
#include "i_net.h"

void I_InitNetwork (void)
{
    int		i;

    doomcom = malloc (sizeof (*doomcom) );
    memset (doomcom, 0, sizeof(*doomcom) );

    // set up for network
    i = M_CheckParm ("-dup");
    if (i && i< myargc-1)
    {
	doomcom->ticdup = myargv[i+1][0]-'0';
	if (doomcom->ticdup < 1)
	    doomcom->ticdup = 1;
	if (doomcom->ticdup > 9)
	    doomcom->ticdup = 9;
    }
    else
	doomcom-> ticdup = 1;

    if (M_CheckParm ("-extratic"))
	doomcom-> extratics = 1;
    else
	doomcom-> extratics = 0;

    if (M_CheckParm ("-net"))
	I_Error ("This port of Doom has no network play");

    // single player game
    netgame = false;
    doomcom->id = DOOMCOM_ID;
    doomcom->numplayers = doomcom->numnodes = 1;
    doomcom->deathmatch = false;
    doomcom->consoleplayer = 0;
}

void I_NetCmd (void)
{
    I_Error ("I_NetCmd: no network");
}
