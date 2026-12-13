# Run in Windows PowerShell with FFmpeg and ffprobe on PATH. The test only
# generates synthetic video and never connects to the publishing server.
$ErrorActionPreference = 'Stop'
$startTemp = $env:TEMP
$startTmp = $env:TMP
$work = Join-Path $startTemp ('Netcup-Verify-' + [Guid]::NewGuid().ToString('N'))
[void][System.IO.Directory]::CreateDirectory($work)
Push-Location -LiteralPath $work
try {
    $env:TEMP = $work
    $env:TMP = $work
    $compiler = Join-Path $env:SystemRoot 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
    foreach ($test in 'Check','Pressure') {
        & $compiler /nologo /warnaserror "/out:$test.exe" "$PSScriptRoot\$test.cs" "$PSScriptRoot\..\..\encoder\Transcode.cs"
        if ($LASTEXITCODE) {throw "Compilation failed for $test"}
    }
    ffmpeg -v error -f lavfi -i testsrc2=size=480x270:rate=24 -f lavfi -i sine=frequency=600 -t 5.3 -c:v libx264 -preset ultrafast -c:a aac "With Sound.mp4"
    if ($LASTEXITCODE) {throw 'Failed to generate source with audio'}
    ffmpeg -v error -f lavfi -i testsrc2=size=270x480:rate=25 -t 4.12 -c:v libx264 -preset ultrafast -an Silent.mp4
    if ($LASTEXITCODE) {throw 'Failed to generate silent portrait source'}
    ffmpeg -v error -f lavfi -i color=c=steelblue:s=360x200:r=20:duration=101.13 -c:v libx264 -preset ultrafast -an "Test's file & queue.mkv"
    if ($LASTEXITCODE) {throw 'Failed to generate long source'}
    .\Check.exe 'With Sound.mp4' 'Silent.mp4'
    if ($LASTEXITCODE) {throw 'Encode verification failed'}
    .\Pressure.exe "Test's file & queue.mkv"
    if ($LASTEXITCODE) {throw 'Backpressure verification failed'}
    if (Get-ChildItem -LiteralPath $work -Directory -Filter 'Netcup-Encode-*') {throw 'Leftover encoder workspace'}
    foreach ($stem in 'Silent','With Sound') {
        $segments = @(Get-ChildItem -Filter "$stem-?.ts" | Sort-Object Name | ForEach-Object {$_.Name})
        if ($segments.Count -ne 3) {throw 'Wrong number of segments'}
        foreach ($segment in $segments) {
            $key = ffprobe -v error -select_streams v:0 -show_entries packet=flags -read_intervals '%+#1' -of compact=nk=0:p=1 -i $segment
            if ($LASTEXITCODE -or !($key -match 'flags=K')) {throw "Missing keyframe for $segment"}
            $video = ffprobe -v error -select_streams v:0 -show_entries stream=codec_name,width,height,pix_fmt,avg_frame_rate -of compact=nk=0:p=1 -i $segment
            $audio = ffprobe -v error -select_streams a:0 -show_entries stream=codec_name,sample_rate,channels -of compact=nk=0:p=1 -i $segment
            if (!($video -match 'codec_name=h264\|width=1280\|height=720\|pix_fmt=yuv420p\|avg_frame_rate=30/1') -or
                !($audio -match 'codec_name=aac\|sample_rate=48000\|channels=2')) {throw "Unexpected format in $segment"}
        }
        foreach ($kind in 'a','v') {
            $step = if ($kind -eq 'v') {3000} else {1920}
            $pts = @(ffprobe -v error -select_streams "$($kind):0" -show_entries frame=best_effort_timestamp -of default=noprint_wrappers=1:nokey=1 -i ('concat:'+($segments -join '|')) |
                Where-Object {$_ -match '^\d+$'} | ForEach-Object {[long]$_})
            if ($LASTEXITCODE -or $pts.Count -lt 100) {throw "Failed to decode $stem $kind"}
            for ($n=1; $n -lt $pts.Count; $n++) {
                if ($pts[$n] - $pts[$n-1] -ne $step) {throw "Timestamp jump at $n in $stem $kind"}
            }
            Write-Output "Pass $stem $kind, $($pts.Count) frames, no timestamp gaps"
        }
    }
} finally {
    $env:TEMP = $startTemp
    $env:TMP = $startTmp
    Pop-Location
    $target = [System.IO.Path]::GetFullPath($work)
    if ((Split-Path -Parent $target).TrimEnd('\') -eq [System.IO.Path]::GetFullPath($startTemp).TrimEnd('\') -and
        (Split-Path -Leaf $target) -match '^Netcup-Verify-[a-f0-9]{32}$') {
        Remove-Item -LiteralPath $target -Recurse -Force
    }
}
