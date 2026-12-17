param([string]$OutputDirectory = (Join-Path ([Environment]::GetFolderPath('Desktop')) 'Pluto-Defender-Report'))
# Read-only diagnostics. Does not restore threats, change protection or upload data.
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
$plutoReport = [ordered]@{ created = [DateTime]::UtcNow.ToString('o'); version = '0.6.0-alpha.611'; detections = @(); threats = @(); errors = @() }
try {
    $plutoStatus = Get-MpComputerStatus
    $plutoReport.status = $plutoStatus | Select-Object AMServiceEnabled,AntivirusEnabled,RealTimeProtectionEnabled,AntivirusSignatureVersion,AntivirusSignatureLastUpdated
} catch { $plutoReport.errors += $_.Exception.Message }
try {
    $plutoDetections = @(Get-MpThreatDetection | Where-Object { ($_.Resources -join ' ') -match 'Pluto' })
    $plutoReport.detections = @($plutoDetections | Select-Object ThreatID,InitialDetectionTime,LastThreatStatusChangeTime,ActionSuccess,Resources)
    $plutoIds = @($plutoDetections | Select-Object -ExpandProperty ThreatID)
    $plutoReport.threats = @(Get-MpThreat | Where-Object { $_.ThreatID -in $plutoIds } | Select-Object ThreatID,ThreatName,SeverityID,IsActive,DidThreatExecute)
} catch { $plutoReport.errors += $_.Exception.Message }
try {
    $plutoReport.events = @(Get-WinEvent -FilterHashtable @{ LogName='Microsoft-Windows-Windows Defender/Operational'; Id=1116,1117,1118; StartTime=(Get-Date).AddDays(-14) } -ErrorAction Stop | Where-Object { $_.Message -match 'Pluto' } | Select-Object TimeCreated,Id,Message)
} catch { $plutoReport.errors += $_.Exception.Message }
$plutoJson = $plutoReport | ConvertTo-Json -Depth 7
[IO.File]::WriteAllText((Join-Path $OutputDirectory 'Defender-report.json'), $plutoJson, [Text.UTF8Encoding]::new($false))
Write-Host ('Report saved: ' + (Join-Path $OutputDirectory 'Defender-report.json'))
