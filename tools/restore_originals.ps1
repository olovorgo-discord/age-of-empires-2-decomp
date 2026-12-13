param(
    [Parameter()]
    [string]$InstallRoot = 'C:\Program Files (x86)\Microsoft Games\Age of Empires II',

    [Parameter()]
    [string]$RepositoryRoot = ''
)

$ErrorActionPreference = 'Stop'

if ([string]::IsNullOrWhiteSpace($RepositoryRoot)) {
    $RepositoryRoot = Split-Path -Parent $PSScriptRoot
}

$targetRoot = Join-Path $RepositoryRoot 'orig\AGE2_X1_1_0C_EN'
New-Item -ItemType Directory -Force -Path $targetRoot | Out-Null

$files = @(
    @{
        Source = Join-Path $InstallRoot 'Age2_X1\age2_x1.exe'
        Destination = Join-Path $targetRoot 'age2_x1.exe'
        Size = 344863
        SHA256 = '83F79C176160C2F246BB61ADBAE665753AFF66DCFB72011FBE9D8D5F225E6B9F'
        Role = 'retail SafeDisc loader'
    },
    @{
        Source = Join-Path $InstallRoot 'Age2_X1\age2_x1.icd'
        Destination = Join-Path $targetRoot 'age2_x1.icd'
        Size = 2699309
        SHA256 = 'A57EE3B6B2A0E5AC566DB215F846E73FC659E69FA0CAAF72E111167777514E11'
        Role = 'retail SafeDisc-protected game image'
    },
    @{
        Source = Join-Path $InstallRoot 'age2_x1.exe'
        Destination = Join-Path $targetRoot 'age2_x1.unwrapped.exe'
        Size = 2699309
        SHA256 = 'DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E'
        Role = 'readable local 1.0c game image'
    }
)

foreach ($file in $files) {
    if (-not (Test-Path -LiteralPath $file.Source)) {
        throw "Missing $($file.Role) at $($file.Source)"
    }

    $item = Get-Item -LiteralPath $file.Source
    if ($item.Length -ne $file.Size) {
        throw "Unexpected size for $($file.Role). Expected $($file.Size), found $($item.Length)."
    }

    $actualHash = (Get-FileHash -LiteralPath $file.Source -Algorithm SHA256).Hash
    if ($actualHash -ne $file.SHA256) {
        throw "Unexpected SHA-256 for $($file.Role). Expected $($file.SHA256), found $actualHash."
    }

    Copy-Item -LiteralPath $file.Source -Destination $file.Destination -Force
    $destinationHash = (Get-FileHash -LiteralPath $file.Destination -Algorithm SHA256).Hash
    if ($destinationHash -ne $file.SHA256) {
        throw "Copy verification failed for $($file.Destination)."
    }

    Write-Host "Restored $($file.Role)"
    Write-Host "  $($file.Destination)"
    Write-Host "  $actualHash"
}

Write-Host "All local The Conquerors 1.0c reference binaries are restored and verified."
