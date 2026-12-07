param([string]$Configuration = "Debug", [switch]$Check)
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
$exe = Join-Path $root "build\$Configuration\UARMS.exe"
if (!(Test-Path $exe)) { throw "Build UARMS.sln in Visual Studio first. Missing: $exe" }
$dsn = Read-Host "ODBC DSN name (Enter = UARMS)"
if (!$dsn) { $dsn = "UARMS" }
$user = Read-Host "MySQL username (Enter = uarms_app)"
if (!$user) { $user = "uarms_app" }
$secure = Read-Host "MySQL password (demo setup uses DbSample!26)" -AsSecureString
$pointer = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($secure)
$old = $env:UARMS_CONNECTION_STRING
try {
 Add-Type -AssemblyName System.Data
 $builder = New-Object System.Data.Odbc.OdbcConnectionStringBuilder
 $builder["DSN"] = $dsn
 $builder["UID"] = $user
 $builder["PWD"] = [Runtime.InteropServices.Marshal]::PtrToStringBSTR($pointer)
 $env:UARMS_CONNECTION_STRING = $builder.ConnectionString
 $options = @{ FilePath = $exe; Wait = $true; PassThru = $true; WorkingDirectory = $root }
 if ($Check) { $options["ArgumentList"] = "--check" }
 $process = Start-Process @options
 if ($process.ExitCode -ne 0) { throw "Application/checks exited with code $($process.ExitCode)." }
 if ($Check) { Get-Content (Join-Path $root "Windows_Service_Checks.txt") }
} finally {
 $env:UARMS_CONNECTION_STRING = $old
 [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($pointer)
 $builder = $null
 $secure.Dispose()
}
