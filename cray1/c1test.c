/* c1test.c: does ACK's C code run on a CRAY-1? CRAY port of Doom, test only.
   Bare metal (cray1/start.s): no library, no system calls. Results go to words 020000-020027
   (relative to the base address), where cray1_run's status line shows them. */
typedef int fixed_t;
#define FRACBITS 16
#define SRA(x,n) ((x) < 0 ? ~(~(x) >> (n)) : (x) >> (n))
#define WRAP32(x) ((int)((((long)(x) & 0xffffffffL) ^ 0x80000000L) - 0x80000000L))

/* the FixedMul and FixedDiv the COS build of Doom uses (src/m_fixed.c, ACK path) */
static fixed_t FixedMul (fixed_t a, fixed_t b)
{
    int neg = 0; unsigned long ua, ub, lo, mid, hi, r;
    if (a < 0) { ua = -(long)a; neg = !neg; } else ua = a;
    if (b < 0) { ub = -(long)b; neg = !neg; } else ub = b;
    lo = (ua & 0xffff) * (ub & 0xffff);
    mid = (ua >> 16) * (ub & 0xffff) + (ua & 0xffff) * (ub >> 16);
    hi = (ua >> 16) * (ub >> 16);
    r = (hi << 16) + mid + (lo >> 16);
    if (neg) return WRAP32(-(long)r - ((lo & 0xffff) != 0));
    return WRAP32(r);
}
static fixed_t FixedDiv (fixed_t a, fixed_t b) { return (fixed_t)((((long)a) << 16) / (long)b); }

static unsigned char bytes[64];
static double f = 1.5;

int main (int argc, char **argv, char **envp)
{
    long *out = (long *)(020000L << 3);     /* ACK pointers are byte addresses */
    long i, sum = 0;
    int k;

    out[0] = 0x434159314F4B21L;                  /* marker */
    out[1] = FixedMul (3 << FRACBITS, 5 << FRACBITS);       /* 15<<16 = 983040 */
    out[2] = FixedMul (-(7 << FRACBITS) / 2, 3 << FRACBITS); /* -10.5 -> -688128 */
    out[3] = FixedDiv (1 << FRACBITS, 3 << FRACBITS);        /* 21845 */
    out[4] = SRA (-65536L, 16);                              /* -1 */
    out[5] = WRAP32 (0xE0000000L);                           /* -536870912 */
    for (k = 0; k < 64; k++)
        bytes[k] = (unsigned char)(k * 7 + 1);
    for (k = 0; k < 64; k++)
        sum += bytes[k];
    out[6] = sum;                                            /* 7264 */
    out[7] = (long)(f * 4.0 + 0.25);                         /* 6 */
    out[8] = 123456789L / 1000L;                             /* 123456 */
    out[9] = 123456789L % 1000L;                             /* 789 */
    /* speed: count to 2 million, showing progress in word 020026 */
    for (i = 0; i < 2000000L; i++)
        if ((i & 0xffff) == 0)
            out[22] = i;
    out[22] = i;
    return 0x600D;
}
