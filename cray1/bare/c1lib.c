/* c1lib.c: CRAY port of Doom. The system calls ACK's C library needs, for a bare CRAY-1:
   no operating system, no files. It replaces ACK's COS library (libsys).
   - Text written to stdout or stderr goes out on channel 3, eight characters a word,
     which cray1_run's FileOutput channel appends to a file.
   - The only file that can be opened is DOOMWAD: the WAD that mkc1doom.py put in the
     memory image. read() from it copies from memory (and copies nothing when the
     destination is the WAD itself: see c1wad.c).
   - Words O'100-O'127 are a status block that cray1_run prints while the program runs.
   Parameters written into the image by mkc1doom.py (word addresses relative to the base):
     O'10 heap start, O'11 stack top, O'12 WAD byte address, O'13 WAD size in bytes,
     O'14 base address (absolute), O'20-O'77 the command line. */
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define PARAM	((long *)(010L << 3))
#define CMDLINE	((char *)(020L << 3))
#define STATUS	((long *)(0100L << 3))
/* status block: 0 "C1DOOM", 1 state (1 running, 0x600D exit(0), 0xBAD exit(not 0),
   0xDEAD trap), 2 exit code or trap number, 3 bytes written, 4 frames drawn, 5 gametic,
   6 WAD reads, 7 heap pointer (word address) at the last frame, 8 the lowest stack
   address seen at a frame (word address) */
#define ST_RUNNING 1

extern void c1halt (void);
extern void c1chout (long first, long limit);
extern long c1heap (void);
extern int main (int argc, char **argv);

static char	outbuf[4096];		/* word-aligned by ACK (static data is laid out in words) */
static int	outlen;
static long	wadpos;

static void flushwords (int all)
{
    long first, n;
    if (all)
	while (outlen & 7)
	    outbuf[outlen++] = '\n';
    n = outlen >> 3;
    if (!n)
	return;
    first = ((long)outbuf >> 3) + PARAM[4];
    c1chout (first, first + n);
    memmove (outbuf, outbuf + (n << 3), outlen - (n << 3));
    outlen -= n << 3;
}

int write (int fd, void *buffer, unsigned long count)
{
    char *p = buffer;
    unsigned long i;
    if (fd != 1 && fd != 2) { errno = EBADF; return -1; }
    for (i = 0; i < count; i++)
    {
	outbuf[outlen++] = p[i];
	if (outlen == sizeof(outbuf))
	    flushwords (0);
    }
    flushwords (0);
    STATUS[3] += count;
    return count;
}

/* Bytes that are not text (a frame buffer, for c1video.c's -dump): the text so far is
   padded with newlines to a whole word, then n bytes (a multiple of 8) are sent. */
void c1rawout (void *p, long n)
{
    long first, i;
    flushwords (1);
    if (((long)p & 7) == 0)
    {
	first = ((long)p >> 3) + PARAM[4];
	c1chout (first, first + (n >> 3));
    }
    else
	for (i = 0; i < n; i++)
	{
	    outbuf[outlen++] = ((char *)p)[i];
	    if (outlen == sizeof(outbuf))
		flushwords (0);
	}
    flushwords (0);
    STATUS[3] += n;
}

int open (const char *path, int access, ...)
{
    if (strcmp (path, "DOOMWAD")) { errno = ENOENT; return -1; }
    wadpos = 0;
    return 3;
}
int creat (const char *path, int mode) { errno = ENOENT; return -1; }
int close (int fd) { return 0; }
int unlink (const char *path) { errno = ENOENT; return -1; }
int isatty (int fd) { return fd <= 2; }
int access (const char *path, int mode) { return -1; }
int mkdir (const char *path, int mode) { return -1; }
long time (long *t) { if (t) *t = 0; return 0; }

int read (int fd, void *buffer, unsigned long count)
{
    char *wad = (char *)PARAM[2];
    long size = PARAM[3];
    if (fd != 3) return 0;
    if ((long)count > size - wadpos)
	count = size - wadpos;
    if ((char *)buffer != wad + wadpos)
	memcpy (buffer, wad + wadpos, count);
    wadpos += count;
    STATUS[6]++;
    return count;
}

long lseek (int fd, long offset, int whence)
{
    if (fd != 3) { errno = EBADF; return -1; }
    wadpos = whence == 0 ? offset : whence == 1 ? wadpos + offset : PARAM[3] + offset;
    return wadpos;
}

void _exit (int status)
{
    flushwords (1);
    STATUS[2] = status;
    STATUS[1] = status ? 0xBAD : 0x600D;
    c1halt ();
}

void c1trap (long number)
{
    static char msg[] = "\nACK trap 00\n";
    msg[10] = '0' + (number / 10) % 10;
    msg[11] = '0' + number % 10;
    write (2, msg, sizeof(msg) - 1);
    flushwords (1);
    STATUS[2] = number;
    STATUS[1] = 0xDEAD;
    c1halt ();
}

/* The WAD in the image, for c1wad.c */
void *c1wadbase (void) { return (void *)PARAM[2]; }
long c1wadsize (void) { return PARAM[3]; }
/* Progress, for c1video.c */
void c1progress (long frames, long tic)
{
    long here = (long)&here >> 3;
    STATUS[4] = frames; STATUS[5] = tic; STATUS[7] = c1heap ();
    if (!STATUS[8] || here < STATUS[8]) STATUS[8] = here;
}

void c1main (void)
{
    static char	*argv[40];
    int		argc = 1;
    char	*p = CMDLINE;

    STATUS[0] = 0x4331444F4F4DL;		/* "C1DOOM" */
    STATUS[1] = ST_RUNNING;
    argv[0] = "doom";
    while (argc < 39)
    {
	while (*p == ' ') *p++ = 0;
	if (!*p) break;
	argv[argc++] = p;
	while (*p && *p != ' ') p++;
    }
    argv[argc] = 0;
    exit (main (argc, argv));
}
