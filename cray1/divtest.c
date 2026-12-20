/* divtest.c: CRAY port of Doom, test only. Checks ACK's integer divide and remainder
   (libem %dvi, %rmi, %udv) against exact shift-and-subtract division, bare on the simulated
   CRAY-1. Words 020000+: magic, then mismatches out of 3000 pairs for dividends of 8, 16, 24,
   32, 40 and 48 bits (divisors up to 16 bits), then 4196020/10, 4196020%10, 419602%10,
   and the first failing pair. */
static unsigned long x = 88172645463325252UL;
static unsigned long xorshift (void) { x ^= x << 13; x ^= x >> 7; x ^= x << 17; return x; }
static void exact (unsigned long a, unsigned long b, unsigned long *q, unsigned long *r)
{
    unsigned long qq = 0, rr = 0; int i;
    for (i = 63; i >= 0; i--)
    {
	rr = (rr << 1) | ((a >> i) & 1);
	if (rr >= b) { rr -= b; qq |= 1UL << i; }
    }
    *q = qq; *r = rr;
}
int main (int argc, char **argv, char **envp)
{
    long *out = (long *)(020000L << 3);
    static int sizes[] = { 8, 16, 24, 32, 40, 48 };
    int s, i, n;
    volatile long a10 = 4196020, b10 = 419602, ten = 10;
    out[0] = 0x44495654455354L;		/* "DIVTEST" */
    out[7] = a10 / ten; out[8] = a10 % ten; out[9] = b10 % ten;
    for (s = 0; s < 6; s++)
    {
	n = 0;
	for (i = 0; i < 3000; i++)
	{
	    long a = xorshift () & ((1UL << sizes[s]) - 1), b = (xorshift () & 0xffff) + 1;
	    unsigned long q, r;
	    exact (a, b, &q, &r);
	    if (a / b != (long)q || a % b != (long)r)
	    {
		if (!out[10]) { out[10] = a; out[11] = b; out[12] = a / b; out[13] = a % b; }
		n++;
	    }
	}
	out[1 + s] = n;
    }
    return 0x600D;
}
