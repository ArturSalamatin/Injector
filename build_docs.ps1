# Builds refman.pdf containing only Chapter "Class Documentation"

$root      = $PSScriptRoot
$doxyfile  = "$root\Doxyfile"
$refman    = "$root\docs\latex\refman.tex"
$makebat   = "$root\docs\latex\make.bat"
$doxygen   = "E:\Program Files\doxygen\bin\doxygen.exe"
$lualatex  = "C:\Users\Artur\AppData\Local\Programs\MiKTeX\miktex\bin\x64\lualatex.exe"
$makeindex = "C:\Users\Artur\AppData\Local\Programs\MiKTeX\miktex\bin\x64\makeindex.exe"

# Step 1 — clean previous LaTeX output and run Doxygen
Write-Host "=== Cleaning docs/latex ===" -ForegroundColor Cyan
if (Test-Path "$root\docs\latex") {
    Remove-Item "$root\docs\latex\*" -Recurse -Force -ErrorAction SilentlyContinue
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

Set-Content $refman $result -Encoding UTF8
Write-Host "Kept only 'Class Documentation' chapter." -ForegroundColor Green

# Remove all stale graph/diagram PDFs from previous builds (generated when HAVE_DOT=YES)
Get-ChildItem "$root\docs\latex" -Filter "*.pdf" -ErrorAction SilentlyContinue |
    Where-Object { $_.Name -ne "refman.pdf" } |
    Remove-Item -Force

# Step 3 — compile LaTeX -> PDF
Write-Host "=== Compiling LaTeX ===" -ForegroundColor Cyan
$env:LATEX_CMD = $lualatex
$env:MKIDX_CMD = $makeindex
& cmd.exe /c $makebat
if ($LASTEXITCODE -ne 0) { Write-Error "make.bat failed"; exit 1 }

# Step 4 — report
$pdf = "$root\docs\latex\refman.pdf"
if (Test-Path $pdf) {
    $size = [math]::Round((Get-Item $pdf).Length / 1MB, 2)
    Write-Host "=== Done: $pdf ($size MB) ===" -ForegroundColor Green
} else {
    Write-Error "PDF not found - check docs\latex\refman.log"
    exit 1
}
