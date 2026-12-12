param([string]$Python='python',[string]$Binary='build/Pluto.exe')
$ErrorActionPreference='Stop'
Set-Location -LiteralPath $PSScriptRoot
$compiler=Join-Path $PSScriptRoot 'tools/innosetup/ISCC.exe'
if(-not (Test-Path -LiteralPath $compiler)){throw 'Inno Setup is required to build the installer'}
$plutoPackagingTemp=Join-Path $PSScriptRoot 'work/packaging-temp'
New-Item -ItemType Directory -Force -Path $plutoPackagingTemp | Out-Null
$env:TEMP=$plutoPackagingTemp
$env:TMP=$plutoPackagingTemp
$releaseJson=& $Python packaging/stage-release.py --pluto --binary $Binary
if($LASTEXITCODE -ne 0){throw 'Pluto release staging failed'}
$release=$releaseJson | ConvertFrom-Json
& $compiler ('/DStage='+$release.stage) 'packaging/Pluto.iss'
if($LASTEXITCODE -ne 0){throw 'Pluto installer compilation failed'}
$hashes=foreach($name in @('Pluto-0.6.0-alpha-win64-Setup.exe','Pluto-0.6.0-source.zip')){
    (Get-FileHash -LiteralPath (Join-Path 'dist' $name) -Algorithm SHA256).Hash.ToLowerInvariant()+'  '+$name
}
[IO.File]::WriteAllLines((Join-Path $PSScriptRoot 'dist/Pluto-0.6.0-SHA256SUMS.txt'),$hashes,[Text.UTF8Encoding]::new($false))
$hashes
