# Builds docs/html/ with Doxygen Awesome theme and places redirect at docs/index.html

$root      = Split-Path $PSScriptRoot -Parent
$doxyfile  = "$root\build\.doxygen\Doxyfile-html"

$_cmd = Get-Command doxygen -ErrorAction SilentlyContinue
$doxygen = if ($_cmd) { $_cmd.Source } else { "E:\Program Files\doxygen\bin\doxygen.exe" }

if (-not (Test-Path $doxyfile)) {
    Write-Error "Doxyfile-html not found at $doxyfile. Run cmake first."
    exit 1
}

# Step 1 — clean previous HTML output
Write-Host "=== Cleaning docs/html ===" -ForegroundColor Cyan
if (Test-Path "$root\docs\html") {
    Remove-Item "$root\docs\html" -Recurse -Force
}

# Step 2 — run Doxygen
Write-Host "=== Running Doxygen ===" -ForegroundColor Cyan
& $doxygen $doxyfile
if ($LASTEXITCODE -ne 0) { Write-Error "Doxygen failed"; exit 1 }

# Step 3 — create redirect index.html in docs/
Write-Host "=== Creating redirect index.html ===" -ForegroundColor Cyan
$redirect = @'
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8"/>
  <meta http-equiv="refresh" content="0; url=html/index.html"/>
  <title>InjectorGPN Documentation</title>
</head>
<body>
  <p>Redirecting to <a href="html/index.html">documentation</a>...</p>
</body>
</html>
'@
[System.IO.File]::WriteAllText("$root\docs\index.html", $redirect)

Write-Host "=== Done: $root\docs\index.html ===" -ForegroundColor Green
