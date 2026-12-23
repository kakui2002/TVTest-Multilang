# madVR is closed-source freeware from madVR Labs.
# The license packaged with the official download does not allow this project
# to bundle madVR, and it forbids creating a tool that downloads or places
# madVR on a PC. This script therefore asks for consent and opens the official
# download page. It does not download, unpack, or register madVR.

$ErrorActionPreference = "Stop"
$OfficialPage = "https://madshi.net/"
$OfficialZip = "http://madshi.net/madVR.zip"

Write-Host "madVR is not included in this package."
Write-Host "Read the license in the official download before installing."
Write-Host "Official site: $OfficialPage"
Write-Host "Official package: $OfficialZip"
Write-Host ""
$answer = Read-Host "Open the official madVR site in your browser? [y/N]"
if ($answer -notmatch '^[Yy]') {
    Write-Host "Cancelled. Nothing was downloaded."
    exit 0
}

Start-Process $OfficialPage
Write-Host ""
Write-Host "Download madVR yourself from the official site."
Write-Host "Extract the original package, then run its install.bat as administrator."
Write-Host "After madVR is registered, TVTest lists madVR in the renderer choice."
Write-Host "To use the madVR preset, copy presets\TVTest.madvr.ini over TVTest.ini"
Write-Host "or set Renderer=madVR in the [Settings] section."
exit 0
