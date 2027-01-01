using System.Diagnostics;
using System.Net;
using System.Net.Http.Json;
using System.Text;
using System.Text.Json;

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
        Shown += async (_, _) => { await RefreshStatus(); poll.Start(); };
        FormClosing += async (_, e) => { if (await IsHealthy()) { e.Cancel = true; MessageBox.Show("Arrête AUREL Media avant de fermer AUREL Control. Tu peux réduire cette fenêtre : le serveur restera surveillé et ses journaux seront enregistrés.", "Serveur encore actif", MessageBoxButtons.OK, MessageBoxIcon.Information); } };
        FormClosed += (_, _) => { poll.Stop(); http.Dispose(); };
        poll.Tick += async (_, _) => await RefreshStatus();
    }

    private Button MakeButton(string caption, int width = 150)
    {
        var b = new Button { Text = caption, Width = width, Height = 42, FlatStyle = FlatStyle.Flat, BackColor = Color.FromArgb(34, 43, 58), ForeColor = Color.White, Cursor = Cursors.Hand, Margin = new Padding(5) };
        b.FlatAppearance.BorderColor = Color.FromArgb(70, 86, 108);
        b.FlatAppearance.BorderSize = 1;
        return b;
    }

    private void BuildUi()
    {
        var layout = new TableLayoutPanel { Dock = DockStyle.Fill, ColumnCount = 1, RowCount = 4, Padding = new Padding(24), BackColor = BackColor };
        layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 86));
        layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 118));
        layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 68));
        layout.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
        Controls.Add(layout);

        var header = new Panel { Dock = DockStyle.Fill };
        var logo = new Label { Text = "AUREL", Font = new Font("Segoe UI", 23, FontStyle.Bold), ForeColor = Color.White, AutoSize = true, Location = new Point(0, 0) };
        var sub = new Label { Text = "CONTROL  •  MEDIA SERVER", Font = new Font("Segoe UI", 9), ForeColor = Color.FromArgb(145, 163, 188), AutoSize = true, Location = new Point(4, 43) };
        header.Controls.Add(logo); header.Controls.Add(sub); layout.Controls.Add(header, 0, 0);

        var statusPanel = new Panel { Dock = DockStyle.Fill, BackColor = Color.FromArgb(23, 30, 42), Padding = new Padding(18) };
        state.Text = "Vérification du serveur…"; state.Font = new Font("Segoe UI", 16, FontStyle.Bold); state.AutoSize = true; state.Location = new Point(18, 14);
        detail.Text = "http://127.0.0.1:8096"; detail.ForeColor = Color.FromArgb(165, 180, 200); detail.AutoSize = true; detail.Location = new Point(20, 54);
        statusPanel.Controls.Add(state); statusPanel.Controls.Add(detail); layout.Controls.Add(statusPanel, 0, 1);

        var actions = new FlowLayoutPanel { Dock = DockStyle.Fill, FlowDirection = FlowDirection.LeftToRight, WrapContents = true, Padding = new Padding(0, 10, 0, 0) };
        start.Text = "▶  Démarrer"; start.Click += async (_, _) => await StartServer();
        stop.Text = "■  Arrêter"; stop.Click += async (_, _) => await StopServer();
        var open = MakeButton("Ouvrir AUREL", 145); open.Click += (_, _) => OpenAurel();
        var backup = MakeButton("Sauvegarder", 145); backup.Click += async (_, _) => await Backup();
        var setup = MakeButton("Configurer AUREL ID", 175); setup.Click += async (_, _) => await SetupId();
        var logsButton = MakeButton("Ouvrir les journaux", 175); logsButton.Click += (_, _) => OpenLogs();
        foreach (var b in new[] { start, stop, open, backup, setup, logsButton }) actions.Controls.Add(b);
        layout.Controls.Add(actions, 0, 2);

        logs.Dock = DockStyle.Fill; logs.Multiline = true; logs.ReadOnly = true; logs.ScrollBars = ScrollBars.Vertical;
        logs.BackColor = Color.FromArgb(8, 11, 17); logs.ForeColor = Color.FromArgb(190, 205, 222); logs.BorderStyle = BorderStyle.FixedSingle; logs.Font = new Font("Consolas", 9);
        logs.Text = "Les événements de démarrage et les diagnostics apparaîtront ici.";
        layout.Controls.Add(logs, 0, 3);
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
    private string BackupScript => Path.Combine(root, "backup-aurel-data.ps1");
    private string PidInfo => Path.Combine(dataDir, "control-process.json");
    private string StdOut => Path.Combine(dataDir, "server.log");
    private string StdErr => Path.Combine(dataDir, "server-error.log");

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
            if (File.Exists(BackupScript))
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

    private async Task RunBackup()
    {
        var powershell = FindExecutable("powershell.exe") ?? FindExecutable("pwsh.exe");
        if (powershell is null) throw new InvalidOperationException("PowerShell est introuvable : sauvegarde non exécutée, démarrage annulé.");
        var psi = new ProcessStartInfo(powershell) { WorkingDirectory = root, UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true };
        psi.ArgumentList.Add("-NoProfile"); psi.ArgumentList.Add("-ExecutionPolicy"); psi.ArgumentList.Add("Bypass"); psi.ArgumentList.Add("-File"); psi.ArgumentList.Add(BackupScript);
        psi.ArgumentList.Add("-DataDir"); psi.ArgumentList.Add(dataDir);
        psi.ArgumentList.Add("-BackupDir"); psi.ArgumentList.Add(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments), "AUREL Media Backups"));
        using var p = Process.Start(psi) ?? throw new InvalidOperationException("Impossible de lancer la sauvegarde.");
        var output = await p.StandardOutput.ReadToEndAsync(); var error = await p.StandardError.ReadToEndAsync(); await p.WaitForExitAsync();
        if (!string.IsNullOrWhiteSpace(output)) Log(output.Trim());
        if (p.ExitCode != 0) throw new InvalidOperationException("Sauvegarde impossible : " + error + output);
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
