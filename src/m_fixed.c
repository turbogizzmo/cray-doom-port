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
// $Log:$
//
// DESCRIPTION:
//	Fixed point implementation.
//
//-----------------------------------------------------------------------------


static const char
rcsid[] = "$Id: m_bbox.c,v 1.1 1997/02/03 22:45:10 b1 Exp $";

#include "stdlib.h"

#include "doomtype.h"
#include "i_system.h"

#ifdef __GNUG__
#pragma implementation "m_fixed.h"
#endif
#include "m_fixed.h"




// Fixme. __USE_C_FIXED__ or something.

#if defined(__cray) && !defined(_CRAY)
// CRAY (ACK C for COS): ACK multiplies integers through the floating-point
// unit, exact only to 48 bits. Multiply in 16-bit pieces, each product exact.
fixed_t
FixedMul
( fixed_t	a,
  fixed_t	b )
{
    unsigned long	ua, ub, al, ah, bl, bh, lo, q;
    int			neg = 0;

    ua = a < 0 ? (neg = 1, -a) : a;
    if (b < 0) { neg ^= 1; ub = -b; } else ub = b;
    ua &= 0xffffffffUL; ub &= 0xffffffffUL;
    al = ua & 0xffff; ah = ua >> 16;
    bl = ub & 0xffff; bh = ub >> 16;
    lo = al * bl;
    q = ((ah * bh) << 16) + ah * bl + al * bh + (lo >> 16);
    if (neg)
	return WRAP32(-(long)(q + ((lo & 0xffff) != 0)));
    return WRAP32(q);
}
#else
fixed_t
FixedMul
( fixed_t	a,
  fixed_t	b )
{
    // CRAY: WRAP32 keeps the 32-bit result id's code returned (fixed_t is 64 bits)
    return WRAP32(SRA(((long long) a * (long long) b), FRACBITS));
}
#endif



//
// FixedDiv, C version.
//

fixed_t
FixedDiv
( fixed_t	a,
  fixed_t	b )
{
    if ( (SRA(abs(a), 14)) >= abs(b))
	return (a^b)<0 ? MININT : MAXINT;
    return FixedDiv2 (a,b);
}



fixed_t
FixedDiv2
( fixed_t	a,
  fixed_t	b )
{
#if defined(_CRAY) || defined(__cray)
    // CRAY: a Cray double has a 48-bit mantissa (an IEEE double 53), so the
    // quotient is worked out exactly in 64-bit integers instead. FixedDiv only
    // calls this when the result fits in 32 bits.
    return (fixed_t) ((((long)a) << 16) / (long)b);
#else

    double c;

    c = ((double)a) / ((double)b) * FRACUNIT;

    if (c >= 2147483648.0 || c < -2147483648.0)
	I_Error("FixedDiv: divide by zero");
    return (fixed_t) c;
#endif
}
