/* Can 128 to 255 all be redefined, without harm to 32 to 126? */
#include <stdio.h>
main()
{
  int i,j; FILE *v;
  v = fopen("rawvdu:","w");
  putc(22,v); putc(0,v);
  for (i = 128; i < 256; i++)
    {
      putc(23,v); putc(i,v);
      for (j = 0; j < 7; j++) putc(i,v);
      putc(255,v);
    }
  for (i = 32; i < 127; i++) putc(i,v);
  putc(13,v); putc(10,v); putc(10,v);
  for (i = 128; i < 256; i++) putc(i,v);
  putc(13,v); putc(10,v); putc(10,v);
  fclose(v);
}
