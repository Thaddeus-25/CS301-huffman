#pragma once

#include <fstream>
#include <string>
#include <vector>

bool validateInputArguments(int argc);

std::string handleCommandLine(
    int argc,
    char* argv[]
);

bool openInputFile(
    const std::string& filename,
    std::ifstream& input
);

bool readInputFile(
    std::ifstream& input,
    std::string& text
);

std::string makeOutputFilename(
    const std::string& inputFilename
);

bool openOutputFile(
    const std::string& filename,
    std::ofstream& output
);

unsigned long long calculateBitCount(
    const std::string& text,
    const std::vector<std::string>& codes
);

bool writeHeader(
    std::ofstream& output,
    const std::vector<std::string>& codes,
    unsigned long long totalBits
);

bool writeEncodedData(
    std::ofstream& output,
    const std::string& text,
    const std::vector<std::string>& codes
);