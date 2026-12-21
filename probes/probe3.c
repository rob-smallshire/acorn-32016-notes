/* unsigned short semantics: output must match a host build's. */
#include <stdio.h>
unsigned short us, arr[4], *p;
struct leaf { short f,t,score,reply; unsigned short flags; };
struct leaf n, *np;
short ss, sa[4];

show(tag,v) char *tag; int v; { printf("%-8s %d\n", tag, v); }
int viashort(u) short u; { return(u); }
int viaus(u) unsigned short u; { return(u > 0); }
int usval(u) unsigned short u; { return(u + 0); }

main()
{
  register short f,t,j; unsigned short mv, loc[4]; short big; int i; unsigned m;
  f = 255; t = 0; ss = 255; np = &n; p = arr;
  mv = (f<<8) + t; us = (f<<8) + t; arr[1] = (f<<8) + t; loc[1] = (f<<8)+t;
  n.flags = 0x8001; n.f = 255; n.t = 0;
  show("arg us", us); show("arg +0", us + 0); show("cast", (int)us); show("and", us & 0xFFFF);
  show("shr g", us >> 8); show("shr l", mv >> 8); show("shr a", arr[1] >> 8); show("shr la", loc[1] >> 8);
  show("gt g", us > 0); show("gt l", mv > 0); show("gt a", arr[1] > 0); show("gt p", p[1] > 0);
  i = us; show("int=us", i); i = mv; show("int=mv", i); i = arr[1]; show("int=arr", i);
  i = us + 1; show("us+1", i); i = us / 2; show("us/2", i);
  m = us; show("uns=us", (int)m);
  show("eq l", mv == (f<<8) + t); show("eq gl", mv == us); show("eq a", arr[1] == mv);
  show("eq sh", (np->f<<8) + np->t == m); show("eq su", (np->f<<8) + np->t == us);
  show("lo", us & 0xFF); show("flag", (n.flags & 0x8000) != 0); show("fl0", (np->flags & 1) == 0);
  n.flags |= 0x0100; show("fl|=", n.flags & 0xFFFF);
  f = us >> 8; t = us & 0xFF; show("f", f); show("t", t); show("f255", f == 255);
  show("vs", viashort(us >> 8)); show("vu", viaus(us)); show("uv", usval(us));
  big = -300; ss = 100 - big; show("100--300", ss); sa[1] = -5; sa[1] += 3; sa[1]--; show("sa", sa[1]);
  show("neg/3", -big/3); show("big/7", big/7); show("big%7", big%7);
  us = 0; us--; show("us--", us == 65535); us = -1; show("us=-1", us == 0xFFFF);
  show("max", big > 5 ? 1 : 0); for (j = 3, i = 0; j >= 0; j--) i += j; show("loop", i);
  switch (mv) { case 0xFF00: show("sw", 1); break; default: show("sw", 0); }
  j = -1; show("unm", j >= 0); f = 32767; f++; show("wrap", f);
  ss = -20000; ss -= 600; show("ss", ss); show("s<<", ss << 2); show("s*", ss * ss);
  show("tern", (us ? us : 0) & 0xFFFF); show("cmp32", ss > -12000);
}
