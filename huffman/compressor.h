#pragma once

#include <cstdint>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

// One Huffman code stored as a number instead of a string of '0'/'1' chars.
// Example: the code "0110" is stored as bits = 6 (binary 110), length = 4.
struct PackedCode {
    std::uint64_t bits;
    int length;
};

// The "alphabet" of the file. Usually each symbol is one byte, but when the
// file contains non-English characters (UTF-8), a symbol can be a whole
// character like "é" (2 bytes) so the header matches the reference program.
struct SymbolTable {
    std::vector<std::string> symbols;           // symbols[i] = the bytes of symbol i
    std::vector<unsigned long long> counts;     // counts[i]  = how often symbol i appears
    std::vector<std::uint32_t> sequence;        // UTF-8 mode only: the text as symbol numbers
    bool byteMode = true;                       // true = one symbol per byte
};

bool validateInputArguments(int argc);

std::string handleCommandLine(
    int argc,
    char* argv[]
);

std::string makeOutputFilename(
    const std::string& inputFilename
);

bool openOutputFile(
    const std::string& filename,
    std::ofstream& output
);

void countByteFrequencies(
    std::string_view text,
    std::vector<unsigned long long>& counts
);

SymbolTable buildSymbolTable(
    std::string_view text
);

bool packCodes(
    const std::vector<std::string>& codes,
    std::vector<PackedCode>& packed
);

unsigned long long calculateBitCount(
    const std::vector<unsigned long long>& counts,
    const std::vector<std::string>& codes
);

bool writeHeader(
    std::ofstream& output,
    const SymbolTable& table,
    const std::vector<std::string>& codes,
    unsigned long long totalBits
);

bool writeEncodedData(
    std::ofstream& output,
    std::string_view text,
    const SymbolTable& table,
    const std::vector<PackedCode>& packed,
    unsigned long long totalBits
);
