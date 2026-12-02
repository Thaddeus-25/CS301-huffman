# CS 301 Final Project Log

**November 13, 2026 - Thaddeus Mak**

I created the GitHub repository and the starting Visual Studio solution (`huffman.slnx`, `huffman/huffman.vcxproj`) with the default "Hello World" `huffman.cpp`, so everyone had the same project to build on.

Visual Studio solution and project
    - A solution (.slnx) holds one or more projects; each project (.vcxproj) builds one program.
    - https://learn.microsoft.com/en-us/visualstudio/ide/solutions-and-projects-in-visual-studio

---

**November 13, 2026 - Joshua**

*(Written by Thaddeus from Joshua's Git commits.)*

- Removed Visual Studio's local cache folder (`.vs/`) from the repository. These files are machine-specific and very large (one was about 90 MB).
- Note: this commit is titled "Added frequencyCounter function", but it only contains the `.vs/` removal; the frequency counter code itself is not in the repository.

---

**November 14, 2026 - Betero Tiikana**

I added the initial input file validation. I am also thinking of keeping `main()` simple and using helpers for the main logic.

Possible helper logics I found from the instructions:

- **“Count the frequencies of each character in the file.”** -> one helper could handle reading the file and keeping track of how many times each byte appears.
- **“Construct a Huffman Tree of the frequencies.”** -> one helper could take the frequency data and build the Huffman tree.
- **“Create unique prefix codes for each character by assigning 0's to left edges and 1's to right edges.”** -> one helper could walk through the tree and create the code for each character.

For input validation, I used `cerr` instead of `cout` for error messages to practice standard C++ convention. [Microsoft's C++ documentation](https://learn.microsoft.com/en-us/cpp/standard-library/cpp-program-startup-and-termination?view=msvc-170) identifies `cerr` as the standard error output stream.
I also opened the input with `ios::binary` because the restored file must match the original byte for byte. Binary mode prevents text-mode translation from changing the file contents before compression.

---

**November 23, 2026 - Thaddeus Mak**

I wrote `FORMAT.md`, our team agreement for splitting the work and for the `.zip301` format:

- **Part A** (me): `buildCodes()` in `huffman.h` / `huffman.cpp`, which turns the text into one Huffman code per byte.
- **Part B** (Betero): the compressor, which calls `buildCodes()` and writes the `.zip301` file.
- **Part C** (Joshua): the decompressor, which rebuilds the codes from the file header.
- The shared function signature, the file layout, edge cases (empty file, one unique character), and rules such as "open every file in binary mode".

(On December 1 I rewrote `FORMAT.md` to match the real format used by Draper's reference programs; see that entry.)

---

**November 30, 2026 - Betero Tiikana**

Compressor Flow

The compressor gets the input file, reads it in binary mode, gets the Huffman codes, counts the encoded bits, creates the .zip301 file, writes the header, and packs the Huffman bits into bytes. Files include:
- compressor.h
- compressor.cpp
  - Compressor-side code is complete but waiting for Part A to run the full compression.
  - Some code is commented out while waiting for Part A.
    - #include "huffman.h"
    - Expected function buildCodes() from Part A.
    - The codes variable will store the Huffman code for each possible byte value.


Below are the main concepts I implemented:

Command-line arguments (argc, argv)
    - Obvious requirement
    - I used helper functions to split tasks for this.

Helper functions
    - They are a deliberate choice.
    - Used to split the compressor into smaller jobs and keep main() simple.
    - https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#S-functions

Boolean helper functions
    - Used bool for helpers like opening, reading, and writing files because they only need to tell main() if the task succeeded or failed.
    - https://en.cppreference.com/w/cpp/language/types

Header file (compressor.h)
    - Declares the helper functions separately from their code.
    - I decided on this only so I can freely relocate the helper functions in whatever order I want.
    - https://en.cppreference.com/w/cpp/language/declarations

std:: in header files
    - Used std:: in compressor.h because "using namespace std;" inside a header can affect every file that includes it.
    - https://google.github.io/styleguide/cppguide.html#Namespaces

Reference (&)
    - Work with the original object instead of making a copy.
    - https://www.youtube.com/watch?v=sxHng1iufQE
    - https://en.cppreference.com/w/cpp/language/reference

Const reference (const &)
    - Use the original object without copying or changing it.
    - https://www.youtube.com/watch?v=aP_VwBrPrJw
    - https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-in

Return values
    - Send results back to the caller so they can be stored in variables.
    - Learned this in python.
    - Practice passing values in C++
    - https://www.youtube.com/watch?v=IYw4amRS5Z8
    - https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rf-out

Binary mode (ios::binary)
    - Read and write the exact file bytes, literally everything on file, even the "\n".
    - https://www.youtube.com/watch?v=fCvJ9Rsfy6c
    - https://en.cppreference.com/w/cpp/io/ios_base/openmode

seekg() / tellg()
    - Move through the file and get its size.
    - https://www.youtube.com/watch?v=CuRYnhzk8RE
    - https://en.cppreference.com/w/cpp/io/basic_istream/seekg
    - https://en.cppreference.com/w/cpp/io/basic_istream/tellg

resize()
    - Make enough space for the file before reading it.
    - https://en.cppreference.com/w/cpp/string/basic_string/resize

static_cast
    - Clearly convert one type into another when needed.
    - https://en.cppreference.com/w/cpp/language/static_cast

size_t
    - Used for sizes and indexes.
    - https://en.cppreference.com/w/cpp/types/size_t

string::npos
    - Means a character or position was not found.
    - https://en.cppreference.com/w/cpp/string/basic_string/npos

substr()
    - Used to remove the old file extension before adding .zip301.
    - https://en.cppreference.com/w/cpp/string/basic_string/substr

vector<string>
    - Stores the Huffman code for each byte.
    - https://en.cppreference.com/w/cpp/container/vector

unsigned char
    - Treats each byte as a value from 0–255.
    - https://en.cppreference.com/w/cpp/language/types

Range-based for loop
    - Goes through every byte or Huffman bit.
    - https://en.cppreference.com/w/cpp/language/range-for

unsigned long long
    - Stores the total number of encoded bits for large files. 
    - "unsigned" for allowing 0 and positive numbers. 
    - "long long" gives enough space to be at least 64 bits.
    - https://www.youtube.com/watch?v=wOM3FyZbSCk
    - https://en.cppreference.com/w/cpp/language/types

Bit shift (<<=)
    - Moves current bits left to make room for the next bit.
    - https://en.cppreference.com/w/cpp/language/operator_arithmetic#Bitwise_logic_operators

Bitwise OR (|=)
    - Adds a 1 bit when needed.
    - https://en.cppreference.com/w/cpp/language/operator_arithmetic#Bitwise_logic_operators

Byte packing
    - Combines 8 Huffman bits into 1 byte.

output.put()
    - Writes one packed byte to the .zip301 file.
    - https://en.cppreference.com/w/cpp/io/basic_ostream/put

Zero padding
    - Fills the rest of the last byte with 0s if it has fewer than 8 bits.

---

**November 30, 2026 - Thaddeus Mak**

Part A: Huffman tree and codes

I added `huffman.h` and `huffman.cpp` with `buildCodes(text)`, which returns the Huffman code (a string of 0s and 1s) for every byte value 0-255:

1. Count how often each byte appears.
2. Make one leaf node per byte that appears and put it in a min-heap.
3. Repeatedly take the two least frequent nodes and join them under a new parent node.
4. Walk the finished tree: going left adds `0`, going right adds `1`; at a leaf, the path is that byte's code.

Edge cases: an empty file gets no codes, and a file with only one distinct character gives that character the code `0`.

Below are the main concepts I used:

priority_queue (min-heap)
    - Always gives back the node with the smallest frequency.
    - priority_queue is a max-heap by default, so I wrote a comparison struct (ByFreq) that flips the order.
    - https://en.cppreference.com/w/cpp/container/priority_queue

Tree nodes stored in a vector ("node pool")
    - Children are stored as index numbers into a vector instead of pointers, so there is no new/delete.
    - https://en.cppreference.com/w/cpp/container/vector

Recursion
    - assignCodes() calls itself for the left and right child to build every code.
    - https://en.cppreference.com/w/cpp/language/functions

Unnamed namespace
    - Keeps helper code (Node, ByFreq, assignCodes) private to huffman.cpp.
    - https://en.cppreference.com/w/cpp/language/namespace

Include guards (#ifndef / #define / #endif)
    - Stop huffman.h from being included twice in the same file.
    - https://en.cppreference.com/w/cpp/preprocessor/conditional

Huffman coding
    - https://en.wikipedia.org/wiki/Huffman_coding

---

**December 1, 2026 - Joshua**

*(Written by Thaddeus from Joshua's Git commits.)*

Joshua added the first version of the decompressor (Part C): `Decompressor.cpp` and `Decompressor.h`.

- Takes the `.zip301` file name from the command line and opens it in binary mode.
- Reads the header lines (`<code> <character>`) until the `*****` line, turning the words `space` and `newline` back into real characters.
- Stores the codes in an `unordered_map<string, char>` (code -> character).
- Reads the bit count, then turns every remaining byte into 8 text bits with `bitset<8>`.
- Cuts off the padding bits using the bit count.
- Decodes by adding one bit at a time to the current code and checking the map; on a match, outputs the character and starts a new code.
- Writes the result to `name2.txt` in binary mode.
- Also added `.gitignore` so Git stops tracking Visual Studio's `.vs/` folder.

Main concepts:

unordered_map (hash map)
    - Looks up the character for a code string.
    - https://en.cppreference.com/w/cpp/container/unordered_map

bitset
    - Converts a byte into a string of 8 '0'/'1' characters.
    - https://en.cppreference.com/w/cpp/utility/bitset

Reading with >>
    - Reads the header one word at a time.
    - https://en.cppreference.com/w/cpp/io/basic_istream/operator_gtgt

---

**December 1, 2026 - Betero Tiikana**

I made some changes and added a few things, including:

- Fixed `Decompressor.cpp` restoring tabs (`09`) as `t` (`74`).
- Added proper carriage return (`\r`) handling.
- Fixed binary reading to prevent compressed bytes from being skipped.
- Improved bit-count validation, header checking, and error handling.
- Added an optional output path for decompressed files.
- Updated the decompressor's success message.
- Updated PowerShell commands to save our compressed files in `draperszip-vs-ourzip` and `huffman/decompress-zip`.
- Updated decompression to save our restored `2.txt` files in `original-vs-our-2.txt`.
- Added overwrite protection to prevent duplicate filenames.
- Created `huffman/decompress-drapers` to test Professor Draper's ZIP301 files separately.
- Created `original-vs-drapers-2.txt` to store restored files from Draper's ZIP301 files.
- Added `huffman/a-note.md` explaining compilation and executable locations.
- Compared our compressed ZIP301 files with Professor Draper's files in `draperszip-vs-ourzip`.
- Tested decompression before and after the code changes.
- Verified that all 12 files passed byte-for-byte comparisons using our compressed files.
- Verified that all 12 files passed when decompressing Professor Draper's files.
- Created a PDF documenting compression and decompression test results.

---

**December 1, 2026 - Thaddeus Mak**

I made these changes with **Claude Code** (Anthropic's AI coding assistant). It is cited in `WRITEUP.md`.

Build setup
- Split the solution into two projects so Visual Studio can build both programs (a program can only have one `main()`):
  - `Zip301.vcxproj` builds `compressor.cpp` + `huffman.cpp` into `Zip301.exe`.
  - `Unzip301.vcxproj` builds `Decompressor.cpp` into `Unzip301.exe`.
- Made **Release** the only configuration, so the grader can't accidentally time a slow Debug build.
- The compressor now writes `name.zip301` (as the assignment requires) instead of `name-test.zip301`.
- Added Visual Studio build folders (`x64/`, `Release/`, `Debug/`) to `.gitignore`.

Compatibility fixes (found by testing with Draper's `ZIP301.exe` / `UNZIP301.exe`)
- Draper's programs read files as UTF-8 text, so a character like `é` (2 bytes) is one header line. Our compressor now does the same when a file has bytes above 127, and our decompressor accepts header characters longer than one byte.
- Draper's `ZIP301.exe` ends header lines with `\r\n`; our decompressor now accepts both `\n` and `\r\n`.
- For a file with only one distinct character, Draper writes an empty code; our decompressor now accepts that too.

Speed (`biglog.txt`, 55 MB): zip 1,119 ms -> about 142 ms, unzip 2,471 ms -> about 180 ms (Draper's: 4,039 ms / 9,235 ms).
- Compressor: counts the file once, stores each code as a number plus a length instead of a string, encodes two characters per step with a 65,536-entry pair table, and collects bits in a 64-bit number written 8 bytes at a time.
- Decompressor: reads the whole file at once and decodes with a 4,096-row lookup table on the next 12 bits. Each row can hold several whole characters, so one lookup often outputs 2 or more characters. Codes longer than 12 bits finish with a short tree walk.
- Both programs read input with one Windows `ReadFile` call (new shared file `fileio.h`), which measured about twice as fast as `ifstream` on big files.
- Generalized `buildCodes()` into `buildCodesFromCounts()` so it works for any number of symbols (needed for UTF-8 characters).

Testing
- Wrote a test script that checks every rubric direction byte for byte: our zip -> our unzip (23 files: the 12 samples plus edge cases such as an empty file, `aaaa`, tabs and `\r\n`, accented letters, Chinese, emoji, random bytes, and a file with codes longer than 32 bits), Draper's `.zip301` files -> our unzip, and our `.zip301` files -> Draper's unzip. All 58 checks pass.
- Found that Git's `core.autocrlf` setting changes `\n` to `\r\n` in the sample `.txt` files on checkout, so they no longer match the files Draper compressed. Tests use the original versions stored in Git.

Docs and submission
- Rewrote `FORMAT.md` to describe the real format, checked against Draper's programs.
- Wrote `WRITEUP.md` (build steps, design, test results, timings, citations).
- Added this log entry and the entries for Joshua's commits.
- Created the Canvas zip `ZIP301-Mak-Tiikana-Joshua.zip` (source, project files, and docs only).

Main concepts:

Lookup tables
    - Work out answers ahead of time and store them in an array, so the main loop only does one array access instead of many steps.

Bit manipulation with a 64-bit accumulator
    - Shifts (<<, >>) and OR (|) move many bits at once instead of one at a time.
    - https://en.cppreference.com/w/cpp/language/operator_arithmetic

std::string_view
    - A read-only "window" onto text that is already in memory, so it doesn't have to be copied.
    - https://en.cppreference.com/w/cpp/string/basic_string_view

std::unique_ptr
    - Owns a memory buffer and frees it automatically.
    - https://en.cppreference.com/w/cpp/memory/unique_ptr

Templates
    - decode<true> / decode<false> make two versions of one function, each specialized for its case.
    - https://en.cppreference.com/w/cpp/language/templates

UTF-8
    - How characters outside English are stored as 2-4 bytes, and which byte sequences are valid.
    - https://www.rfc-editor.org/rfc/rfc3629

Windows ReadFile
    - Reads a file straight into our buffer.
    - https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-readfile

Git line endings (core.autocrlf)
    - https://git-scm.com/book/en/v2/Customizing-Git-Git-Configuration

---

**Date - Name**

Add the next log below this line.
