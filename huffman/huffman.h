// huffman.h
#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <string>
#include <vector>

// Index with (unsigned char). codes[c] is the bit string for byte c,
// e.g. "0110". An empty string means c never appears in the text.
//
// Special cases (see FORMAT.md):
//   - empty text           -> all 256 codes are empty
//   - one unique character -> that character gets the code "0"
std::vector<std::string> buildCodes(const std::string& text);

// General version used by the compressor. counts[i] is how many times
// symbol number i appears (a "symbol" can be one byte, or one whole UTF-8
// character such as "é"). Returns one code per symbol; symbols with a
// count of 0 get an empty code. Same special cases as buildCodes.
std::vector<std::string> buildCodesFromCounts(const std::vector<unsigned long long>& counts);

#endif  // HUFFMAN_H
