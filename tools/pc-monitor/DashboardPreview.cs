using System;
using System.Drawing;
using System.Collections.Generic;
using System.Windows.Forms;

namespace St7789Monitor
{
    internal sealed class DashboardPreview : Control
    {
        private const int ScreenWidth = 240;
        private const int ScreenHeight = 320;
        private static readonly Color Background = WireFormat.DisplayColor(0x1082);
        private static readonly Color TextColor = WireFormat.DisplayColor(0xf7df);
        private static readonly Color Muted = WireFormat.DisplayColor(0xadba);
        private static readonly Color Rule = WireFormat.DisplayColor(0x2946);
        private static readonly Color Track = WireFormat.DisplayColor(0x4229);
        private const int Samples = 25;
        private readonly List<int>[] traces = { new List<int>(), new List<int>() };
        private const int Series = 2;
        private static readonly byte[] Glyphs = LoadFont();
        private Color accent;
        private Reading[] readings;

        internal DashboardPreview()
        {
            DoubleBuffered = true;
            ResizeRedraw = true;
            BackColor = Color.FromArgb(232, 234, 231);
            AccessibleName = "Предпросмотр дисплея ST7789";
            Margin = new Padding(0);
        }

        internal void UpdateFrame(Color color, Reading[] values)
        {
            if (color != accent) {
                foreach (var trace in traces) trace.Clear();
                readings = null;
            }
            accent = color;
            if (values != readings) {
                for (int i = 0; i < Series; ++i) {
                    var value = values[i].Percent;
                    var trace = traces[i];
                    if (!value.HasValue) trace.Clear();
                    else {
                        if (trace.Count == Samples) trace.RemoveAt(0);
                        trace.Add(value.Value);
                    }
                }
            }
            readings = values;
            Invalidate();
        }

        private static int Level(int percent)
        {
            return 160 - (percent * 76 + 50) / 100;
        }

        private void DrawChart(Graphics g, Brush text, Brush muted, Brush grid, Brush first, Brush second)
        {
            DrawText(g, muted, "100", 8, 81, 1);
            DrawText(g, muted, "50", 14, 119, 1);
            DrawText(g, muted, "0", 20, 157, 1);
            for (int y = 84; y <= 160; y += 38) g.FillRectangle(grid, 32, y, 193, 1);
            for (int x = 32; x <= 224; x += 48)
                for (int y = 84; y <= 160; y += 4) g.FillRectangle(grid, x, y, 1, 1);

            for (int i = 0; i < Series; ++i) {
                int x = 12 + 112 * i;
                Brush color = i == 0 ? first : second;
                g.FillEllipse(color, x, 51, 7, 7);
                DrawText(g, text, Metrics.DisplayNames[i], x + 12, 51, 1);
                DrawText(g, text, readings[i].Value.PadLeft(4), x + 36, 44, 3);

                var trace = traces[i];
                if (trace.Count == 0) continue;
                x = 32 + 8 * (Samples - trace.Count);
                int last = Level(trace[0]);
                for (int j = 1; j < trace.Count; ++j) {
                    int a = last, b = Level(trace[j]);
                    for (int step = 1; step <= 8; ++step) {
                        int y = (a * (8 - step) + b * step + 4) / 8;
                        g.FillRectangle(color, x++, Math.Min(y, last), 1, Math.Abs(y - last) + 2);
                        last = y;
                    }
                }
                g.FillEllipse(color, x, last - 2, 5, 5);
            }
        }

        private static void DrawIcon(Graphics g, Pen pen, int id, int y)
        {
            if (id == 5) {
                g.DrawEllipse(pen, 12, y - 7, 14, 14);
                g.DrawLine(pen, 19, y - 4, 19, y);
                g.DrawLine(pen, 19, y, 22, y + 2);
            } else if (id == 3 || id == 4) {
                int tip = y + (id == 3 ? 6 : -6);
                g.DrawLine(pen, 19, y - 6, 19, y + 6);
                g.DrawLine(pen, 13, y, 19, tip);
                g.DrawLine(pen, 19, tip, 25, y);
            } else {
                g.DrawRectangle(pen, 12, y - 5, 14, 10);
                g.DrawLine(pen, 15, y + 2, 19, y + 2);
                g.DrawLine(pen, 23, y + 2, 24, y + 2);
            }
        }

        protected override void OnPaint(PaintEventArgs args)
        {
            base.OnPaint(args);
            float scale = Math.Min((Width - 32f) / ScreenWidth, (Height - 32f) / ScreenHeight);
            if (scale <= 0f) return;
            Graphics g = args.Graphics;
            g.TranslateTransform((Width - ScreenWidth * scale) / 2f, (Height - ScreenHeight * scale) / 2f);
            g.ScaleTransform(scale, scale);

            using (var frame = new SolidBrush(Color.FromArgb(36, 38, 37)))
            using (var bg = new SolidBrush(Background))
            using (var text = new SolidBrush(TextColor))
            using (var muted = new SolidBrush(Muted))
            using (var rule = new SolidBrush(Rule))
            using (var track = new SolidBrush(Track))
            using (var pen = new Pen(Muted))
            using (var first = new SolidBrush(accent))
            using (var second = new SolidBrush(WireFormat.DisplayColor(accent.R >= 192 ? 0x5e9f : 0xfd68))) {
                g.FillRectangle(frame, -6, -6, ScreenWidth + 12, ScreenHeight + 12);
                g.FillRectangle(bg, 0, 0, ScreenWidth, ScreenHeight);
                g.FillRectangle(first, 12, 16, 3, 8);
                g.FillRectangle(first, 18, 9, 3, 15);
                g.FillRectangle(first, 24, 12, 3, 12);
                DrawText(g, text, "PC Monitor", 36, 10, 2);
                g.FillEllipse(first, 175, 14, 7, 7);
                DrawText(g, text, "Live", 187, 14, 1);
                g.FillRectangle(rule, 12, 33, 216, 1);
                DrawChart(g, text, muted, rule, first, second);

                for (int id = Series; id < readings.Length; ++id) {
                    Reading reading = readings[id];
                    int y = 192 + (id - Series) * 36;
                    g.FillRectangle(rule, 12, y - 17, 216, 1);
                    DrawIcon(g, pen, id, y);
                    DrawText(g, muted, Metrics.DisplayNames[id], 36, y - 3, 1);
                    DrawText(g, text, reading.Value, 228 - reading.Value.Length * 12, y - 7, 2);
                    if (id < 3) {
                        for (int i = 0; i < 20; ++i)
                            g.FillRectangle(i * 5 + 2 < reading.Percent.GetValueOrDefault() ? first : track,
                                            68 + 5 * i, y - 3, 4, 7);
                    }
                }
            }
            g.ResetTransform();
        }

        private static byte[] LoadFont()
        {
            using (var stream = typeof(DashboardPreview).Assembly.GetManifestResourceStream("ST7789.Font5x7"))
            using (var reader = new System.IO.BinaryReader(stream)) {
                return reader.ReadBytes(95 * 7);
            }
        }

        private static void DrawText(Graphics graphics, Brush brush, string text, int x, int y, int scale)
        {
            foreach (char ch in text) {
                int glyph = (ch - ' ') * 7;
                for (int row = 0; row < 7; ++row) {
                    for (int col = 0; col < 5; ++col) {
                        if ((Glyphs[glyph + row] & (16 >> col)) != 0) {
                            graphics.FillRectangle(brush, x + col * scale, y + row * scale, scale, scale);
                        }
                    }
                }
                x += 6 * scale;
            }
        }
    }
}
