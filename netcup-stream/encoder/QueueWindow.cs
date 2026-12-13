using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;

// The local queue contains only clips that haven't finished delivery yet.
// Netcup controls the playback clock, even after this window has closed.
public class QueueWindow : Form
{
    private enum Phase { Ready, Sending, Delivered, Ending, Ended, Failed }
    private Phase phase;
    private readonly ListBox queue = new ListBox();
    private readonly Button add, up, down, remove, clear, send, end, copy, open;
    private readonly System.Windows.Forms.Timer tick = new System.Windows.Forms.Timer();
    private readonly Font heading = new Font("Segoe UI Semibold", 18f);
    private readonly Font medium = new Font("Segoe UI Semibold", 11.5f);
    private readonly Font normal = new Font("Segoe UI", 9.5f);
    private readonly Font small = new Font("Segoe UI", 9f);
    private readonly Font bold = new Font("Segoe UI Semibold", 9.5f);
    private readonly Color background = Color.FromArgb(15, 20, 27);
    private readonly Color surface = Color.FromArgb(24, 31, 41);
    private readonly Color darker = Color.FromArgb(18, 24, 33);
    private readonly Color border = Color.FromArgb(48, 59, 73);
    private readonly Color accent = Color.FromArgb(103, 226, 190);
    private readonly Color ink = Color.FromArgb(239, 244, 249);
    private readonly Color subtle = Color.FromArgb(165, 181, 199);
    private readonly Color danger = Color.FromArgb(255, 155, 151);
    private readonly float scale;
    private Rectangle leftPane, rightPane, footer;
    private CancellationTokenSource cancellation;
    private Task transfer;
    private int current = -1, batchCount;
    private double fraction, buffer;
    private bool haveReading, closeAfterEnd;
    private string status = "", clip = "";
    private DateTime copiedUntil;
    private readonly object readingLock = new object();
    private Reading latest;

    private sealed class Clip
    {
        public readonly string Path, Name, Size;
        public Clip(string path)
        {
            FileInfo file = new FileInfo(path);
            Path = file.FullName;
            Name = file.Name;
            Size = file.Length >= 1073741824L
                ? (file.Length / 1073741824d).ToString("0.00") + " GB"
                : (file.Length / 1048576d).ToString("0.#") + " MB";
        }
        public override string ToString() { return Name; }
    }

    private sealed class Reading
    {
        public int Index;
        public double Fraction, Seconds;
        public string Text;
    }

    public QueueWindow()
    {
        Text = "Netcup Stream";
        DoubleBuffered = true;
        ResizeRedraw = true;
        BackColor = background;
        ForeColor = ink;
        Font = normal;
        StartPosition = FormStartPosition.CenterScreen;
        AutoScaleMode = AutoScaleMode.None;
        using (Graphics g = CreateGraphics()) scale = g.DpiX / 96f;
        KeyPreview = true;
        AllowDrop = true;
        DragEnter += AcceptDrop;
        DragDrop += DropFiles;
        queue.AllowDrop = true;
        queue.DragEnter += AcceptDrop;
        queue.DragDrop += DropFiles;
        queue.AccessibleName = "Video queue";
        queue.BackColor = darker;
        queue.ForeColor = ink;
        queue.BorderStyle = BorderStyle.None;
        queue.DrawMode = DrawMode.OwnerDrawFixed;
        queue.ItemHeight = U(45);
        queue.IntegralHeight = false;
        queue.DrawItem += DrawClip;
        queue.SelectedIndexChanged += delegate { SetControls(); };
        queue.KeyDown += QueueKeys;

        add = MakeButton("Add files", delegate { ChooseFiles(); });
        Controls.Add(queue);
        up = MakeButton("Move up", delegate { MoveClip(-1); });
        down = MakeButton("Move down", delegate { MoveClip(1); });
        remove = MakeButton("Remove", delegate { RemoveClip(); });
        clear = MakeButton("Clear", delegate { queue.Items.Clear(); SetControls(); });
        send = MakeButton("Go live", delegate { StartBatch(); });
        end = MakeButton("End broadcast", delegate { RequestEnd(false); });
        copy = MakeButton("Copy link", delegate { CopyLink(); });
        open = MakeButton("Open player", delegate { OpenPlayer(); });
        end.ForeColor = danger;
        end.BackColor = Color.FromArgb(53, 38, 45);
        MinimumSize = SizeFromClientSize(new Size(U(792), U(528)));
        Rectangle desktop = Screen.FromControl(this).WorkingArea;
        ClientSize = new Size(Math.Min(U(974), desktop.Width - U(40)),
                              Math.Min(U(612), desktop.Height - U(65)));
        PlaceControls();
        SetControls();
        tick.Interval = 140;
        tick.Tick += delegate
        {
            if (phase == Phase.Sending) ReadProgress();
            if (copy.Text != "Copy link" && DateTime.UtcNow > copiedUntil) copy.Text = "Copy link";
        };
        tick.Start();
    }

    private int U(int n) { return (int)Math.Round(n * scale); }
    private bool Busy { get { return phase == Phase.Sending || phase == Phase.Ending; } }

    private sealed class QueueButton : Button
    {
        protected override void OnPaint(PaintEventArgs e)
        {
            if (Enabled) { base.OnPaint(e); return; }
            e.Graphics.Clear(Color.FromArgb(34, 43, 55));
            TextRenderer.DrawText(e.Graphics, Text, Font, ClientRectangle, Color.FromArgb(142, 156, 175),
                TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.SingleLine);
        }
    }

    private Button MakeButton(string text, EventHandler click)
    {
        Button b = new QueueButton();
        b.Text = text;
        b.Font = bold;
        b.ForeColor = ink;
        b.BackColor = border;
        b.FlatStyle = FlatStyle.Flat;
        b.FlatAppearance.BorderSize = 0;
        b.FlatAppearance.MouseOverBackColor = Color.FromArgb(63, 76, 91);
        b.Cursor = Cursors.Hand;
        b.Click += click;
        Controls.Add(b);
        return b;
    }

    protected override void OnResize(EventArgs e)
    {
        base.OnResize(e);
        if (open != null && WindowState != FormWindowState.Minimized) PlaceControls();
    }

    private void PlaceControls()
    {
        int pad = U(22), gap = U(14), top = U(74), rail = U(288);
        int width = ClientSize.Width - 2 * pad;
        footer = new Rectangle(pad, ClientSize.Height - pad - U(78), width, U(78));
        leftPane = new Rectangle(pad, top, width - gap - rail, footer.Top - top - gap);
        rightPane = new Rectangle(leftPane.Right + gap, top, rail, leftPane.Height);
        add.SetBounds(leftPane.Right - U(112), top + U(14), U(96), U(32));
        queue.Bounds = Rectangle.FromLTRB(pad + U(1), top + U(60), leftPane.Right - U(1), leftPane.Bottom - U(60));
        int y = leftPane.Bottom - U(46);
        up.SetBounds(pad + U(14), y, U(82), U(32));
        down.SetBounds(pad + U(102), y, U(97), U(32));
        remove.SetBounds(pad + U(205), y, U(80), U(32));
        clear.SetBounds(leftPane.Right - U(79), y, U(65), U(32));
        send.SetBounds(rightPane.Left + U(16), rightPane.Bottom - U(105), rail - U(32), U(42));
        end.SetBounds(send.Left, send.Bottom + U(8), send.Width, U(38));
        open.SetBounds(footer.Right - U(132), footer.Top + U(21), U(116), U(36));
        copy.SetBounds(open.Left - U(104), open.Top, U(96), open.Height);
    }

    private static void Fill(Graphics g, Color color, Rectangle rect)
    {
        using (Brush brush = new SolidBrush(color)) g.FillRectangle(brush, rect);
    }

    private void Caption(Graphics g, string text, Font font, Color color, int x, int y, int w, int h,
                         TextFormatFlags flags = TextFormatFlags.Left)
    {
        TextFormatFlags mode = TextFormatFlags.NoPrefix | TextFormatFlags.NoPadding | TextFormatFlags.EndEllipsis;
        if ((flags & TextFormatFlags.WordBreak) == 0) mode |= TextFormatFlags.SingleLine | TextFormatFlags.VerticalCenter;
        TextRenderer.DrawText(g, text, font, new Rectangle(x, y, w, h), color, mode | flags);
    }

    private void DrawClip(object sender, DrawItemEventArgs e)
    {
        if (e.Index < 0 || e.Index >= queue.Items.Count) return;
        Clip file = (Clip)queue.Items[e.Index];
        bool active = phase == Phase.Sending && e.Index == current;
        bool selected = (e.State & DrawItemState.Selected) != 0;
        bool done = phase == Phase.Sending && e.Index < current;
        Rectangle r = e.Bounds;
        Fill(e.Graphics, active ? Color.FromArgb(25, 58, 57) :
             selected ? Color.FromArgb(39, 52, 67) : darker, r);
        if (active || selected) Fill(e.Graphics, active ? accent : subtle, new Rectangle(r.Left, r.Top, U(3), r.Height));
        Caption(e.Graphics, (e.Index + 1).ToString("00"), small, active || done ? accent : subtle,
                r.Left + U(15), r.Top, U(34), r.Height);
        Caption(e.Graphics, file.Name, normal, done ? subtle : ink, r.Left + U(54),
                r.Top, r.Width - U(166), r.Height);
        Caption(e.Graphics, done ? "Sent" : active ? fraction.ToString("P0") : file.Size, small,
                done || active ? accent : subtle, r.Right - U(108), r.Top, U(92), r.Height, TextFormatFlags.Right);
    }

    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e);
        if (open == null) return;
        Graphics g = e.Graphics;
        int pad = leftPane.Left;
        int[] heights = { 10, 22, 32, 18, 10 };
        for (int i = 0; i < heights.Length; i++)
            Fill(g, accent, new Rectangle(pad + U(i * 6), U(37) - U(heights[i]) / 2, U(4), U(heights[i])));
        Caption(g, "Netcup Stream", heading, ink, pad + U(44), U(14), U(300), U(44));
        string state = phase == Phase.Sending ? "Sending to Netcup" : phase == Phase.Delivered ? "Queue delivered" :
                       phase == Phase.Ending ? "Ending broadcast" : phase == Phase.Ended ? "Broadcast ended" :
                       phase == Phase.Failed ? "Check broadcast" : "Ready to encode";
        Caption(g, state, bold, phase == Phase.Failed ? danger : phase == Phase.Sending ? accent : subtle,
                rightPane.Left, U(17), rightPane.Width, U(40), TextFormatFlags.Right);
        Fill(g, surface, leftPane);
        Fill(g, surface, rightPane);
        Fill(g, surface, footer);
        int x = leftPane.Left + U(16), y = leftPane.Top;
        Caption(g, "Video queue", medium, ink, x, y, U(112), U(60));
        Caption(g, queue.Items.Count.ToString() + (queue.Items.Count == 1 ? " file" : " files"),
                small, subtle, x + U(112), y, U(120), U(60));
        if (queue.Items.Count == 0)
        {
            Fill(g, darker, queue.Bounds);
            int center = queue.Top + queue.Height / 2;
            Caption(g, "Drop video files here", medium, ink, queue.Left, center - U(28), queue.Width, U(26),
                    TextFormatFlags.HorizontalCenter);
            Caption(g, "Clips play in queue order, one after another.", normal, subtle,
                    queue.Left, center + U(2), queue.Width, U(25), TextFormatFlags.HorizontalCenter);
        }

        x = rightPane.Left + U(16);
        int room = rightPane.Width - U(32);
        Caption(g, "Broadcast", medium, ink, x, y, room, U(60));
        string count = batchCount > 0 && current >= 0 ? "Clip " + (current + 1) + " of " + batchCount : "";
        Caption(g, count, small, subtle, x + U(107), y, room - U(107), U(60), TextFormatFlags.Right);
        Caption(g, clip.Length > 0 ? clip : "No active transfer", normal, ink, x, y + U(57), room, U(24));
        Rectangle track = new Rectangle(x, y + U(90), room, U(5));
        Fill(g, border, track);
        if (current >= 0 && batchCount > 0)
            Fill(g, accent, new Rectangle(track.Left, track.Top, (int)(room * ((current + fraction) / batchCount)), track.Height));
        Caption(g, phase == Phase.Sending ? "Server buffer" : "Last buffer reading", small, subtle,
                x, y + U(104), room - U(90), U(24));
        Caption(g, haveReading ? buffer.ToString("0.0") + " s" : "\u2014", bold, accent,
                x + room - U(103), y + U(104), U(103), U(24), TextFormatFlags.Right);
        Caption(g, status, small, phase == Phase.Failed ? danger : subtle, x, y + U(133),
                room, send.Top - y - U(184), TextFormatFlags.WordBreak);
        Caption(g, "Anyone with the public link can watch.", bold, ink,
                x, send.Top - U(46), room, U(42), TextFormatFlags.WordBreak);
        x = footer.Left + U(16);
        Caption(g, "Public player", bold, ink, x, footer.Top + U(14), copy.Left - x - U(12), U(22));
        Caption(g, Broadcast.WatchUrl, normal, subtle, x, footer.Top + U(37), copy.Left - x - U(12), U(24));
    }

    private void SetControls()
    {
        if (open == null || IsDisposed) return;
        int n = queue.Items.Count, i = queue.SelectedIndex;
        queue.Visible = n > 0;
        add.Enabled = !Busy;
        up.Enabled = !Busy && i > 0;
        down.Enabled = !Busy && i >= 0 && i < n - 1;
        remove.Enabled = !Busy && i >= 0;
        clear.Enabled = !Busy && n > 0;
        send.Enabled = !Busy && n > 0;
        send.Text = phase == Phase.Sending ? "Sending\u2026" : "Go live";
        send.BackColor = send.Enabled ? accent : border;
        send.ForeColor = background;
        send.FlatAppearance.MouseOverBackColor = Color.FromArgb(141, 239, 211);
        end.Enabled = phase != Phase.Ending;
        if (phase == Phase.Ready) status = "Go live encodes the queue and sends it to Netcup. Playback starts after buffering.";
        queue.Invalidate();
        Invalidate();
    }

    private void AcceptDrop(object sender, DragEventArgs e)
    {
        e.Effect = !Busy && e.Data.GetDataPresent(DataFormats.FileDrop) ? DragDropEffects.Copy : DragDropEffects.None;
    }

    private void DropFiles(object sender, DragEventArgs e)
    {
        if (!Busy && e.Data.GetDataPresent(DataFormats.FileDrop))
            AddClips((string[])e.Data.GetData(DataFormats.FileDrop));
    }

    private void ChooseFiles()
    {
        using (OpenFileDialog d = new OpenFileDialog())
        {
            d.Title = "Add videos to the queue";
            d.Multiselect = true;
            d.Filter = "Video files|*.mp4;*.mov;*.m4v;*.mkv;*.webm;*.ts;*.m2ts;*.avi;*.mpg;*.mpeg;*.wmv;*.flv;*.mts;*.vob;*.ogv;*.3gp|All files|*.*";
            if (d.ShowDialog(this) == DialogResult.OK) AddClips(d.FileNames);
        }
    }

    private void AddClips(string[] files)
    {
        if (Busy || files == null) return;
        int prior = queue.Items.Count, skipped = 0;
        queue.BeginUpdate();
        try
        {
            foreach (string file in files)
            {
                if (!File.Exists(file)) { skipped++; continue; }
                try { queue.Items.Add(new Clip(file)); }
                catch (IOException) { skipped++; }
                catch (UnauthorizedAccessException) { skipped++; }
            }
            if (queue.Items.Count > prior) queue.SelectedIndex = prior;
        }
        finally { queue.EndUpdate(); }
        SetControls();
        if (skipped > 0) MessageBox.Show(this, "Some items could not be opened. Drop individual video files.",
            Text, MessageBoxButtons.OK, MessageBoxIcon.Information);
    }

    private void QueueKeys(object sender, KeyEventArgs e)
    {
        if (Busy) return;
        if (e.KeyCode == Keys.Delete) RemoveClip();
        else if (e.Alt && e.KeyCode == Keys.Up) MoveClip(-1);
        else if (e.Alt && e.KeyCode == Keys.Down) MoveClip(1);
        else return;
        e.SuppressKeyPress = true;
    }

    private void MoveClip(int step)
    {
        int i = queue.SelectedIndex, j = i + step;
        if (Busy || i < 0 || j < 0 || j >= queue.Items.Count) return;
        object file = queue.Items[i];
        queue.BeginUpdate();
        queue.Items.RemoveAt(i);
        queue.Items.Insert(j, file);
        queue.SelectedIndex = j;
        queue.EndUpdate();
        queue.Focus();
    }

    private void RemoveClip()
    {
        int i = queue.SelectedIndex;
        if (Busy || i < 0) return;
        queue.Items.RemoveAt(i);
        if (queue.Items.Count > 0) queue.SelectedIndex = Math.Min(i, queue.Items.Count - 1);
        queue.Focus();
    }

    // Coalesce frequent encoder updates instead of blocking the sending thread on painting.
    private void Report(int index, double value, double seconds, string text)
    {
        lock (readingLock)
            latest = new Reading { Index = index, Fraction = value, Seconds = seconds, Text = text };
    }

    private void ReadProgress()
    {
        Reading r;
        lock (readingLock) { r = latest; latest = null; }
        if (r == null || batchCount == 0) return;
        int index = Math.Max(0, Math.Min(batchCount - 1, r.Index));
        if (index != current) queue.SelectedIndex = index;
        current = index;
        clip = ((Clip)queue.Items[index]).Name;
        fraction = double.IsNaN(r.Fraction) ? 0 : Math.Max(0, Math.Min(1, r.Fraction));
        if (r.Seconds >= 0 && !double.IsInfinity(r.Seconds))
        {
            haveReading = true;
            buffer = r.Seconds;
        }
        status = r.Text ?? "Sending video to Netcup\u2026";
        queue.Invalidate();
        Invalidate(rightPane);
    }

    private async void StartBatch()
    {
        if (Busy || queue.Items.Count == 0) return;
        if (phase == Phase.Failed && MessageBox.Show(this,
                "Some clips may already be buffered. Sending again can repeat them. Send this queue now?",
                Text, MessageBoxButtons.OKCancel, MessageBoxIcon.Warning, MessageBoxDefaultButton.Button2) != DialogResult.OK)
            return;

        string[] paths = new string[queue.Items.Count];
        for (int i = 0; i < paths.Length; i++) paths[i] = ((Clip)queue.Items[i]).Path;
        phase = Phase.Sending;
        batchCount = paths.Length;
        current = 0;
        queue.SelectedIndex = 0;
        fraction = 0;
        haveReading = false;
        clip = ((Clip)queue.Items[0]).Name;
        status = "Preparing video and connecting to Netcup\u2026";
        lock (readingLock) latest = null;
        var source = new CancellationTokenSource();
        cancellation = source;
        SetControls();
        try
        {
            transfer = Task.Run(delegate { Broadcast.Send(paths, Report, source.Token); });
            await transfer;
            if (IsDisposed || phase != Phase.Sending) return;
            ReadProgress();
            phase = Phase.Delivered;
            current = batchCount - 1;
            fraction = 1;
            clip = batchCount == 1 ? "One clip delivered" : batchCount + " clips delivered";
            status = "Netcup plays the remaining buffer even if you close this window. Add more files to continue.";
            queue.Items.Clear();
        }
        catch (Exception ex)
        {
            if (IsDisposed || phase != Phase.Sending) return;
            phase = Phase.Failed;
            status = "Delivery interrupted. Check the player before sending again.";
            SetControls();
            MessageBox.Show(this, ex.Message, "Could not finish delivery", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
        finally
        {
            if (cancellation == source) cancellation = null;
            source.Dispose();
            if (!IsDisposed) SetControls();
        }
    }

    private async void RequestEnd(bool close)
    {
        if (phase == Phase.Ending) return;
        string message = "End public playback and clear the Netcup buffer? This will stop any active transfer. Your local files stay on this PC.";
        if (MessageBox.Show(this, message, close ? "End broadcast and close" : "End broadcast",
                MessageBoxButtons.OKCancel, MessageBoxIcon.Warning, MessageBoxDefaultButton.Button2) != DialogResult.OK)
            return;
        closeAfterEnd = close;
        phase = Phase.Ending;
        status = "Stopping delivery and clearing the server buffer\u2026";
        SetControls();
        try
        {
            if (cancellation != null) cancellation.Cancel();
            // Always wait for the sender to exit before clearing the remote buffer.
            if (transfer != null)
            {
                try { await transfer; }
                catch (Exception) { /* Stopping still has to run after an interrupted send. */ }
            }
            await Task.Run((Action)Broadcast.Stop);
            if (IsDisposed) return;
            phase = Phase.Ended;
            clip = "";
            batchCount = 0;
            current = -1;
            haveReading = false;
            status = "Netcup has cleared the broadcast. Go live to send a new queue.";
            SetControls();
            if (closeAfterEnd) Close();
        }
        catch (Exception ex)
        {
            if (IsDisposed) return;
            phase = Phase.Failed;
            closeAfterEnd = false;
            status = "Playback may still be active. Try End broadcast again.";
            SetControls();
            MessageBox.Show(this, ex.Message, "Could not confirm the end of playback",
                MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }

    private void CopyLink()
    {
        try
        {
            Clipboard.SetText(Broadcast.WatchUrl);
            copiedUntil = DateTime.UtcNow.AddSeconds(2);
            copy.Text = "Copied";
        }
        catch (Exception) { MessageBox.Show(this, Broadcast.WatchUrl, "Public viewing link"); }
    }

    private void OpenPlayer()
    {
        try
        {
            Uri url;
            if (!Uri.TryCreate(Broadcast.WatchUrl, UriKind.Absolute, out url) || url.Scheme != Uri.UriSchemeHttps)
                throw new InvalidOperationException("The player needs a valid HTTPS address.");
            Process.Start(new ProcessStartInfo(url.AbsoluteUri) { UseShellExecute = true });
        }
        catch (Exception ex) { MessageBox.Show(this, ex.Message, "Could not open player"); }
    }

    protected override void OnFormClosing(FormClosingEventArgs e)
    {
        if (e.CloseReason == CloseReason.UserClosing && Busy)
        {
            e.Cancel = true;
            if (phase == Phase.Sending) RequestEnd(true);
        }
        else if (Busy && cancellation != null) cancellation.Cancel();
        base.OnFormClosing(e);
    }

    protected override void Dispose(bool disposing)
    {
        if (disposing)
        {
            tick.Dispose();
            if (cancellation != null) cancellation.Cancel();
            heading.Dispose();
            medium.Dispose();
            normal.Dispose();
            small.Dispose();
            bold.Dispose();
        }
        base.Dispose(disposing);
    }
}
