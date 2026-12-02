// fileio.h - fast "read a whole file into memory", shared by Zip301 and Unzip301.
#pragma once

#include <cstring>
#include <iostream>
#include <memory>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <fstream>
#endif

// Reads the whole file into a new buffer. "size" gets the file size.
// "padding" extra zero bytes are added after the data (the decompressor uses
// them so it can safely read 8 bytes at a time near the end).
//
// On Windows this calls the operating system's ReadFile directly, which
// measured about twice as fast as std::ifstream for big files. Other systems
// use plain std::ifstream so the code still compiles everywhere.
inline bool readWholeFile(const std::string& filename,
    std::unique_ptr<char[]>& data, size_t& size, size_t padding)
{
#ifdef _WIN32
    HANDLE file = CreateFileA(filename.c_str(), GENERIC_READ, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);

    if (file == INVALID_HANDLE_VALUE) {
        std::cerr << "Cannot open input file: " << filename << std::endl;
        return false;
    }

    LARGE_INTEGER fileSize;
    if (!GetFileSizeEx(file, &fileSize)) {
        std::cerr << "Cannot determine input file size." << std::endl;
        CloseHandle(file);
        return false;
    }

    size = static_cast<size_t>(fileSize.QuadPart);
    data.reset(new char[size + padding]);   // no "()" = no slow zero-filling

    // ReadFile can read at most 4 GB per call, so read in 1 GB pieces.
    size_t done = 0;
    while (done < size) {
        size_t left = size - done;
        DWORD want = static_cast<DWORD>(left > (1u << 30) ? (1u << 30) : left);
        DWORD got = 0;

        if (!ReadFile(file, data.get() + done, want, &got, nullptr) || got == 0) {
            std::cerr << "Error reading input file." << std::endl;
            CloseHandle(file);
            return false;
        }
        done += got;
    }

    CloseHandle(file);
#else
    std::ifstream input(filename, std::ios::in | std::ios::binary);

    if (!input) {
        std::cerr << "Cannot open input file: " << filename << std::endl;
        return false;
    }

    input.seekg(0, std::ios::end);
    std::streamsize fileSize = input.tellg();
    input.seekg(0, std::ios::beg);

    if (fileSize < 0 || !input) {
        std::cerr << "Cannot determine input file size." << std::endl;
        return false;
    }

    size = static_cast<size_t>(fileSize);
    data.reset(new char[size + padding]);

    if (size > 0 && !input.read(data.get(), fileSize)) {
        std::cerr << "Error reading input file." << std::endl;
        return false;
    }
#endif

    std::memset(data.get() + size, 0, padding);
    return true;
}
