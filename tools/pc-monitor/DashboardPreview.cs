using System;
using System.Drawing;
using System.Windows.Forms;

namespace St7789Monitor
{
    internal sealed class DashboardPreview : Control
    {
        private const int ScreenWidth = 240;
        private const int ScreenHeight = 320;
        // Match the RGB565 palette and panel coordinates in Src/pc_monitor.c.
        private const int ContentX = 16;
        private const int ContentWidth = 208;
        private const int RowY = 48;
        private const int RowHeight = 44;
        private const int RowRuleOffset = 40;
        private const int BarOffset = 28;
        private const int BarHeight = 4;
        private static readonly Color Background = WireFormat.DisplayColor(0x1082);
        private static readonly Color TextColor = WireFormat.DisplayColor(0xef7d);
        private static readonly Color Muted = WireFormat.DisplayColor(0xa575);
        private static readonly Color Rule = WireFormat.DisplayColor(0x31a7);
        private static readonly Color Track = WireFormat.DisplayColor(0x4249);
        private static readonly byte[] Glyphs = LoadFont();
        private Color accent;
        private int[] order = new int[0];
        private Reading[] readings;

        internal DashboardPreview()
        {
            DoubleBuffered = true;
            ResizeRedraw = true;
            BackColor = Color.FromArgb(232, 234, 231);
            AccessibleName = "Предпросмотр дисплея ST7789";
            Margin = new Padding(0);
        }

        internal void UpdateFrame(Color color, int[] displayed, Reading[] values)
        {
            accent = color;
            order = displayed;
            readings = values;
            Invalidate();
        }

        protected override void OnPaint(PaintEventArgs args)
        {
            base.OnPaint(args);
            float scale = Math.Min((Width - 32f) / ScreenWidth, (Height - 32f) / ScreenHeight);
            if (scale <= 0f) return;
            Graphics graphics = args.Graphics;
            graphics.TranslateTransform((Width - ScreenWidth * scale) / 2f, (Height - ScreenHeight * scale) / 2f);
            graphics.ScaleTransform(scale, scale);

            using (var frameBrush = new SolidBrush(Color.FromArgb(36, 38, 37)))
            using (var backgroundBrush = new SolidBrush(Background))
            using (var textBrush = new SolidBrush(TextColor))
            using (var mutedBrush = new SolidBrush(Muted))
            using (var ruleBrush = new SolidBrush(Rule))
            using (var trackBrush = new SolidBrush(Track))
            using (var accentBrush = new SolidBrush(accent)) {
                graphics.FillRectangle(frameBrush, -6, -6, ScreenWidth + 12, ScreenHeight + 12);
                graphics.FillRectangle(backgroundBrush, 0, 0, ScreenWidth, ScreenHeight);
                DrawText(graphics, textBrush, "PC Monitor", ContentX, 14, 2);
                graphics.FillRectangle(accentBrush, 172, 20, 4, 4);
                DrawText(graphics, textBrush, "Live", 182, 19, 1);
                graphics.FillRectangle(ruleBrush, ContentX, 40, ContentWidth, 1);

                if (order.Length == 0) DrawText(graphics, mutedBrush, "No metrics selected", ContentX, RowY + 16, 1);
                for (int slot = 0; slot < order.Length; ++slot) {
                    int id = order[slot];
                    Reading reading = readings[id];
                    int y = RowY + slot * RowHeight;
                    int valueY = y + (reading.Percent.HasValue ? 8 : 12);
                    graphics.FillRectangle(ruleBrush, ContentX, y + RowRuleOffset, ContentWidth, 1);
                    DrawText(graphics, mutedBrush, Metrics.DisplayNames[id], ContentX, valueY + 4, 1);
                    DrawText(graphics, textBrush, reading.Value, ContentX + ContentWidth - reading.Value.Length * 12, valueY, 2);
                    if (reading.Percent.HasValue) {
                        int barY = y + BarOffset;
                        graphics.FillRectangle(trackBrush, ContentX, barY, ContentWidth, BarHeight);
                        for (int tick = ContentWidth / 4; tick < ContentWidth; tick += ContentWidth / 4) {
                            graphics.FillRectangle(trackBrush, ContentX + tick, barY + BarHeight, 1, BarHeight);
                        }
                        graphics.FillRectangle(accentBrush, ContentX, barY, ContentWidth * reading.Percent.Value / 100, BarHeight);
                    }
                }
            }
            graphics.ResetTransform();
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
