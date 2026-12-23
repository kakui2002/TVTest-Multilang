#Requires -Version 5.1
[CmdletBinding()]
param(
    [string]$Configuration = "Release",
    [string]$Platform = "x64",
    [string]$OutputDir = "artifacts"
)

$ErrorActionPreference = "Stop"
$repoRoot = Resolve-Path (Join-Path $PSScriptRoot "..\..")
Set-Location $repoRoot

function Find-MSBuild {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $installPath = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -property installationPath
        if ($installPath) {
            $candidate = Join-Path $installPath "MSBuild\Current\Bin\MSBuild.exe"
            if (Test-Path $candidate) {
                return $candidate
            }
        }
    }

    $cmd = Get-Command msbuild.exe -ErrorAction SilentlyContinue
    if ($cmd) {
        return $cmd.Source
    }

    throw "MSBuild.exe was not found. Install Visual Studio with the MSBuild component."
}

function Invoke-MSBuild {
    param(
        [Parameter(Mandatory = $true)][string]$MSBuild,
        [Parameter(Mandatory = $true)][string]$Project,
        [Parameter(Mandatory = $true)][string]$Configuration,
        [Parameter(Mandatory = $true)][string]$Platform
    )

    Write-Host "Building $Project ($Configuration|$Platform)"
    & $MSBuild $Project /m /nologo /verbosity:minimal /p:Configuration=$Configuration /p:Platform=$Platform
    if ($LASTEXITCODE -ne 0) {
        throw "MSBuild failed for $Project with exit code $LASTEXITCODE"
    }
}

function Install-HtmlHelpWorkshop {
    $hhcCandidates = @(
        "${env:ProgramFiles(x86)}\HTML Help Workshop\hhc.exe",
        "$env:ProgramFiles\HTML Help Workshop\hhc.exe"
    )
    foreach ($candidate in $hhcCandidates) {
        if (Test-Path $candidate) {
            $env:PATH = "$(Split-Path $candidate -Parent);$env:PATH"
            return $true
        }
    }

    $choco = Get-Command choco.exe -ErrorAction SilentlyContinue
    if ($choco) {
        Write-Host "Installing HTML Help Workshop with Chocolatey"
        & choco install htmlhelpworkshop -y --no-progress
        foreach ($candidate in $hhcCandidates) {
            if (Test-Path $candidate) {
                $env:PATH = "$(Split-Path $candidate -Parent);$env:PATH"
                return $true
            }
        }
    }

    Write-Warning "HTML Help Workshop was not found. The Help project may fail; TVTest.exe can still be packaged."
    return $false
}

function Copy-IfExists {
    param(
        [string]$Source,
        [string]$Destination
    )
    if (Test-Path $Source) {
        $destParent = Split-Path $Destination -Parent
        if ($destParent -and -not (Test-Path $destParent)) {
            New-Item -ItemType Directory -Force -Path $destParent | Out-Null
        }
        Copy-Item -Force $Source $Destination
        return $true
    }
    return $false
}

$solution = Join-Path $repoRoot "src\TVTest.sln"
if (-not (Test-Path $solution)) {
    Write-Host "src\TVTest.sln is not present yet. Skipping the native build until the core sources land on this branch."
    $skipMarker = Join-Path $repoRoot $OutputDir
    New-Item -ItemType Directory -Force -Path $skipMarker | Out-Null
    Set-Content -Path (Join-Path $skipMarker "BUILD_SKIPPED.txt") -Value "TVTest sources were not present in this commit."
    exit 0
}

$libisdbSolution = Join-Path $repoRoot "src\LibISDB\Projects\LibISDB.sln"
if (-not (Test-Path $libisdbSolution)) {
    throw "LibISDB solution was not found. Check out submodules with --recursive."
}

$msbuild = Find-MSBuild
Write-Host "Using MSBuild: $msbuild"

# LibISDB uses x86/x64, while TVTest uses Win32/x64.
$libisdbPlatform = if ($Platform -eq "Win32") { "x86" } else { $Platform }
Invoke-MSBuild -MSBuild $msbuild -Project $libisdbSolution -Configuration $Configuration -Platform $libisdbPlatform

$helpAvailable = Install-HtmlHelpWorkshop
try {
    Invoke-MSBuild -MSBuild $msbuild -Project $solution -Configuration $Configuration -Platform $Platform
}
catch {
    $exePath = Join-Path $repoRoot "src\$Platform\$Configuration\TVTest.exe"
    if (-not $helpAvailable -and (Test-Path $exePath)) {
        Write-Warning "The full solution build reported an error, but TVTest.exe was produced. Continuing so Help/CHM failure does not hide a successful core build."
        Write-Warning $_
    }
    else {
        throw
    }
}

$samples = Join-Path $repoRoot "sdk\Samples\Samples.sln"
if (Test-Path $samples) {
    $pluginConfig = if ($Configuration -eq "Release") { "Release_static" } else { $Configuration }
    try {
        Invoke-MSBuild -MSBuild $msbuild -Project $samples -Configuration $pluginConfig -Platform $Platform
    }
    catch {
        Write-Warning "Sample plugin build failed; packaging will continue with the core binaries."
        Write-Warning $_
    }
}

$binDir = Join-Path $repoRoot "src\$Platform\$Configuration"
$exe = Join-Path $binDir "TVTest.exe"
if (-not (Test-Path $exe)) {
    throw "TVTest.exe was not produced at $exe"
}

$stageDir = Join-Path $repoRoot (Join-Path $OutputDir "TVTest-Multilang-$Platform")
if (Test-Path $stageDir) {
    Remove-Item -Recurse -Force $stageDir
}
New-Item -ItemType Directory -Force -Path $stageDir | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $stageDir "Plugins") | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $stageDir "Themes") | Out-Null

Copy-Item -Force $exe (Join-Path $stageDir "TVTest.exe")
Get-ChildItem -Path $binDir -File | Where-Object {
    $_.Extension -in ".dll", ".chm", ".exe"
} | ForEach-Object {
    Copy-Item -Force $_.FullName (Join-Path $stageDir $_.Name)
}

foreach ($docName in @("README.md", "README.zh-CN.md", "README.ja.md", "LICENSE", "CONTRIBUTING.md", "CONTRIBUTING.zh-CN.md", "CONTRIBUTING.ja.md")) {
    Copy-IfExists (Join-Path $repoRoot $docName) (Join-Path $stageDir $docName) | Out-Null
}

$docDir = Join-Path $repoRoot "doc"
if (Test-Path $docDir) {
    Get-ChildItem -Path $docDir -File | ForEach-Object {
        Copy-Item -Force $_.FullName (Join-Path $stageDir $_.Name)
    }
}

$dataDir = Join-Path $repoRoot "data"
foreach ($dataFile in @("DRCSMap.sample.ini", "TVTest.search.ini", "TVTest.style.ini", "TVTest.tuner.ini")) {
    Copy-IfExists (Join-Path $dataDir $dataFile) (Join-Path $stageDir $dataFile) | Out-Null
}

$logo = if ($Platform -eq "x64") {
    Join-Path $dataDir "Data_x64\TVTest_Logo.bmp"
} else {
    Join-Path $dataDir "TVTest_Logo.bmp"
}
if (-not (Copy-IfExists $logo (Join-Path $stageDir "TVTest_Logo.bmp"))) {
    Copy-IfExists (Join-Path $dataDir "TVTest_Logo.bmp") (Join-Path $stageDir "TVTest_Logo.bmp") | Out-Null
}

$themesDir = Join-Path $dataDir "Themes"
if (Test-Path $themesDir) {
    Copy-Item -Force (Join-Path $themesDir "*.httheme") (Join-Path $stageDir "Themes")
}

$pluginDirs = @(
    (Join-Path $repoRoot "sdk\Samples\$Platform\${Configuration}_static"),
    (Join-Path $repoRoot "sdk\Samples\$Platform\$Configuration")
)
foreach ($pluginDir in $pluginDirs) {
    if (Test-Path $pluginDir) {
        Get-ChildItem -Path $pluginDir -File | Where-Object {
            $_.Extension -in ".tvtp", ".dll"
        } | ForEach-Object {
            Copy-Item -Force $_.FullName (Join-Path $stageDir "Plugins\$($_.Name)")
        }
        break
    }
}

$zipName = "TVTest-Multilang-$Platform-$Configuration.zip"
$zipPath = Join-Path $repoRoot (Join-Path $OutputDir $zipName)
if (Test-Path $zipPath) {
    Remove-Item -Force $zipPath
}
Compress-Archive -Path (Join-Path $stageDir "*") -DestinationPath $zipPath -Force
Write-Host "Created $zipPath"
