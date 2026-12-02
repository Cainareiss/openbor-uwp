param(
    [string]$BuildDirectory = 'build-uwp',
    [string]$OutputDirectory = 'artifacts/package'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
Set-Location $root
$exe = Join-Path $BuildDirectory 'Release/OpenBOR-UWP.exe'
if (!(Test-Path $exe)) { throw "No compiled UWP engine at $exe; refusing to package" }
$sdk = Get-ChildItem "${env:ProgramFiles(x86)}/Windows Kits/10/bin" -Directory |
    Where-Object { Test-Path "$($_.FullName)/x64/makeappx.exe" } |
    Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
if (!$sdk) { throw 'Windows SDK packaging tools not found' }
$makeappx = "$($sdk.FullName)/x64/makeappx.exe"
$signtool = "$($sdk.FullName)/x64/signtool.exe"
$stage = Join-Path $BuildDirectory 'msix-stage'
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
New-Item -ItemType Directory $stage, $OutputDirectory -Force | Out-Null
Copy-Item $exe $stage
$deps = Join-Path $PSScriptRoot 'vcpkg_installed/x64-openbor-uwp'
$dlls = Get-ChildItem "$deps/bin/*.dll"
if (!$dlls) { throw 'UWP runtime DLLs not found' }
Copy-Item $dlls.FullName $stage
Copy-Item "$PSScriptRoot/Assets" $stage -Recurse
New-Item -ItemType Directory "$stage/Licenses" -Force | Out-Null
Copy-Item "$PSScriptRoot/font/LICENSE.txt" "$stage/Licenses/DejaVu.txt"
Copy-Item 'LICENSE' "$stage/Licenses/OpenBOR.txt"
Get-ChildItem "$deps/share/*/copyright" | ForEach-Object {
    Copy-Item $_.FullName "$stage/Licenses/$($_.Directory.Name).txt"
}
[xml]$manifest = Get-Content "$PSScriptRoot/Package.appxmanifest"
$revision = if ($env:GITHUB_RUN_NUMBER) { [int]$env:GITHUB_RUN_NUMBER } else { 1 }
if ($revision -gt 65535 -or $revision -lt 1) { throw 'MSIX revision out of range' }
$manifest.Package.Identity.Version = "4.0.7533.$revision"
$manifest.Save((Join-Path (Resolve-Path $stage) 'AppxManifest.xml'))
$package = Join-Path $OutputDirectory "OpenBOR-UWP-4.0.7533.$revision-x64.msix"
& $makeappx pack /d $stage /p $package /o
if ($LASTEXITCODE) { throw 'MakeAppx validation or packaging failed' }

# Only a disposable development certificate. Never upload its private key.
$cert = $null
try {
    $cert = New-SelfSignedCertificate -Type Custom -Subject 'CN=Cainareiss.OpenBOR.Test' `
        -KeyUsage DigitalSignature -KeyAlgorithm RSA -KeyLength 2048 -HashAlgorithm SHA256 `
        -CertStoreLocation 'Cert:\CurrentUser\My' `
        -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}') `
        -NotAfter (Get-Date).AddMonths(6)
    $certFile = Join-Path $OutputDirectory 'OpenBOR-UWP-Test.cer'
    Export-Certificate -Cert $cert -FilePath $certFile | Out-Null
    & $signtool sign /fd SHA256 /s My /sha1 $cert.Thumbprint $package
    if ($LASTEXITCODE) { throw 'MSIX signing failed' }
    # App-package test certificates belong in TrustedPeople. Importing into
    # the current user's Root store can wait for an invisible consent dialog
    # on a headless runner.
    Write-Host 'Trusting this test certificate temporarily in LocalMachine/TrustedPeople'
    Import-Certificate -FilePath $certFile -CertStoreLocation 'Cert:\LocalMachine\TrustedPeople' | Out-Null
    Write-Host 'Verifying the MSIX signature'
    & $signtool verify /pa /v $package
    if ($LASTEXITCODE) { throw 'MSIX signature verification failed' }
} finally {
    if ($cert) {
        Remove-Item "Cert:\LocalMachine\TrustedPeople\$($cert.Thumbprint)" -ErrorAction SilentlyContinue
        Remove-Item "Cert:\CurrentUser\My\$($cert.Thumbprint)" -ErrorAction SilentlyContinue
    }
}
$vs = $env:VS_INSTALL
if (!$vs) {
    $vs = & "${env:ProgramFiles(x86)}/Microsoft Visual Studio/Installer/vswhere.exe" -latest -products '*' -property installationPath
}
$vclibs = Get-ChildItem "$vs/VC/Redist/MSVC" -Recurse -Filter 'Microsoft.VCLibs.x64.14.00.appx' |
    Where-Object { $_.FullName -notmatch '[\\/]Debug[\\/]' } | Select-Object -First 1
if (!$vclibs) {
    $sdkRedist = "${env:ProgramFiles(x86)}/Microsoft SDKs/Windows Kits/10/ExtensionSDKs/Microsoft.VCLibs/14.0/Appx/Retail/x64/Microsoft.VCLibs.x64.14.00.appx"
    $vclibs = Get-Item $sdkRedist -ErrorAction SilentlyContinue
}
if (!$vclibs) { throw 'UWP VCLibs framework package missing from Visual Studio redist' }
New-Item -ItemType Directory "$OutputDirectory/Dependencies/x64" -Force | Out-Null
Copy-Item $vclibs.FullName "$OutputDirectory/Dependencies/x64"
Copy-Item "$PSScriptRoot/README.md" "$OutputDirectory/README.md"
Get-FileHash $package -Algorithm SHA256 | Format-List | Out-File "$OutputDirectory/SHA256.txt"
