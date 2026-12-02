### Decompress All ZIP301 Files (PowerShell)

1. Cd into `CS301-huffman\huffman\decompress-zip`.
2. Run:

```powershell
New-Item -ItemType Directory -Path ..\..\compare-output -Force | Out-Null

$destination = (Resolve-Path ..\..\compare-output).Path

# Find the decompressor executable.
$exe = Join-Path (Resolve-Path ..).Path "decompressor.exe"

if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) {
    $exe = Join-Path (Get-Location).Path "decompressor.exe"
}

if (-not (Test-Path -LiteralPath $exe -PathType Leaf)) {
    throw "decompressor.exe not found in huffman or decompress-zip."
}

Get-ChildItem ..\compress-input -Filter "*.txt" -File |
Where-Object { $_.BaseName -notlike "*-test" } |
ForEach-Object {
    $inputFile = "$($_.BaseName)-test.zip301"
    $output = "$($_.BaseName)2.txt"
    $outputPath = Join-Path $destination $output

    if (Test-Path -LiteralPath ".\$inputFile" -PathType Leaf) {
        & $exe $inputFile $outputPath

        if ($LASTEXITCODE -eq 0 -and (Test-Path -LiteralPath $outputPath -PathType Leaf)) {
            Write-Host "$output saved to 'CS301-huffman\compare-output'"
        }
        else {
            Write-Host "Failed: $inputFile"
        }
    }
    else {
        Write-Host "Missing: $inputFile"
    }
}
```

3. **Results:** All decompressed `2.txt` files will be saved exclusively in `CS301-huffman\original-vs-our-2.txt`.

**Expected output:**

```text
gulliver2.txt has been created successfully.
gulliver2.txt saved to 'CS301-huffman\compare-output'
```

The decompressor's first message may include the full output path.

**Notes:**
- Source: `Decompress.cpp`.
- Executable: `decompressor.exe` inside `huffman` or `decompress-zip`.
- Only our `-test.zip301` files corresponding to original TXT inputs are processed.
- Existing `2.txt` files are overwritten with the same filenames.
- No temporary decompressed files are created in `decompress-zip`.
- Original `.txt` and `.zip301` files remain unchanged.
- Professor Draper's reference files remain untouched.