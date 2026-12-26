# Dates under Panos

Panos gives its files the RISC OS filetype `&FFF` and a RISC OS date. Panos 1.40
shows a date in 1986 properly, but one in 2026 as raw hexadecimal. So set the
clock to the 1980s (`set date 20-dec-86 12:00`) before making files, and date the
files of an archive in the 1980s.

**Why: Panos 1.40 accepts only the years 1910 to 1999** (drdpj, from decompiling
Panos). Its time stamp counts hundredths of a second from the start of 1900 in five
bytes, enough for about 348 years, and files on ADFS and DFS keep the whole stamp in
their load and execution addresses, so a 2026 date is stored properly. But the
procedure that decides whether a time is valid (`00C75`, in module `TimeAndDate`)
refuses any year outside 1910 to 1999, and everything goes through it. So in 2026
`BinaryTime` gives `F0606E00`, "Time not set"; `SetBinaryTime` and turning a stamp
into text give `F0606E01`, "Invalid binary time"; and `SYS$Time` and `SYS$Date` are
`<unset>`. The rest of the module assumes the 1900s too:

- the century of a standard time, such as `1985-02-17 11:23:12.14`, is always written
  as `19`, and no other is accepted;
- a two-digit year means 19xx, so `17 Feb 26` is 1926, and 00 to 09 are refused;
- `set date 23-dec-2026 12:34` is understood by `set`, which allows four digits, but
  Panos then refuses it: "Invalid binary time, detected by 'Time'".

**On a Master, Panos starts in 1926.** It takes the year from the Master's clock as
two digits. `show date` looks right, as `23 Dec 26`, but a file made then is stamped
`13D1D1C058`, 23 December 1926 (MOS 3.20's `*TIME` also says 1926). Set the date by
hand before making files. Seen by booting Panos 1.40 in Beebium.

A year with the same calendar as 2026 keeps the days of the week right: 1998, 1987
or 1981, for example.

**Econet dates stop in 1996.** In two places Panos makes a year as 1981 plus four
bits, so it can give only 1981 to 1996: the date of a file on a file server that has
no Panos stamp (`09641`), and the time from the file server, which Panos can use to
set its clock (`13B2E`). Later file servers are believed to keep three more bits of
the year in the top of the day's byte, and Panos doesn't take them out: `13B2E`
passes the whole byte on as the day, so with those bits set the day would be over
31, be refused, and leave the clock unset. That is from reading the code, not tried
with a server.
([issue 10](https://github.com/rob-smallshire/acorn-32016-notes/issues/10))

