# SPDX-License-Identifier: MIT
#Requires -Version 5.1
[CmdletBinding()]
param(
    [string]$ToolRoot = (Join-Path $env:LOCALAPPDATA 'UC3Bduino/tools/atmel-2.4.2-dfu-1.1.0'),
    [string]$MediaDirectory,
    [switch]$Offline,
    [string]$ToolchainPath, [string]$DfuToolPath,
    [ValidateRange(1,65535)][int]$UsbVendorId,
    [ValidateRange(1,65535)][int]$UsbProductId,
    [ValidateSet('Unconfirmed','AT32UC3B0256')][string]$LegacyDevice = 'Unconfirmed',
    [switch]$EnableLegacyAutoUpload
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$platform = Split-Path -Parent $PSScriptRoot
$settings = Join-Path $platform 'platform.local.txt'
$configure = Join-Path $PSScriptRoot 'setup-boards-manager.ps1'
if (!(Test-Path -LiteralPath (Join-Path $platform 'platform.txt'))) {
    throw 'Run this script from the installed UC3Bduino core tools directory.'
}
foreach ($folder in @($env:ProgramFiles, (Join-Path $env:LOCALAPPDATA 'Programs'))) {
    $ide = Join-Path $folder 'Arduino IDE/Arduino IDE.exe'
    if (Test-Path -LiteralPath $ide) { Write-Host "Arduino IDE found at $ide"; break }
}
Write-Host "Configuring Arduino platform $platform"
$options = @{}
foreach ($key in 'UsbVendorId','UsbProductId','LegacyDevice','EnableLegacyAutoUpload') {
    if ($PSBoundParameters.ContainsKey($key)) { $options[$key] = $PSBoundParameters[$key] }
}
if ($ToolchainPath -or $DfuToolPath) {
    if (!$ToolchainPath -or !$DfuToolPath) { throw 'Provide both -ToolchainPath and -DfuToolPath for manual setup.' }
    & $configure -ToolchainPath $ToolchainPath -DfuToolPath $DfuToolPath @options
    return
}
$ToolRoot = [IO.Path]::GetFullPath($ToolRoot)
$rows = Get-Content -LiteralPath (Join-Path $PSScriptRoot 'tool-files.txt')
function Test-ToolFiles([string]$Folder) {
    $sha = [Security.Cryptography.SHA256]::Create()
    try {
        foreach ($row in $rows) {
            $name,$offset,$packed,$size,$expected = $row.Split('|')
            $path = Join-Path $Folder $name
            if (![IO.File]::Exists($path)) { throw "Missing $name in $Folder. Choose a fresh -ToolRoot." }
            $file = [IO.File]::OpenRead($path)
            try {
                if ($file.Length -ne [int]$size -or
                    [BitConverter]::ToString($sha.ComputeHash($file)).Replace('-','') -ne $expected) {
                    throw "Damaged file $name in $Folder. Choose a fresh -ToolRoot."
                }
            } finally { $file.Dispose() }
        }
    } finally { $sha.Dispose() }
}
function Get-Original([string]$Url, [long]$Length, [string]$Hash) {
    $name = [IO.Path]::GetFileName($Url)
    $path = Join-Path $media $name
    if (![IO.File]::Exists($path)) {
        if ($Offline -or $MediaDirectory) { throw "Missing $path. Supply both original downloads or allow online setup." }
        Write-Host "Downloading $Url"
        $client = New-Object Net.WebClient
        try { $client.DownloadFile($Url,$path) }
        catch { throw "Download failed. Check HTTPS access or use -MediaDirectory. $Url $_" }
        finally { $client.Dispose() }
    }
    $sha = [Security.Cryptography.SHA256]::Create()
    $file = [IO.File]::OpenRead($path)
    try { $actual = [BitConverter]::ToString($sha.ComputeHash($file)).Replace('-','') }
    finally { $file.Dispose(); $sha.Dispose() }
    if ((Get-Item -LiteralPath $path).Length -ne $Length -or $actual -ne $Hash) {
        throw "Unexpected size or SHA-256 for $name. Stop and verify the source. Never run this file."
    }
    return $path
}
function Expand-Compiler([byte[]]$Image, [string]$Folder) {
    foreach ($row in $rows) {
        $name,$offset,$packed,$size,$expected = $row.Split('|')
        if ($name.StartsWith('dfu/')) { continue }
        if ($name -notmatch '^(bin|avr32|lib|libexec)/[a-zA-Z0-9_+./-]+$' -or $name.Contains('..')) {
            throw "Unexpected tool path $name"
        }
        $dest = Join-Path $Folder $name
        [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($dest))
        $stream = [IO.File]::Open($dest,[IO.FileMode]::CreateNew)
        try {
            # Verified InstallShield 2.4.2 payload only. Each raw Deflate block has a uint16 LE length.
            $pos = [int]$offset
            $end = $pos + [int]$packed
            while ($pos -lt $end) {
                $n = [BitConverter]::ToUInt16($Image,$pos)
                $pos += 2
                if (!$n -or $pos+$n -gt $end) { throw "Invalid compressed block for $name" }
                $inputBlock = [IO.MemoryStream]::new($Image,$pos,$n,$false)
                $decoder = [IO.Compression.DeflateStream]::new($inputBlock,[IO.Compression.CompressionMode]::Decompress)
                try { $decoder.CopyTo($stream) }
                finally { $decoder.Dispose(); $inputBlock.Dispose() }
                $pos += $n
            }
        } finally { $stream.Dispose() }
    }
}
if (Test-Path -LiteralPath $ToolRoot) {
    Write-Host 'Checking cached tools without downloading...'
    Test-ToolFiles $ToolRoot
} else {
    $tmp = Join-Path ([IO.Path]::GetTempPath()) ([guid]::NewGuid().ToString('N'))
    [void][IO.Directory]::CreateDirectory($tmp)
    $media = if ($MediaDirectory) { $MediaDirectory } else { $tmp }
    $stage = $ToolRoot + '.partial-' + [guid]::NewGuid().ToString('N')
    $tls = [Net.ServicePointManager]::SecurityProtocol
    try {
        [Net.ServicePointManager]::SecurityProtocol = $tls -bor [Net.SecurityProtocolType]::Tls12
        $exe = Get-Original 'https://ww1.microchip.com/downloads/archive/avr32-gnu-toolchain-2.4.2-setup.exe' 51312781 '367ad80c64daaa3a5749d70eea56acac611c440eaf057214384dd59be74db13b'
        $zip = Get-Original 'https://github.com/dfu-programmer/dfu-programmer/releases/download/v1.1.0/dfu-programmer-x64-1.1.0.zip' 423421 '0ab135fd9f7c54d142fdd9112f2183d82f5a362032dc3d52860a84756fe96e27'
        Write-Host 'Extracting verified files without launching the installer...'
        Expand-Compiler ([IO.File]::ReadAllBytes($exe)) $stage
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        [IO.Compression.ZipFile]::ExtractToDirectory($zip,(Join-Path $stage 'dfu'))
        Test-ToolFiles $stage
        [IO.Directory]::Move($stage,$ToolRoot)
    } finally {
        [Net.ServicePointManager]::SecurityProtocol = $tls
        Remove-Item -LiteralPath $tmp -Recurse -Force
    }
}
if ((Test-Path -LiteralPath $settings) -and !$options.Count) {
    Write-Host 'Existing platform.local.txt preserved. Check its paths or use explicit setup options to reconfigure.'
    return
}
& $configure -ToolchainPath $ToolRoot -DfuToolPath (Join-Path $ToolRoot 'dfu/dfu-programmer.exe') @options
Write-Host 'UC3Bduino ready. Restart Arduino IDE, select AT32UC3B0256 and the correct crystal, then verify Blink.'
