/* coslib.c: CRAY port of Doom, COS build only. Functions Doom calls that ACK's COS
   library lacks. Doom only uses them to look for files that are not there on COS. */
int access (const char *path, int mode) { (void)path; (void)mode; return -1; }
int mkdir (const char *path, int mode) { (void)path; (void)mode; return -1; }
