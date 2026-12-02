### Compare ZIP301 Files with Draper's

Cd `CS301-huffman\drapersZip-vs-ourZip`

**Compare an individual file:**

```powershell
$n = "gulliver"
$p = "$n.zip301"
$o = "$n-test.zip301"

Write-Host "`nComparing $p with $o"

$size1 = (Get-Item $p).Length
$size2 = (Get-Item $o).Length

Write-Host "Professor's file: $size1 bytes"
Write-Host "Our file: $size2 bytes"

if ($size1 -eq $size2) {
    Write-Host "Same size: Both files contain the same number of bytes."
}
else {
    Write-Host "Different size: The files contain different numbers of bytes."
}

fc.exe /b $p $o | Out-Null

if ($LASTEXITCODE -eq 0) {
    Write-Host "No differences encountered: Every byte matches exactly."
}
elseif ($LASTEXITCODE -eq 1) {
    if ($size1 -eq $size2) {
        Write-Host "Files differ: At least one byte has a different value."
    }
    else {
        Write-Host "Files differ: The sizes are different, and byte values may differ."
    }
}
else {
    Write-Host "Comparison error."
}
```

Change `$n = "gulliver"` to any filename, such as `"biglog"`, `"bom"`, or `"canon"`.

**Or compare all pairs at once:**

```powershell
Get-ChildItem -Filter "*-test.zip301" -File | ForEach-Object {
    $ours = $_.Name
    $professor = $ours -replace '-test\.zip301$', '.zip301'

    if (Test-Path $professor) {
        Write-Host "`nComparing $professor with $ours"

        $size1 = (Get-Item $professor).Length
        $size2 = $_.Length

        Write-Host "Professor's file: $size1 bytes"
        Write-Host "Our file: $size2 bytes"

        if ($size1 -eq $size2) {
            Write-Host "Same size: Both files contain the same number of bytes."
        }
        else {
            Write-Host "Different size: The files contain different numbers of bytes."
        }

        fc.exe /b $professor $ours | Out-Null

        if ($LASTEXITCODE -eq 0) {
            Write-Host "No differences encountered: Every byte matches exactly."
        }
        elseif ($LASTEXITCODE -eq 1) {
            if ($size1 -eq $size2) {
                Write-Host "Files differ: At least one byte has a different value."
            }
            else {
                Write-Host "Files differ: The sizes are different, and byte values may differ."
            }
        }
        else {
            Write-Host "Comparison error."
        }
    }
}
```

**IMPORTANT NOTE:** Different Huffman codes can produce different byte values while still being valid. The main test is comparing the original and decompressed files byte for byte, plus checking compatibility with Draper's decompressor.