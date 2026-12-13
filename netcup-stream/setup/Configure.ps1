# Generate only the machine-local destination. Never read or copy SSH keys.
[CmdletBinding(DefaultParameterSetName='Site')]
param(
    [Parameter(Mandatory=$true, ParameterSetName='Site')]
    [string]$WatchHost,
    [Parameter(ParameterSetName='Site')]
    [string]$PublishHost,
    [Parameter(Mandatory=$true, ParameterSetName='Offline')]
    [switch]$Offline
)
$ErrorActionPreference = 'Stop'
if ($Offline) {
    $WatchHost = 'viewer.invalid'
    $PublishHost = 'publisher.invalid'
} elseif (!$PublishHost) {
    $PublishHost = $WatchHost
}
function Test-StreamHost([string]$Name) {
    if (!$Name -or $Name.Length -gt 253 -or $Name -cmatch '[^A-Za-z0-9.-]') { return $false }
    foreach ($label in $Name.Split('.')) {
        if ($label -cnotmatch '^[A-Za-z0-9](?:[A-Za-z0-9-]{0,61}[A-Za-z0-9])?$') {return $false}
    }
    if ($Name -match '^[0-9.]+$') {
        return $Name -match '^\d{1,3}(\.\d{1,3}){3}$' -and [Uri]::CheckHostName($Name) -eq [UriHostNameType]::IPv4
    }
    return $true
}
if (!(Test-StreamHost $WatchHost) -or !(Test-StreamHost $PublishHost)) {
    throw 'Supply a DNS name or IPv4 address only. Omit schemes, paths, ports, quotes and SSH options.'
}
$dir = Join-Path (Split-Path -Parent $PSScriptRoot) 'encoder'
$source = [IO.File]::ReadAllText((Join-Path $dir 'Broadcast.cs.in'))
foreach ($field in '__WATCH_HOST__','__PUBLISH_HOST__') {
    if ([regex]::Matches($source, $field).Count -ne 1) {throw "Invalid template field $field"}
}
$source = $source.Replace('__WATCH_HOST__',$WatchHost).Replace('__PUBLISH_HOST__',$PublishHost)
$destination = Join-Path $dir 'Broadcast.cs'
[IO.File]::WriteAllText($destination,$source,[Text.UTF8Encoding]::new($false))
Write-Output "Configured https://$WatchHost/live/ and publisher streamcast@$PublishHost"
Write-Output 'Run .\Build.cmd from netcup-stream to compile both programs.'
