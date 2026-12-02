# ZIP301: Huffman Text Compression (CS 301 Final Project)

**Team:** Thaddeus Mak, Betero Tiikana, Joshua

## 1. How to build and run

1. Unzip the project and open **`huffman.slnx`** in Visual Studio.
2. Choose **Build > Build Solution**. The solution only has a **Release** configuration on purpose (the speed of Debug builds is much worse).
3. Two programs are built:
   - `x64\Release\Zip301.exe` (or `Release\Zip301.exe` for x86)
   - `x64\Release\Unzip301.exe` (or `Release\Unzip301.exe` for x86)
4. Run from a command prompt in the folder that holds the text file:

```
Zip301.exe gulliver.txt        ->  writes gulliver.zip301
Unzip301.exe gulliver.zip301   ->  writes gulliver2.txt
```

`Unzip301.exe` also accepts an optional second argument for the output path.

## 2. Files

| File | Purpose |
|---|---|
| `huffman/huffman.cpp`, `huffman.h` | Builds the Huffman tree and the prefix codes (0 = left, 1 = right). |
| `huffman/compressor.cpp`, `compressor.h` | `Zip301.exe`: counts characters, writes the header and the packed bits. |
| `huffman/Decompressor.cpp`, `Decompressor.h` | `Unzip301.exe`: reads the header, rebuilds the tree, decodes the bits. |
| `huffman/fileio.h` | Fast "read a whole file into memory" helper shared by both programs. |
| `huffman/Zip301.vcxproj`, `huffman/Unzip301.vcxproj` | One Visual Studio project per program. |
| `FORMAT.md` | The `.zip301` format exactly as we read and write it. |
| `huffman/PROJECT_LOG.md` | Team development log. |

## 3. How it works

### Zip301 (compression)

1. Read the whole input file into memory in one call.
2. Count how often each byte appears. If the file contains bytes above 127, count whole UTF-8 characters instead (for example `é` is one symbol), because the reference programs treat files as UTF-8 text.
3. Build the Huffman tree with a priority queue (min-heap): repeatedly join the two least frequent nodes. Walk the tree to get each code (left = `0`, right = `1`). A file with one distinct character gets the code `0`.
4. Write the header: one `<code> <character>` line per character (`space`, `newline`, `return`, `tab` for whitespace), then `*****`, then the total number of bits.
5. Encode the text into raw bytes, most significant bit first, padding the last byte with zeros.

### Unzip301 (decompression)

1. Read the whole `.zip301` file into memory in one call.
2. Read the header lines (accepting `\n` or `\r\n` line endings), then the bit count.
3. Rebuild the Huffman tree from the codes, checking that no code is a prefix of another.
4. Decode the bits and write the restored text in one call.

### Speed techniques

The project is graded on speed, so both programs avoid working one bit at a time:

- **Codes as numbers, not strings.** A code like `0110` is stored as the number 6 plus a length of 4, so packing bits is plain integer math.
- **Two characters per step when compressing.** A 65,536-entry table holds the joined codes of every pair of bytes, so the main loop handles two characters per lookup. Bits are collected in a 64-bit number and written 8 bytes at a time.
- **Table-driven decoding.** Instead of walking the tree bit by bit, the decoder looks at the next 12 bits and finds the answer in a 4,096-row table. Most rows hold *several* whole characters (codes average about 5 bits), so one lookup often outputs 2 or more characters. Rare codes longer than 12 bits finish with a short tree walk.
- **Counting only once.** The compressor counts characters a single time and computes the total bit count from those counts.
- **Big reads and writes.** Each input file is read with one Windows `ReadFile` call, and each output file is built in memory and written in one or two large `write` calls.

## 4. Testing

We tested all three compatibility requirements from the rubric, comparing files byte for byte:

| Test | Files | Result |
|---|---|---|
| Our Zip301 -> our Unzip301 | 12 sample files + 11 edge cases (empty file, one repeated character, tabs/`\r\n`/backslashes, accented letters, non-breaking spaces, Chinese, emoji, byte-order mark, random binary data, a 15 MB file with codes over 32 bits long) | 23 / 23 identical |
| Draper's `.zip301` files -> our Unzip301 | 12 sample files | 12 / 12 identical |
| Draper's ZIP301.exe on special files -> our Unzip301 | 6 files | Same output as Draper's own UNZIP301.exe in all 6 |
| Our `.zip301` files -> Draper's UNZIP301.exe | 12 sample files + 5 special files | 17 / 17 identical |

### Timing

Best of 3 runs, Release x64, on a Windows 11 laptop (lab PCs will differ):

| File | Our Zip301 | Our Unzip301 | Draper's ZIP301 | Draper's UNZIP301 |
|---|---|---|---|---|
| kjvbible.txt (4.4 MB) | 44 ms | 46 ms | 340 ms | 734 ms |
| smallog.txt (19 MB) | 71 ms | 81 ms | 1,232 ms | 3,234 ms |
| biglog.txt (55 MB) | 142 ms | 180 ms | 4,039 ms | 9,235 ms |

Before the speed work, our programs took 1,119 ms (zip) and 2,471 ms (unzip) on `biglog.txt`.

### Known limitations (of the reference programs)

- For a file with only one distinct character, Draper's ZIP301 writes an empty code and 0 bits, so the length is lost. Our Zip301 writes code `0` with the real bit count, which both unzip programs restore correctly.
- Draper's programs read text as UTF-8, so bytes that are not valid UTF-8, emoji, and a byte-order mark do not survive his round trip. Our programs restore those files exactly with each other.

## 5. Who did what

Based on our Git history (details by date in `huffman/PROJECT_LOG.md`):

- **Thaddeus Mak:** GitHub repository and Visual Studio solution; team plan and format agreement (`FORMAT.md`); Huffman tree and code generation (`huffman.cpp`, `huffman.h`); two-project solution (Zip301 / Unzip301); speed optimization of both programs; UTF-8 and header compatibility fixes; testing against Draper's reference programs; write-up and submission zip.
- **Betero Tiikana:** compressor (`compressor.cpp`, `compressor.h`); project log; decompressor fixes (tabs, carriage returns, binary reading, error checks); compatibility testing against Draper's sample files.
- **Joshua:** first version of the decompressor (`Decompressor.cpp`, `Decompressor.h`); repository cleanup (`.gitignore`, removing Visual Studio's `.vs/` cache files).

> TODO (team): check this list and adjust it if anything is missing.

## 6. Resources and citations

### Course materials

- Draper, G. *Final Project – Text Compression 1: Implementation* (assignment page, CS 301, BYU–Hawaii), including the ZIP301 file format page, the sample files, and the linked Huffman encoding videos.
- Draper, G. Reference implementations `ZIP301.exe` and `UNZIP301.exe`. We ran them to check compatibility and to learn details of the format (for example `\r\n` header lines, the `return` keyword, and how UTF-8 characters are written).
- > TODO (team): add the course textbook (title, author) if anyone used its Huffman pseudocode.

### C++ and Windows references

- cppreference.com, *C++ reference*: `std::priority_queue`, `std::string_view`, `std::vector`, `std::unique_ptr`, `std::memcpy`, file streams, `static_cast`, range-based `for`, `seekg`/`tellg`. https://en.cppreference.com/
- Microsoft Learn, *C++ program startup and termination* (use of `cerr`). https://learn.microsoft.com/en-us/cpp/standard-library/cpp-program-startup-and-termination?view=msvc-170
- Microsoft Learn, *ReadFile function (fileapi.h)*. https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-readfile
- Microsoft Learn, *CreateFileA function (fileapi.h)*. https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilea
- Microsoft Learn, *_byteswap_uint64, _byteswap_ulong, _byteswap_ushort*. https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/byteswap-uint64-byteswap-ulong-byteswap-ushort
- C++ Core Guidelines (functions, parameter passing). https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines
- Google C++ Style Guide (namespaces in header files). https://google.github.io/styleguide/cppguide.html#Namespaces
- YouTube tutorials on references, const references, return values, binary file I/O, `seekg`/`tellg`, and integer types, listed with links in `huffman/PROJECT_LOG.md`.

### Algorithms and formats

- Wikipedia, *Huffman coding*. https://en.wikipedia.org/wiki/Huffman_coding
- Yergeau, F. (2003). *RFC 3629: UTF-8, a transformation format of ISO 10646*. https://www.rfc-editor.org/rfc/rfc3629 (rules for valid UTF-8 byte sequences).

### AI tools

- **Claude** (Anthropic), used through **Claude Code** with the Claude Opus 5.5 model, December 2026. Used to: split the solution into two Visual Studio projects; rewrite the compression and decompression loops for speed (packed codes, pair table, table-driven decoding, fast file reading); add UTF-8 compatibility with the reference programs; write and run the compatibility and timing tests; update `FORMAT.md`; and draft this write-up. All of its changes were tested against the reference programs as described in Section 4.
- > TODO (team): add any other AI tools you used (for example ChatGPT or Copilot), what you used them for, and when.
