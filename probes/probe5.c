/* rawvdu:, short argument lists, and the cost of reading the clock. */
#include <stdio.h>
extern int BinaryTime() asm;
int total;
int pw(fmt,a,b,c,d) char *fmt; long a,b,c,d; { char buf[80]; sprintf(buf,fmt,a,b,c,d); total += strlen(buf); return(0); }
unsigned now() { struct { unsigned low, high; } t; BinaryTime(&t); return(t.low); }
main()
{
  FILE *v; int i; unsigned t0; int guard1; int x[4]; int guard2;
  guard1 = 1111; guard2 = 2222;
  for (i = 0; i < 20000; i++) { pw("ab"); if ((i & 7) == 0) pw("%d %s", i, "z"); }
  printf("short calls ok %d %d %d\n", total, guard1, guard2);
  t0 = now(); for (i = 0; i < 1000; i++) now(); printf("1000 clock reads: %u cs\n", now() - t0);
  t0 = now(); for (i = 0; i < 100000; i++) x[i & 3] = i; printf("100000 loops: %u cs\n", now() - t0);
  fflush(stdout);
  v = fopen("rawvdu:", "w"); if (v == NULL) { printf("no rawvdu\n"); exit(1); }
  putc(12,v); putc(31,v); putc(10,v); putc(13,v); fprintf(v,"at 10,13");
  putc(31,v); putc(0,v); putc(10,v); putc(17,v); putc(0,v); putc(17,v); putc(129,v); fprintf(v,"inverse");
  putc(17,v); putc(1,v); putc(17,v); putc(128,v); putc(31,v); putc(0,v); putc(20,v); fclose(v);
  printf("done\n");
}
