# Builds docs/InjectorGPN_docs.pdf containing only Chapter "Class Documentation"

$root      = Split-Path $PSScriptRoot -Parent
$doxyfile  = "$root\build\.doxygen\Doxyfile"
$refman    = "$root\build\docs\latex\refman.tex"
$makebat   = "$root\build\docs\latex\make.bat"

$_cmd = Get-Command doxygen   -ErrorAction SilentlyContinue
$doxygen   = if ($_cmd) { $_cmd.Source } else { "E:\Program Files\doxygen\bin\doxygen.exe" }

$_cmd = Get-Command lualatex  -ErrorAction SilentlyContinue
$lualatex  = if ($_cmd) { $_cmd.Source } else { "C:\Users\Artur\AppData\Local\Programs\MiKTeX\miktex\bin\x64\lualatex.exe" }

$_cmd = Get-Command makeindex -ErrorAction SilentlyContinue
$makeindex = if ($_cmd) { $_cmd.Source } else { "C:\Users\Artur\AppData\Local\Programs\MiKTeX\miktex\bin\x64\makeindex.exe" }

# Step 1 — clean previous LaTeX output and run Doxygen
Write-Host "=== Cleaning build/docs/latex ===" -ForegroundColor Cyan
if (Test-Path "$root\build\docs\latex") {
    Remove-Item "$root\build\docs\latex\*" -Recurse -Force -ErrorAction SilentlyContinue
}

Write-Host "=== Running Doxygen ===" -ForegroundColor Cyan
& $doxygen $doxyfile
if ($LASTEXITCODE -ne 0) { Write-Error "Doxygen failed"; exit 1 }

# Step 2 — strip all chapters except "Class Documentation" from refman.tex
Write-Host "=== Patching refman.tex ===" -ForegroundColor Cyan

$lines  = Get-Content $refman
$result = [System.Collections.Generic.List[string]]::new()

$insideGenerated = $false
$insideClass     = $false
$skip            = $false

foreach ($line in $lines) {
    if ($line -match '%--- Begin generated contents ---') {
        $insideGenerated = $true
        $result.Add($line)
        continue
    }
    if ($line -match '%--- End generated contents ---') {
        $insideGenerated = $false
        $insideClass     = $false
        $result.Add($line)
        continue
    }

    if ($insideGenerated) {
        if ($line -match '\\chapter\{Class Documentation\}') {
            $insideClass = $true
            $skip        = $false
        } elseif ($line -match '\\chapter\{') {
            $insideClass = $false
            $skip        = $true
        }

        if (-not $skip) {
            $result.Add($line)
        }
        continue
    }

    $result.Add($line)
}

[System.IO.File]::WriteAllLines($refman, $result)
Write-Host "Kept only 'Class Documentation' chapter." -ForegroundColor Green

# Step 2b — strip subsections from each class/struct tex file
Write-Host "=== Stripping subsections from class/struct files ===" -ForegroundColor Cyan

$skipPatterns = @(
    '\\doxysubsection\{Detailed Description',
    '\\doxysubsection\{Constructor',
    '\\doxysubsection\{Member'
)

$utf8NoBom = [System.Text.UTF8Encoding]::new($false)

Get-ChildItem "$root\build\docs\latex" -Filter "*.tex" |
    Where-Object { $_.Name -match '^(class_|struct_)' } |
    ForEach-Object {
        # Remove U+0098 (C2 98) control chars inserted by Doxygen
        $bytes   = [System.IO.File]::ReadAllBytes($_.FullName)
        $cleaned = [System.Collections.Generic.List[byte]]::new($bytes.Length)
        for ($i = 0; $i -lt $bytes.Length; $i++) {
            if ($bytes[$i] -eq 0xC2 -and ($i + 1) -lt $bytes.Length -and $bytes[$i+1] -eq 0x98) {
                $i++; continue
            }
            $cleaned.Add($bytes[$i])
        }
        $text = $utf8NoBom.GetString($cleaned.ToArray())
        $src  = $text -split "`r?`n"

        $out     = [System.Collections.Generic.List[string]]::new()
        $skipSub = $false

        foreach ($line in $src) {
            if ($line -match '\\doxysubsection\{') {
                $skipSub = [bool]($skipPatterns | Where-Object { $line -match $_ })
            }
            if (-not $skipSub) { $out.Add($line) }
        }

        [System.IO.File]::WriteAllLines($_.FullName, $out, $utf8NoBom)
    }

Write-Host "Subsections stripped." -ForegroundColor Green

# Remove all stale graph/diagram PDFs from previous builds
Get-ChildItem "$root\build\docs\latex" -Filter "*.pdf" -ErrorAction SilentlyContinue |
    Where-Object { $_.Name -ne "refman.pdf" } |
    Remove-Item -Force

# Step 3 — compile LaTeX -> PDF
Write-Host "=== Compiling LaTeX ===" -ForegroundColor Cyan
$env:LATEX_CMD = $lualatex
$env:MKIDX_CMD = $makeindex
& cmd.exe /c $makebat
if ($LASTEXITCODE -ne 0) { Write-Error "make.bat failed"; exit 1 }

# Step 4 — move PDF to docs/ and remove build/docs/latex/
$pdf    = "$root\build\docs\latex\refman.pdf"
$target = "$root\docs\InjectorGPN_docs.pdf"
if (Test-Path $pdf) {
    Copy-Item $pdf $target -Force
    Remove-Item "$root\build\docs\latex" -Recurse -Force

    # Clean LaTeX aux files written next to latex_header.tex
    Get-ChildItem "$PSScriptRoot" -Exclude "*.tex","*.ps1","Doxyfile","*.in" -ErrorAction SilentlyContinue |
        Remove-Item -Force

    $size = [math]::Round((Get-Item $target).Length / 1MB, 2)
    Write-Host "=== Done: $target ($size MB) ===" -ForegroundColor Green
} else {
    Write-Error "PDF not found - check build\docs\latex\refman.log"
    exit 1
}
