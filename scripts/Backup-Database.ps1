param([string]$User = "root", [string]$Output = "")
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
if (!$Output) { $Output = Join-Path $root "sql\backup.sql" }
# MySQL prompts for the password. --result-file avoids PowerShell output-encoding changes.
& mysqldump --host=127.0.0.1 --user=$User --password --single-transaction --routines --triggers --databases uarms_complete --result-file=$Output
if ($LASTEXITCODE -ne 0) { throw "Database backup failed." }
Write-Host "Backup saved to $Output"
