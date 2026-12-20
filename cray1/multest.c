/* multest.c: is ACK's integer multiply exact? ACK multiplies integers in the floating-point
   unit (libem %mli: convert both to float, multiply, convert back). CRAY port of Doom, test
   only; runs bare on the simulated CRAY-1 like c1test.c. For pseudo-random pairs of a given
   size it compares a*b with an exact shift-and-add product.
   Words 020000+: for each size (8, 16, 20, 24, 28, 32 bits): mismatches out of 2000 pairs.
   Word 020026: the first pair that differed (a<<32|b, for sizes <= 32 bits). */
static unsigned long x = 88172645463325252UL;
static unsigned long xorshift (void) { x ^= x << 13; x ^= x >> 7; x ^= x << 17; return x; }

static long exact (long a, long b)          /* product mod 2^64, shifts and adds only */
{
    unsigned long ua = a, ub = b, r = 0;
    while (ub) { if (ub & 1) r += ua; ua <<= 1; ub >>= 1; }
    return (long)r;
}

int main (int argc, char **argv, char **envp)
{
    long *out = (long *)(020000L << 3);
    static int sizes[] = { 8, 16, 20, 24, 28, 32 };
    int s, i, n;
    out[0] = 0x4D554C54455354L;                 /* "MULTEST" */
    for (s = 0; s < 6; s++)
    {
        n = 0;
        for (i = 0; i < 2000; i++)
        {
            long a = xorshift () & ((1UL << sizes[s]) - 1), b = xorshift () & ((1UL << sizes[s]) - 1);
            if (i & 1) a = -a;
            if (a * b != exact (a, b))
            {
                if (!out[22]) out[22] = (a & 0xffffffffL) << 32 | (b & 0xffffffffL);
                n++;
            }
        }
        out[1 + s] = n;
    }
    return 0x600D;
}
