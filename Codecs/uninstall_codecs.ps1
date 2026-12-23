# Unregister only the bundled copies registered from this Codecs folder.
# A system-wide install that lives elsewhere is left unchanged.
# Does not change Secure Boot, driver signing, or any boot configuration.

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $MyInvocation.MyCommand.Path

function Test-Administrator {
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    $principal = New-Object Security.Principal.WindowsPrincipal($identity)
    return $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}

if (-not (Test-Administrator)) {
    $arg = "-NoProfile -ExecutionPolicy Bypass -File `"$PSCommandPath`""
    $proc = Start-Process -FilePath "powershell.exe" -Verb RunAs -ArgumentList $arg -Wait -PassThru
    exit $proc.ExitCode
}

$Filters = @(
    @{ Name = "LAV Video Decoder"; Clsid = "{EE30215D-164F-4A92-A4EB-9D4C13390F9F}"; Path = Join-Path $Root "LAVFilters\LAVVideo.ax" },
    @{ Name = "LAV Audio Decoder"; Clsid = "{E8E73B6B-4CB3-44A4-BE99-4F7BCB96E491}"; Path = Join-Path $Root "LAVFilters\LAVAudio.ax" },
    @{ Name = "LAV Splitter"; Clsid = "{171252A0-8820-4AFE-9DF8-5C92B2D66B04}"; Path = Join-Path $Root "LAVFilters\LAVSplitter.ax" },
    @{ Name = "MPC Video Renderer"; Clsid = "{71F080AA-8661-4093-B15E-4F6903E77D0A}"; Path = Join-Path $Root "MPCVideoRenderer\MpcVideoRenderer64.ax" }
)

$CodecRoot = [IO.Path]::GetFullPath($Root).TrimEnd('\') + '\'
$Regsvr = Join-Path $env:SystemRoot "System32\regsvr32.exe"
$Failed = $false
$Seen = @{}

foreach ($Filter in $Filters) {
    $key = "Registry::HKEY_CLASSES_ROOT\CLSID\$($Filter.Clsid)\InprocServer32"
    $existing = $null
    if (Test-Path -LiteralPath $key) {
        $existing = (Get-ItemProperty -LiteralPath $key -ErrorAction SilentlyContinue).'(default)'
    }
    if (-not $existing) {
        Write-Host "Skip $($Filter.Name): not registered"
        continue
    }

    $existingFull = $existing.Trim('"')
    try { $existingFull = [IO.Path]::GetFullPath($existingFull) } catch { }
    if (-not $existingFull.StartsWith($CodecRoot, [StringComparison]::OrdinalIgnoreCase)) {
        Write-Host "Skip $($Filter.Name): registered outside this folder at $existingFull"
        continue
    }

    if ($Seen.ContainsKey($Filter.Path)) { continue }
    $Seen[$Filter.Path] = $true

    if (-not (Test-Path -LiteralPath $Filter.Path)) {
        Write-Host "Missing $($Filter.Path)"
        $Failed = $true
        continue
    }

    Write-Host "Unregister $($Filter.Name)"
    $proc = Start-Process -FilePath $Regsvr -ArgumentList "/u /s `"$($Filter.Path)`"" -Wait -PassThru
    if ($proc.ExitCode -ne 0) {
        Write-Host "Failed to unregister $($Filter.Name) (exit $($proc.ExitCode))"
        $Failed = $true
    }
}

if ($Failed) { exit 1 }
Write-Host "Codec unregistration finished."
exit 0
