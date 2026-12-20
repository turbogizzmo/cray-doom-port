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
//	Handles WAD file header, directory, lump I/O.
//
//-----------------------------------------------------------------------------


static const char
rcsid[] = "$Id: w_wad.c,v 1.5 1997/02/03 16:47:57 b1 Exp $";


#ifdef NORMALUNIX
#include <ctype.h>
#include <sys/types.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>	// CRAY: was <malloc.h>
#include <fcntl.h>
#ifndef __cos
#include <sys/stat.h>	// CRAY: not in ACK's COS library
#endif
#endif
#if !defined(O_BINARY) && !defined(__cos)
// CRAY: ACK's COS library has a real O_BINARY, an enum constant in <unistd.h> (so
// #ifdef cannot see it). Without it COS reads the WAD as text and changes the bytes.
#define O_BINARY		0
#endif

#include "doomtype.h"
#include "m_swap.h"
#include "i_system.h"
#include "z_zone.h"

#ifdef __GNUG__
#pragma implementation "w_wad.h"
#endif
#include "w_wad.h"






//
// GLOBALS
//

// Location of each lump on disk.
lumpinfo_t*		lumpinfo;		
int			numlumps;

void**			lumpcache;


#define strcmpi	strcasecmp

void strupr (char* s)
{
    while (*s) { *s = toupper(*s); s++; }
}

#ifndef __cos
int filelength (int handle) 
{ 
    struct stat	fileinfo;
    
    if (fstat (handle,&fileinfo) == -1)
	I_Error ("Error fstating");

    return fileinfo.st_size;
}
#else
// CRAY (COS): no fstat; single-lump files are not used there.
int filelength (int handle) 
{ 
    I_Error ("filelength: not on COS");
    return 0;
}
#endif


void
ExtractFileBase
( char*		path,
  char*		dest )
{
    char*	src;
    int		length;

    src = path + strlen(path) - 1;
    
    // back up until a \ or the start
    while (src != path
	   && *(src-1) != '\\'
	   && *(src-1) != '/')
    {
	src--;
    }
    
    // copy up to eight characters
    memset (dest,0,8);
    length = 0;
    
    while (*src && *src != '.')
    {
	if (++length == 9)
	    I_Error ("Filename base of %s >8 chars",path);

	*dest++ = toupper((int)*src++);
    }
}





//
// LUMP BASED ROUTINES.
//

//
// W_AddFile
// All files are optional, but at least one file must be
//  found (PWAD, if all required lumps are present).
// Files with a .wad extension are wadlink files
//  with multiple lumps.
// Other files are single lumps with the base filename
//  for the lump name.
//
// If filename starts with a tilde, the file is handled
//  specially to allow map reloads.
// But: the reload feature is a fragile hack...

int			reloadlump;
char*			reloadname;

#if defined(__cos) || defined(WADMEM)
// CRAY (COS): a COS dataset can only be read forwards (ACK's lseek re-reads from
// the start to go back), so the whole WAD is read into memory once and lumps are
// copied from there. Such lumps have handle -2-n for wadmem[n].
#define WADMEMORY 1
static byte*		wadmem[8];
static int		numwadmem;

static byte* W_ReadWhole (int handle, int* length)
{
    // The size comes from the header: the directory is the last thing in an id WAD,
    // so one buffer of exactly that size is enough (no growing buffer: the X-MP's
    // job field has room for the WAD once, not twice).
    byte	hdr[12];
    byte*	buf;
    int		size, got = 12, n;

    if (read (handle, hdr, 12) != 12)
	I_Error ("W_ReadWhole: can't read the WAD header");
    size = RD32S(hdr + 8) + RD32S(hdr + 4) * 16;
    buf = malloc (size);
    if (!buf)
	I_Error ("W_ReadWhole: no memory for %d bytes", size);
    memcpy (buf, hdr, 12);
    while (got < size && (n = read (handle, buf + got, size - got)) > 0)
	got += n;
    if (got < size)
	I_Error ("W_ReadWhole: read %d of %d bytes", got, size);
    *length = size;
    return buf;
}
#endif


void W_AddFile (char *filename)
{
    byte		header[12];	// CRAY: read as bytes, see below
    lumpinfo_t*		lump_p;
    unsigned int		i;
    int			handle;
    int			length;
    int			startlump;
    byte*		fileinfo;	// CRAY: 16-byte directory entries
    byte*		fileinfo_base = NULL;
    filelump_t		singleinfo;
    int			single = 0;
    int			storehandle;
    int			hnumlumps, hinfotableofs;
    
    // open the file and add to directory

    // handle reload indicator.
    if (filename[0] == '~')
    {
	filename++;
	reloadname = filename;
	reloadlump = numlumps;
    }
		
    if ( (handle = open (filename,O_RDONLY | O_BINARY)) == -1)
    {
	printf (" couldn't open %s\n",filename);
	return;
    }

    printf (" adding %s\n",filename);
    startlump = numlumps;
	
    if (strcmpi (filename+strlen(filename)-3 , "wad" ) )
    {
	// single lump file
	single = 1;
	singleinfo.filepos = 0;
	singleinfo.size = filelength(handle);
	ExtractFileBase (filename, singleinfo.name);
	numlumps++;
    }
    else 
    {
	// WAD file
	// CRAY: the 12-byte header and 16-byte directory entries are packed
	// little-endian; a Cray struct of int fields would be 8 bytes a field.
#ifdef WADMEMORY
	{
	    int wadlength;
	    if (numwadmem == 8)
		I_Error ("Too many WAD files");
	    wadmem[numwadmem] = W_ReadWhole (handle, &wadlength);
	    memcpy (header, wadmem[numwadmem], 12);
	    printf (" read %d bytes into memory\n", wadlength);
	}
#else
	read (handle, header, 12);
#endif
	if (strncmp((char *)header,"IWAD",4))
	{
	    // Homebrew levels?
	    if (strncmp((char *)header,"PWAD",4))
	    {
		I_Error ("Wad file %s doesn't have IWAD "
			 "or PWAD id\n", filename);
	    }
	    
	    // ???modifiedgame = true;		
	}
	hnumlumps = RD32S(header+4);
	hinfotableofs = RD32S(header+8);
	length = hnumlumps*16;
	fileinfo = fileinfo_base = malloc (length);
#ifdef WADMEMORY
	memcpy (fileinfo, wadmem[numwadmem] + hinfotableofs, length);
#else
	lseek (handle, hinfotableofs, SEEK_SET);
	read (handle, fileinfo, length);
#endif
	numlumps += hnumlumps;
    }

    
    // Fill in lumpinfo
    lumpinfo = realloc (lumpinfo, numlumps*sizeof(lumpinfo_t));

    if (!lumpinfo)
	I_Error ("Couldn't realloc lumpinfo");

    lump_p = &lumpinfo[startlump];
	
    storehandle = reloadname ? -1 : handle;
#ifdef WADMEMORY
    if (!single)
    {
	storehandle = -2 - numwadmem++;
	close (handle);
    }
#endif
	
    for (i=startlump ; i<numlumps ; i++,lump_p++, fileinfo += 16)
    {
	lump_p->handle = storehandle;
	if (single)
	{
	    lump_p->position = singleinfo.filepos;
	    lump_p->size = singleinfo.size;
	    strncpy (lump_p->name, singleinfo.name, 8);
	}
	else
	{
	    lump_p->position = RD32S(fileinfo);
	    lump_p->size = RD32S(fileinfo+4);
	    strncpy (lump_p->name, (char *)fileinfo+8, 8);
	}
    }
    if (fileinfo_base)
	free (fileinfo_base);
	
    if (reloadname)
	close (handle);
}




//
// W_Reload
// Flushes any of the reloadable lumps in memory
//  and reloads the directory.
//
void W_Reload (void)
{
    byte		header[12];	// CRAY: bytes, as in W_AddFile
    int			lumpcount;
    lumpinfo_t*		lump_p;
    unsigned int		i;
    int			handle;
    int			length;
    byte*		fileinfo;
    byte*		fileinfo_base;
	
    if (!reloadname)
	return;
		
    if ( (handle = open (reloadname,O_RDONLY | O_BINARY)) == -1)
	I_Error ("W_Reload: couldn't open %s",reloadname);

    read (handle, header, 12);
    lumpcount = RD32S(header+4);
    length = lumpcount*16;
    fileinfo = fileinfo_base = malloc (length);
    lseek (handle, RD32S(header+8), SEEK_SET);
    read (handle, fileinfo, length);
    
    // Fill in lumpinfo
    lump_p = &lumpinfo[reloadlump];
	
    for (i=reloadlump ;
	 i<reloadlump+lumpcount ;
	 i++,lump_p++, fileinfo += 16)
    {
	if (lumpcache[i])
	    Z_Free (lumpcache[i]);

	lump_p->position = RD32S(fileinfo);
	lump_p->size = RD32S(fileinfo+4);
    }
    free (fileinfo_base);
	
    close (handle);
}



//
// W_InitMultipleFiles
// Pass a null terminated list of files to use.
// All files are optional, but at least one file
//  must be found.
// Files with a .wad extension are idlink files
//  with multiple lumps.
// Other files are single lumps with the base filename
//  for the lump name.
// Lump names can appear multiple times.
// The name searcher looks backwards, so a later file
//  does override all earlier ones.
//
void W_InitMultipleFiles (char** filenames)
{	
    int		size;
    
    // open all the files, load headers, and count lumps
    numlumps = 0;

    // will be realloced as lumps are added
    lumpinfo = malloc(1);	

    for ( ; *filenames ; filenames++)
	W_AddFile (*filenames);

    if (!numlumps)
	I_Error ("W_InitFiles: no files found");
    
    // set up caching
    size = numlumps * sizeof(*lumpcache);
    lumpcache = malloc (size);
    
    if (!lumpcache)
	I_Error ("Couldn't allocate lumpcache");

    memset (lumpcache,0, size);
}




//
// W_InitFile
// Just initialize from a single file.
//
void W_InitFile (char* filename)
{
    char*	names[2];

    names[0] = filename;
    names[1] = NULL;
    W_InitMultipleFiles (names);
}



//
// W_NumLumps
//
int W_NumLumps (void)
{
    return numlumps;
}



//
// W_CheckNumForName
// Returns -1 if name not found.
//

int W_CheckNumForName (char* name)
{
    // CRAY: id packed the 8-character name into two 32-bit ints for quick
    // compares; a Cray int is 8 bytes and lump names need not be word aligned.
    char	name8[9];
    lumpinfo_t*	lump_p;

    strncpy (name8,name,8);

    // in case the name was a fill 8 chars
    name8[8] = 0;

    // case insensitive
    strupr (name8);

    // scan backwards so patch lump files take precedence
    lump_p = lumpinfo + numlumps;

    while (lump_p-- != lumpinfo)
    {
	if (!strncmp (lump_p->name, name8, 8))
	{
	    return lump_p - lumpinfo;
	}
    }

    // TFB. Not found.
    return -1;
}




//
// W_GetNumForName
// Calls W_CheckNumForName, but bombs out if not found.
//
int W_GetNumForName (char* name)
{
    int	i;

    i = W_CheckNumForName (name);
    
    if (i == -1)
      I_Error ("W_GetNumForName: %s not found!", name);
      
    return i;
}


//
// W_LumpLength
// Returns the buffer size needed to load the given lump.
//
int W_LumpLength (int lump)
{
    if (lump >= numlumps)
	I_Error ("W_LumpLength: %i >= numlumps",lump);

    return lumpinfo[lump].size;
}



//
// W_ReadLump
// Loads the lump into the given buffer,
//  which must be >= W_LumpLength().
//
void
W_ReadLump
( int		lump,
  void*		dest )
{
    int		c;
    lumpinfo_t*	l;
    int		handle;
	
    if (lump >= numlumps)
	I_Error ("W_ReadLump: %i >= numlumps",lump);

    l = lumpinfo+lump;
	
    // ??? I_BeginRead ();
	
#ifdef WADMEMORY
    if (l->handle <= -2)
    {
	memcpy (dest, wadmem[-2 - l->handle] + l->position, l->size);
	return;
    }
#endif
    if (l->handle == -1)
    {
	// reloadable file, so use open / read / close
	if ( (handle = open (reloadname,O_RDONLY | O_BINARY)) == -1)
	    I_Error ("W_ReadLump: couldn't open %s",reloadname);
    }
    else
	handle = l->handle;
		
    lseek (handle, l->position, SEEK_SET);
    c = read (handle, dest, l->size);

    if (c < l->size)
	I_Error ("W_ReadLump: only read %i of %i on lump %i",
		 c,l->size,lump);	

    if (l->handle == -1)
	close (handle);
		
    // ??? I_EndRead ();
}




//
// W_CacheLumpNum
//
void*
W_CacheLumpNum
( int		lump,
  int		tag )
{
    byte*	ptr;

    if ((unsigned int)lump >= numlumps)
	I_Error ("W_CacheLumpNum: %i >= numlumps",lump);
		
    if (!lumpcache[lump])
    {
	// read the lump in
	
	//printf ("cache miss on lump %i\n",lump);
	ptr = Z_Malloc (W_LumpLength (lump), tag, &lumpcache[lump]);
	W_ReadLump (lump, lumpcache[lump]);
    }
    else
    {
	//printf ("cache hit on lump %i\n",lump);
	Z_ChangeTag (lumpcache[lump],tag);
    }
	
    return lumpcache[lump];
}



//
// W_CacheLumpName
//
void*
W_CacheLumpName
( char*		name,
  int		tag )
{
    return W_CacheLumpNum (W_GetNumForName(name), tag);
}


//
// W_Profile
//
int		info[2500][10];
int		profilecount;

void W_Profile (void)
{
    int		i;
    memblock_t*	block;
    void*	ptr;
    char	ch;
    FILE*	f;
    int		j;
    char	name[9];
	
	
    for (i=0 ; i<numlumps ; i++)
    {	
	ptr = lumpcache[i];
	if (!ptr)
	{
	    ch = ' ';
	    continue;
	}
	else
	{
	    block = (memblock_t *) ( (byte *)ptr - sizeof(memblock_t));
	    if (block->tag < PU_PURGELEVEL)
		ch = 'S';
	    else
		ch = 'P';
	}
	info[i][profilecount] = ch;
    }
    profilecount++;
	
    f = fopen ("waddump.txt","w");
    name[8] = 0;

    for (i=0 ; i<numlumps ; i++)
    {
	memcpy (name,lumpinfo[i].name,8);

	for (j=0 ; j<8 ; j++)
	    if (!name[j])
		break;

	for ( ; j<8 ; j++)
	    name[j] = ' ';

	fprintf (f,"%s ",name);

	for (j=0 ; j<profilecount ; j++)
	    fprintf (f,"    %c",info[i][j]);

	fprintf (f,"\n");
    }
    fclose (f);
}


