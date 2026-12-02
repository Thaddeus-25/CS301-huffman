#include <iostream>
#include "compressor.h"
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
// Opens the input file in binary mode.
bool openInputFile(const string& filename, ifstream& input) {
    input.open(filename, ios::in | ios::binary);

    if (!input) {
        cerr << "Cannot open input file." << endl;
        return false;
    }

    return true;
}

// Reads the whole file into a string.
bool readInputFile(ifstream& input, string& text) {
    // Move to the end to get the file size.
    input.seekg(0, ios::end);
    streamsize fileSize = input.tellg();

    if (fileSize < 0) {
        cerr << "Cannot determine input file size." << endl;
        return false;
    }

    // Move back to the beginning.
    input.seekg(0, ios::beg);

    if (!input) {
        cerr << "Cannot read input file." << endl;
        return false;
    }

    // Make enough space for the file.
    text.resize(static_cast<size_t>(fileSize));

    if (fileSize > 0 && !input.read(&text[0], fileSize)) {
        cerr << "Error reading input file." << endl;
        return false;
    }

    return true;
}


/* Output file handling */
// Creates the .zip301 file name.
string makeOutputFilename(const string& inputFilename) {
    size_t dotPosition = inputFilename.find_last_of('.');
    size_t slashPosition = inputFilename.find_last_of("/\\");

    // Make sure the dot belongs to the file name.
    if (dotPosition != string::npos &&
        (slashPosition == string::npos || dotPosition > slashPosition)) {
        return inputFilename.substr(0, dotPosition) + "-test.zip301";
    }

    return inputFilename + "-test.zip301";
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


/* Encoding information */
// Counts how many Huffman bits will be written.
unsigned long long calculateBitCount(
    const string& text,
    const vector<string>& codes) {

    unsigned long long totalBits = 0;

    // Use each byte to find its Huffman code.
    for (unsigned char byte : text) {
        totalBits += codes[byte].size();
    }

    return totalBits;
}


/* ZIP301 header */
// Writes the Huffman codes and bit count.
bool writeHeader(
    ofstream& output,
    const vector<string>& codes,
    unsigned long long totalBits) {

    for (size_t i = 0; i < codes.size(); i++) {
        // Skip bytes that do not have a code.
        if (codes[i].empty()) {
            continue;
        }

        unsigned char byte = static_cast<unsigned char>(i);

        output << codes[i] << " ";

        // Write names for special whitespace characters.
        if (byte == ' ') {
            output << "space";
        }
        else if (byte == '\n') {
            output << "newline";
        }
        else if (byte == '\r') {
            output << "return";
        }
        else if (byte == '\t') {
            output << "tab";
        }
        else {
            output.put(static_cast<char>(byte));
        }

        output << '\n';
    }

    output << "*****\n";
    output << totalBits << '\n';

    if (!output) {
        cerr << "Error writing ZIP301 header." << endl;
        return false;
    }

    return true;
}


/* Binary encoding */
// Packs Huffman bits into bytes.
bool writeEncodedData(
    ofstream& output,
    const string& text,
    const vector<string>& codes) {

    unsigned char outputByte = 0;
    int bitsUsed = 0;

    for (unsigned char byte : text) {
        const string& code = codes[byte];

        for (char bit : code) {
            // Move the current bits left for the next bit.
            outputByte <<= 1;

            if (bit == '1') {
                outputByte |= 1;
            }

            bitsUsed++;

            // Write the byte when all 8 bits are filled.
            if (bitsUsed == 8) {
                output.put(static_cast<char>(outputByte));

                outputByte = 0;
                bitsUsed = 0;
            }
        }
    }

    // Fill the rest of the last byte with 0s.
    if (bitsUsed > 0) {
        outputByte <<= (8 - bitsUsed);
        output.put(static_cast<char>(outputByte));
    }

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

    ifstream input;

    if (!openInputFile(inputFilename, input)) {
        return 1;
    }

    string text;

    if (!readInputFile(input, text)) {
        return 1;
    }


    // Gets the Huffman codes.
    vector<string> codes = buildCodes(text);

    if (codes.size() < 256) {
        cerr << "Invalid Huffman code table." << endl;
        return 1;
    }

    unsigned long long totalBits =
        calculateBitCount(text, codes);

    string outputFilename =
        makeOutputFilename(inputFilename);

    ofstream output;

    if (!openOutputFile(outputFilename, output)) {
        return 1;
    }

    if (!writeHeader(output, codes, totalBits)) {
        return 1;
    }

    if (!writeEncodedData(output, text, codes)) {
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