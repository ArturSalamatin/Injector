param(
    [string]$LatexDir,
    [string]$PdfLatex,
    [string]$BinDir
)

$refman = "$LatexDir\refman.tex"

# Patch refman.tex: keep only "Class Documentation" chapter
$lines  = Get-Content $refman
$result = [System.Collections.Generic.List[string]]::new()

$insideGenerated = $false
$skip            = $false

foreach ($line in $lines) {
    if ($line -match '%--- Begin generated contents ---') {
        $insideGenerated = $true
        $result.Add($line)
        continue
    }
    if ($line -match '%--- End generated contents ---') {
        $insideGenerated = $false
        $skip            = $false
        $result.Add($line)
        continue
    }

    if ($insideGenerated) {
        if ($line -match '\\chapter\{Class Documentation\}') {
            $skip = $false
        } elseif ($line -match '\\chapter\{') {
            $skip = $true
        }
        if (-not $skip) { $result.Add($line) }
    } else {
        $result.Add($line)
    }
}

$utf8NoBom = [System.Text.UTF8Encoding]::new($false)
[System.IO.File]::WriteAllLines($refman, $result, $utf8NoBom)
Write-Host "refman.tex patched: kept only 'Class Documentation'" -ForegroundColor Green

# Strip subsections from class_*.tex / struct_*.tex
$skipPatterns = @(
    '\\doxysubsection\{Detailed Description',
    '\\doxysubsection\{Constructor',
    '\\doxysubsection\{Member'
)

Get-ChildItem $LatexDir -Filter "*.tex" |
    Where-Object { $_.Name -match '^(class_|struct_)' } |
    ForEach-Object {
        $bytes   = [System.IO.File]::ReadAllBytes($_.FullName)
        $cleaned = [System.Collections.Generic.List[byte]]::new($bytes.Length)
        for ($i = 0; $i -lt $bytes.Length; $i++) {
            if ($bytes[$i] -eq 0xC2 -and ($i+1) -lt $bytes.Length -and $bytes[$i+1] -eq 0x98) {
                $i++; continue
            }
            $cleaned.Add($bytes[$i])
        }
        $text = $utf8NoBom.GetString($cleaned.ToArray())
        $src  = $text -split "`r?`n"
        $out  = [System.Collections.Generic.List[string]]::new()
        $skipSub = $false
        foreach ($line in $src) {
            if ($line -match '\\doxysubsection\{') {
                $skipSub = [bool]($skipPatterns | Where-Object { $line -match $_ })
            }
            if (-not $skipSub) { $out.Add($line) }
        }
        [System.IO.File]::WriteAllLines($_.FullName, $out, $utf8NoBom)
    }
Write-Host "Subsections stripped" -ForegroundColor Green

# Remove stale diagram PDFs
Get-ChildItem $LatexDir -Filter "*.pdf" -ErrorAction SilentlyContinue |
    Where-Object { $_.Name -ne "refman.pdf" } |
    Remove-Item -Force

# Compile LaTeX x3
Push-Location $LatexDir
& $PdfLatex -interaction=nonstopmode refman.tex | Out-Null
& $PdfLatex -interaction=nonstopmode refman.tex | Out-Null
& $PdfLatex -interaction=nonstopmode refman.tex | Out-Null
Pop-Location

# Copy to bin
if (-not (Test-Path $BinDir)) { New-Item -ItemType Directory -Path $BinDir | Out-Null }
$pdf = "$LatexDir\refman.pdf"
if (Test-Path $pdf) {
    Copy-Item $pdf "$BinDir\InjectorGPN_docs.pdf" -Force
    $size = [math]::Round((Get-Item "$BinDir\InjectorGPN_docs.pdf").Length / 1MB, 2)
    Write-Host "Done: InjectorGPN_docs.pdf ($size MB)" -ForegroundColor Green
} else {
    Write-Error "PDF not found"
    exit 1
}
