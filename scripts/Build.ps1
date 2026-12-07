param([string]$Configuration = "Debug")
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
& msbuild (Join-Path $root "UARMS.sln") /m /p:Configuration=$Configuration /p:Platform=x64
if ($LASTEXITCODE -ne 0) { throw "Build failed. Use a Visual Studio Developer PowerShell with C++/CLI installed." }
