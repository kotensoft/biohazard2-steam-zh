using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Windows.Forms;

internal static class SteamChineseLauncher
{
    const string StockSha = "72f14437d79367bef6ec88a9c35bc0c2d796097ac527fcda6a40a104644f758b";
    const string Chinese = "\u7b80\u4f53\u4e2d\u6587";
    private static readonly BindingFlags Instance = BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic;
    private static Form hooked;
    private static string steamRoot;
    private static bool gameActive;

    [STAThread]
    static int Main(string[] args)
    {
        try
        {
            steamRoot = Path.GetFullPath(AppDomain.CurrentDomain.BaseDirectory);
            string exe = Path.Combine(steamRoot, "4249110_Launcher.re2zh-stock.exe");
            using (var lockStock = VerifyFile(exe, StockSha))
            {
                return RunLauncher(exe, args);
            }
        }
        catch (Exception ex) { ShowError(null, ex.Message); return 1; }
    }

    private static int RunLauncher(string exe, string[] args)
    {
        if (args.Length != 0) return RunStock(exe, args);
        Environment.CurrentDirectory = Path.GetDirectoryName(exe);
        Assembly stock;
        Type formType;
        try {
            stock = Assembly.LoadFrom(exe);
            formType = stock.GetTypes().Single(t => t.BaseType == typeof(Form) && t.Name == "Form1");
        } catch (Exception) { return RunStock(exe, args); }
        EventHandler idle = null;
        idle = (s, e) => {
            Form form = Application.OpenForms.Cast<Form>().SingleOrDefault(f => f.GetType() == formType);
            if (form == null || !form.Visible) return;
            Application.Idle -= idle;
            try { AddChinese(form); }
            catch (Exception ex) { ShowError(form, ex.Message); }
        };
        Application.Idle += idle;
        MethodInfo entry = stock.EntryPoint;
        entry.Invoke(null, entry.GetParameters().Length == 0 ? null : new object[] { args });
        return 0;
    }

    // Standard Windows argv quoting; preserve explicit Steam command-line overrides for stock.
    private static string Quote(string value)
    {
        var b = new System.Text.StringBuilder("\"");
        int slashes = 0;
        foreach (char c in value)
        {
            if (c == '\\') { ++slashes; continue; }
            b.Append('\\', c == '\"' ? slashes * 2 + 1 : slashes);
            b.Append(c);
            slashes = 0;
        }
        return b.Append('\\', slashes * 2).Append('\"').ToString();
    }

    private static int RunStock(string path, string[] args)
    {
        using (var p = Process.Start(new ProcessStartInfo(path, String.Join(" ", args.Select(Quote))) {
            UseShellExecute = false, WorkingDirectory = Path.GetDirectoryName(path)
        }))
        {
            if (p == null) throw new InvalidOperationException("Could not start stock launcher.");
            p.WaitForExit();
            return p.ExitCode;
        }
    }

    private static EventHandler StockHandler(Form form, string method)
    {
        return (EventHandler)Delegate.CreateDelegate(typeof(EventHandler), form,
            form.GetType().GetMethod(method, Instance, null, new[] { typeof(object), typeof(EventArgs) }, null));
    }

    private static string Id(object item) { return Convert.ToString(item).Trim().ToLowerInvariant(); }

    private static void AddChinese(Form form)
    {
        if (hooked != null) return;
        Type t = form.GetType();
        var candidates = t.GetFields(Instance).Where(f => f.FieldType == typeof(ComboBox))
            .Select(f => (ComboBox)f.GetValue(form)).Where(c => c != null && c.Items.Count == 6).ToArray();
        var language = candidates.Single(c => c.Items.Cast<object>().Select(Id)
            .Any(v => v.Contains("japan") || v.Contains("\u65e5\u672c")));
        if (language.DataSource != null || language.Parent == null || language.SelectedIndex < 0)
            throw new InvalidOperationException("Unrecognized Steam language selector.");
        var first = t.GetField("button3", Instance).GetValue(form) as Control;
        var second = t.GetField("button2", Instance).GetValue(form) as Control;
        if (first == null || second == null || first == second)
            throw new InvalidOperationException("Unrecognized character controls.");
        EventHandler oldFirst = StockHandler(form, "button3_Click");
        EventHandler oldSecond = StockHandler(form, "button2_Click");
        var view = new ComboBox {
            Name = "re2ChineseLanguages",
            AccessibleName = language.AccessibleName,
            DropDownStyle = ComboBoxStyle.DropDownList,
            Bounds = language.Bounds, Font = language.Font, Anchor = language.Anchor,
            BackColor = language.BackColor, ForeColor = language.ForeColor,
            FlatStyle = language.FlatStyle, TabIndex = language.TabIndex,
            IntegralHeight = language.IntegralHeight, DropDownWidth = language.DropDownWidth,
            MaxDropDownItems = 8
        };
        view.Items.AddRange(language.Items.Cast<object>().ToArray());
        view.Items.Add(Chinese);
        view.SelectedIndex = language.SelectedIndex;
        Func<bool> isChinese = () => view.SelectedIndex == 6;
        view.SelectedIndexChanged += (s, e) => {
            if (view.SelectedIndex >= 0 && !isChinese() && language.SelectedIndex != view.SelectedIndex)
                language.SelectedIndex = view.SelectedIndex;
        };
        language.SelectedIndexChanged += (s, e) => {
            if (!isChinese() && language.SelectedIndex >= 0 && view.SelectedIndex != language.SelectedIndex)
                view.SelectedIndex = language.SelectedIndex;
        };
        EventHandler firstSwitch = (s, e) => { if (isChinese()) RunChinese(form, false); else oldFirst(s, e); };
        EventHandler secondSwitch = (s, e) => { if (isChinese()) RunChinese(form, true); else oldSecond(s, e); };
        try {
            language.Parent.Controls.Add(view);
            view.BringToFront();
            first.Click -= oldFirst;
            second.Click -= oldSecond;
            first.Click += firstSwitch;
            second.Click += secondSwitch;
            language.Visible = false;
            hooked = form;
        } catch {
            first.Click -= firstSwitch;
            second.Click -= secondSwitch;
            first.Click -= oldFirst;
            second.Click -= oldSecond;
            first.Click += oldFirst;
            second.Click += oldSecond;
            language.Visible = true;
            view.Dispose();
            throw;
        }
    }

    private const string Title = "BIOHAZARD 2 - \u7b80\u4f53\u4e2d\u6587";

    private static void ShowError(IWin32Window owner, string message)
    {
        MessageBox.Show(owner, message, Title, MessageBoxButtons.OK, MessageBoxIcon.Warning);
    }

    private static void Plain(string path, bool directory)
    {
        FileAttributes attributes = File.GetAttributes(path);
        if ((attributes & FileAttributes.ReparsePoint) != 0 ||
            ((attributes & FileAttributes.Directory) != 0) != directory)
            throw new InvalidDataException("Unexpected or linked installation path: " + Path.GetFileName(path));
        for (DirectoryInfo parent = Directory.GetParent(path); parent != null; parent = parent.Parent)
            if ((parent.Attributes & FileAttributes.ReparsePoint) != 0)
                throw new InvalidDataException("Move the installation out of linked folders.");
    }

    private static FileStream VerifyFile(string path, string manifestHash)
    {
        Plain(path, false);
        var stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read);
        try
        {
            using (var sha = SHA256.Create())
            {
                string actual = BitConverter.ToString(sha.ComputeHash(stream)).Replace("-", "");
                if (!String.Equals(actual, manifestHash, StringComparison.OrdinalIgnoreCase))
                    throw new InvalidDataException("Unsupported or changed file: " + Path.GetFileName(path));
            }
            stream.Position = 0;
            return stream;
        }
        catch { stream.Dispose(); throw; }
    }

    private static void ValidateGamePath(string exe)
    {
        string folder = Path.GetDirectoryName(exe);
        if (exe.Length >= 260 || folder.Length + 20 >= 260 ||
            !System.Text.RegularExpressions.Regex.IsMatch(exe, @"^[A-Za-z]:\\[ -~]+$") ||
            folder.Substring(3).Split('\\').Any(part =>
                part.Length == 0 || part.StartsWith(" ", StringComparison.Ordinal) ||
                part.EndsWith(" ", StringComparison.Ordinal) || part.EndsWith(".", StringComparison.Ordinal)))
            throw new InvalidDataException("Use a short local Steam library path with ASCII characters.");
    }

    private static int StartVerifiedGame(bool claire)
    {
        // Only the Chinese copy is eligible. Never fall back to stock if it fails.
        string folder = Path.Combine(steamRoot, "re2zh", "japanese");
        string exe = Path.Combine(folder, claire ? "ClaireJ.exe" : "LeonJ.exe");
        ValidateGamePath(exe);
        Plain(folder, true);
        Plain(Path.Combine(folder, "zh-saves"), true);
        using (var marker = VerifyFile(Path.Combine(folder, "re2zh-windows.v1"), PayloadHashes.Marker))
        using (var runtime = VerifyFile(Path.Combine(folder, "d3d9.dll"), PayloadHashes.Runtime))
        using (var game = VerifyFile(exe, claire ? PayloadHashes.Claire : PayloadHashes.Leon))
        using (var process = Process.Start(new ProcessStartInfo(exe) {
            UseShellExecute = false, WorkingDirectory = folder
        }))
        {
            if (process == null) throw new InvalidOperationException("Could not start the Chinese edition.");
            process.WaitForExit();
            return process.ExitCode;
        }
    }

    private static async void RunChinese(Form form, bool claire)
    {
        if (gameActive) return;
        gameActive = true;
        form.Enabled = false;
        try
        {
            int code = await System.Threading.Tasks.Task.Run(() => StartVerifiedGame(claire));
            if (code == 45)
                throw new InvalidDataException("Chinese save verification failed. No stock save path was used.");
            if (code != 0)
                throw new InvalidOperationException("The Chinese edition exited with code " + code + ".");
        }
        catch (Exception ex) { if (!form.IsDisposed) ShowError(form, ex.Message); }
        finally
        {
            gameActive = false;
            if (!form.IsDisposed) { form.Enabled = true; form.Activate(); }
        }
    }
}
