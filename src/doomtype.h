// Emacs style mode select   -*- C++ -*- 
//-----------------------------------------------------------------------------
//
// $Id:$
//
// Copyright (C) 1993-1996 by id Software, Inc.
//
// This source is available for distribution and/or modification
// only under the terms of the DOOM Source Code License as
// published by id Software. All rights reserved.
//
// The source is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// FITNESS FOR A PARTICULAR PURPOSE. See the DOOM Source Code License
// for more details.
//
// DESCRIPTION:
//	Simple basic typedefs, isolated here to make it easier
//	 separating modules.
//    
//-----------------------------------------------------------------------------


#ifndef __DOOMTYPE__
#define __DOOMTYPE__


#ifndef __BYTEBOOL__
#define __BYTEBOOL__
// Fixed to use builtin bool type with C++.
#ifdef __cplusplus
typedef bool boolean;
#else
#ifdef CRAYEMU
// host test build only: an enum stays 4 bytes in clang but is a 64-bit word
// in Cray C, and the status bar points int* at booleans.
enum {false, true};
typedef int boolean;
#else
typedef enum {false, true} boolean;
#endif
#endif
typedef unsigned char byte;
#endif


// CRAY: Doom's limits are 32-bit values. On a Cray int and short are 64-bit words, so
// (int)0x80000000 is a positive number there; write the limits without casts.
// UNICOS's <values.h> (pulled in by its <math.h>) has 64-bit versions of these
// names, so it is included first here and its definitions replaced.
#if defined(_CRAY) && !defined(HOSTTEST)	// HOSTTEST: tools/host.sh
#include <values.h>
#endif
#undef MAXCHAR
#undef MAXSHORT
#undef MAXINT
#undef MAXLONG
#undef MINCHAR
#undef MINSHORT
#undef MININT
#undef MINLONG
#define MAXCHAR		0x7f
#define MAXSHORT	0x7fff
#define MAXINT		0x7fffffff
#define MAXLONG		0x7fffffff
#define MINCHAR		(-0x80)
#define MINSHORT	(-0x7fff-1)
#define MININT		(-0x7fffffff-1)
#define MINLONG		(-0x7fffffff-1)

#include "crayport.h"




#endif
//-----------------------------------------------------------------------------
//
// $Log:$
//
//-----------------------------------------------------------------------------
