/* A narrowing cast does nothing in cc 1.6: each line prints what it should
 * give, then what it gives. From the CambZ project. */
#include <stdio.h>
typedef unsigned short word;
typedef unsigned char byte;
word g;
int i;
byte zero() { return 0; }
show(v) int v; { printf(" %d", v); }
#define B(e) if (e) printf(" T"); else printf(" F")

main()
{
	register word r;
	byte b;
	g = 256; r = 0x1234; i = 0x1234;
	printf("1 conditions, want T T T T:");
	B((byte)g == 0); B((byte)g == zero()); B((byte)r == 0x34); B((byte)i == 0x34);
	printf("\n2 values, want 0 52 52 1:");
	show((int)(byte)g); show((byte)r); show((byte)i); show((byte)g == 0);
	printf("\n3 assigned, want 0 T:");
	b = (byte)g; show(b); B(b == 0);
	printf("\n4 arithmetic, want 1 53:");
	show((byte)g + 1); show((byte)r + 1);
	printf("\n5 (word) of int, want 4660 T:");
	i = 0x11234; show((word)i); B((word)i == 0x1234);
	printf("\n");
	return 0;
}
