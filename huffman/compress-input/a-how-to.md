### Compress All TXT Files (PowerShell)

1. Cd into `CS301-huffman\huffman\compress-input`.
2. Run:

```powershell
New-Item -ItemType Directory -Path ..\..\compare-zip, ..\decompress-zip -Force | Out-Null

$compare = (Resolve-Path ..\..\compare-zip).Path
$decompress = (Resolve-Path ..\decompress-zip).Path

Get-ChildItem -Filter "*.txt" -File |
Where-Object { $_.BaseName -notlike "*-test" } |
ForEach-Object {
    $output = "$($_.BaseName)-test.zip301"

    # Remove any old local output before compressing again.
    Remove-Item ".\$output" -Force -ErrorAction SilentlyContinue

    & .\compressor.exe $_.Name

    if ($LASTEXITCODE -eq 0 -and (Test-Path ".\$output")) {
        try {
            Copy-Item ".\$output" $compare -Force -ErrorAction Stop
            Copy-Item ".\$output" $decompress -Force -ErrorAction Stop
            Remove-Item ".\$output"

            Write-Host "$output saved to 'compare-zip' and 'decompress-zip'"
        }
        catch {
            Write-Host "Failed to copy: $output"
        }
    }
    else {
        Write-Host "Failed: $($_.Name)"
    }
}
```

3. **Results:** All generated `-test.zip301` files will be saved in both locations:

   - `CS301-huffman\drapersZip-vs-ourZip`
   - `CS301-huffman\huffman\decompress-zip`

**Expected output:**

```text
gulliver-test.zip301 has been created successfully!
gulliver-test.zip301 saved to 'compare-zip' and 'decompress-zip'
```

**Notes:**
- `compressor.exe` must be inside `compress-input`.
- Existing `-test.zip301` files are overwritten with the same names.
- Missing files are created automatically.
- Original `.txt` files remain unchanged.
- Professor Draper's `.zip301` files in `drapersZip-vs-ourZip` will not be overwritten.
- This command assumes the compressor creates filenames ending in `-test.zip301`.