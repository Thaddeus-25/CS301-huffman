### Decompress Professor Draper's ZIP301 Files (PowerShell)

1. Cd into `CS301-huffman\huffman\decompress-drapers`.

2. Run:

```powershell
New-Item -ItemType Directory -Path ..\..\original-vs-drapers-2.txt -Force | Out-Null

$destination = (Resolve-Path ..\..\original-vs-drapers-2.txt).Path

if (!(Test-Path .\decompressor.exe -PathType Leaf)) {
    throw "decompressor.exe not found."
}

Get-ChildItem -Filter "*.zip301" -File |
Where-Object { $_.BaseName -notlike "*-test" } |
ForEach-Object {
    $output = "$($_.BaseName)2.txt"
    $outputPath = Join-Path $destination $output

    & .\decompressor.exe $_.FullName $outputPath

    if ($LASTEXITCODE -eq 0) {
        Write-Host "$output saved to 'original-vs-drapers-2.txt'"
    }
    else {
        Write-Host "Failed: $($_.Name)"
    }
}
```

3. **Results:** All decompressed `2.txt` files are saved exclusively in `CS301-huffman\original-vs-drapers-2.txt`.

**Expected output:**

```text
gulliver2.txt saved to 'original-vs-drapers-2.txt'
```

**Notes:**
- `decompressor.exe` and Draper's `.zip301` files must be inside `decompress-drapers`.
- Only Draper's `.zip301` files are processed.
- Existing `2.txt` files are overwritten with the same filenames.
- No temporary decompressed files are created.
- Original `.zip301` files remain unchanged.