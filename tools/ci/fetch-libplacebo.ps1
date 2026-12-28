# Download the unmodified MSYS2 UCRT64 libplacebo build and its runtime DLLs.
# Headers are extracted for compilation only. The DLLs are not modified.
# Each package is checked against the SHA-256 in the MSYS2 repository database
# and against the detached signature from that repository.

$ErrorActionPreference = "Stop"

$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$Mirror = "https://repo.msys2.org/mingw/ucrt64"
$PinnedName = "mingw-w64-ucrt-x86_64-libplacebo"
$PinnedVersion = "7.387.0-1"
$PinnedFile = "$PinnedName-$PinnedVersion-any.pkg.tar.zst"
$PinnedSha256 = "e30ab96249a06a18012d93b88318fe0ddb04e815fda0310bcf3d5dc0f4ba0131"
$PackagerKeys = @(
    "5F944B027F7FE2091985AA2EFA11531AA0AA7F57",
    "87771331B3F1FF5263856A6D974C8BE49078F532"
)

$Work = Join-Path $env:TEMP "tvtest-libplacebo-fetch"
$Sdk = Join-Path $RepoRoot "third_party\libplacebo-sdk"
$Runtime = Join-Path $RepoRoot "Codecs\libplacebo"
$SevenZip = "C:\Program Files\7-Zip\7z.exe"
if (-not (Test-Path $SevenZip)) {
    $cmd = Get-Command 7z -ErrorAction SilentlyContinue
    if ($cmd) { $SevenZip = $cmd.Source } else { throw "7-Zip is required to unpack MSYS2 packages." }
}

function Get-BashPath([string]$Path) {
    $full = [System.IO.Path]::GetFullPath($Path)
    return "/" + $full.Substring(0, 1).ToLowerInvariant() + $full.Substring(2).Replace("\", "/")
}

function Invoke-Download([string]$Url, [string]$OutFile) {
    $dir = Split-Path $OutFile -Parent
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    & curl.exe -fsSL --retry 4 --retry-delay 2 $Url -o $OutFile
    if ($LASTEXITCODE -ne 0) { throw "Download failed: $Url" }
}

function Expand-Zst([string]$Archive, [string]$Destination) {
    New-Item -ItemType Directory -Force -Path $Destination | Out-Null
    & $SevenZip x -y "-o$Destination" $Archive | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "Could not extract $Archive" }
    $tar = Get-ChildItem $Destination -Filter "*.tar" | Select-Object -First 1
    if ($tar) {
        $inner = Join-Path $Destination "tar"
        New-Item -ItemType Directory -Force -Path $inner | Out-Null
        & $SevenZip x -y "-o$inner" $tar.FullName | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "Could not extract $($tar.FullName)" }
        return $inner
    }
    return $Destination
}

function Read-Desc([string]$DescPath) {
    $map = @{}
    $key = $null
    foreach ($line in Get-Content -LiteralPath $DescPath) {
        if ($line -match '^%([A-Z0-9]+)%$') {
            $key = $Matches[1]
            if (-not $map.ContainsKey($key)) { $map[$key] = New-Object System.Collections.Generic.List[string] }
        } elseif ($key -and $line.Trim().Length -gt 0) {
            $map[$key].Add($line.Trim())
        }
    }
    return $map
}

function Get-DependName([string]$Depend) {
    return ($Depend -split '[<>=]')[0].Trim()
}

if (Test-Path $Work) { Remove-Item $Work -Recurse -Force }
New-Item -ItemType Directory -Force -Path $Work | Out-Null

Invoke-Download "$Mirror/ucrt64.db.tar.zst" (Join-Path $Work "ucrt64.db.tar.zst")
$dbRoot = Expand-Zst (Join-Path $Work "ucrt64.db.tar.zst") (Join-Path $Work "db")

$packages = @{}
$provides = @{}
Get-ChildItem $dbRoot -Directory | ForEach-Object {
    $desc = Join-Path $_.FullName "desc"
    if (Test-Path $desc) {
        $info = Read-Desc $desc
        if ($info.ContainsKey("NAME") -and $info["NAME"].Count -gt 0) {
            $packages[$info["NAME"][0]] = $info
            if ($info.ContainsKey("PROVIDES")) {
                foreach ($item in $info["PROVIDES"]) {
                    $provides[(Get-DependName $item)] = $info["NAME"][0]
                }
            }
        }
    }
}

function Resolve-PackageName([string]$Name) {
    if ($packages.ContainsKey($Name)) { return $Name }
    if ($provides.ContainsKey($Name)) { return $provides[$Name] }
    return $Name
}

if (-not $packages.ContainsKey($PinnedName)) { throw "The MSYS2 database does not contain $PinnedName." }
$dbVersion = $packages[$PinnedName]["VERSION"][0]
$dbFile = $packages[$PinnedName]["FILENAME"][0]
$dbHash = $packages[$PinnedName]["SHA256SUM"][0].ToLowerInvariant()
if ($dbVersion -ne $PinnedVersion -or $dbFile -ne $PinnedFile) {
    throw "Pinned libplacebo $PinnedVersion is not the database package ($dbVersion, $dbFile). Update the pin after reviewing the new package."
}
if ($dbHash -ne $PinnedSha256) {
    throw "MSYS2 database SHA-256 for $PinnedFile is $dbHash, expected $PinnedSha256."
}

$keyring = Join-Path $Work "msys2.gpg"
Invoke-Download "https://raw.githubusercontent.com/msys2/MSYS2-keyring/master/msys2.gpg" $keyring

$bash = "C:\Program Files\Git\bin\bash.exe"
if (-not (Test-Path $bash)) { throw "Git Bash is required to verify MSYS2 package signatures." }

function Test-PackageSignature([string]$PackagePath, [string]$SignaturePath) {
    $script = Join-Path $Work "verify-one.sh"
    $homeDir = Join-Path $Work "gnupg"
    $text = @"
set -euo pipefail
export GNUPGHOME="$(Get-BashPath $homeDir)"
rm -rf "`$GNUPGHOME"
mkdir -p "`$GNUPGHOME"
chmod 700 "`$GNUPGHOME"
gpg --batch --import "$(Get-BashPath $keyring)" >/dev/null
gpg --batch --status-fd 1 --verify "$(Get-BashPath $SignaturePath)" "$(Get-BashPath $PackagePath)"
"@
    [System.IO.File]::WriteAllText($script, $text.Replace("`r`n", "`n"))
    $previous = $ErrorActionPreference
    $ErrorActionPreference = "Continue"
    $output = & $bash (Get-BashPath $script) 2>&1 | ForEach-Object { "$_" } | Out-String
    $ErrorActionPreference = $previous
    if ($LASTEXITCODE -ne 0) { throw "Signature verification failed for $PackagePath`n$output" }
    $ok = $false
    foreach ($key in $PackagerKeys) {
        if ($output -match "VALIDSIG $key" -or $output -match $key) { $ok = $true }
    }
    if ($output -notmatch "GOODSIG|VALIDSIG") { throw "No good signature for $PackagePath`n$output" }
    if (-not $ok) { throw "Signature for $PackagePath is not from a current MSYS2 packager key.`n$output" }
}

function Get-VerifiedPackage([string]$Name) {
    $Name = Resolve-PackageName $Name
    if (-not $packages.ContainsKey($Name)) { throw "Missing MSYS2 package $Name" }
    $file = $packages[$Name]["FILENAME"][0]
    $expect = $packages[$Name]["SHA256SUM"][0].ToLowerInvariant()
    $pkgPath = Join-Path $Work $file
    $sigPath = "$pkgPath.sig"
    if (-not (Test-Path $pkgPath)) {
        Invoke-Download "$Mirror/$file" $pkgPath
        Invoke-Download "$Mirror/$file.sig" $sigPath
    }
    $actual = (Get-FileHash $pkgPath -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($actual -ne $expect) { throw "SHA-256 mismatch for $file. Database $expect, file $actual." }
    Test-PackageSignature $pkgPath $sigPath
    return $pkgPath
}

$queue = New-Object System.Collections.Generic.Queue[string]
$seen = New-Object "System.Collections.Generic.HashSet[string]"
$queue.Enqueue($PinnedName)
while ($queue.Count -gt 0) {
    $name = Resolve-PackageName ($queue.Dequeue())
    if (-not $seen.Add($name)) { continue }
    if (-not $packages.ContainsKey($name)) { throw "Dependency $name is not in the UCRT64 database." }
    if ($packages[$name].ContainsKey("DEPENDS")) {
        foreach ($depend in $packages[$name]["DEPENDS"]) {
            $depName = Get-DependName $depend
            if ($depName) { $queue.Enqueue($depName) }
        }
    }
}

# Headers for the optional Vulkan fallback. Not a runtime requirement of the D3D11 path.
$headerPackages = @("mingw-w64-ucrt-x86_64-vulkan-headers", "mingw-w64-ucrt-x86_64-vulkan-loader")

if (Test-Path $Sdk) { Remove-Item $Sdk -Recurse -Force }
New-Item -ItemType Directory -Force -Path (Join-Path $Sdk "include"), $Runtime | Out-Null
Get-ChildItem $Runtime -Filter "*.dll" -ErrorAction SilentlyContinue | Remove-Item -Force

$licenseRoot = Join-Path $Runtime "licenses"
if (Test-Path $licenseRoot) { Remove-Item $licenseRoot -Recurse -Force }
New-Item -ItemType Directory -Force -Path $licenseRoot | Out-Null

$staging = Join-Path $Work "dlls"
New-Item -ItemType Directory -Force -Path $staging | Out-Null

$dllCount = 0
foreach ($name in ($seen + $headerPackages | Select-Object -Unique)) {
    if (-not $packages.ContainsKey($name)) { continue }
    $pkgPath = Get-VerifiedPackage $name
    $extract = Expand-Zst $pkgPath (Join-Path $Work ("pkg-" + $name))
    $bin = Join-Path $extract "ucrt64\bin"
    if (($seen.Contains($name)) -and (Test-Path $bin)) {
        Get-ChildItem $bin -Filter "*.dll" | ForEach-Object {
            Copy-Item $_.FullName (Join-Path $staging $_.Name) -Force
        }
    }
    $inc = Join-Path $extract "ucrt64\include"
    if (Test-Path (Join-Path $inc "libplacebo")) {
        Copy-Item (Join-Path $inc "libplacebo") (Join-Path $Sdk "include\libplacebo") -Recurse -Force
    }
    if (Test-Path (Join-Path $inc "vulkan")) {
        Copy-Item (Join-Path $inc "vulkan") (Join-Path $Sdk "include\vulkan") -Recurse -Force
    }
    if (Test-Path (Join-Path $inc "vk_video")) {
        Copy-Item (Join-Path $inc "vk_video") (Join-Path $Sdk "include\vk_video") -Recurse -Force
    }
    $lic = Join-Path $extract "ucrt64\share\licenses"
    if (Test-Path $lic) {
        Copy-Item $lic (Join-Path $licenseRoot $name) -Recurse -Force
    }
}

$dumpbin = Get-ChildItem "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\*\bin\Hostx64\x64\dumpbin.exe" -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $dumpbin) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $found = & $vswhere -latest -products * -find "**\Hostx64\x64\dumpbin.exe" | Select-Object -First 1
        if ($found) { $dumpbin = Get-Item $found }
    }
}
if (-not $dumpbin) { throw "dumpbin.exe is required to select the runtime DLLs that libplacebo actually loads." }

$needed = New-Object "System.Collections.Generic.HashSet[string]" ([StringComparer]::OrdinalIgnoreCase)
$pending = New-Object System.Collections.Generic.Queue[string]
$placeboStaged = Get-ChildItem $staging -Filter "libplacebo-*.dll" | Select-Object -First 1
if (-not $placeboStaged) { throw "libplacebo DLL was not extracted." }
$pending.Enqueue($placeboStaged.Name)
while ($pending.Count -gt 0) {
    $dllName = $pending.Dequeue()
    if (-not $needed.Add($dllName)) { continue }
    $dllPath = Join-Path $staging $dllName
    if (-not (Test-Path $dllPath)) { continue }
    $deps = & $dumpbin.FullName /DEPENDENTS $dllPath
    foreach ($line in $deps) {
        $dep = $line.Trim()
        if ($dep -match '\.dll$' -and (Test-Path (Join-Path $staging $dep))) {
            $pending.Enqueue($dep)
        }
    }
}
foreach ($dllName in $needed) {
    Copy-Item (Join-Path $staging $dllName) (Join-Path $Runtime $dllName) -Force
    $dllCount++
}

$placeboDll = Get-ChildItem $Runtime -Filter "libplacebo-*.dll" | Select-Object -First 1
if (-not $placeboDll) { throw "libplacebo DLL was not extracted." }
if (-not (Test-Path (Join-Path $Sdk "include\libplacebo\d3d11.h"))) { throw "libplacebo headers were not extracted." }
if (-not (Test-Path (Join-Path $Sdk "include\vulkan\vulkan.h"))) { throw "Vulkan headers were not extracted." }
if (-not (Test-Path (Join-Path $Runtime "vulkan-1.dll"))) { throw "vulkan-1.dll is a runtime dependency of the unmodified libplacebo DLL and was not extracted." }

$licenseSrc = Join-Path $licenseRoot "mingw-w64-ucrt-x86_64-libplacebo\libplacebo\LICENSE"
if (-not (Test-Path $licenseSrc)) { throw "The libplacebo LGPL license was not extracted." }
Copy-Item $licenseSrc (Join-Path $Runtime "LICENSE.txt") -Force

$source = @"
libplacebo $PinnedVersion (MSYS2 UCRT64, unmodified)
License: LGPL-2.1-or-later
Binary package: $Mirror/$PinnedFile
SHA-256: $PinnedSha256
Signature: $Mirror/$PinnedFile.sig
Source: https://code.videolan.org/videolan/libplacebo/-/archive/v7.387.0/libplacebo-v7.387.0.tar.gz
MSYS2 recipe: https://github.com/msys2/MINGW-packages/tree/master/mingw-w64-libplacebo

This package also ships the unmodified runtime DLLs that libplacebo loads:
lcms2, libdovi, shaderc, spirv-cross, the Vulkan loader, and the MinGW runtime.
Their license texts are under licenses\.
Corresponding source is available from the MSYS2 package recipes and the upstream projects named there.
The Vulkan loader is bundled because the unmodified libplacebo DLL imports vulkan-1.dll.
TVTest still prefers the Direct3D 11 backend and uses Vulkan only if Direct3D 11 cannot start.
"@
$utf8 = New-Object System.Text.UTF8Encoding $false
[System.IO.File]::WriteAllText((Join-Path $Runtime "SOURCE.txt"), $source, $utf8)

Write-Host "Fetched libplacebo $PinnedVersion with $dllCount runtime DLLs."
Write-Host "DLL: $($placeboDll.Name)"
