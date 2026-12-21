#include <setjm.h>
jmp_buf b; main() { if (setjmp(b) == 0) longjmp(b, 5); printf("setjm ok\n"); }
