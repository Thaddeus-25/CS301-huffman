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

#endif  // HUFFMAN_H
