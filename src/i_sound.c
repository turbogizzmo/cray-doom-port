// Emacs style mode select   -*- C++ -*-
//-----------------------------------------------------------------------------
//
// CRAY: replaces id's Linux i_sound.c. The simulated Cray has no sound device, so
// every sound and music call does nothing. The game still decides which sounds to
// play (s_sound.c), as it would on a silent PC.
//
// Copyright (C) 1993-1996 by id Software, Inc.; this file 2026, for the Cray port.
// Distributed under the GNU General Public License, version 2 (see LICENSE.TXT).
//
//-----------------------------------------------------------------------------

#include <stdio.h>

#include "doomdef.h"
#include "i_sound.h"
#include "w_wad.h"
#include "sounds.h"

// named in the defaults table (m_misc.c)
char*	sndserver_filename = "./sndserver ";

void I_InitSound(void)			{ }
void I_UpdateSound(void)		{ }
void I_SubmitSound(void)		{ }
void I_ShutdownSound(void)		{ }
void I_SetChannels(void)		{ }
void I_SetSfxVolume(int volume)		{ (void)volume; }
void I_SetMusicVolume(int volume)	{ (void)volume; }

int I_GetSfxLumpNum(sfxinfo_t* sfx)
{
    char namebuf[9];
    sprintf(namebuf, "ds%s", sfx->name);
    return W_GetNumForName(namebuf);
}

int I_StartSound(int id, int vol, int sep, int pitch, int priority)
{
    (void)vol; (void)sep; (void)pitch; (void)priority;
    return id;
}

void I_StopSound(int handle)		{ (void)handle; }
int I_SoundIsPlaying(int handle)	{ (void)handle; return 0; }
void I_UpdateSoundParams(int handle, int vol, int sep, int pitch)
{
    (void)handle; (void)vol; (void)sep; (void)pitch;
}

void I_InitMusic(void)			{ }
void I_ShutdownMusic(void)		{ }
void I_PauseSong(int handle)		{ (void)handle; }
void I_ResumeSong(int handle)		{ (void)handle; }
int I_RegisterSong(void *data)		{ (void)data; return 1; }
void I_PlaySong(int handle, int looping) { (void)handle; (void)looping; }
void I_StopSong(int handle)		{ (void)handle; }
void I_UnRegisterSong(int handle)	{ (void)handle; }
int I_QrySongPlaying(int handle)	{ (void)handle; return 0; }
