/* What does this compiler and its library do?  Run under Panos. */
#include <stdio.h>

extern int OSWord() asm;
extern int OSByte() asm;

struct leaf { short f,t,score,reply; unsigned short flags; };
struct leaf one, two, arr[3];
short g[3];
unsigned short us;

int f(a,b) short a,b; { register short c; c = a - b; return(c); }
setit(p) short *p; { *p = -7; }
deflt(s) short s; { short l; l = s; setit(&l); setit(&s); return(l + s); }

main()
{
  short s; int i,h1,h2; unsigned u; char c; char b[8];
  printf("sizes char %d short %d int %d long %d ptr %d leaf %d\n",
    sizeof(char),sizeof(short),sizeof(int),sizeof(long),sizeof(char *),sizeof(struct leaf));
  c = 255; printf("char is %s\n", c < 0 ? "signed" : "unsigned");
  us = -1; printf("ushort -1 = %d, >>8 = %d\n", us, us>>8);
  s = (200<<8) + 5; printf("short wrap %d\n", s);
  us = (255<<8) + 1; printf("us %d eq %d\n", us, us == (255<<8) + 1);
  printf("f %d %d\n", f(3,5), f(-30000,-1));
  printf("deflt %d\n", deflt(4));
  one.f = 1; one.t = 2; one.score = -12000; one.reply = 4; one.flags = 0xFF00;
  arr[1] = one; two = arr[1];
  printf("struct %d %d %d %d %d\n", two.f,two.t,two.score,two.reply,two.flags);
  g[0] = 1; g[1] = 2; i = 0; g[++i] += 5; g[2] = 9; printf("g %d %d %d i %d\n", g[0],g[1],g[2],i);
  h1 = h2 = 0;
  i = sscanf("12 -34 65535", "%hd%hd%hd", &g[0], &g[1], &us);
  printf("hd n=%d %d %d %d\n", i, g[0], g[1], us);
  printf("neg div %d mod %d shr %d\n", -7/3, -7%3, -8>>1);
  for (i = 0; i < 4; i++) printf("rand %d\n", rand());
  printf("pad [%5s] [%-6s] [%6d] [%c%c]\n", "ab","cd",-42,'x','y');
}
