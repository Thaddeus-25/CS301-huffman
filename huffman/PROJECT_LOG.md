# CS 301 Final Project Log

**November 14, 2026 - Betero Tiikana**

I added the initial input file validation. I am also thinking of keeping `main()` simple and using helpers for the main logic.

Possible helper logics I found from the instructions:

- **“Count the frequencies of each character in the file.”** -> one helper could handle reading the file and keeping track of how many times each byte appears.
- **“Construct a Huffman Tree of the frequencies.”** -> one helper could take the frequency data and build the Huffman tree.
- **“Create unique prefix codes for each character by assigning 0's to left edges and 1's to right edges.”** -> one helper could walk through the tree and create the code for each character.

For input validation, I used `cerr` instead of `cout` for error messages to practice standard C++ convention. [Microsoft's C++ documentation](https://learn.microsoft.com/en-us/cpp/standard-library/cpp-program-startup-and-termination?view=msvc-170) identifies `cerr` as the standard error output stream.
I also opened the input with `ios::binary` because the restored file must match the original byte for byte. Binary mode prevents text-mode translation from changing the file contents before compression.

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

**Date - Name**

Add the next log below this line.
