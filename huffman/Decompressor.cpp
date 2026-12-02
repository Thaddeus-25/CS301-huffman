#include "Decompressor.h"
#include "fileio.h"
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using namespace std;

/*
 * How the fast decoder works (big picture):
 *
 * 1. Read the whole .zip301 file into memory with ONE read call.
 * 2. Read the header lines ("<code> <character>") and rebuild the Huffman
 *    tree from them: '0' = go left, '1' = go right, a leaf = a character.
 * 3. Build a lookup table with 2^12 = 4096 rows. Row number r answers the
 *    question "if the next 12 bits are r, which character comes next and how
 *    many bits long is its code?" That lets us decode a whole character with
 *    one array lookup instead of walking the tree one bit at a time.
 * 4. Codes longer than 12 bits (rare characters) use the table for the first
 *    12 bits and then finish by walking the tree.
 */

// How many bits the lookup table looks at in one step.
const int TABLE_BITS = 12;

// One node of the rebuilt Huffman tree. Children are indices into a vector.
struct TreeNode {
    int child[2];   // child[0] = left ('0'), child[1] = right ('1'), -1 = none
    int symbol;     // index into the symbol list if this is a leaf, else -1
};

// One row of the lookup table.
struct TableEntry {
    uint32_t value;   // LEAF: the symbol (or the byte itself); NODE: tree node index
    uint8_t length;   // LEAF: code length in bits; NODE: TABLE_BITS
    uint8_t kind;     // one of the three kinds below
};

const uint8_t KIND_INVALID = 0;   // these bits don't match any code
const uint8_t KIND_LEAF = 1;      // a whole code fits in the 12 bits
const uint8_t KIND_NODE = 2;      // the code is longer; keep walking the tree

// A second table used when every symbol is one byte (normal English text).
// Codes are usually only ~5 bits long, so the next 12 bits often hold 2 or
// more whole characters. Each row stores ALL the characters that fit, so one
// lookup can produce several characters at once.
struct MultiEntry {
    unsigned char bytes[4];   // up to 4 decoded characters
    uint8_t count;            // how many of them are valid (0 = use the slow path)
    uint8_t bits;             // total bits those characters use
    uint8_t unused[2];        // padding so each row is exactly 8 bytes
};


/* File reading */
// The whole file is read with readWholeFile() from fileio.h. We ask for 8
// extra zero bytes at the end so the decoder can always safely read 8 bytes
// at a time.


/* Header */
// Reads the prefix code lines, the ***** line, and the bit count.
// On success, dataStart is where the packed binary data begins.
bool readHeader(const unsigned char* file, size_t size,
    vector<string>& codes, vector<string>& symbols,
    unsigned long long& bitCount, size_t& dataStart)
{
    const char* text = reinterpret_cast<const char*>(file);
    size_t pos = 0;
    bool foundSeparator = false;

    while (pos < size)
    {
        const void* found = memchr(text + pos, '\n', size - pos);
        if (found == nullptr)
        {
            break;
        }

        size_t lineEnd = static_cast<const char*>(found) - text;
        string line(text + pos, lineEnd - pos);
        pos = lineEnd + 1;

        // The reference ZIP301.exe ends lines with Windows "\r\n", other
        // files use just "\n". Drop the '\r' so both work. (A real carriage
        // return character is always written as the word "return".)
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }

        // Indicates the end of the prefix code section.
        if (line == "*****")
        {
            foundSeparator = true;
            break;
        }

        // Each line is "<code> <character>". The code is only 0s and 1s,
        // so the first space always separates the two parts.
        // The code may be empty: for a file with only one distinct character
        // (like "aaaa"), the reference program writes " a" and 0 bits.
        size_t space = line.find(' ');
        if (space == string::npos || space + 1 >= line.size())
        {
            cerr << "Invalid prefix code header." << endl;
            return false;
        }

        string code = line.substr(0, space);
        string symbol = line.substr(space + 1);

        // Convert special keywords back into their actual characters.
        if (symbol == "space")
        {
            symbol = " ";
        }
        else if (symbol == "newline")
        {
            symbol = "\n";
        }
        else if (symbol == "return")
        {
            symbol = "\r";
        }
        else if (symbol == "tab")
        {
            symbol = "\t";
        }
        // Anything else is the character itself. It can be more than one
        // byte when it is a UTF-8 character such as "é".

        codes.push_back(code);
        symbols.push_back(symbol);
    }

    // Check that the ZIP301 separator exists.
    if (!foundSeparator)
    {
        cerr << "Missing ZIP301 separator." << endl;
        return false;
    }

    // Read the number of meaningful bits stored in the compressed data.
    // This is needed because the final byte may contain padding bits.
    bitCount = 0;
    size_t digits = 0;
    while (pos < size && file[pos] >= '0' && file[pos] <= '9')
    {
        bitCount = bitCount * 10 + (file[pos] - '0');
        pos++;
        digits++;
    }

    if (digits == 0)
    {
        cerr << "Invalid bit count." << endl;
        return false;
    }

    // Skip only the line ending after the bit count, so binary data that
    // happens to look like whitespace is never skipped.
    if (pos < size && file[pos] == '\r')
    {
        pos++;
    }
    if (pos >= size || file[pos] != '\n')
    {
        // A file with 0 bits may end right after the number.
        if (!(bitCount == 0 && pos >= size))
        {
            cerr << "Invalid header separator." << endl;
            return false;
        }
    }
    else
    {
        pos++;
    }

    dataStart = pos;
    return true;
}


/* Huffman tree */
// Rebuilds the Huffman tree from the code strings.
bool buildTree(const vector<string>& codes, vector<TreeNode>& tree)
{
    tree.assign(1, TreeNode{ { -1, -1 }, -1 });   // node 0 is the root

    for (size_t i = 0; i < codes.size(); i++)
    {
        int node = 0;

        for (char bit : codes[i])
        {
            if (bit != '0' && bit != '1')
            {
                cerr << "Invalid prefix code: " << codes[i] << endl;
                return false;
            }

            // A code can't continue past another character's code.
            if (tree[node].symbol != -1)
            {
                cerr << "Prefix codes conflict: " << codes[i] << endl;
                return false;
            }

            int direction = bit - '0';
            if (tree[node].child[direction] == -1)
            {
                tree[node].child[direction] = static_cast<int>(tree.size());
                tree.push_back(TreeNode{ { -1, -1 }, -1 });
            }
            node = tree[node].child[direction];
        }

        if (tree[node].symbol != -1 || tree[node].child[0] != -1 || tree[node].child[1] != -1)
        {
            cerr << "Prefix codes conflict: " << codes[i] << endl;
            return false;
        }

        tree[node].symbol = static_cast<int>(i);
    }

    return true;
}

// Fills the 4096-row lookup table by walking the tree once for every
// possible 12-bit pattern. leafValue[s] is what a LEAF row stores for symbol s.
void buildTable(const vector<TreeNode>& tree, const vector<uint32_t>& leafValue,
    vector<TableEntry>& table)
{
    table.assign(size_t(1) << TABLE_BITS, TableEntry{ 0, 0, KIND_INVALID });

    for (uint32_t pattern = 0; pattern < table.size(); pattern++)
    {
        int node = 0;

        for (int depth = 0; depth < TABLE_BITS; depth++)
        {
            int bit = (pattern >> (TABLE_BITS - 1 - depth)) & 1;
            node = tree[node].child[bit];

            if (node == -1)
            {
                break;   // stays KIND_INVALID
            }

            if (tree[node].symbol != -1)
            {
                table[pattern] = TableEntry{ leafValue[tree[node].symbol],
                    static_cast<uint8_t>(depth + 1), KIND_LEAF };
                break;
            }

            if (depth == TABLE_BITS - 1)
            {
                table[pattern] = TableEntry{ static_cast<uint32_t>(node),
                    static_cast<uint8_t>(TABLE_BITS), KIND_NODE };
            }
        }
    }
}


// Fills the multi-character table from the single-character table: starting
// from each 12-bit pattern, keep decoding characters while the whole next
// code still fits inside the 12 bits.
void buildMultiTable(const vector<TableEntry>& table, vector<MultiEntry>& multi)
{
    const uint32_t mask = (1u << TABLE_BITS) - 1;
    multi.assign(table.size(), MultiEntry{ { 0, 0, 0, 0 }, 0, 0, { 0, 0 } });

    for (uint32_t pattern = 0; pattern < table.size(); pattern++)
    {
        MultiEntry& row = multi[pattern];
        int used = 0;

        while (row.count < 4)
        {
            // Look at the bits after the ones already used (zeros fill the
            // end, so we only accept a code that fits in the real bits left).
            const TableEntry& next = table[(pattern << used) & mask];
            if (next.kind != KIND_LEAF || next.length > TABLE_BITS - used)
            {
                break;
            }
            row.bytes[row.count++] = static_cast<unsigned char>(next.value);
            used += next.length;
        }

        row.bits = static_cast<uint8_t>(used);
    }
}


/* Decoding */
// Reads 8 bytes starting at p as one 64-bit number, first byte = highest bits.
static inline uint64_t load64BigEndian(const unsigned char* p)
{
    uint64_t value;
    memcpy(&value, p, 8);
#if defined(_MSC_VER)
    return _byteswap_uint64(value);   // Windows PCs are little-endian
#else
    return __builtin_bswap64(value);
#endif
}

// Decodes bitCount bits from data into out. Returns the number of bytes
// written, or -1 if the data doesn't match the codes.
//
// SingleByte = true is the common case where every symbol is one byte, so a
// LEAF row stores the byte itself. "template" lets the compiler make two
// versions of this function, each without the if-check inside the loop.
template <bool SingleByte>
long long decode(const unsigned char* data, unsigned long long bitCount,
    const vector<TableEntry>& table, const vector<MultiEntry>& multi,
    const vector<TreeNode>& tree, const vector<string>& symbols, char* out)
{
    const TableEntry* rows = table.data();
    const MultiEntry* fast = multi.data();
    unsigned long long pos = 0;   // which bit we are on
    char* write = out;

    while (pos < bitCount)
    {
        // FAST PATH (one byte per character): one 8-byte read gives at least
        // 57 usable bits, enough for three 12-bit lookups. Each lookup can
        // output several characters. It only runs while 36+ real bits remain,
        // so it never mistakes the zero padding at the end for data.
        if (SingleByte && pos + 3 * TABLE_BITS <= bitCount)
        {
            uint64_t bits64 = load64BigEndian(data + (pos >> 3)) << (pos & 7);
            MultiEntry row = fast[bits64 >> (64 - TABLE_BITS)];

            if (row.count != 0)
            {
                // Always copy 4 bytes (fast), but only move ahead by "count".
                memcpy(write, row.bytes, 4);
                write += row.count;
                pos += row.bits;
                bits64 <<= row.bits;

                row = fast[bits64 >> (64 - TABLE_BITS)];
                if (row.count == 0)
                {
                    continue;
                }
                memcpy(write, row.bytes, 4);
                write += row.count;
                pos += row.bits;
                bits64 <<= row.bits;

                row = fast[bits64 >> (64 - TABLE_BITS)];
                if (row.count == 0)
                {
                    continue;
                }
                memcpy(write, row.bytes, 4);
                write += row.count;
                pos += row.bits;
                continue;
            }
            // row.count == 0: a long code starts here; fall through to the
            // one-character-at-a-time code below.
        }

        // ONE CHARACTER AT A TIME (long codes, UTF-8 files, and the last
        // few bits). Grab the next 64 bits starting at bit "pos", keep the top 12.
        uint64_t window = load64BigEndian(data + (pos >> 3)) << (pos & 7);
        const TableEntry entry = rows[window >> (64 - TABLE_BITS)];

        uint32_t symbolValue;

        if (entry.kind == KIND_LEAF)
        {
            symbolValue = entry.value;
            pos += entry.length;
        }
        else if (entry.kind == KIND_NODE)
        {
            // Long code: continue walking the tree one bit at a time.
            int node = static_cast<int>(entry.value);
            unsigned long long bitPos = pos + TABLE_BITS;

            while (tree[node].symbol == -1)
            {
                if (bitPos >= bitCount)
                {
                    return -1;
                }
                int bit = (data[bitPos >> 3] >> (7 - (bitPos & 7))) & 1;
                node = tree[node].child[bit];
                if (node == -1)
                {
                    return -1;
                }
                bitPos++;
            }

            symbolValue = SingleByte
                ? static_cast<unsigned char>(symbols[tree[node].symbol][0])
                : static_cast<uint32_t>(tree[node].symbol);
            pos = bitPos;
        }
        else
        {
            return -1;
        }

        if (SingleByte)
        {
            *write++ = static_cast<char>(symbolValue);
        }
        else
        {
            const string& s = symbols[symbolValue];
            memcpy(write, s.data(), s.size());
            write += s.size();
        }
    }

    // The last code must end exactly on the last real bit.
    if (pos != bitCount)
    {
        return -1;
    }

    return write - out;
}


int main(int argc, char* argv[])
{
    // Allow an optional output file location.
    if (argc != 2 && argc != 3)
    {
        cerr << "Usage: " << argv[0] << " <file.zip301> [output.txt]" << endl;
        return 1;
    }

    // Store the input filename provided by the user.
    string inputFileName = argv[1];

    unique_ptr<char[]> fileData;
    size_t fileSize = 0;

    if (!readWholeFile(inputFileName, fileData, fileSize, 8))
    {
        return 1;
    }

    // Work with the bytes as unsigned values (0-255).
    const unsigned char* file = reinterpret_cast<const unsigned char*>(fileData.get());

    vector<string> codes;
    vector<string> symbols;
    unsigned long long bitCount = 0;
    size_t dataStart = 0;

    if (!readHeader(file, fileSize, codes, symbols, bitCount, dataStart))
    {
        return 1;
    }

    // Check for missing bits.
    unsigned long long dataBits = static_cast<unsigned long long>(fileSize - dataStart) * 8;
    if (bitCount > dataBits)
    {
        cerr << "Compressed data is incomplete." << endl;
        return 1;
    }

    vector<TreeNode> tree;
    if (!buildTree(codes, tree))
    {
        return 1;
    }

    // Is every symbol a single byte? (Always true for plain English text.)
    bool singleByte = true;
    size_t longestSymbol = 1;
    size_t shortestCode = 64;
    for (size_t i = 0; i < symbols.size(); i++)
    {
        if (symbols[i].size() != 1)
        {
            singleByte = false;
        }
        if (symbols[i].size() > longestSymbol)
        {
            longestSymbol = symbols[i].size();
        }
        if (codes[i].size() < shortestCode)
        {
            shortestCode = codes[i].size();
        }
    }

    vector<uint32_t> leafValue(symbols.size());
    for (size_t i = 0; i < symbols.size(); i++)
    {
        leafValue[i] = singleByte
            ? static_cast<unsigned char>(symbols[i][0])
            : static_cast<uint32_t>(i);
    }

    vector<TableEntry> table;
    buildTable(tree, leafValue, table);

    vector<MultiEntry> multi;
    if (singleByte)
    {
        buildMultiTable(table, multi);
    }

    // An empty code can't be decoded from bits; avoid dividing by zero below.
    if (shortestCode == 0)
    {
        shortestCode = 1;
    }

    // The output can't be longer than (number of codes that fit) x (longest
    // symbol), so this buffer is always big enough. +8 spare bytes because
    // the fast path always copies 4 bytes at a time.
    size_t maxOutput = static_cast<size_t>(bitCount / shortestCode) * longestSymbol + 8;
    unique_ptr<char[]> decoded(new char[maxOutput]);

    const unsigned char* data = file + dataStart;
    long long decodedSize = singleByte
        ? decode<true>(data, bitCount, table, multi, tree, symbols, decoded.get())
        : decode<false>(data, bitCount, table, multi, tree, symbols, decoded.get());

    if (decodedSize < 0)
    {
        cerr << "Compressed data does not match the prefix codes." << endl;
        return 1;
    }

    // Generate the restored output filename.
    // Example:
    // gulliver.zip301 -> gulliver2.txt
    string outputFileName = inputFileName;
    size_t pos = outputFileName.rfind(".zip301");

    if (pos != string::npos)
    {
        outputFileName.replace(pos, 7, "2.txt");
    }
    else
    {
        outputFileName += "2.txt";
    }

    // Allow PowerShell to set the output location.
    if (argc == 3)
    {
        outputFileName = argv[2];
    }

    // Open the output file in binary mode.
    ofstream ofs(outputFileName, ios::out | ios::binary | ios::trunc);

    if (!ofs.is_open())
    {
        cerr << "File open error: " << outputFileName << endl;
        return 1;
    }

    // Write all decoded characters to the file in one go.
    ofs.write(decoded.get(), static_cast<streamsize>(decodedSize));
    ofs.close();

    // Check that the output file was written and closed correctly.
    if (!ofs)
    {
        cerr << "Error writing to file: " << outputFileName << endl;
        return 1;
    }

    cout << outputFileName << " has been created successfully." << endl;

    return 0;
}
