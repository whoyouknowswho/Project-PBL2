$ErrorActionPreference = "Stop"
Set-Location -LiteralPath $PSScriptRoot
Stop-Process -Name QuanLyNhaHangGUI -Force -ErrorAction SilentlyContinue
Start-Sleep -Milliseconds 200

$sources = @(Get-ChildItem main.cpp,Module*/*.cpp | ForEach-Object FullName)
$objDir = Join-Path $PSScriptRoot ".build"
New-Item -ItemType Directory -Path $objDir -Force | Out-Null
try {
    $objs = @()
    foreach ($src in $sources) {
        $obj = Join-Path $objDir ([System.IO.Path]::GetFileNameWithoutExtension($src) + ".o")
        & g++ -std=c++14 -O2 -Wall -Wextra -c $src -o $obj
        if ($LASTEXITCODE -ne 0) { throw "Bien dich that bai: $src" }
        $objs += $obj
    }
    $resObj = Join-Path $objDir "pbl2-gui-res.o"
    & windres -I Module7_CuaSo Module7_CuaSo/UngDung.rc -o $resObj
    if ($LASTEXITCODE -ne 0) { throw "Bien dich tai nguyen that bai." }
    & g++ -static -mwindows -s @objs $resObj -lcomctl32 -lcomdlg32 -lgdi32 -luxtheme -lgdiplus -lole32 -o QuanLyNhaHangGUI.exe
    if ($LASTEXITCODE -ne 0) { throw "Build that bai." }
} finally {
    Remove-Item -LiteralPath $objDir -Recurse -Force -ErrorAction SilentlyContinue
}
Write-Host "Build thanh cong: $PSScriptRoot\QuanLyNhaHangGUI.exe"
