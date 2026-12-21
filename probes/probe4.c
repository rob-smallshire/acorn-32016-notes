/* Are control characters sent untranslated?  What does line input do? */
#include <stdio.h>
extern int OSByte() asm;
main(argc,argv) int argc; char *argv[];
{
  unsigned a,b; int c,st,i; char s[80];
  for (i = 0; i < argc; i++) printf("arg %d [%s]\n", i, argv[i]);
  st = OSByte(&a,&b,&c,135,0,0); printf("st %d char %u mode %u\n", st,a,b);
  putchar(22); putchar(3); fflush(stdout);
  putchar(31); putchar(10); putchar(13); printf("at 10,13"); fflush(stdout);
  putchar(31); putchar(0); putchar(10); printf("at 0,10>"); fflush(stdout);
  i = 0; while ((c = getchar()) != '\n' && c != EOF) s[i++] = c; s[i] = 0;
  printf("got %d [%s]\n", i, s);
  st = OSByte(&a,&b,&c,134,0,0); printf("pos %u %u\n", a,b);
}
