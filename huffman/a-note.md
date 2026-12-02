# Notes — Huffman Directory

> **Update (December 1, 2026):** the solution now builds both programs in Visual Studio. Open `huffman.slnx` and build (Release is the only configuration). The executables are `x64\Release\Zip301.exe` (was `compressor.exe`) and `x64\Release\Unzip301.exe` (was `decompressor.exe`). The compressor now writes `name.zip301` as the assignment requires, not `name-test.zip301`, so the PowerShell commands in the `a-how-to.md` files that look for `-test.zip301` need updating before they are used again. The notes below describe the earlier manual workflow.

This directory is where I compile both the compressor and decompressor before moving their executables to their respective testing folders.

### 1. Compilation
- **Compressor:** Compile `compressor.cpp` together with `huffman.cpp` in the `huffman` directory.
- **Decompressor:** Compile `Decompress.cpp` separately in the same directory.
- Both executables are initially generated in `huffman`.

### 2. Executable Locations
- **`compressor.exe`** → Move to `huffman/compress-input/`.
- **`decompressor.exe`** → Move to `huffman/decompress-zip/`.

### 3. Running the Programs
- **Compression:** Run `compressor.exe` inside `compress-input` using the PowerShell compression instructions.
- **Decompression:** Run `decompressor.exe` inside `decompress-zip` using the PowerShell decompression instructions.

### 4. Important Notes
- The executables are moved after compilation, so they may not be present in the main `huffman` directory.
- After recompiling, move the updated executables to their respective folders, replacing the older versions.
- The source files remain in `huffman`; only the executables are moved.