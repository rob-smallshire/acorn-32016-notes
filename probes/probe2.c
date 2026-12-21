/* Reading the BBC's centisecond clock through the Panos library. */
#include <stdio.h>
extern int BinaryTime() asm;
main()
{
  struct { unsigned int low, high; } t;
  int i, st;
  for (i = 0; i < 3; i++)
    {
      st = BinaryTime(&t);
      printf("status %d time %u %u\n", st, t.low, t.high);
    }
}
