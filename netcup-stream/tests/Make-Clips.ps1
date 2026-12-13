# Local-only synthetic fixtures for the optional two-file acceptance test.
[CmdletBinding()]
param([string]$OutputDirectory = (Join-Path $env:TEMP ('Streamcast-demo-' + [guid]::NewGuid().ToString('N'))))
$ErrorActionPreference='Stop'
$root = [IO.Directory]::CreateDirectory($OutputDirectory).FullName
$a = Join-Path $root 'Landscape.mp4'
$b = Join-Path $root 'Portrait.mkv'
if ((Test-Path -LiteralPath $a) -or (Test-Path -LiteralPath $b)) {throw 'Choose a new output directory to avoid replacing an existing clip.'}
ffmpeg -v error -nostdin -n -f lavfi -i 'testsrc2=s=960x540:r=25:duration=20' -f lavfi -i 'sine=frequency=440:sample_rate=44100:duration=20' -filter:a volume=0.1 -c:v libx264 -preset ultrafast -crf 22 -c:a aac $a
if ($LASTEXITCODE) {throw 'Failed to generate the landscape clip'}
ffmpeg -v error -nostdin -n -f lavfi -i 'testsrc2=s=360x640:r=24:duration=18' -vf 'hue=h=180' -an -c:v libx264 -preset ultrafast -crf 22 $b
if ($LASTEXITCODE) {throw 'Failed to generate the portrait clip'}
Write-Output $root
