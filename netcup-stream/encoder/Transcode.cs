using System;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Text;
using System.Threading;

// One input per invocation. The sender marks a discontinuity between inputs.
// FFmpeg writes a rolling HLS manifest to stdout only after closing each TS file.
// Waiting in emit naturally fills the pipe and pauses encoding without spooling
// the rest of the source to disk. Consumed segments are deleted immediately.
public static class Transcode
{
    private const string InputOptions =
        "-protocol_whitelist file -format_whitelist mov,matroska,avi,asf,flv,mpegts,mpeg,ogg,mxf,dv,h264,hevc,m4v,mpegvideo,vc1,rm,nut";
    private static readonly CultureInfo Inv = CultureInfo.InvariantCulture;

    private class Media
    {
        public bool Video;
        public bool Audio;
        public double Duration;
    }

    private static string FindTools()
    {
        foreach (string entry in (Environment.GetEnvironmentVariable("PATH") ?? "").Split(';'))
        {
            string dir = Environment.ExpandEnvironmentVariables(entry.Trim().Trim('"'));
            if (dir.Length < 3 || dir[1] != ':' || (dir[2] != '\\' && dir[2] != '/')) continue;
            if (File.Exists(Path.Combine(dir, "ffmpeg.exe")) &&
                File.Exists(Path.Combine(dir, "ffprobe.exe"))) return dir;
        }
        throw new FileNotFoundException("Install FFmpeg and ffprobe on PATH, then restart the encoder.");
    }

    private static void Kill(Process process)
    {
        try { if (!process.HasExited) process.Kill(); }
        catch (InvalidOperationException) { }
        catch (System.ComponentModel.Win32Exception) { }
    }

    private static void Run(string exe, string args, string dir, Action<string> onLine, CancellationToken token)
    {
        token.ThrowIfCancellationRequested();
        using (var proc = new Process())
        {
            var errors = new StringBuilder();
            proc.StartInfo = new ProcessStartInfo(exe, "-hide_banner -loglevel error " + args) {
                UseShellExecute = false, CreateNoWindow = true, WorkingDirectory = dir,
                RedirectStandardOutput = true, RedirectStandardError = true,
                StandardOutputEncoding = Encoding.UTF8, StandardErrorEncoding = Encoding.UTF8
            };
            proc.ErrorDataReceived += delegate(object sender, DataReceivedEventArgs line) {
                if (line.Data != null && errors.Length < 1500) errors.AppendLine(line.Data);
            };
            proc.Start();
            using (token.Register(delegate { Kill(proc); }))
            {
                try
                {
                    proc.BeginErrorReadLine();
                    string line;
                    while ((line = proc.StandardOutput.ReadLine()) != null)
                    {
                        token.ThrowIfCancellationRequested();
                        onLine(line);
                    }
                    proc.WaitForExit();
                    token.ThrowIfCancellationRequested();
                    if (proc.ExitCode != 0)
                    {
                        string detail = errors.ToString().Trim();
                        throw new InvalidDataException(Path.GetFileName(exe) + " failed. " +
                            (detail.Length > 0 ? detail : "Exit code " + proc.ExitCode.ToString(Inv)));
                    }
                }
                finally
                {
                    Kill(proc);
                    proc.WaitForExit();
                }
            }
        }
    }

    private static Media Probe(string bin, string input, string dir, CancellationToken token)
    {
        Media info = new Media();
        double formatDuration = 0;
        Run(Path.Combine(bin, "ffprobe.exe"), InputOptions +
            " -show_entries stream=codec_type,duration:stream_disposition=attached_pic:format=duration" +
            " -of compact=nk=0:p=1 -i \"" + input + "\"", dir, delegate(string line) {
            double duration = 0;
            foreach (string field in line.Split('|'))
                if (field.StartsWith("duration=", StringComparison.Ordinal))
                    double.TryParse(field.Substring(9), NumberStyles.Float, Inv, out duration);
            if (line.StartsWith("format|", StringComparison.Ordinal)) formatDuration = duration;
            if (line.Contains("|codec_type=audio")) info.Audio = true;
            if (!info.Video && line.Contains("|codec_type=video") && !line.Contains("attached_pic=1"))
            {
                info.Video = true;
                info.Duration = duration;
            }
        }, token);
        if (!info.Video) throw new InvalidDataException("This file has no video stream.");
        if (!(info.Duration > 0)) info.Duration = formatDuration;
        return info;
    }

    public static void Encode(string source, Action<byte[], double, double> emit, CancellationToken token)
    {
        if (emit == null) throw new ArgumentNullException("emit");
        token.ThrowIfCancellationRequested();
        string input = Path.GetFullPath(source);
        if (input.Length < 3 || input[1] != ':' || input.IndexOf(':', 2) >= 0 ||
            input.IndexOf('"') >= 0 || new DriveInfo(Path.GetPathRoot(input)).DriveType == DriveType.Network)
            throw new InvalidDataException("Choose a video file on a local drive.");
        if (!File.Exists(input)) throw new FileNotFoundException("Video file not found.", input);
        string bin = FindTools();
        string dir = Path.Combine(Path.GetTempPath(), "Netcup-Encode-" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(dir);
        try
        {
            Media info = Probe(bin, input, dir, token);
            string args = "-nostdin -nostats -xerror " + InputOptions + " -i \"" + input + "\"" +
                (info.Audio ? "" : " -f lavfi -i anullsrc=r=48000:cl=stereo") +
                " -map 0:V:0 -map " + (info.Audio ? "0:a:0" : "1:a:0") +
                " -map_metadata -1 -map_chapters -1 -sn -dn" +
                " -vf \"fps=30,scale=w=1280:h=720:force_original_aspect_ratio=decrease:" +
                "force_divisible_by=2:reset_sar=1:flags=lanczos,pad=1280:720:(ow-iw)/2:(oh-ih)/2,format=yuv420p\"" +
                " -af \"aresample=48000:async=1:first_pts=0,apad\" -shortest" +
                " -c:v libx264 -preset veryfast -crf 20 -maxrate 3800k -bufsize 7600k" +
                " -profile:v high -level:v 3.1 -g 60 -keyint_min 60 -sc_threshold 0 -flags +cgop" +
                " -c:a aac -ac 2 -ar 48000 -b:a 128k" +
                " -f hls -hls_time 2 -hls_list_size 32 -hls_segment_type mpegts" +
                " -hls_flags independent_segments -hls_segment_filename part%010d.ts pipe:1";
            int next = 0;
            double length = 0, delivered = 0;
            bool complete = false;
            Run(Path.Combine(bin, "ffmpeg.exe"), args, dir, delegate(string line) {
                if (line == "#EXT-X-ENDLIST") complete = true;
                if (line.StartsWith("#EXTINF:", StringComparison.Ordinal))
                {
                    length = double.Parse(line.Substring(8).Split(',')[0], Inv);
                    return;
                }
                if (!line.StartsWith("part", StringComparison.Ordinal) || !line.EndsWith(".ts", StringComparison.Ordinal)) return;
                int index = int.Parse(line.Substring(4, line.Length - 7), NumberStyles.None, Inv);
                if (index < next) return;
                if (index != next || !(length > 0 && length <= 3))
                    throw new InvalidDataException("Unexpected HLS sequence or segment duration.");
                string path = Path.Combine(dir, "part" + index.ToString("D10", Inv) + ".ts");
                byte[] bytes = File.ReadAllBytes(path);
                if (bytes.Length == 0 || bytes.Length % 188 != 0 || bytes[0] != 0x47)
                    throw new InvalidDataException("Incomplete MPEG-TS segment.");
                File.Delete(path);
                delivered += length;
                double fraction = info.Duration > 0 ? Math.Min(1, delivered / info.Duration) : 0;
                if (length < 1.999 || delivered + 0.017 >= info.Duration && info.Duration > 0) fraction = 1;
                token.ThrowIfCancellationRequested();
                emit(bytes, length, fraction);
                next++;
                length = 0;
            }, token);
            if (!complete || next == 0) throw new InvalidDataException("The encoder produced no complete stream.");
        }
        finally
        {
            // The folder is unique to this invocation and contains only generated chunks.
            foreach (string file in Directory.GetFiles(dir, "part*.ts")) File.Delete(file);
            Directory.Delete(dir);
        }
    }
}
