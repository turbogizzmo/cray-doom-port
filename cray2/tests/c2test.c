/* c2test.c: more of ACK's run-time library on cray2sim, bare metal (tools/c2start.cal).
   Uses only long and double so that a host build
   (cc -DHOST c2test.c) prints the same integers. Results go to words 020000-020037. */
#ifdef HOST
#include <stdio.h>
#endif

struct blk { long a, b, c, d, e; };
static struct blk s1 = { 1, 2, 3, 4, 5 }, s2;
static double fd[6] = { 7.0, 2.0, 6.0, 3.0, 1.0, 3.0 };
static long add1 (long x) { return x + 1; }
static long dbl (long x) { return 2 * x; }
static long (*fp[2]) (long) = { add1, dbl };

static long sw (long x)
{
    switch (x) {                    /* dense: csa */
    case 0: return 10; case 1: return 11; case 2: return 12; case 3: return 13;
    default: return -1;
    }
}
static long sws (long x)
{
    switch (x) {                    /* sparse: csb */
    case 5: return 50; case 500: return 51; case 50000: return 52;
    default: return -2;
    }
}

#ifdef HOST
static long outbuf[32];
#endif

int main (int argc, char **argv, char **envp)
{
#ifdef HOST
    long *out = outbuf;
#else
    long *out = (long *)(020000L << 3);
#endif
    long i, n = 37, m = -1000003;
    double q;
    union { double d; long l; } u;            /* raw bits of the quotients (CRAY-2 run only) */

    out[0] = 123456789L * 1000L;               /* mli */
    out[1] = m * 77;                           /* mli, negative */
    out[2] = -123456789L / 1000L;              /* dvi, negative */
    out[3] = -123456789L % 1000L;              /* rmi, negative */
    out[4] = 0x7fffffffffffL / n;              /* dvi above 2^32 */
    s2 = s1;                                   /* blm */
    out[5] = s2.a + 10 * s2.b + 100 * s2.c + 1000 * s2.d + 10000 * s2.e;
    out[6] = fp[0] (41) + fp[1] (100);         /* cai */
    out[7] = sw (2) * 100 + sw (9);            /* csa */
    out[8] = sws (500) * 100 + sws (7);        /* csb */
    i = 5;
    out[9] = (1L << i) + (0x100000L >> i);     /* lsha, rsha */
    q = fd[0] / fd[1];                         /* dvf: 3.5 */
    out[10] = (long)(q * 2.0);                 /* 7 */
    u.d = q; out[15] = u.l;
    q = fd[2] / fd[3];                         /* dvf: 2.0 */
    out[11] = (long) q;                        /* 2 if the quotient is exact */
    u.d = q; out[16] = u.l;
    q = fd[4] / fd[5];                         /* dvf: 1/3 */
    out[12] = (long)(q * 3000000.0);           /* 999999 or 1000000 */
    u.d = q; out[17] = u.l;
    out[13] = (long)(-7.9);                    /* cfi, truncation toward zero: -7 */
    out[14] = (long)((double) 1234567L * 8.0); /* cif then cfi */
#ifdef HOST
    for (i = 0; i < 15; i++) printf ("%ld %ld\n", i, out[i]);
#endif
    return 0x600D;
}
