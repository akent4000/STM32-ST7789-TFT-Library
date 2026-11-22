using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.IO.Ports;
using System.Linq;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace St7789Monitor
{
    internal static class Program
    {
        [STAThread]
        private static void Main(string[] args)
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            var window = new MonitorWindow();
            if (args.Contains("--connect")) window.Shown += delegate { window.TogglePort(); };
            Application.Run(window);
        }
    }

    internal sealed class MonitorWindow : Form
    {
        private sealed class MetricOption
        {
            internal readonly int Id;
            internal MetricOption(int id) { Id = id; }
            public override string ToString() { return Metrics.SettingsNames[Id]; }
        }

        private static readonly Color Paper = Color.FromArgb(245, 246, 243);
        private static readonly Color Surface = Color.FromArgb(253, 253, 251);
        private static readonly Color Ink = Color.FromArgb(34, 39, 37);
        private static readonly Color Hint = Color.FromArgb(86, 94, 89);
        private static readonly Color Rule = Color.FromArgb(206, 211, 206);
        private static readonly Color Hover = Color.FromArgb(231, 234, 229);
        private static readonly Color Live = Color.FromArgb(35, 120, 101);
        private const string StLink = "ST-LINK (SWD)";
        private static readonly string SettingsFile = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
            "ST7789-PC-Monitor", "settings.txt");

        private readonly ComboBox ports = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, Width = 120, AccessibleName = "Подключение к STM32" };
        private readonly Button refresh = new Button { Text = "Обновить" };
        private readonly Button connect = new Button { Text = "Подключить" };
        private readonly Button exit = new Button { Text = "Выйти" };
        private readonly CheckedListBox list = new CheckedListBox { CheckOnClick = true, Dock = DockStyle.Fill, IntegralHeight = false, AccessibleName = "Показатели на дисплее" };
        private readonly Button up = new Button { Text = "Выше" };
        private readonly Button down = new Button { Text = "Ниже" };
        private readonly Button colorButton = new Button { Text = "Цвет акцента" };
        private readonly Panel swatch = new Panel { Size = new Size(20, 20), Margin = new Padding(0, 6, 16, 0), BorderStyle = BorderStyle.FixedSingle };
        private readonly NumericUpDown interval = new NumericUpDown { Minimum = 500, Maximum = 3000, Increment = 250, Width = 64, Margin = new Padding(0, 4, 4, 0), AccessibleName = "Интервал в миллисекундах" };
        private readonly Panel statusLight = new Panel { Size = new Size(8, 8), Margin = new Padding(0), Anchor = AnchorStyles.Left };
        private readonly Label status = new Label { AutoEllipsis = true, Dock = DockStyle.Fill, Margin = new Padding(0), TextAlign = ContentAlignment.MiddleLeft, ForeColor = Hint };
        private readonly DashboardPreview preview = new DashboardPreview { Dock = DockStyle.Fill };
        private readonly SystemSampler sampler = new SystemSampler();
        private readonly Stopwatch clock = Stopwatch.StartNew();
        private readonly IContainer components = new Container();
        private readonly Timer timer;
        private readonly NotifyIcon trayIcon;

        private Reading[] readings;
        private IMonitorLink link;
        private string linkName;
        private long lastAck;
        private string rememberedPort = StLink;
        private Color accent = Color.FromArgb(103, 221, 194);
        private bool moving;
        private bool opening;
        private bool exitRequested;

        internal MonitorWindow()
        {
            Text = "Монитор ПК · ST7789";
            StartPosition = FormStartPosition.CenterScreen;
            ClientSize = new Size(844, 560);
            MinimumSize = new Size(800, 576);
            Font = new Font("Segoe UI", 10f);
            AutoScaleMode = AutoScaleMode.Font;
            BackColor = Paper;
            ForeColor = Ink;

            timer = new Timer(components);
            trayIcon = new NotifyIcon(components) { Icon = SystemIcons.Application, Text = Text };
            var trayMenu = new ContextMenuStrip(components);
            trayMenu.Items.Add("Открыть", null, delegate { RestoreFromTray(); });
            trayMenu.Items.Add("Выйти", null, delegate { ExitApplication(); });
            trayIcon.ContextMenuStrip = trayMenu;
            trayIcon.MouseDoubleClick += delegate(object sender, MouseEventArgs args) {
                if (args.Button == MouseButtons.Left) RestoreFromTray();
            };

            Controls.Add(BuildLayout());
            LoadSettings();
            RefreshPorts();
            SetStatus("Предпросмотр без подключения к STM32");
            UpdateOrderButtons();

            refresh.Click += delegate { RefreshPorts(); };
            connect.Click += delegate { TogglePort(); };
            exit.Click += delegate { ExitApplication(); };
            ports.SelectedIndexChanged += delegate { UpdateConnectionControls(); };
            list.SelectedIndexChanged += delegate { UpdateOrderButtons(); };
            list.ItemCheck += delegate {
                if (!moving) BeginInvoke(new Action(UpdatePreview));
            };
            up.Click += delegate { MoveSelected(-1); };
            down.Click += delegate { MoveSelected(1); };
            colorButton.Click += delegate { ChooseColor(); };
            interval.ValueChanged += delegate { timer.Interval = (int)interval.Value; };
            FormClosing += delegate(object sender, FormClosingEventArgs args) {
                if (args.CloseReason == CloseReason.UserClosing && !exitRequested) {
                    args.Cancel = true;
                    trayIcon.Visible = true;
                    Hide();
                    return;
                }
                exitRequested = true;
                if (opening) {
                    args.Cancel = true;
                    return;
                }
                trayIcon.Visible = false;
                timer.Stop();
                ClosePort();
                SaveSettings();
            };

            readings = sampler.Sample();
            UpdatePreview();
            timer.Interval = (int)interval.Value;
            timer.Tick += delegate { UpdateReadings(); };
            timer.Start();
        }

        private void RestoreFromTray()
        {
            Show();
            if (WindowState == FormWindowState.Minimized) WindowState = FormWindowState.Normal;
            Activate();
            trayIcon.Visible = false;
        }

        private void ExitApplication()
        {
            exitRequested = true;
            Close();
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing) components.Dispose();
            base.Dispose(disposing);
        }

        private Control BuildLayout()
        {
            StyleButton(refresh, 88);
            StyleButton(connect, 112);
            StyleButton(up, 72);
            StyleButton(down, 72);
            StyleButton(colorButton, 116);
            StyleButton(exit, 92);
            exit.Margin = new Padding(12, 0, 0, 0);
            ports.Margin = new Padding(0, 4, 8, 0);
            ports.BackColor = interval.BackColor = list.BackColor = Surface;
            ports.ForeColor = interval.ForeColor = list.ForeColor = Ink;
            list.BorderStyle = BorderStyle.FixedSingle;

            var root = new TableLayoutPanel { Dock = DockStyle.Fill, Padding = new Padding(24, 20, 24, 12), RowCount = 4, ColumnCount = 1 };
            root.RowStyles.Add(new RowStyle(SizeType.Absolute, 76));
            root.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
            root.RowStyles.Add(new RowStyle(SizeType.Absolute, 16));
            root.RowStyles.Add(new RowStyle(SizeType.Absolute, 32));

            var heading = new Panel { Dock = DockStyle.Fill, Margin = new Padding(0) };
            heading.Controls.Add(new Label {
                Text = "Монитор ПК", AutoSize = true, Location = Point.Empty, Font = new Font("Segoe UI", 23f)
            });
            heading.Controls.Add(new Label { Text = "Настройка экрана ST7789", AutoSize = true, Location = new Point(0, 44), ForeColor = Hint });
            root.Controls.Add(heading, 0, 0);

            var content = new TableLayoutPanel { Dock = DockStyle.Fill, RowCount = 1, ColumnCount = 2, Margin = new Padding(0) };
            content.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 52));
            content.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 48));
            var settings = new TableLayoutPanel { Dock = DockStyle.Fill, RowCount = 8, ColumnCount = 1, Margin = new Padding(0, 0, 24, 0) };
            foreach (int height in new[] { 24, 48, 24, 136, 48, 24, 36 }) settings.RowStyles.Add(new RowStyle(SizeType.Absolute, height));
            settings.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
            settings.Controls.Add(Section("Подключение"), 0, 0);
            settings.Controls.Add(Flow(ports, refresh, connect), 0, 1);
            settings.Controls.Add(Section("Показатели на дисплее"), 0, 2);
            list.Margin = new Padding(0, 0, 0, 8);
            settings.Controls.Add(list, 0, 3);
            settings.Controls.Add(Flow(up, down), 0, 4);
            settings.Controls.Add(Section("Вид и частота обновления"), 0, 5);
            settings.Controls.Add(Flow(colorButton, swatch,
                new Label { Text = "Интервал", AutoSize = true, Margin = new Padding(0, 7, 8, 0), ForeColor = Hint },
                interval, new Label { Text = "мс", AutoSize = true, Margin = new Padding(0, 7, 0, 0), ForeColor = Hint }), 0, 6);
            content.Controls.Add(settings, 0, 0);

            var view = new TableLayoutPanel { Dock = DockStyle.Fill, RowCount = 2, ColumnCount = 1, Margin = new Padding(0) };
            view.RowStyles.Add(new RowStyle(SizeType.Absolute, 24));
            view.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
            var viewHeading = new TableLayoutPanel { Dock = DockStyle.Fill, RowCount = 1, ColumnCount = 2, Margin = new Padding(0) };
            viewHeading.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
            viewHeading.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));
            viewHeading.Controls.Add(Section("Предпросмотр"), 0, 0);
            viewHeading.Controls.Add(new Label { Text = "240 × 320", AutoSize = true, Margin = new Padding(0), ForeColor = Hint }, 1, 0);
            view.Controls.Add(viewHeading, 0, 0);
            view.Controls.Add(preview, 0, 1);
            content.Controls.Add(view, 1, 0);
            root.Controls.Add(content, 0, 1);
            root.Controls.Add(new Panel { BackColor = Rule, Dock = DockStyle.Fill, Margin = new Padding(0, 15, 0, 0) }, 0, 2);
            var footer = new TableLayoutPanel { Dock = DockStyle.Fill, RowCount = 1, ColumnCount = 3, Margin = new Padding(0) };
            footer.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 16));
            footer.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
            footer.ColumnStyles.Add(new ColumnStyle(SizeType.AutoSize));
            footer.Controls.Add(statusLight, 0, 0);
            footer.Controls.Add(status, 1, 0);
            footer.Controls.Add(exit, 2, 0);
            root.Controls.Add(footer, 0, 3);
            return root;
        }

        private Label Section(string text)
        {
            return new Label { Text = text, AutoSize = true, Margin = new Padding(0), Font = new Font("Segoe UI Semibold", 10f) };
        }

        private static void StyleButton(Button button, int width)
        {
            button.Size = new Size(width, 32);
            button.Margin = new Padding(0, 0, 8, 0);
            button.FlatStyle = FlatStyle.Flat;
            button.BackColor = Surface;
            button.FlatAppearance.BorderColor = Rule;
            button.FlatAppearance.MouseOverBackColor = Hover;
        }

        private void SetStatus(string message, bool confirmed = false)
        {
            status.Text = message;
            statusLight.BackColor = confirmed ? Live : Hint;
        }

        private static FlowLayoutPanel Flow(params Control[] controls)
        {
            var row = new FlowLayoutPanel { Dock = DockStyle.Fill, Margin = new Padding(0), WrapContents = false };
            row.Controls.AddRange(controls);
            return row;
        }

        private void UpdateOrderButtons()
        {
            int index = list.SelectedIndex;
            up.Enabled = index > 0;
            down.Enabled = index >= 0 && index < list.Items.Count - 1;
        }

        private void MoveSelected(int offset)
        {
            int index = list.SelectedIndex;
            int target = index + offset;
            if (index < 0 || target < 0 || target >= list.Items.Count) return;

            moving = true;
            var item = list.Items[index];
            bool enabled = list.GetItemChecked(index);
            list.Items.RemoveAt(index);
            list.Items.Insert(target, item);
            list.SetItemChecked(target, enabled);
            list.SelectedIndex = target;
            moving = false;
            UpdatePreview();
        }

        private void ChooseColor()
        {
            using (var dialog = new ColorDialog { Color = accent, FullOpen = true }) {
                if (dialog.ShowDialog(this) == DialogResult.OK) {
                    accent = dialog.Color;
                    UpdatePreview();
                }
            }
        }

        private int[] DisplayOrder()
        {
            return list.CheckedItems.Cast<MetricOption>().Select(item => item.Id).ToArray();
        }

        private void UpdatePreview()
        {
            swatch.BackColor = WireFormat.DisplayColor(WireFormat.Rgb565(accent));
            preview.UpdateFrame(swatch.BackColor, DisplayOrder(), readings);
        }

        private void RefreshPorts()
        {
            string selected = ports.SelectedItem as string ?? rememberedPort;
            string[] available = SerialPort.GetPortNames();
            Array.Sort(available, StringComparer.OrdinalIgnoreCase);
            ports.Items.Clear();
            ports.Items.Add(StLink);
            ports.Items.AddRange(available);
            int serialIndex = Array.FindIndex(available, name => string.Equals(name, selected, StringComparison.OrdinalIgnoreCase));
            ports.SelectedIndex = serialIndex + 1;
            UpdateConnectionControls();
        }

        private void UpdateConnectionControls()
        {
            ports.Enabled = refresh.Enabled = !opening && link == null;
            connect.Enabled = !opening && ports.SelectedIndex >= 0;
            connect.Text = link == null ? "Подключить" : "Отключить";
            bool primary = connect.Enabled && link == null;
            connect.BackColor = primary ? Ink : Surface;
            connect.ForeColor = primary ? Surface : Ink;
            connect.FlatAppearance.BorderColor = primary ? Ink : Rule;
            connect.FlatAppearance.MouseOverBackColor = primary ? Color.FromArgb(56, 65, 60) : Hover;
            connect.FlatAppearance.MouseDownBackColor = primary ? Color.FromArgb(46, 53, 49) : Rule;
        }

        internal async void TogglePort()
        {
            if (link != null) {
                ClosePort();
                SetStatus("STM32 отключена. Предпросмотр обновляется");
                return;
            }
            var selected = ports.SelectedItem as string;
            if (selected == null || opening) return;

            opening = true;
            UpdateConnectionControls();
            SetStatus("Подключение через " + selected + "…");
            try {
                link = await Task.Run<IMonitorLink>(() => selected == StLink
                    ? (IMonitorLink)SwdMonitorLink.Open() : new SerialMonitorLink(selected));
                linkName = rememberedPort = selected;
                lastAck = -8001;
                if (!exitRequested) SendReadings();
            } catch (Exception error) {
                if (!IsPortError(error)) throw;
                SetStatus("Не удалось подключиться через " + selected + ". " + error.Message);
            } finally {
                opening = false;
                UpdateConnectionControls();
                if (exitRequested) Close();
            }
        }

        private void ClosePort()
        {
            if (link == null) return;
            try {
                link.Dispose();
            } catch (Exception error) {
                if (!IsPortError(error)) throw;
            } finally {
                link = null;
                UpdateConnectionControls();
            }
        }

        private static bool IsPortError(Exception error)
        {
            return error is IOException || error is UnauthorizedAccessException || error is InvalidOperationException ||
                   error is TimeoutException || error is ArgumentException || error is Win32Exception;
        }

        private void UpdateReadings()
        {
            readings = sampler.Sample();
            UpdatePreview();
            if (link != null) SendReadings();
        }

        private void SendReadings()
        {
            try {
                long now = clock.ElapsedMilliseconds;
                if (link.ReadAck()) lastAck = now;
                link.Send(WireFormat.Encode(accent, DisplayOrder(), readings));
                bool confirmed = now - lastAck < 8000;
                SetStatus(linkName + (confirmed ? " · STM32 подтвердил обновление" : " · Ожидание ответа STM32"), confirmed);
            } catch (Exception error) {
                if (!IsPortError(error)) throw;
                ClosePort();
                SetStatus("Связь через " + linkName + " прервана. " + error.Message);
            }
        }

        private void LoadSettings()
        {
            int count = Metrics.DisplayNames.Length;
            var order = Enumerable.Range(0, count).ToArray();
            var shown = Enumerable.Repeat(true, count).ToArray();
            interval.Value = 1000;
            try {
                string[] entries = File.ReadAllLines(SettingsFile);
                if (entries.Length != 4) throw new FormatException();
                rememberedPort = entries[0];
                int refreshMs;
                if (int.TryParse(entries[1], out refreshMs) && refreshMs >= interval.Minimum && refreshMs <= interval.Maximum) {
                    interval.Value = refreshMs;
                }
                int rgb;
                if (int.TryParse(entries[2], NumberStyles.HexNumber, CultureInfo.InvariantCulture, out rgb) && rgb >= 0 && rgb <= 0xffffff) {
                    accent = Color.FromArgb(0xff, Color.FromArgb(rgb));
                }
                var rows = entries[3].Split(',');
                var used = new HashSet<int>();
                if (rows.Length == count) {
                    for (int i = 0; i < count; ++i) {
                        if (rows[i].Length != 2 || (rows[i][0] != '+' && rows[i][0] != '-')) throw new FormatException();
                        int id = rows[i][1] - '0';
                        if (id < 0 || id >= count || !used.Add(id)) throw new FormatException();
                        order[i] = id;
                        shown[i] = rows[i][0] == '+';
                    }
                }
            } catch (IOException) {
                // The first run has no settings file.
            } catch (UnauthorizedAccessException) {
                // The preview is still usable without persisted settings.
            } catch (FormatException) {
                order = Enumerable.Range(0, count).ToArray();
                shown = Enumerable.Repeat(true, count).ToArray();
            }
            for (int i = 0; i < count; ++i) list.Items.Add(new MetricOption(order[i]), shown[i]);
        }

        private void SaveSettings()
        {
            var rows = new string[list.Items.Count];
            for (int i = 0; i < rows.Length; ++i) {
                rows[i] = (list.GetItemChecked(i) ? "+" : "-") + ((MetricOption)list.Items[i]).Id.ToString(CultureInfo.InvariantCulture);
            }
            string directory = Path.GetDirectoryName(SettingsFile);
            string temporary = Path.Combine(directory, Path.GetRandomFileName());
            try {
                Directory.CreateDirectory(directory);
                File.WriteAllLines(temporary, new[] {
                    ports.SelectedItem as string ?? rememberedPort,
                    interval.Value.ToString(CultureInfo.InvariantCulture),
                    (accent.ToArgb() & 0xffffff).ToString("X6", CultureInfo.InvariantCulture),
                    string.Join(",", rows)
                });
                if (File.Exists(SettingsFile)) File.Replace(temporary, SettingsFile, null);
                else File.Move(temporary, SettingsFile);
            } catch (IOException) {
                MessageBox.Show(this, "Не удалось сохранить настройки.", Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
            } catch (UnauthorizedAccessException) {
                MessageBox.Show(this, "Нет доступа к файлу настроек.", Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
            } finally {
                try {
                    File.Delete(temporary);
                } catch (IOException) {
                    // The previous settings are still usable.
                } catch (UnauthorizedAccessException) {
                    // The previous settings are still usable.
                }
            }
        }
    }
}
