# FORMAT.md: the .zip301 format, as our programs read and write it

> Rule: if the official ZIP301 page says something different from this file, the ZIP301 page wins. Fix this file to match it.
>
> Everything below was checked against Professor Draper's reference `ZIP301.exe` / `UNZIP301.exe` and his sample `.zip301` files (December 1, 2026).

## 1. Overall file layout

```
<code> <character>\n
<code> <character>\n
...
*****\n
<bit count as decimal text>\n
<raw bytes of the encoded bits>
```

Example (`palindrome.zip301`, 20-byte input):

```
000 t
111 a
0101 i
...
10 space
*****
64
<8 raw bytes>
```

## 2. Code lines

Each line is `<code> <character>`: the code first, one space, then the character.

- The code is text `0`s and `1`s.
- Lines can be in any order.
- Special characters are written as words:

| Character | Written as |
|---|---|
| Space | `space` |
| Newline (byte 10) | `newline` |
| Carriage return (byte 13) | `return` |
| Tab (byte 9) | `tab` |
| Anything else | the character itself, e.g. `a`, `*`, `\` |

- **Non-English characters:** the reference programs read files as UTF-8 text, so a character like `é` (bytes `C3 A9`) is **one** line: `<code> é`. Our compressor does the same whenever the file contains bytes above 127. Plain ASCII files use one line per byte.
- **Line endings:** the reference `ZIP301.exe` ends header lines with `\r\n`; our compressor uses `\n`. Our decompressor accepts both.

## 3. After the codes

1. The line `*****`.
2. The total number of bits, as a decimal number, then a newline.
3. The encoded bits as raw bytes.
   - Most significant bit first: the first bit of the text goes into bit 7 of the first byte.
   - If the last byte is not full, it is padded with `0`s.

The bit count tells the decompressor where the real data ends, so the padding zeros are never decoded as extra characters.

## 4. Edge cases

| Case | Our compressor writes | Notes |
|---|---|---|
| Empty file | `*****`, `0`, no data bytes | Restores to an empty file. |
| One distinct character (e.g. `aaaa`) | `0 a`, bit count = 4, data `0000` | Round-trips exactly. The reference program instead writes an **empty** code (` a`) and `0` bits, so it can't restore the length; our decompressor accepts that form too and gives the same result as the reference. |

## 5. Rules for everyone

- Open every file in **binary** mode. Otherwise Windows changes `\n` to `\r\n` and the byte-for-byte match breaks.
- Input `name.txt` -> compressed `name.zip301` -> restored `name2.txt`.
- Watch out for Git: with `core.autocrlf=true`, Git rewrites `\n` as `\r\n` when it checks out the sample `.txt` files, so they no longer match the files Draper compressed. Test with the original downloaded files.
