/* crayemu.h: forced into every file of the host "crayemu" test build (clang on the
   Mac) to imitate Cray Standard C's types: short and int become 64-bit, char unsigned
   (-funsigned-char). It cannot imitate the Cray's zero-filling right shift or its byte
   pointers, which are checked by reading the source. host.sh includes each file's own
   system headers before this one, so they keep their real types. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include <limits.h>
#define int long
#define short long
#define CRAYEMU 1
