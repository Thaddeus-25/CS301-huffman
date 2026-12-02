#include "Decompressor.h"
#include <iostream>
#include <fstream>
#include <string>
#include <unordered_map>
#include <bitset>

using namespace std;

int main(int argc, char* argv[])
{
    // Ensure exactly one command-line argument was provided.
    // The argument should be the name of the .zip301 file.
    if (argc != 2)
    {
        cerr << "Usage: " << argv[0] << " <file.zip301>" << endl;
        return 1;
    }

    // Store the input filename provided by the user.
    string inputFileName = argv[1];

    // Open the compressed file in binary mode so that raw bytes
    // are read exactly as they were written.
    ifstream inputFile(inputFileName, ios::binary);

    // Verify that the file was successfully opened.
    if (!inputFile)
    {
        cerr << "Error opening file: " << inputFileName << endl;
        return 1;
    }

    // Stores mappings from prefix codes to their corresponding
    // characters. Example:
    // "000" -> 't'
    // "111" -> 'a'
    unordered_map<string, char> prefixCodes;

    string code;
    string symbol;

    // Read the prefix code table at the beginning of the file.
    // Continue reading until the ***** separator is reached.
    while (inputFile >> code)
    {
        // Indicates the end of the prefix code section.
        if (code == "*****")
        {
            break;
        }

        // Read the character associated with the code.
        inputFile >> symbol;

        char character;

        // Convert special keywords back into their actual characters.
        if (symbol == "space")
        {
            character = ' ';
        }
        else if (symbol == "newline")
        {
            character = '\n';
        }
        else
        {
            // Regular character entry.
            character = symbol[0];
        }

        // Save the code-character pair for decoding later.
        prefixCodes[code] = character;
    }

    // Read the number of meaningful bits stored in the compressed data.
    // This is needed because the final byte may contain padding bits.
    int bitCount;
    inputFile >> bitCount;

    // Skip any whitespace characters separating the bit count
    // from the binary data section.
    inputFile >> ws;

    // Will contain the complete binary stream extracted
    // from the compressed bytes.
    string bitStream;

    char byte;

    // Read every remaining byte from the file.
    while (inputFile.read(&byte, 1))
    {
        // Convert the byte into an unsigned value so bitset
        // handles values from 0-255 correctly.
        unsigned char uByte = static_cast<unsigned char>(byte);

        // Convert the byte into an 8-character binary string.
        // Example:
        // 65 -> "01000001"
        bitStream += bitset<8>(uByte).to_string();
    }

    inputFile.close();

    // Remove any extra padding bits from the end of the stream.
    // Only the first bitCount bits represent actual compressed data.
    if (bitStream.length() > static_cast<size_t>(bitCount))
    {
        bitStream = bitStream.substr(0, bitCount);
    }

    // Will store the reconstructed plaintext message.
    string decodedText;

    // Builds a prefix code one bit at a time while decoding.
    string currentCode;

    // Examine each bit in the compressed stream.
    for (char bit : bitStream)
    {
        // Add the next bit to the current code pattern.
        currentCode += bit;

        // Check whether this pattern matches a stored prefix code.
        auto found = prefixCodes.find(currentCode);

        // If a matching code is found, the original character
        // has been identified.
        if (found != prefixCodes.end())
        {
            // Add the decoded character to the output text.
            decodedText += found->second;

            // Reset for decoding the next character.
            currentCode.clear();
        }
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
    // Open the output file in binary mode.
    ofstream ofs(outputFileName, ios::out | ios::binary | ios::trunc);

    if (!ofs.is_open())
    {
        cerr << "File open error: " << outputFileName << endl;
        return 1;
    }

    // Write all decoded characters to the file.
    ofs.write(decodedText.data(),
        static_cast<streamsize>(decodedText.size()));

    if (!ofs)
    {
        cerr << "Error writing to file: " << outputFileName << endl;
        return 1;
    }

    ofs.close();

    cout << "Sorted employee data has been written to "
        << outputFileName << endl;

    return 0;
}