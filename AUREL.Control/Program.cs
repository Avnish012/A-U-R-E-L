using System.Diagnostics;
using System.Net;
using System.Net.Http.Json;
using System.IO.Compression;
using System.Text.Json;
using System.Drawing.Drawing2D;

namespace AurelControl;

internal static class Program
{
    [STAThread]
    private static void Main()
    {
        ApplicationConfiguration.Initialize();
        Application.Run(new ControlWindow());
    }
}

internal sealed class ControlWindow : Form
{
    private readonly string root = FindAurelRoot();
    private readonly string dataDir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "AUREL Media", "data");
    private readonly string url = "http://127.0.0.1:8096";
    private readonly HttpClient http = new() { Timeout = TimeSpan.FromSeconds(2) };
    private readonly Label state = new();
    private readonly Label detail = new();
    private readonly TextBox logs = new();
    private readonly Button start = new();
    private readonly Button stop = new();
    private readonly System.Windows.Forms.Timer poll = new() { Interval = 3000 };
    private readonly System.Windows.Forms.Timer updateTimer = new() { Interval = 6 * 60 * 60 * 1000 };
    private readonly Label updateInfo = new();
    private bool updateCheckRunning;
    private string? nodePath;

    public ControlWindow()
    {
        Text = "AUREL Control";
        MinimumSize = new Size(760, 560);
        Size = new Size(900, 650);
        StartPosition = FormStartPosition.CenterScreen;
        BackColor = Color.FromArgb(13, 17, 25);
        ForeColor = Color.White;
        Font = new Font("Segoe UI", 10);
        BuildUi();
        Shown += async (_, _) => { LoadUpdateState(); await CheckForUpdates(); await RefreshStatus(); poll.Start(); updateTimer.Start(); };
        FormClosing += async (_, e) => { if (await IsHealthy()) { e.Cancel = true; MessageBox.Show("Arrête AUREL Media avant de fermer AUREL Control. Tu peux réduire cette fenêtre : le serveur restera surveillé et ses journaux seront enregistrés.", "Serveur encore actif", MessageBoxButtons.OK, MessageBoxIcon.Information); } };
        FormClosed += (_, _) => { poll.Stop(); updateTimer.Stop(); http.Dispose(); };
        updateTimer.Tick += async (_, _) => await CheckForUpdates();
        poll.Tick += async (_, _) => await RefreshStatus();
    }

    private Button MakeButton(string caption, int width = 150)
    {
        var b = new Button { Text = caption, Width = width, Height = 44, FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(30, 34, 44), ForeColor = Color.FromArgb(238, 241, 248), Cursor = Cursors.Hand, Margin = new Padding(6), Font = new Font("Segoe UI Semibold", 9.5f) };
        b.FlatAppearance.BorderColor = Color.FromArgb(65, 73, 91); b.FlatAppearance.BorderSize = 1;
        b.FlatAppearance.MouseOverBackColor = Color.FromArgb(48, 53, 67); b.FlatAppearance.MouseDownBackColor = Color.FromArgb(65, 71, 88);
        return b;
    }

    private void BuildUi()
    {
        var layout = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 1, RowCount = 4, Padding = new Padding(30, 24, 30, 24), BackColor = BackColor };
        layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 92)); layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 142));
        layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 116)); layout.RowStyles.Add(new RowStyle(SizeType.Percent, 100)); Controls.Add(layout);
        var header = new Panel { Dock = DockStyle.Fill, BackColor = BackColor };
        var logo = new Label { Text = "AUREL", Font = new Font("Segoe UI", 27, FontStyle.Bold), ForeColor = Color.FromArgb(248, 249, 252), AutoSize = true, Location = new Point(0, -2) };
        var sub = new Label { Text = "CONTROL  /  PRIVATE MEDIA SERVER", Font = new Font("Segoe UI", 8.5f, FontStyle.Bold), ForeColor = Color.FromArgb(139, 151, 174), AutoSize = true, Location = new Point(4, 51) };
        var version = new Label { Text = "LIQUID GLASS", Font = new Font("Segoe UI", 8, FontStyle.Bold), ForeColor = Color.FromArgb(176, 185, 204), AutoSize = true, Anchor = AnchorStyles.Top | AnchorStyles.Right, Location = new Point(690, 22) };
        header.Resize += (_, _) => version.Left = header.ClientSize.Width - version.Width - 8; header.Controls.AddRange(new Control[] { logo, sub, version }); layout.Controls.Add(header, 0, 0);
        var statusPanel = new GlassPanel { Dock = DockStyle.Fill, Padding = new Padding(22), Radius = 18 };
        var eyebrow = new Label { Text = "ÉTAT DU SYSTÈME", Font = new Font("Segoe UI", 8, FontStyle.Bold), ForeColor = Color.FromArgb(145, 157, 180), AutoSize = true, Location = new Point(22, 17) };
        state.Text = "Vérification du serveur…"; state.Font = new Font("Segoe UI Semibold", 17); state.ForeColor = Color.FromArgb(235, 239, 247); state.AutoSize = true; state.Location = new Point(22, 42);
        detail.Text = "http://127.0.0.1:8096"; detail.Font = new Font("Segoe UI", 9); detail.ForeColor = Color.FromArgb(157, 169, 190); detail.AutoSize = true; detail.Location = new Point(24, 82);
        var dot = new Label { Text = "●", Font = new Font("Segoe UI", 14), ForeColor = Color.FromArgb(157, 169, 190), AutoSize = true, Location = new Point(780, 45) };
        statusPanel.Resize += (_, _) => dot.Left = statusPanel.ClientSize.Width - dot.Width - 22; updateInfo.Text = "Mise à jour : vérification au démarrage"; updateInfo.Font = new Font("Segoe UI", 8.5f); updateInfo.ForeColor = Color.FromArgb(157, 169, 190); updateInfo.AutoSize = true; updateInfo.Location = new Point(24, 108);
        statusPanel.Controls.AddRange(new Control[] { eyebrow, state, detail, updateInfo, dot }); layout.Controls.Add(statusPanel, 0, 1);
        var actions = new FlowLayoutPanel { Dock = DockStyle.Fill, FlowDirection = FlowDirection.LeftToRight, WrapContents = true, Padding = new Padding(0, 16, 0, 0), BackColor = BackColor };
        start.Text = "▶   Démarrer"; start.Width = 150; start.Height = 46; start.BackColor = Color.FromArgb(235, 238, 245); start.ForeColor = Color.FromArgb(20, 23, 31); start.Font = new Font("Segoe UI Semibold", 9.5f); start.FlatAppearance.BorderSize = 0; start.Click += async (_, _) => await StartServer();
        stop.Text = "■   Arrêter"; stop.Click += async (_, _) => await StopServer();
        var open = MakeButton("↗   Ouvrir AUREL", 160); open.Click += (_, _) => OpenAurel();
        var backup = MakeButton("◈   Sauvegarder", 150); backup.Click += async (_, _) => await Backup();
        var setup = MakeButton("◎   Configurer AUREL ID", 190); setup.Click += async (_, _) => await SetupId();
        var logsButton = MakeButton("☷   Journaux", 130); logsButton.Click += (_, _) => OpenLogs();
        foreach (var button in new[] { start, stop, open, backup, setup, logsButton }) actions.Controls.Add(button); layout.Controls.Add(actions, 0, 2);
        var logsCard = new GlassPanel { Dock = DockStyle.Fill, Padding = new Padding(16), Radius = 16 };
        var logsTitle = new Label { Text = "JOURNAUX ET ACTIVITÉ", Font = new Font("Segoe UI", 8, FontStyle.Bold), ForeColor = Color.FromArgb(148, 160, 182), Dock = DockStyle.Top, Height = 24 };
        logs.Dock = DockStyle.Fill; logs.Multiline = true; logs.ReadOnly = true; logs.ScrollBars = ScrollBars.Vertical; logs.BackColor = Color.FromArgb(12, 15, 22); logs.ForeColor = Color.FromArgb(190, 201, 219); logs.BorderStyle = BorderStyle.None; logs.Font = new Font("Cascadia Mono", 9);
        logs.Text = "Les événements de démarrage et les diagnostics apparaîtront ici."; logsCard.Controls.Add(logs); logsCard.Controls.Add(logsTitle); layout.Controls.Add(logsCard, 0, 3);
    }

    private void Log(string message)
    {
        if (logs.Text.StartsWith("Les événements")) logs.Clear();
        logs.AppendText($"[{DateTime.Now:HH:mm:ss}] {message}{Environment.NewLine}");
    }

    private static string FindAurelRoot()
    {
        var dir = new DirectoryInfo(AppContext.BaseDirectory);
        while (dir is not null) { if (File.Exists(Path.Combine(dir.FullName, "server", "server.mjs")) && Directory.Exists(Path.Combine(dir.FullName, "web"))) return dir.FullName; dir = dir.Parent; }
        return AppContext.BaseDirectory;
    }

    private string ServerScript => Path.Combine(root, "server", "server.mjs");
        private string PidInfo => Path.Combine(dataDir, "control-process.json");
    private string StdOut => Path.Combine(dataDir, "server.log");
    private string StdErr => Path.Combine(dataDir, "server-error.log");
    private string UpdateStateFile => Path.Combine(dataDir, "update-status.json");

    private void SaveUpdateState(string status, string message, string version = "")
    {
        try
        {
            Directory.CreateDirectory(dataDir);
            var record = new { status, message, version, checkedAt = DateTimeOffset.UtcNow };
            File.WriteAllText(UpdateStateFile, JsonSerializer.Serialize(record, new JsonSerializerOptions { WriteIndented = true }));
            updateInfo.Text = "Mise à jour : " + message;
        }
        catch (Exception ex) { Log("Impossible d'enregistrer l'état de mise à jour : " + ex.Message); }
    }

    private void LoadUpdateState()
    {
        try
        {
            if (!File.Exists(UpdateStateFile)) return;
            using var doc = JsonDocument.Parse(File.ReadAllText(UpdateStateFile));
            if (doc.RootElement.TryGetProperty("message", out var message)) updateInfo.Text = "Mise à jour : " + message.GetString();
        }
        catch { updateInfo.Text = "Mise à jour : état précédent illisible"; }
    }

    private async Task CheckForUpdates()
    {
        if (updateCheckRunning) return;
        updateCheckRunning = true;
        try
        {
            Log("Recherche automatique des mises à jour GitHub…");
            using var client = new HttpClient { Timeout = TimeSpan.FromSeconds(20) };
            client.DefaultRequestHeaders.UserAgent.ParseAdd("AUREL-Control-Updater/1.0");
            client.DefaultRequestHeaders.Accept.ParseAdd("application/vnd.github+json");
            using var response = await client.GetAsync("https://api.github.com/repos/Avnish012/A-U-R-E-L/releases/latest");
            if (response.StatusCode == HttpStatusCode.NotFound) { Log("Aucune version publiée sur GitHub pour le moment."); SaveUpdateState("unavailable", "aucune version publiée"); return; }
            response.EnsureSuccessStatusCode();
            using var document = JsonDocument.Parse(await response.Content.ReadAsStringAsync());
            var release = document.RootElement;
            var tag = release.GetProperty("tag_name").GetString() ?? "";
            var latestText = tag.TrimStart('v', 'V');
            if (!Version.TryParse(latestText, out var latest) || !Version.TryParse(Application.ProductVersion.Split('+')[0], out var current))
            {
                Log("Version GitHub ou version installée illisible : mise à jour ignorée.");
                SaveUpdateState("error", "version impossible à vérifier");
                return;
            }
            latest = new Version(latest.Major, latest.Minor, Math.Max(0, latest.Build));
            current = new Version(current.Major, current.Minor, Math.Max(0, current.Build));
            if (latest <= current) { Log("AUREL Media est à jour (version " + current + ")."); SaveUpdateState("up-to-date", "à jour · v" + current, current.ToString()); return; }
            var asset = release.GetProperty("assets").EnumerateArray()
                .FirstOrDefault(a => (a.GetProperty("name").GetString() ?? "").StartsWith("AUREL-Media-Setup-", StringComparison.OrdinalIgnoreCase)
                    && (a.GetProperty("name").GetString() ?? "").EndsWith(".exe", StringComparison.OrdinalIgnoreCase));
            if (asset.ValueKind == JsonValueKind.Undefined) { Log("Une nouvelle version existe, mais son installateur n'est pas encore disponible."); SaveUpdateState("pending", "nouvelle version disponible · installateur absent", latest.ToString()); return; }
            var downloadUrl = asset.GetProperty("browser_download_url").GetString();
            if (string.IsNullOrWhiteSpace(downloadUrl) || !downloadUrl.StartsWith("https://github.com/", StringComparison.OrdinalIgnoreCase))
                throw new InvalidOperationException("Adresse de téléchargement GitHub non valide.");
            var digest = asset.TryGetProperty("digest", out var digestElement) ? digestElement.GetString() : null;
            if (string.IsNullOrWhiteSpace(digest) || !digest.StartsWith("sha256:", StringComparison.OrdinalIgnoreCase))
            {
                Log("GitHub ne fournit pas d'empreinte SHA-256 pour cet installateur : installation refusée par sécurité.");
                SaveUpdateState("error", "empreinte SHA-256 absente · installation refusée", latest.ToString());
                return;
            }
            Log("Nouvelle version " + latest + " trouvée. Téléchargement automatique…");
            SaveUpdateState("downloading", "téléchargement de v" + latest, latest.ToString());
            var installerPath = Path.Combine(Path.GetTempPath(), "AUREL-Media-Setup-" + latest + ".exe");
            using (var download = await client.GetAsync(downloadUrl, HttpCompletionOption.ResponseHeadersRead))
            {
                download.EnsureSuccessStatusCode();
                await using var source = await download.Content.ReadAsStreamAsync();
                await using var target = File.Create(installerPath);
                await source.CopyToAsync(target);
            }
            if (!File.Exists(installerPath) || new FileInfo(installerPath).Length < 1024 * 1024)
                throw new InvalidOperationException("Le fichier d'installation téléchargé est incomplet.");
            await using (var verifyStream = File.OpenRead(installerPath))
            {
                var actual = Convert.ToHexString(await System.Security.Cryptography.SHA256.HashDataAsync(verifyStream));
                var expected = digest["sha256:".Length..].Trim();
                if (!actual.Equals(expected, StringComparison.OrdinalIgnoreCase))
                    throw new InvalidOperationException("L'empreinte SHA-256 de l'installateur ne correspond pas à celle publiée par GitHub.");
            }
            Log("Téléchargement vérifié : empreinte SHA-256 correcte.");
            SaveUpdateState("verified", "téléchargement vérifié · v" + latest, latest.ToString());
            Log("Sauvegarde des données avant la mise à jour…");
            await RunBackup();
            if (await IsHealthy())
            {
                await StopServer();
                if (await IsHealthy())
                {
                    Log("Mise à jour reportée : le serveur actif n'a pas pu être arrêté en toute sécurité.");
                    return;
                }
            }
            Log("Installation de la mise à jour " + latest + "…");
            SaveUpdateState("installing", "installation de v" + latest + " en cours", latest.ToString());
            Process.Start(new ProcessStartInfo(installerPath, "/VERYSILENT /SUPPRESSMSGBOXES /RESTARTAPPLICATIONS /CLOSEAPPLICATIONS")
            {
                UseShellExecute = true,
                WorkingDirectory = Path.GetDirectoryName(installerPath)!
            });
            Application.Exit();
        }
        catch (Exception ex)
        {
            Log("Vérification / mise à jour impossible : " + ex.Message);
            SaveUpdateState("error", "échec · " + ex.Message);
        }
        finally { updateCheckRunning = false; }
    }

    private async Task<bool> IsHealthy()
    {
        try { using var r = await http.GetAsync(url + "/api/health"); return r.IsSuccessStatusCode; }
        catch { return false; }
    }

    private async Task RefreshStatus()
    {
        bool healthy = await IsHealthy();
        state.Text = healthy ? "●  AUREL Media fonctionne" : "○  AUREL Media est arrêté";
        state.ForeColor = healthy ? Color.FromArgb(102, 220, 157) : Color.FromArgb(255, 174, 110);
        detail.Text = healthy ? url : "Le serveur local ne répond pas.";
        start.Enabled = !healthy;
        stop.Enabled = healthy || ReadOwnedProcess() is not null;
    }

    private string? FindNode()
    {
        var bundled = Path.Combine(root, "runtime", "node.exe");
        if (File.Exists(bundled)) return bundled;
        var candidates = new List<string>();
        var path = Environment.GetEnvironmentVariable("PATH") ?? "";
        foreach (var dir in path.Split(Path.PathSeparator, StringSplitOptions.RemoveEmptyEntries))
        {
            var candidate = Path.Combine(dir.Trim('"'), "node.exe");
            if (File.Exists(candidate)) candidates.Add(candidate);
        }
        return candidates.FirstOrDefault();
    }

    private async Task StartServer()
    {
        if (await IsHealthy()) { Log("Le serveur est déjà actif. Aucune seconde instance lancée."); return; }
        if (!Directory.Exists(root) || !File.Exists(ServerScript))
        {
            MessageBox.Show("Fichiers AUREL introuvables. Place AUREL Control.exe dans le dossier principal AUREL, à côté de server et web.", "AUREL Control", MessageBoxButtons.OK, MessageBoxIcon.Warning);
            return;
        }
        nodePath = FindNode();
        if (nodePath is null) { MessageBox.Show("Node.js 20 ou plus récent est introuvable. Installe Node.js puis relance AUREL Control.", "Node.js requis", MessageBoxButtons.OK, MessageBoxIcon.Warning); return; }
        try
        {
            Directory.CreateDirectory(dataDir);
            var version = await RunCapture(nodePath, "--version");
            if (!int.TryParse(version.TrimStart('v').Split('.')[0], out var major) || major < 20) throw new InvalidOperationException("Node.js 20 ou plus récent est requis. Version trouvée : " + version);
            {
                Log("Sauvegarde automatique avant démarrage…");
                await RunBackup();
            }
            Log("Vérification de la syntaxe du serveur…");
            await RunCapture(nodePath, $"--check \"{ServerScript}\"");
            File.WriteAllText(StdOut, ""); File.WriteAllText(StdErr, "");
            var info = new ProcessStartInfo(nodePath) { WorkingDirectory = root, UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true };
            info.ArgumentList.Add(ServerScript);
            info.Environment["AUREL_DATA_DIR"] = dataDir;
            var process = Process.Start(info) ?? throw new InvalidOperationException("Windows n'a pas créé le processus Node.js.");
            process.OutputDataReceived += (_, e) => { if (e.Data is not null) try { File.AppendAllText(StdOut, e.Data + Environment.NewLine); } catch { } };
            process.ErrorDataReceived += (_, e) => { if (e.Data is not null) try { File.AppendAllText(StdErr, e.Data + Environment.NewLine); } catch { } };
            process.BeginOutputReadLine(); process.BeginErrorReadLine();
            var stamp = new ProcessStamp { Pid = process.Id, StartedUtcTicks = process.StartTime.ToUniversalTime().Ticks, Executable = Path.GetFullPath(nodePath) };
            File.WriteAllText(PidInfo, JsonSerializer.Serialize(stamp));
            Log($"Processus Node lancé (PID {process.Id}). Attente de disponibilité…");
            for (var i = 0; i < 30; i++) { await Task.Delay(1000); if (await IsHealthy()) { Log("Serveur prêt : " + url); await RefreshStatus(); return; } if (process.HasExited) break; }
            Log("Le serveur n'a pas répondu dans les 30 secondes.");
            await ReadRecentLogs();
            await RefreshStatus();
        }
        catch (Exception ex) { Log("ÉCHEC : " + ex.Message); MessageBox.Show(ex.Message, "Démarrage impossible", MessageBoxButtons.OK, MessageBoxIcon.Error); }
    }

    private async Task<string> RunCapture(string executable, string arguments)
    {
        var psi = new ProcessStartInfo(executable, arguments) { WorkingDirectory = root, UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true };
        psi.Environment["AUREL_DATA_DIR"] = dataDir;
        using var p = Process.Start(psi) ?? throw new InvalidOperationException("Impossible de démarrer le contrôle Node.");
        var output = await p.StandardOutput.ReadToEndAsync(); var error = await p.StandardError.ReadToEndAsync();
        await p.WaitForExitAsync();
        if (p.ExitCode != 0) throw new InvalidOperationException(string.IsNullOrWhiteSpace(error) ? output : error);
        return output;
    }

    private Task RunBackup()
    {
        var backupDir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "AUREL Media Backups");
        Directory.CreateDirectory(dataDir);
        var files = Directory.EnumerateFiles(dataDir, "*", SearchOption.AllDirectories)
            .Where(f => !string.Equals(Path.GetFileName(f), "server.pid", StringComparison.OrdinalIgnoreCase))
            .ToArray();
        if (files.Length == 0) { Log("Aucune donnée AUREL à sauvegarder pour le moment."); return Task.CompletedTask; }
        Directory.CreateDirectory(backupDir);
        var archive = Path.Combine(backupDir, "AUREL-data-" + DateTime.Now.ToString("yyyyMMdd-HHmmss") + ".zip");
        using (var zip = ZipFile.Open(archive, ZipArchiveMode.Create))
        {
            foreach (var file in files)
            {
                var entry = Path.GetRelativePath(dataDir, file).Replace(Path.DirectorySeparatorChar, '/');
                zip.CreateEntryFromFile(file, entry, CompressionLevel.Optimal);
            }
        }
        foreach (var old in new DirectoryInfo(backupDir).GetFiles("AUREL-data-*.zip").OrderByDescending(f => f.LastWriteTimeUtc).Skip(20)) old.Delete();
        Log("Sauvegarde créée : " + archive);
        return Task.CompletedTask;
    }

    private static string? FindExecutable(string name)
    {
        foreach (var dir in (Environment.GetEnvironmentVariable("PATH") ?? "").Split(Path.PathSeparator, StringSplitOptions.RemoveEmptyEntries))
        { var p = Path.Combine(dir.Trim('"'), name); if (File.Exists(p)) return p; }
        return null;
    }

    private Process? ReadOwnedProcess()
    {
        try
        {
            var stamp = JsonSerializer.Deserialize<ProcessStamp>(File.ReadAllText(PidInfo));
            if (stamp is null) return null;
            var p = Process.GetProcessById(stamp.Pid);
            if (p.HasExited || p.StartTime.ToUniversalTime().Ticks != stamp.StartedUtcTicks) return null;
            if (!string.Equals(Path.GetFullPath(p.MainModule?.FileName ?? ""), Path.GetFullPath(stamp.Executable), StringComparison.OrdinalIgnoreCase)) return null;
            return p;
        }
        catch { return null; }
    }

    private async Task StopServer()
    {
        if (await IsHealthy() == false && ReadOwnedProcess() is null) { Log("Aucun serveur AUREL actif détecté."); return; }
        var p = ReadOwnedProcess();
        if (p is null) { Log("Le serveur répond, mais son processus ne correspond pas au marqueur AUREL. Arrêt automatique refusé par sécurité."); return; }
        try { p.Kill(true); await p.WaitForExitAsync(); try { File.Delete(PidInfo); } catch { } Log("Serveur AUREL arrêté."); }
        catch (Exception ex) { Log("Arrêt impossible : " + ex.Message); }
        await RefreshStatus();
    }

    private void OpenAurel()
    {
        try { Process.Start(new ProcessStartInfo(url) { UseShellExecute = true }); }
        catch (Exception ex) { Log("Ouverture impossible : " + ex.Message); }
    }

    private void OpenLogs()
    {
        Directory.CreateDirectory(dataDir);
        if (!File.Exists(StdOut)) File.WriteAllText(StdOut, "");
        Process.Start(new ProcessStartInfo("notepad.exe", $"\"{StdOut}\"") { UseShellExecute = false });
    }

    private async Task ReadRecentLogs()
    {
        foreach (var f in new[] { StdErr, StdOut })
        {
            if (!File.Exists(f)) continue;
            var lines = await File.ReadAllLinesAsync(f);
            foreach (var line in lines.TakeLast(18)) Log(line);
        }
    }

    private async Task Backup()
    {
        try { if (await IsHealthy()) { MessageBox.Show("Arrête AUREL Media avant une sauvegarde manuelle.", "Sauvegarde", MessageBoxButtons.OK, MessageBoxIcon.Information); return; } await RunBackup(); Log("Sauvegarde terminée."); }
        catch (Exception ex) { Log(ex.Message); MessageBox.Show(ex.Message, "Sauvegarde impossible", MessageBoxButtons.OK, MessageBoxIcon.Error); }
    }

    private async Task SetupId()
    {
        try
        {
            var status = await http.GetFromJsonAsync<AuthStatus>(url + "/api/auth/status");
            if (status?.Configured == true) { MessageBox.Show("AUREL ID est déjà configuré. Aucun compte ne sera remplacé.", "AUREL ID"); return; }
            using var dialog = new SetupDialog();
            if (dialog.ShowDialog(this) != DialogResult.OK) return;
            using var response = await http.PostAsJsonAsync(url + "/api/auth/setup", new { username = dialog.Username, password = dialog.Password });
            var body = await response.Content.ReadAsStringAsync();
            if (!response.IsSuccessStatusCode) throw new InvalidOperationException(body);
            Log("Compte AUREL ID créé sur ce PC.");
            MessageBox.Show("Compte AUREL ID créé.", "AUREL ID", MessageBoxButtons.OK, MessageBoxIcon.Information);
        }
        catch (Exception ex) { MessageBox.Show("Démarre d'abord le serveur, puis réessaie.\n" + ex.Message, "AUREL ID", MessageBoxButtons.OK, MessageBoxIcon.Warning); }
    }
}

internal sealed class GlassPanel : Panel
{
    public int Radius { get; set; } = 16;
    public GlassPanel() { DoubleBuffered = true; BackColor = Color.FromArgb(23, 27, 37); }
    protected override void OnPaint(PaintEventArgs e)
    {
        base.OnPaint(e); if (Width < 2 || Height < 2) return;
        e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
        var rect = new Rectangle(0, 0, Width - 1, Height - 1); using var path = new GraphicsPath();
        int d = Math.Min(Radius * 2, Math.Min(Width, Height));
        path.AddArc(rect.X, rect.Y, d, d, 180, 90); path.AddArc(rect.Right - d, rect.Y, d, d, 270, 90);
        path.AddArc(rect.Right - d, rect.Bottom - d, d, d, 0, 90); path.AddArc(rect.X, rect.Bottom - d, d, d, 90, 90); path.CloseFigure();
        using var fill = new LinearGradientBrush(rect, Color.FromArgb(31, 36, 48), Color.FromArgb(19, 23, 32), 90f);
        using var pen = new Pen(Color.FromArgb(61, 69, 86), 1f); e.Graphics.FillPath(fill, path); e.Graphics.DrawPath(pen, path);
    }
}
internal sealed class ProcessStamp { public int Pid { get; set; } public long StartedUtcTicks { get; set; } public string Executable { get; set; } = ""; }
internal sealed class AuthStatus { public bool Configured { get; set; } }

internal sealed class SetupDialog : Form
{
    private readonly TextBox user = new() { Width = 280 };
    private readonly TextBox pass = new() { Width = 280, UseSystemPasswordChar = true };
    public string Username => user.Text.Trim();
    public string Password => pass.Text;
    public SetupDialog()
    {
        Text = "Créer AUREL ID"; FormBorderStyle = FormBorderStyle.FixedDialog; StartPosition = FormStartPosition.CenterParent; ClientSize = new Size(390, 220); MaximizeBox = false; MinimizeBox = false;
        var u = new Label { Text = "Identifiant", Left = 22, Top = 22, AutoSize = true };
        user.Left = 22; user.Top = 46;
        var p = new Label { Text = "Mot de passe (12 caractères minimum)", Left = 22, Top = 82, AutoSize = true };
        pass.Left = 22; pass.Top = 106;
        var ok = new Button { Text = "Créer le compte", Left = 205, Top = 158, Width = 130, DialogResult = DialogResult.OK };
        var cancel = new Button { Text = "Annuler", Left = 22, Top = 158, Width = 100, DialogResult = DialogResult.Cancel };
        ok.Click += (_, e) => { if (Username.Length < 3 || Password.Length < 12) { MessageBox.Show("Identifiant : 3 caractères minimum. Mot de passe : 12 caractères minimum."); DialogResult = DialogResult.None; } };
        Controls.AddRange(new Control[] { u, user, p, pass, ok, cancel }); AcceptButton = ok; CancelButton = cancel;
    }
}
