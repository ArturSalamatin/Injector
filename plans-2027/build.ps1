# Builds main.pdf and work-plan.pdf. Use -Documents details for the detailed version.
# Requires LuaLaTeX, fontspec, polyglossia and the fonts specified in main.tex.
[CmdletBinding()]
param(
    [ValidateSet('main', 'work-plan', 'details')]
    [string[]]$Documents = @('main', 'work-plan')
)

$ErrorActionPreference = 'Stop'
$compiler = Get-Command lualatex -ErrorAction Stop
$outputDirectory = Join-Path $PSScriptRoot 'build'
New-Item -ItemType Directory -Path $outputDirectory -Force | Out-Null

Push-Location $PSScriptRoot
try {
    $compilerArguments = @(
        '-interaction=nonstopmode',
        '-halt-on-error',
        '-file-line-error',
        '-no-shell-escape',
        '-output-directory=build'
    )
    if ($compiler.Source -match 'MiKTeX') {
        # Do not install packages implicitly during a document build.
        $compilerArguments = @('--disable-installer') + $compilerArguments
    }
    foreach ($document in $Documents) {
        $documentArguments = $compilerArguments + @("$document.tex")
        for ($pass = 1; $pass -le 3; $pass++) {
            $transcript = Join-Path $outputDirectory "$document-pass-$pass.txt"
            & $compiler.Source @documentArguments 2>&1 | Out-File -LiteralPath $transcript -Encoding utf8
            if ($LASTEXITCODE -ne 0) {
                Get-Content -LiteralPath $transcript -Tail 35
                throw "LuaLaTeX failed for $document on pass $pass. See $transcript"
            }
        }
        $sourcePdf = Join-Path $outputDirectory "$document.pdf"
        $targetPdf = Join-Path $PSScriptRoot "$document.pdf"
        Copy-Item -LiteralPath $sourcePdf -Destination $targetPdf -Force
        Write-Output "Built: $targetPdf"
    }
}
finally {
    Pop-Location
}
