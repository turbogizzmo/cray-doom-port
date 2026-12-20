/* reltest.c: CRAY port of Doom, test only. Does ACK's linker get a static pointer to an
   element of an array in another file right (r_main.c: finecosine = &finesine[FINEANGLES/4])?
   The array is in reltest2.c. Words 040000+: magic, then p - arr for &arr[2048] (other file),
   &arr[3] (other file), &loc[2048] (this file), and arr[2048] read through the pointer. */
extern long arr[4096];
static long loc[4096];
long *p1 = &arr[2048];
long *p2 = &arr[3];
long *p3 = &loc[2048];
int main (int argc, char **argv, char **envp)
{
    long *out = (long *)(040000L << 3);
    out[0] = 0x52454C54455354L;		/* "RELTEST" */
    out[1] = p1 - arr; out[2] = p2 - arr; out[3] = p3 - loc; out[4] = *p1;
    return 0x600D;
}
