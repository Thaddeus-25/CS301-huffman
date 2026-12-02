#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <unordered_map>
#include "compressor.h"
#include "fileio.h"
#include "huffman.h"

using namespace std;

/* Command-line handling */
// Gets the input file name.
string handleCommandLine(int argc, char* argv[]) {
    if (!validateInputArguments(argc)) {
        return "";
    }

    return argv[1];
}

// Checks if a file name was given.
bool validateInputArguments(int argc) {
    if (argc < 2) {
        cerr << "Missing input file." << endl;
        return false;
    }

    return true;
}


/* Input file handling */
// The input file is read with readWholeFile() from fileio.h (binary mode,
// whole file at once).


/* Output file handling */
// Creates the .zip301 file name.
string makeOutputFilename(const string& inputFilename) {
    size_t dotPosition = inputFilename.find_last_of('.');
    size_t slashPosition = inputFilename.find_last_of("/\\");

    // Make sure the dot belongs to the file name.
    if (dotPosition != string::npos &&
        (slashPosition == string::npos || dotPosition > slashPosition)) {
        return inputFilename.substr(0, dotPosition) + ".zip301";
    }

    return inputFilename + ".zip301";
}

// Opens the output file in binary mode.
bool openOutputFile(const string& filename, ofstream& output) {
    output.open(filename, ios::out | ios::binary);

    if (!output) {
        cerr << "Cannot create output file." << endl;
        return false;
    }

    return true;
}


/* Counting */
// Counts how many times each byte value (0-255) appears in the text.
void countByteFrequencies(string_view text, vector<unsigned long long>& counts) {
    // Speed trick: four separate tally tables. When the same letter shows up
    // several times in a row, the CPU can update four different counters at
    // once instead of waiting on a single counter. They are added up at the end.
    vector<unsigned long long> t0(256, 0), t1(256, 0), t2(256, 0), t3(256, 0);

    const unsigned char* p = reinterpret_cast<const unsigned char*>(text.data());
    size_t n = text.size();
    size_t i = 0;

    for (; i + 4 <= n; i += 4) {
        t0[p[i]]++;
        t1[p[i + 1]]++;
        t2[p[i + 2]]++;
        t3[p[i + 3]]++;
    }
    for (; i < n; i++) {
        t0[p[i]]++;
    }

    counts.assign(256, 0);
    for (int c = 0; c < 256; c++) {
        counts[c] = t0[c] + t1[c] + t2[c] + t3[c];
    }
}


/* UTF-8 support */
// The reference ZIP301 program reads files as UTF-8 text, so a character like
// "é" (bytes C3 A9) is ONE entry in its header. To stay compatible we do the
// same. Returns how many bytes the character starting at p[i] uses (2-4), or
// 1 if it is plain ASCII or not valid UTF-8 (then it is kept as a single byte).
static size_t utf8CharLength(const unsigned char* p, size_t i, size_t n) {
    unsigned char lead = p[i];
    size_t length;
    unsigned char low = 0x80, high = 0xBF;  // allowed range for the 2nd byte

    if (lead < 0x80) {
        return 1;
    }
    else if (lead >= 0xC2 && lead <= 0xDF) {
        length = 2;
    }
    else if (lead >= 0xE0 && lead <= 0xEF) {
        length = 3;
        if (lead == 0xE0) low = 0xA0;   // reject "overlong" encodings
        if (lead == 0xED) high = 0x9F;  // reject UTF-16 surrogate halves
    }
    else if (lead >= 0xF0 && lead <= 0xF4) {
        length = 4;
        if (lead == 0xF0) low = 0x90;
        if (lead == 0xF4) high = 0x8F;  // stay below U+10FFFF
    }
    else {
        return 1;
    }

    if (i + length > n || p[i + 1] < low || p[i + 1] > high) {
        return 1;
    }
    for (size_t k = 2; k < length; k++) {
        if (p[i + k] < 0x80 || p[i + k] > 0xBF) {
            return 1;
        }
    }

    return length;
}

// Decides what the symbols of the file are and counts them.
// Plain ASCII files (the normal case) use one symbol per byte, which is fast.
// Files with bytes above 127 are split into whole UTF-8 characters instead.
SymbolTable buildSymbolTable(string_view text) {
    SymbolTable table;
    countByteFrequencies(text, table.counts);

    // Symbols 0-255 are always the single bytes 0-255.
    table.symbols.resize(256);
    for (int c = 0; c < 256; c++) {
        table.symbols[c] = string(1, static_cast<char>(c));
    }

    bool hasNonAscii = false;
    for (int c = 128; c < 256; c++) {
        if (table.counts[c] > 0) {
            hasNonAscii = true;
            break;
        }
    }

    if (!hasNonAscii) {
        return table;  // byte mode
    }

    // UTF-8 mode: recount, treating each multi-byte character as one symbol.
    table.byteMode = false;
    table.counts.assign(256, 0);
    table.sequence.reserve(text.size());

    // Maps the bytes of a multi-byte character (packed into a number) to its
    // symbol number, which starts at 256.
    unordered_map<uint32_t, uint32_t> multiByteIds;

    const unsigned char* p = reinterpret_cast<const unsigned char*>(text.data());
    size_t n = text.size();

    for (size_t i = 0; i < n; ) {
        size_t length = utf8CharLength(p, i, n);
        uint32_t id;

        if (length == 1) {
            id = p[i];
        }
        else {
            uint32_t key = 0;
            for (size_t k = 0; k < length; k++) {
                key = (key << 8) | p[i + k];
            }

            auto found = multiByteIds.find(key);
            if (found != multiByteIds.end()) {
                id = found->second;
            }
            else {
                id = static_cast<uint32_t>(table.symbols.size());
                multiByteIds[key] = id;
                table.symbols.push_back(string(text.substr(i, length)));
                table.counts.push_back(0);
            }
        }

        table.counts[id]++;
        table.sequence.push_back(id);
        i += length;
    }

    return table;
}


/* Encoding information */
// Turns each code string like "0110" into a number (6) plus a length (4),
// which is much faster to work with than a string.
bool packCodes(const vector<string>& codes, vector<PackedCode>& packed) {
    packed.assign(codes.size(), PackedCode{ 0, 0 });

    for (size_t i = 0; i < codes.size(); i++) {
        if (codes[i].size() > 64) {
            // Would need a file far bigger than any computer can hold.
            cerr << "Huffman code is too long." << endl;
            return false;
        }

        uint64_t bits = 0;
        for (char bit : codes[i]) {
            bits = (bits << 1) | (bit == '1' ? 1u : 0u);
        }

        packed[i].bits = bits;
        packed[i].length = static_cast<int>(codes[i].size());
    }

    return true;
}

// Counts how many Huffman bits will be written.
// Symbol i appears counts[i] times and costs codes[i].size() bits each,
// so we don't need to loop over the whole file again.
unsigned long long calculateBitCount(
    const vector<unsigned long long>& counts,
    const vector<string>& codes) {

    unsigned long long totalBits = 0;

    for (size_t i = 0; i < counts.size(); i++) {
        totalBits += counts[i] * codes[i].size();
    }

    return totalBits;
}


/* ZIP301 header */
// Writes the Huffman codes and bit count.
bool writeHeader(
    ofstream& output,
    const SymbolTable& table,
    const vector<string>& codes,
    unsigned long long totalBits) {

    // Build the whole header in memory, then write it in one go.
    string header;

    for (size_t i = 0; i < codes.size(); i++) {
        // Skip symbols that do not have a code.
        if (codes[i].empty()) {
            continue;
        }

        const string& symbol = table.symbols[i];

        header += codes[i];
        header += ' ';

        // Write names for special whitespace characters.
        if (symbol == " ") {
            header += "space";
        }
        else if (symbol == "\n") {
            header += "newline";
        }
        else if (symbol == "\r") {
            header += "return";
        }
        else if (symbol == "\t") {
            header += "tab";
        }
        else {
            header += symbol;
        }

        header += '\n';
    }

    header += "*****\n";
    header += to_string(totalBits);
    header += '\n';

    output.write(header.data(), static_cast<streamsize>(header.size()));

    if (!output) {
        cerr << "Error writing ZIP301 header." << endl;
        return false;
    }

    return true;
}


/* Binary encoding */
// Writes a 64-bit number as 8 bytes, highest byte first ("big-endian").
static inline void store64BigEndian(unsigned char* p, uint64_t value) {
#if defined(_MSC_VER)
    value = _byteswap_uint64(value);   // Windows PCs store numbers lowest byte first
#else
    value = __builtin_bswap64(value);
#endif
    memcpy(p, &value, 8);
}

// Collects code bits and writes them into a byte array, first bit = highest
// bit of the first byte. Instead of handling one bit at a time, it keeps the
// bits that don't fill a whole byte yet at the TOP of a 64-bit number
// ("accumulator"). Each put() adds the new code right below them, stores all
// 8 bytes, and then moves ahead only by the bytes that are complete.
class BitWriter {
public:
    explicit BitWriter(unsigned char* out) : out_(out) {}

    void put(uint64_t bits, int length) {
        if (length > 56) {
            // Practically never happens: split very long codes in two.
            put(bits >> 32, length - 32);
            bits &= 0xFFFFFFFFu;
            length = 32;
        }

        count_ += length;
        acc_ |= bits << (64 - count_);
        store64BigEndian(out_ + pos_, acc_);
        pos_ += count_ >> 3;          // whole bytes finished
        acc_ <<= (count_ & ~7);       // drop them from the accumulator
        count_ &= 7;                  // 0-7 bits are still waiting
    }

    // The last partial byte was already stored (padded with 0s) by put().
    // Returns the total number of bytes used.
    size_t finish() const {
        return pos_ + (count_ > 0 ? 1 : 0);
    }

private:
    unsigned char* out_;
    size_t pos_ = 0;
    uint64_t acc_ = 0;
    int count_ = 0;   // how many bits at the top of acc_ are waiting (0-7)
};

// Packs Huffman bits into bytes and writes them after the header.
bool writeEncodedData(
    ofstream& output,
    string_view text,
    const SymbolTable& table,
    const vector<PackedCode>& packed,
    unsigned long long totalBits) {

    size_t byteCount = static_cast<size_t>((totalBits + 7) / 8);

    // +8 spare bytes because BitWriter always stores 8 bytes at a time.
    // (new[] without "()" skips zero-filling memory we overwrite anyway.)
    unique_ptr<unsigned char[]> buffer(new unsigned char[byteCount + 8]);
    BitWriter writer(buffer.get());

    int longestCode = 0;
    for (const PackedCode& code : packed) {
        if (code.length > longestCode) {
            longestCode = code.length;
        }
    }

    const unsigned char* p = reinterpret_cast<const unsigned char*>(text.data());
    size_t n = text.size();

    if (table.byteMode && longestCode <= 28) {
        // FAST PATH: encode TWO characters per step. pairs[(a << 8) | b]
        // holds the codes of a and b joined together, so one lookup and one
        // put() handle two characters. Each entry packs the bits and the
        // length into one number: (bits << 8) | length. Two codes of at most
        // 28 bits each fit in the 56 bits available.
        vector<uint64_t> pairs(65536);
        for (int a = 0; a < 256; a++) {
            for (int b = 0; b < 256; b++) {
                uint64_t bits = (packed[a].bits << packed[b].length) | packed[b].bits;
                int length = packed[a].length + packed[b].length;
                pairs[(a << 8) | b] = (bits << 8) | static_cast<uint64_t>(length);
            }
        }

        size_t i = 0;
        for (; i + 2 <= n; i += 2) {
            uint64_t entry = pairs[(p[i] << 8) | p[i + 1]];
            writer.put(entry >> 8, static_cast<int>(entry & 0xFF));
        }
        if (i < n) {
            writer.put(packed[p[i]].bits, packed[p[i]].length);   // odd last byte
        }
    }
    else if (table.byteMode) {
        for (size_t i = 0; i < n; i++) {
            writer.put(packed[p[i]].bits, packed[p[i]].length);
        }
    }
    else {
        for (uint32_t id : table.sequence) {
            writer.put(packed[id].bits, packed[id].length);
        }
    }

    size_t written = writer.finish();

    output.write(reinterpret_cast<const char*>(buffer.get()),
        static_cast<streamsize>(written));

    if (!output) {
        cerr << "Error writing encoded data." << endl;
        return false;
    }

    return true;
}


/* Compressor flow */
//main function
int main(int argc, char* argv[]) {
    string inputFilename = handleCommandLine(argc, argv);

    if (inputFilename.empty()) {
        return 1;
    }

    // Read the whole input file into memory (binary mode).
    unique_ptr<char[]> fileData;
    size_t fileSize = 0;

    if (!readWholeFile(inputFilename, fileData, fileSize, 0)) {
        return 1;
    }

    // string_view = a read-only "window" onto the bytes we just read,
    // so the text is never copied.
    string_view text(fileData.get(), fileSize);

    // Decide on the symbols (bytes or UTF-8 characters) and count them.
    SymbolTable table = buildSymbolTable(text);

    // Gets the Huffman codes.
    vector<string> codes = buildCodesFromCounts(table.counts);

    vector<PackedCode> packed;

    if (!packCodes(codes, packed)) {
        return 1;
    }

    unsigned long long totalBits =
        calculateBitCount(table.counts, codes);

    string outputFilename =
        makeOutputFilename(inputFilename);

    ofstream output;

    if (!openOutputFile(outputFilename, output)) {
        return 1;
    }

    if (!writeHeader(output, table, codes, totalBits)) {
        return 1;
    }

    if (!writeEncodedData(output, text, table, packed, totalBits)) {
        return 1;
    }

    // Make sure the output file finishes writing successfully.
    output.close();

    if (!output) {
        cerr << "Error closing output file." << endl;
        return 1;
    }

    cout << outputFilename << " has been created successfully!" << endl;

    return 0;
}
