$ErrorActionPreference = "Stop"

$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$pioCommand = Get-Command pio.exe -ErrorAction SilentlyContinue
$pioPath = $null
if ($pioCommand) {
  $pioPath = $pioCommand.Source
}

if (-not $pioPath) {
  foreach ($executable in @("pio.exe", "platformio.exe")) {
    $candidate = Join-Path $env:USERPROFILE (".platformio\penv\Scripts\" + $executable)
    if (Test-Path -LiteralPath $candidate) {
      $pioPath = $candidate
      break
    }
  }
}

if (-not $pioPath) {
  throw "PlatformIO Core was not found. Open PlatformIO Core CLI once from the PlatformIO IDE extension, then rerun this task."
}

$usedLetters = (Get-PSDrive -PSProvider FileSystem).Name
$availableLetter = @("P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "O", "N", "M") |
  Where-Object { $usedLetters -notcontains $_ } |
  Select-Object -First 1

if (-not $availableLetter) {
  throw "No free drive letter is available for the temporary ASCII build path."
}

$mappedDrive = $availableLetter + ":"
& subst.exe $mappedDrive $projectRoot
if ($LASTEXITCODE -ne 0) {
  throw "Could not map the project folder to a temporary drive."
}

$buildExitCode = 1
$locationPushed = $false
try {
  Push-Location ($mappedDrive + "\")
  $locationPushed = $true
  & $pioPath run
  $buildExitCode = $LASTEXITCODE
}
finally {
  if ($locationPushed) {
    Pop-Location
  }
  & subst.exe $mappedDrive /D
}

exit $buildExitCode
