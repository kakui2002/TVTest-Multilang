param(
    [Parameter(Mandatory = $true)]
    [string]$PackageDir,
    [Parameter(Mandatory = $true)]
    [string]$ExpectedVersion
)

$ErrorActionPreference = "Stop"

Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;
using System.Text;

public static class SmokeNative
{
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    public static extern IntPtr LoadLibrary(string path);

    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    public static extern IntPtr LoadLibraryEx(string path, IntPtr file, uint flags);

    [DllImport("kernel32.dll", CharSet = CharSet.Ansi, SetLastError = true)]
    public static extern IntPtr GetProcAddress(IntPtr module, string name);

    [DllImport("kernel32.dll", SetLastError = true)]
    public static extern bool FreeLibrary(IntPtr module);

    [DllImport("user32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    public static extern int LoadString(IntPtr instance, uint id, StringBuilder buffer, int max);

    [UnmanagedFunctionPointer(CallingConvention.Winapi)]
    public delegate uint GetVersionProc();
}
"@

function Assert-True([bool]$Condition, [string]$Message) {
    if (-not $Condition) {
        throw $Message
    }
}

$exe = Join-Path $PackageDir "TVTest.exe"
Assert-True (Test-Path $exe) "TVTest.exe is missing."
$product = [Diagnostics.FileVersionInfo]::GetVersionInfo((Resolve-Path $exe)).ProductVersion
Assert-True ($product -eq $ExpectedVersion) "TVTest.exe product version is $product, expected $ExpectedVersion."

foreach ($dllName in @("TVTest_zh-CN.dll", "TVTest_en.dll", "TVTest_Image.dll")) {
    $dll = Join-Path $PackageDir $dllName
    Assert-True (Test-Path $dll) "$dllName is missing."
}

foreach ($dllName in @("TVTest_zh-CN.dll", "TVTest_en.dll")) {
    $dll = Join-Path $PackageDir $dllName
    $module = [SmokeNative]::LoadLibrary((Resolve-Path $dll))
    Assert-True ($module -ne [IntPtr]::Zero) "Could not load $dllName."
    $buffer = New-Object System.Text.StringBuilder 512
    $length = [SmokeNative]::LoadString($module, 40000, $buffer, $buffer.Capacity)
    [void][SmokeNative]::FreeLibrary($module)
    Assert-True ($length -gt 0) "$dllName did not contain UI string 40000."
}

$pluginDir = Join-Path $PackageDir "Plugins"
Assert-True (Test-Path $pluginDir) "Plugins folder is missing."
$plugins = @(Get-ChildItem -Path $pluginDir -Filter *.tvtp)
Assert-True ($plugins.Count -ge 10) "Expected the bundled plugins, found $($plugins.Count)."

foreach ($plugin in $plugins) {
    $module = [SmokeNative]::LoadLibrary($plugin.FullName)
    Assert-True ($module -ne [IntPtr]::Zero) "Could not load $($plugin.Name)."
    $proc = [SmokeNative]::GetProcAddress($module, "TVTGetVersion")
    Assert-True ($proc -ne [IntPtr]::Zero) "$($plugin.Name) does not export TVTGetVersion."
    $getVersion = [Runtime.InteropServices.Marshal]::GetDelegateForFunctionPointer($proc, [SmokeNative+GetVersionProc])
    $version = $getVersion.Invoke()
    [void][SmokeNative]::FreeLibrary($module)
    $major = $version -shr 24
    $minor = ($version -shr 12) -band 0xFFF
    Assert-True (($major -eq 0) -and ($minor -eq 0)) "$($plugin.Name) reports plugin ABI $major.$minor, expected 0.0."
}

$placeboDir = Join-Path $PackageDir "Codecs\libplacebo"
$placeboDll = Get-ChildItem -Path $placeboDir -Filter "libplacebo-*.dll" -ErrorAction SilentlyContinue | Select-Object -First 1
Assert-True ($null -ne $placeboDll) "The libplacebo runtime DLL is missing."
Assert-True (Test-Path (Join-Path $placeboDir "LICENSE.txt")) "The libplacebo license is missing."
$placeboLicense = Get-Content -Raw (Join-Path $placeboDir "LICENSE.txt")
Assert-True ($placeboLicense -match "LESSER GENERAL PUBLIC LICENSE") "Codecs\libplacebo\LICENSE.txt is not the LGPL license."
Assert-True (Test-Path (Join-Path $placeboDir "SOURCE.txt")) "The libplacebo source offer is missing."
$placeboModule = [SmokeNative]::LoadLibraryEx($placeboDll.FullName, [IntPtr]::Zero, 0x00000008)
Assert-True ($placeboModule -ne [IntPtr]::Zero) "Could not load $($placeboDll.Name)."
[void][SmokeNative]::FreeLibrary($placeboModule)

Write-Host "Smoke test passed for TVTest-Multilang $ExpectedVersion."
