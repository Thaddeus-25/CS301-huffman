### Compare Our Decompressed Files with Original

Cd `CS301-huffman\original-vs-our-2.txt`

Run the function and then each command individually in PowerShell or VS Code PowerShell:

```powershell
function Compare-Files($original, $ours) {
    if (!(Test-Path $original) -or !(Test-Path $ours)) {
        Write-Host "Comparison error: File not found."
        return
    }

    Write-Host "`nComparing $original with $ours"

    $size1 = (Get-Item $original).Length
    $size2 = (Get-Item $ours).Length

    Write-Host "Original file: $size1 bytes"
    Write-Host "Our file: $size2 bytes"

    if ($size1 -eq $size2) {
        Write-Host "Same size: Both files contain the same number of bytes."
    }
    else {
        Write-Host "Different size: The files contain different numbers of bytes."
    }

    fc.exe /b $original $ours | Out-Null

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

Compare-Files .\biglog.txt .\biglog2.txt

Compare-Files .\bom.txt .\bom2.txt

Compare-Files .\canon.txt .\canon2.txt

Compare-Files .\dc.txt .\dc2.txt

Compare-Files .\gulliver.txt .\gulliver2.txt

Compare-Files .\jacob5.txt .\jacob52.txt

Compare-Files .\kjvbible.txt .\kjvbible2.txt

Compare-Files .\log.txt .\log2.txt

Compare-Files .\minilog.txt .\minilog2.txt

Compare-Files .\palindrome.txt .\palindrome2.txt

Compare-Files .\pgp.txt .\pgp2.txt

Compare-Files .\smallog.txt .\smallog2.txt
```

Or run this command to compare all pairs at once (no function required):

```powershell
Get-ChildItem -Filter "*2.txt" -File | ForEach-Object {
    $original = $_.Name -replace '2\.txt$', '.txt'
    $ours = $_.Name

    if (Test-Path $original) {
        Write-Host "`nComparing $original with $ours"

        $size1 = (Get-Item $original).Length
        $size2 = $_.Length

        Write-Host "Original file: $size1 bytes"
        Write-Host "Our file: $size2 bytes"

        if ($size1 -eq $size2) {
            Write-Host "Same size: Both files contain the same number of bytes."
        }
        else {
            Write-Host "Different size: The files contain different numbers of bytes."
        }

        fc.exe /b $original $ours | Out-Null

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

**Expected result (PASS):**

```text
Comparing gulliver.txt with gulliver2.txt
Original file: 281 bytes
Our file: 281 bytes
Same size: Both files contain the same number of bytes.
No differences encountered: Every byte matches exactly.
```

**Understanding the results:**

- **Same size:** Both files contain the same number of bytes.
- **Different size:** The files contain different numbers of bytes.
- **Files differ:** At least one byte differs when sizes match, or the files have different lengths.
- **No differences encountered:** Every byte matches exactly.
- **Comparison error:** The comparison could not be completed.

**Reminder:** Make sure both the original `.txt` and decompressed `2.txt` files exist in `compare-output`.

**IMPORTANT NOTE:** Unlike comparing compressed ZIP301 files, the original and decompressed text files must match byte for byte. Any difference means the test failed.