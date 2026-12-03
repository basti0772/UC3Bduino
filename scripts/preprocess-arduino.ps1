# SPDX-License-Identifier: MIT
#Requires -Version 5.1
# Windows PowerShell -File splits native arguments such as -IC:\path at the
# colon even without a param block. Recover the original process argv instead.
$processArguments = [Environment]::GetCommandLineArgs()
$fileIndex = -1
for ($i = 0; $i -lt $processArguments.Length; ++$i) {
    if ($processArguments[$i] -ieq '-File') { $fileIndex = $i; break }
}
$ErrorActionPreference = 'Stop'
try {
    if ($fileIndex -lt 0 -or $processArguments.Length -lt $fileIndex + 4) {
        throw 'Invoke this preprocessor through powershell.exe -File.'
    }
    $compilerArguments = $processArguments[($fileIndex+2)..($processArguments.Length-1)]
    if ($compilerArguments.Count -lt 2) { throw 'Expected compiler executable and preprocessing arguments.' }
    . (Join-Path $PSScriptRoot 'installation-common.ps1')
    $result = Invoke-Uc3Process -Program $compilerArguments[0] -Arguments $compilerArguments[1..($compilerArguments.Count-1)] -AllowFailure
    [Console]::Out.Write($result.Output)
    # GCC 4.3 omits both 'fatal' and the include source line that Arduino CLI
    # uses for library discovery. Adapt only its missing-header diagnostic.
    $errors = [regex]::Replace($result.Errors,
        '(?m)^(.+:\d+(?::\d+)?:)\s+error:\s+([^:\r\n]+): No such file or directory\s*$',
        '$1 fatal error: $2: No such file or directory' + "`n" + '#include <$2>' + "`n")
    [Console]::Error.Write($errors)
    exit $result.ExitCode
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 1
}
