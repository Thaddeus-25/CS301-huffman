### Compare Professor Draper's Decompressed Files with Original

1. Cd into `CS301-huffman\original-vs-drapers-2.txt`.

2. Run the function and then each comparison command individually in PowerShell or VS Code PowerShell:

```powershell
$originalFolder = (Resolve-Path ..\huffman\compress-input).Path

function Compare-Files($original, $drapers) {
    if (!(Test-Path $original) -or !(Test-Path $drapers)) {
        Write-Host "Comparison error: File not found."
        return
    }

    $originalName = Split-Path $original -Leaf
    $drapersName = Split-Path $drapers -Leaf

    Write-Host "`nComparing $originalName with $drapersName"

    $size1 = (Get-Item $original).Length
    $size2 = (Get-Item $drapers).Length

    Write-Host "Original file: $size1 bytes"
    Write-Host "Draper's restored file: $size2 bytes"

    if ($size1 -eq $size2) {
        Write-Host "Same size: Both files contain the same number of bytes."
    }
    else {
        Write-Host "Different size: The files contain different numbers of bytes."
    }

    fc.exe /b $original $drapers | Out-Null

    if ($LASTEXITCODE -eq 0) {
        Write-Host "No differences encountered: Every byte matches exactly."
    }
    elseif ($LASTEXITCODE -eq 1) {
        if ($size1 -eq $size2) {
            Write-Host "Files differ: At least one byte has a different value."
        }
        else {
            Write-Host "Files differ: The file sizes are different."
        }
    }
    else {
        Write-Host "Comparison error."
    }
}

Compare-Files (Join-Path $originalFolder "biglog.txt") .\biglog2.txt

Compare-Files (Join-Path $originalFolder "bom.txt") .\bom2.txt

Compare-Files (Join-Path $originalFolder "canon.txt") .\canon2.txt

Compare-Files (Join-Path $originalFolder "dc.txt") .\dc2.txt

Compare-Files (Join-Path $originalFolder "gulliver.txt") .\gulliver2.txt

Compare-Files (Join-Path $originalFolder "jacob5.txt") .\jacob52.txt

Compare-Files (Join-Path $originalFolder "kjvbible.txt") .\kjvbible2.txt

Compare-Files (Join-Path $originalFolder "log.txt") .\log2.txt

Compare-Files (Join-Path $originalFolder "minilog.txt") .\minilog2.txt

Compare-Files (Join-Path $originalFolder "palindrome.txt") .\palindrome2.txt

Compare-Files (Join-Path $originalFolder "pgp.txt") .\pgp2.txt

Compare-Files (Join-Path $originalFolder "smallog.txt") .\smallog2.txt
```

### Compare All Files at Once

Alternatively, run this command to compare all pairs automatically (no function required):

```powershell
$originalFolder = (Resolve-Path ..\huffman\compress-input).Path

Get-ChildItem -Filter "*2.txt" -File |
Where-Object { $_.Name -notlike "*-test2.txt" } |
ForEach-Object {
    $original = $_.Name -replace '2\.txt$', '.txt'
    $originalPath = Join-Path $originalFolder $original
    $drapers = $_.Name

    if (Test-Path -LiteralPath $originalPath -PathType Leaf) {
        Write-Host "`nComparing $original with $drapers"

        $size1 = (Get-Item $originalPath).Length
        $size2 = $_.Length

        Write-Host "Original file: $size1 bytes"
        Write-Host "Draper's restored file: $size2 bytes"

        if ($size1 -eq $size2) {
            Write-Host "Same size: Both files contain the same number of bytes."
        }
        else {
            Write-Host "Different size: The files contain different numbers of bytes."
        }

        fc.exe /b $originalPath $_.FullName | Out-Null

        if ($LASTEXITCODE -eq 0) {
            Write-Host "No differences encountered: Every byte matches exactly."
        }
        elseif ($LASTEXITCODE -eq 1) {
            if ($size1 -eq $size2) {
                Write-Host "Files differ: At least one byte has a different value."
            }
            else {
                Write-Host "Files differ: The file sizes are different."
            }
        }
        else {
            Write-Host "Comparison error."
        }
    }
    else {
        Write-Host "Missing original file: $original"
    }
}
```

### Expected Result (PASS)

```text
Comparing gulliver.txt with gulliver2.txt
Original file: 281 bytes
Draper's restored file: 281 bytes
Same size: Both files contain the same number of bytes.
No differences encountered: Every byte matches exactly.
```

### Understanding the Results

- **Same size:** Both files contain the same number of bytes.
- **Different size:** The files contain different numbers of bytes.
- **Files differ:** At least one byte differs, or the file lengths are different.
- **No differences encountered:** Every byte matches exactly.
- **Comparison error:** The comparison could not be completed.

### Folder Locations

- **Original TXT:** `CS301-huffman\huffman\compress-input`
- **Draper's ZIP301:** `CS301-huffman\huffman\decompress-drapers`
- **Restored TXT:** `CS301-huffman\original-vs-drapers-2.txt`

**Notes:**
- Only compare files; do not move, rename, or overwrite them.
- Original `.txt` files remain in `compress-input`.
- Only restored `2.txt` files are stored in `original-vs-drapers-2.txt`.
- All comparisons use `fc.exe /b` for exact byte matching.

**IMPORTANT:** This test verifies that **our decompressor can correctly restore Professor Draper's ZIP301 files**. The restored files must match their originals byte for byte. Any difference means the test failed.