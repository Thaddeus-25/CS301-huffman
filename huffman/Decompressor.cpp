#include "Decompressor.h"
#include <iostream>
#include <fstream>
#include <string>
#include <unordered_map>
#include <bitset>

using namespace std;

int main(int argc, char* argv[])
{
    //------------------------------------------------//
    // Updated: Allow an optional output file location.
    if (argc != 2 && argc != 3)
    {
        cerr << "Usage: " << argv[0] << " <file.zip301> [output.txt]" << endl;
        return 1;
    }
    //------------------------------------------------//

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
    bool foundSeparator = false;

    // Read the prefix code table at the beginning of the file.
    // Continue reading until the ***** separator is reached.
    while (inputFile >> code)
    {
        // Indicates the end of the prefix code section.
        if (code == "*****")
        {
            foundSeparator = true;
            break;
        }

        //------------------------------------------------//
        // Updated: Check that the header character was read.
        if (!(inputFile >> symbol))
        {
            cerr << "Invalid prefix code header." << endl;
            return 1;
        }
        //------------------------------------------------//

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

        //------------------------------------------------//
        // Updated: Fix tabs being restored as 't' instead of '\t'.
        // Also restore carriage returns correctly.
        else if (symbol == "return")
        {
            character = '\r';
        }
        else if (symbol == "tab")
        {
            character = '\t';
        }
        //------------------------------------------------//

        else
        {
            // Regular character entry.
            character = symbol[0];
        }


        // Save the code-character pair for decoding later.
        prefixCodes[code] = character;
    }

    //------------------------------------------------//
    // Updated: Check that the ZIP301 separator exists.
    if (!foundSeparator)
    {
        cerr << "Missing ZIP301 separator." << endl;
        return 1;
    }
    //------------------------------------------------//

    // Read the number of meaningful bits stored in the compressed data.
    // This is needed because the final byte may contain padding bits.
    unsigned long long bitCount;
    if (!(inputFile >> bitCount))
    {
        cerr << "Invalid bit count." << endl;
        return 1;
    }

    //------------------------------------------------//
    // Updated: Skip only the line ending after the bit count.
    // Prevent binary data from being skipped accidentally.
    char separator;
    if (!inputFile.get(separator))
    {
        cerr << "Missing header separator." << endl;
        return 1;
    }

    if (separator == '\r')
    {
        if (!inputFile.get(separator) || separator != '\n')
        {
            cerr << "Invalid header separator." << endl;
            return 1;
        }
    }
    else if (separator != '\n')
    {
        cerr << "Invalid header separator." << endl;
        return 1;
    }
    //------------------------------------------------//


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

    //------------------------------------------------//
    // Updated: Check for errors when reading compressed data.
    if (inputFile.bad())
    {
        cerr << "Error reading compressed data." << endl;
        return 1;
    }
    //------------------------------------------------//

    inputFile.close();

    // Remove any extra padding bits from the end of the stream.
    // Only the first bitCount bits represent actual compressed data.
    //------------------------------------------------//
    // Updated: Check for missing bits before removing padding.
    if (bitCount > bitStream.size())
    {
        cerr << "Compressed data is incomplete." << endl;
        return 1;
    }

    bitStream.resize(static_cast<size_t>(bitCount));
    //------------------------------------------------//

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

    //------------------------------------------------//
    // Updated: Check for an unfinished Huffman code.
    if (!currentCode.empty())
    {
        cerr << "Incomplete Huffman code." << endl;
        return 1;
    }
    //------------------------------------------------//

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
    
    //------------------------------------------------//
    // Updated: Allow PowerShell to set the output location.
    if (argc == 3)
    {
        outputFileName = argv[2];
    }
    //------------------------------------------------//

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

    //------------------------------------------------//
    // Updated: Check that the output file closed correctly.
    if (!ofs)
    {
        cerr << "Error closing output file: " << outputFileName << endl;
        return 1;
    }
    //------------------------------------------------//

    //------------------------------------------------//
    // Updated: Display the correct decompression message.
    cout << outputFileName << " has been created successfully." << endl;
    //------------------------------------------------//

    return 0;
}