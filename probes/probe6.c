/* VDU 23, PLOT and their speed, through rawvdu: in MODE 0. */
#include <stdio.h>
extern int BinaryTime() asm;
FILE *v;
unsigned now() { struct { unsigned low,high; } t; BinaryTime(&t); return(t.low); }
wd(n) int n; { putc(n & 255,v); putc((n >> 8) & 255,v); }
plot(k,x,y) int k,x,y; { putc(25,v); putc(k,v); wd(x); wd(y); }
main()
{
  int i,j; unsigned t0,t1,t2,t3;
  v = fopen("rawvdu:","w");
  putc(22,v); putc(0,v); fflush(v);
  t0 = now();
  for (i = 0; i < 576; i++)               /* 32 pieces of 18 cells */
    {
      putc(23,v); putc(224,v);
      for (j = 0; j < 8; j++) putc((i*37+j*11) & 255,v);
      putc(224,v);
    }
  fflush(v); t1 = now();
  for (i = 0; i < 576; i++) putc(224,v);  /* printing alone */
  fflush(v); t2 = now();
  plot(4,900,200); plot(4,1200,200); plot(85,1050,500);      /* triangle */
  plot(4,900,600); plot(5,1200,600); plot(5,1200,900); plot(5,900,600);
  putc(24,v); wd(900); wd(60); wd(1200); wd(150); putc(18,v); putc(0,v); putc(129,v);
  putc(16,v); putc(26,v);                 /* fill a graphics window */
  fflush(v); t3 = now();
  putc(31,v); putc(0,v); putc(25,v);
  fprintf(v,"define+print 576: %u cs; print 576: %u cs; plots: %u cs\r\n",t1-t0,t2-t1,t3-t2);
  fclose(v);
}
