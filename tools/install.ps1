# Copies the built SDK into MX Bikes\plugins, with -Examples the three examples as well, or removes it with -Uninstall.
param([string]$Game, [switch]$Examples, [switch]$Uninstall)
$ErrorActionPreference = 'Stop'
if (-not $Game) {
    $steam = (Get-ItemProperty 'HKCU:\Software\Valve\Steam' -ErrorAction SilentlyContinue).SteamPath
    $libraries = @($steam)
    $vdf = Join-Path $steam 'steamapps\libraryfolders.vdf'
    if (Test-Path $vdf) { $libraries += [regex]::Matches((Get-Content $vdf -Raw), '"path"\s+"([^"]+)"') | ForEach-Object { $_.Groups[1].Value -replace '\\\\', '\' } }
    $Game = $libraries | ForEach-Object { Join-Path $_ 'steamapps\common\MX Bikes' } | Where-Object { Test-Path (Join-Path $_ 'mxbikes.exe') } | Select-Object -First 1
}
if (-not $Game -or -not (Test-Path (Join-Path $Game 'mxbikes.exe'))) { throw 'MX Bikes was not found. Use: install.bat -Game "D:\...\MX Bikes"' }
if (Get-Process mxbikes -ErrorAction SilentlyContinue) { throw 'Close MX Bikes first.' }
$plugins = Join-Path $Game 'plugins'
if ($Uninstall) {
    Remove-Item (Join-Path $plugins 'mxbsdk.dlo') -ErrorAction SilentlyContinue
    Write-Host "Removed mxbsdk.dlo. Your mods and settings are still in $plugins\mxbsdk"
    exit 0
}
$built = Join-Path $PSScriptRoot '..\build\plugins'
if (-not (Test-Path (Join-Path $built 'mxbsdk.dlo'))) { throw 'Run build.bat first.' }
$mods = Join-Path $plugins 'mxbsdk\mods'
New-Item -ItemType Directory -Force $mods | Out-Null
Copy-Item (Join-Path $built 'mxbsdk.dlo') $plugins -Force
if ($Examples) { foreach ($mod in 'speedometer', 'chams', 'bike_tuner') { Copy-Item (Join-Path $built "examples\$mod.dll") $mods -Force } }
Write-Host "Installed to $plugins"
