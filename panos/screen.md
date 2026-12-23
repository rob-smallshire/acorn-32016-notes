# The screen from C: the BBC Micro's VDU drivers

A Panos program on the 32016 has no screen of its own. It sends bytes across the
Tube to the BBC Micro, whose operating system draws them. Anything the BBC Micro's
VDU drivers can do, a C program can do, by writing the bytes a BBC BASIC `VDU`
statement would. This is how Cambridge Chess draws its board and title screen, and
CambZ its windows and title.

## Sending VDU codes: `rawvdu:`

```c
FILE *vdu;
vdu = fopen("rawvdu:","w");
putc(22,vdu); putc(0,vdu);         /* MODE 0 */
putc(31,vdu); putc(x,vdu); putc(y,vdu);    /* move the text cursor */
fflush(vdu);
```

The device `rawvdu:` passes every byte on, 0, 10 and 13 included. `stdout` and
`vdu:` print control codes as `[16]` and the like instead, so CTRL-L (12) on them
writes `[0C]` and clears nothing. The size of the screen is best read with
`StreamType` (the window's last column and row, from 0) rather than `DeviceType`,
which always says 80 by 24 ([library-faults.md](library-faults.md), drdpj). Flush
before reading input or timing anything.

**A VDU sequence can be tried without compiling.** Write its bytes to a file on the
host, put it on the floppy, and `copy FILE -to rawvdu:` replays them (CambZ).

The codes used so far:

| Code | Bytes after | What it does |
|---|---|---|
| 12 | | clear the text window |
| 17 | colour | text colour; +128 for the background |
| 19 | logical, physical, 0, 0, 0 | set the palette |
| 22 | mode | change mode |
| 23 | char, 8 rows | define a character (128 to 255) |
| 23 | 1, on, 7 zeros | cursor off (0) or on (1) |
| 25 | k, x lo, x hi, y lo, y hi | PLOT k at x, y |
| 26 | | restore the default windows |
| 28 | left, bottom, right, top | set a text window |
| 31 | x, y | move the text cursor |

Where the cursor is can be read back with OSBYTE 134
([calling-panos-from-c.md](calling-panos-from-c.md)), so a program can count what
Panos echoed as well as what it wrote itself (CambZ).

## The modes

- **MODE 3**: 80 columns by 25 lines of text. It leaves two blank scan lines
  between text rows, so inverse text (VDU 17,0 and 17,129) over several rows comes
  out in stripes. **MODE 0** has the same 8 by 8 characters in 32 rows with no
  gaps, so inverse blocks are solid; CambZ moved its Z-machine upper windows
  (status lines, quote boxes) from MODE 3 to MODE 0 for this. **MODE 0**: 640 by 256
  pixels, two colours, 80 columns by 32 rows, used by Cambridge Chess.
- A character is 8 by 8 pixels.
- In MODE 0 a pixel is twice as tall as it is wide on the screen. Design on a grid
  of square units and halve the height: Cambridge Chess's pieces are drawn on 48 by
  48 and reduced to 48 by 24.
- Graphics coordinates run 0 to 1279 across and 0 to 1023 up, so in MODE 0 a pixel
  is 2 units wide and 4 high. Text row `r`, column `c` has its top left at
  `(16c, 1023 - 32r)`.
- **A character in the last column of a text window's last line scrolls it at
  once,** because the cursor moves on straight away. Don't write in column 80 of
  the screen's last row; CambZ used 79 columns of text for this reason. Within a
  window that has a screen line below it, the cell can be written: make the window
  one line deeper (VDU 28 with bottom + 1), VDU 31 to the cell, print, then set the
  window back with VDU 28 and VDU 31 to the cell again. (CambZ, checked by
  replaying the bytes to `rawvdu:`.)

## No page mode

Page mode (VDU 14, CTRL-N) does not work under Panos. A 40-line text file starting
with character 14, printed with `copy paged-txt`, sends the 14 on to the BBC
Micro's VDU drivers, but all 40 lines scroll past without stopping. The same file
`*TYPE`d at the MOS's `*` prompt, before `*Panos`, stops at a full screen and waits
for SHIFT, so the machine's page mode itself works. Why Panos defeats it is not
known; one guess is that Panos reads the keyboard as it prints, and reading input
resets the MOS's count of lines. So a readme longer than a screen, about 21 lines
in MODE 3 with the prompt, loses its first lines off the top under
`copy readme-txt`. (CambZ, in Beebium 0.28.0.)

## Text windows

VDU 28 sets a text window, and the VDU drivers then scroll and clear it by
themselves (VDU 12). CambZ keeps the Z-machine's status line outside the lower
window, and erases a line by making it a window and clearing that.

Input from `getchar()` is echoed by Panos wherever the cursor is, and a long line
would run over a drawing. Cambridge Chess's `readline` sets a two-row text window
round its input field and restores the whole screen (VDU 26) afterwards, marking
what was typed as unknown in its copy of the screen so that it is redrawn.

## Characters instead of plotting

The 6502 draws characters far faster than shapes. Measured with the machine's own
clock, from C through `rawvdu:` ([`probes/probe6.c`](../probes/probe6.c)):

| Work | Time |
|---|---|
| print 576 characters already defined | 0.20 s |
| define and print 576 characters | 1.21 s |
| a picture as about 1,900 filled triangles (PLOT 85) | about 33 s |
| the same picture as 663 defined characters | 2.9 s |

So pictures are made on the host, cut into 8 by 8 cells, and sent as character
definitions. Time such things on a machine whose output is not being copied to the
serial port ([speed.md](speed.md)): with Beebium's console copying it, the second
line took 6.4 s.

**With a second processor, all of 128 to 255 can be redefined.** The MOS "explodes"
the font fully when a Tube processor is present (see OSBYTE `&14`), since the memory
it needs is not the language's. [`probes/probe7.c`](../probes/probe7.c) defines all
128 and checks that 32 to 126 are unharmed.

**Redefining a character does not change what is already on the screen**: the
pixels were copied when it was printed. So a character can be defined, printed,
then redefined for another use, and 128 characters can draw a picture of any number
of different cells. Cambridge Chess keeps a cache
([`src/squares.c`](https://github.com/rob-smallshire/cambridge-chess/blob/master/src/squares.c)):

- each of the 128 characters remembers its pattern, in a hash table of 64 chains;
- a pattern already defined is printed as it is;
- otherwise the character used longest ago (a doubly linked list in order of use)
  is redefined with VDU 23 and printed.

Its 12 kinds of piece on two colours of square need 288 patterns, and the cache
holds what one move redraws. An all-black cell is a space and costs nothing.

## Drawing only what changed

Every byte crosses the Tube and is drawn by a 2 MHz 6502, so a program should send
only the difference between what is on the screen and what should be:

- Cambridge Chess's
  [`scrn.c`](https://github.com/rob-smallshire/cambridge-chess/blob/master/src/scrn.c),
  which stands in for curses in 280 lines, keeps the text it wants on the screen
  and what is there, and `refresh` sends only the difference;
- its `squares.c` remembers what each square shows and redraws only squares whose
  state changed.

For a large picture, work out all its bytes first and send them in one `fwrite`:
the 6502 then never waits for the 32016. CambZ's title, sent as it was expanded,
took 17.5 s to draw, and 4.8 s when expanded first ([speed.md](speed.md)).

## Hiding and revealing

VDU 19 changes the colour a logical colour shows, at once and without redrawing.
Cambridge Chess's title sets logical colour 1 to black (`19,1,0,0,0,0`), prints the
picture unseen, then sets it to white (`19,1,7,0,0,0`), so that it appears whole
rather than being built up in view. CambZ's title does the same.

## Making pictures on the host

Make picture data on the host, as C or as a data file, and regenerate it in CI to
see that it is up to date. Cambridge Chess's
[`tools/make-pieces.py`](https://github.com/rob-smallshire/cambridge-chess/blob/master/tools/make-pieces.py)
and
[`tools/make-title.py`](https://github.com/rob-smallshire/cambridge-chess/blob/master/tools/make-title.py)
use Pillow:

- Draw each shape on a grid 8 times the size, reduce it with a box filter, and
  threshold it.
- Cut a 640 by 256 picture into characters, keep the distinct shapes, and compress
  runs of the same shape.
- **Lettering**: render each glyph separately, threshold it, and place it with a
  fixed gap. Rendering a whole string and thresholding it let anti-aliasing join
  letters and nick serifs. Check the result at the pixel level.
- **Pin Pillow's major version**: its rasterising changed between versions enough
  to change the output.
- Write a preview PNG, and look at it.

Store such tables as `unsigned int`: an initialiser over 32767 in an
`unsigned short` array gives a harmless "Trunction" warning. Cambridge Chess's
pieces take 3.4 KB and its title about 8 KB. CambZ instead keeps its title in a
data file of VDU codes compressed with LZSS, which it loads with `LoadFile`,
expands in memory and sends in one write, so the program knows nothing of the
picture.
