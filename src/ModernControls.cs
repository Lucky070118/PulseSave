using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;

namespace PulseSave
{
    public static class Theme
    {
        public static readonly Color BgCanvas     = Color.FromArgb(13, 17, 26);
        public static readonly Color BgSidebar    = Color.FromArgb(19, 25, 38);
        public static readonly Color BgCard       = Color.FromArgb(26, 34, 52);
        public static readonly Color BgInput      = Color.FromArgb(34, 44, 66);
        public static readonly Color BgHover      = Color.FromArgb(40, 52, 78);
        public static readonly Color BorderSubtle = Color.FromArgb(43, 56, 84);

        public static readonly Color AccentCyan   = Color.FromArgb(56, 189, 248);
        public static readonly Color AccentBlue   = Color.FromArgb(59, 130, 246);
        public static readonly Color AccentViolet = Color.FromArgb(129, 140, 248);
        public static readonly Color AccentGreen  = Color.FromArgb(16, 185, 129);
        public static readonly Color AccentPink   = Color.FromArgb(244, 63, 94);
        public static readonly Color AccentAmber  = Color.FromArgb(245, 158, 11);

        public static readonly Color TextPrimary  = Color.FromArgb(241, 245, 249);
        public static readonly Color TextMuted    = Color.FromArgb(148, 163, 184);

        public static readonly Color[] CharAccents = new[]
        {
            Color.FromArgb(244, 114, 182), // Lightning (Rose)
            Color.FromArgb(56, 189, 248),  // Snow (Ice Cyan)
            Color.FromArgb(251, 146, 60),  // Vanille (Warm Amber)
            Color.FromArgb(250, 204, 21),  // Sazh (Gold)
            Color.FromArgb(52, 211, 153),  // Hope (Emerald)
            Color.FromArgb(167, 139, 250)  // Fang (Violet)
        };

        public static GraphicsPath RoundedRect(Rectangle r, int radius)
        {
            var path = new GraphicsPath();
            int d = radius * 2;
            if (d > r.Width) d = r.Width;
            if (d > r.Height) d = r.Height;
            if (d <= 0) { path.AddRectangle(r); return path; }

            path.AddArc(r.X, r.Y, d, d, 180, 90);
            path.AddArc(r.Right - d, r.Y, d, d, 270, 90);
            path.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90);
            path.AddArc(r.X, r.Bottom - d, d, d, 90, 90);
            path.CloseFigure();
            return path;
        }
    }

    public class ModernCard : Panel
    {
        public int CornerRadius { get; set; }
        public Color CardColor { get; set; }
        public Color BorderColor { get; set; }
        public Color TopAccent { get; set; }
        public bool ShowTopAccent { get; set; }

        public ModernCard()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.SupportsTransparentBackColor, true);
            CornerRadius = 12;
            CardColor = Theme.BgCard;
            BorderColor = Theme.BorderSubtle;
            TopAccent = Theme.AccentCyan;
            ShowTopAccent = false;
            BackColor = Color.Transparent;
            DoubleBuffered = true;
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
            var rect = new Rectangle(0, 0, Width - 1, Height - 1);
            using (var path = Theme.RoundedRect(rect, CornerRadius))
            using (var brush = new SolidBrush(CardColor))
            using (var pen = new Pen(BorderColor, 1f))
            {
                e.Graphics.FillPath(brush, path);
                if (ShowTopAccent)
                {
                    e.Graphics.SetClip(path);
                    using (var accBrush = new SolidBrush(TopAccent))
                        e.Graphics.FillRectangle(accBrush, 0, 0, Width, 3);
                    e.Graphics.ResetClip();
                }
                e.Graphics.DrawPath(pen, path);
            }
            base.OnPaint(e);
        }
    }

    public class ModernButton : Control
    {
        public Color FillColor { get; set; }
        public Color HoverColor { get; set; }
        public Color BorderColor { get; set; }
        public int CornerRadius { get; set; }
        public bool Outlined { get; set; }
        private bool _hover;
        private bool _pressed;

        public ModernButton()
        {
            FillColor = Theme.AccentCyan;
            HoverColor = Color.FromArgb(86, 205, 255);
            BorderColor = Theme.BorderSubtle;
            CornerRadius = 8;
            Outlined = false;
            ForeColor = Color.White;
            Font = new Font("Segoe UI", 9.5f, FontStyle.Bold);
            Cursor = Cursors.Hand;
            Size = new Size(120, 36);
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.SupportsTransparentBackColor, true);
            BackColor = Color.Transparent;
        }

        protected override void OnMouseEnter(EventArgs e) { _hover = true; Invalidate(); base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { _hover = false; _pressed = false; Invalidate(); base.OnMouseLeave(e); }
        protected override void OnMouseDown(MouseEventArgs e) { if (e.Button == MouseButtons.Left) { _pressed = true; Invalidate(); } base.OnMouseDown(e); }
        protected override void OnMouseUp(MouseEventArgs e) { _pressed = false; Invalidate(); base.OnMouseUp(e); }

        protected override void OnPaint(PaintEventArgs e)
        {
            e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
            var rect = new Rectangle(0, 0, Width - 1, Height - 1);

            Color bg = !Enabled ? Theme.BgInput : (Outlined ? (_hover ? Theme.BgHover : Theme.BgCard) : (_hover ? HoverColor : FillColor));
            if (_pressed && Enabled) bg = ControlPaint.Dark(bg, 0.12f);

            using (var path = Theme.RoundedRect(rect, CornerRadius))
            using (var brush = new SolidBrush(bg))
            {
                e.Graphics.FillPath(brush, path);
                if (Outlined || !Enabled)
                {
                    using (var pen = new Pen(Enabled ? BorderColor : Color.FromArgb(40, 48, 66), 1f))
                        e.Graphics.DrawPath(pen, path);
                }
            }

            Color txtColor = Enabled ? ForeColor : Color.FromArgb(100, 114, 138);
            TextRenderer.DrawText(e.Graphics, Text, Font, rect, txtColor, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);
        }
    }

    public class SidebarNavButton : Control
    {
        public string Glyph { get; set; }
        public bool Active { get { return _active; } set { _active = value; Invalidate(); } }
        private bool _active;
        private bool _hover;

        public SidebarNavButton()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.SupportsTransparentBackColor, true);
            Glyph = "◆";
            Size = new Size(188, 42);
            Cursor = Cursors.Hand;
            Font = new Font("Segoe UI", 10f, FontStyle.Regular);
            BackColor = Color.Transparent;
        }

        protected override void OnMouseEnter(EventArgs e) { _hover = true; Invalidate(); base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { _hover = false; Invalidate(); base.OnMouseLeave(e); }

        protected override void OnPaint(PaintEventArgs e)
        {
            e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
            var rect = new Rectangle(0, 0, Width - 1, Height - 1);

            if (_active || _hover)
            {
                Color bg = _active ? Color.FromArgb(24, 52, 76) : Color.FromArgb(28, 36, 54);
                using (var path = Theme.RoundedRect(rect, 8))
                using (var brush = new SolidBrush(bg))
                    e.Graphics.FillPath(brush, path);
            }

            if (_active)
            {
                var bar = new Rectangle(0, 8, 4, Height - 16);
                using (var barPath = Theme.RoundedRect(bar, 2))
                using (var barBrush = new SolidBrush(Theme.AccentCyan))
                    e.Graphics.FillPath(barBrush, barPath);
            }

            Color iconCol = _active ? Theme.AccentCyan : Theme.TextMuted;
            Color textCol = _active ? Color.White : (_hover ? Theme.TextPrimary : Theme.TextMuted);
            var drawFont = _active ? new Font(Font, FontStyle.Bold) : Font;

            TextRenderer.DrawText(e.Graphics, Glyph, new Font("Segoe UI", 10.5f), new Rectangle(14, 0, 26, Height), iconCol, TextFormatFlags.VerticalCenter | TextFormatFlags.HorizontalCenter);
            TextRenderer.DrawText(e.Graphics, Text, drawFont, new Rectangle(42, 0, Width - 48, Height), textCol, TextFormatFlags.VerticalCenter | TextFormatFlags.Left);

            if (_active) drawFont.Dispose();
        }
    }

    public class SegmentBar : Control
    {
        public int MinSegments { get; set; }
        public int MaxSegments { get; set; }
        public int Value { get { return _value; } set { _value = Math.Max(MinSegments, Math.Min(MaxSegments, value)); Invalidate(); } }
        public Color ActiveColor { get; set; }
        public event EventHandler ValueChanged;

        private int _value;
        private int _hoverSeg = -1;

        public SegmentBar()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.SupportsTransparentBackColor, true);
            MinSegments = 1;
            MaxSegments = 10;
            _value = 1;
            ActiveColor = Theme.AccentCyan;
            Size = new Size(340, 26);
            Cursor = Cursors.Hand;
            BackColor = Color.Transparent;
        }

        private int SegmentAtX(int x)
        {
            int count = MaxSegments;
            if (count <= 0) return MinSegments;
            int seg = (x * count) / Math.Max(1, Width) + 1;
            return Math.Max(MinSegments, Math.Min(MaxSegments, seg));
        }

        protected override void OnMouseMove(MouseEventArgs e)
        {
            _hoverSeg = SegmentAtX(e.X);
            Invalidate();
            base.OnMouseMove(e);
        }

        protected override void OnMouseLeave(EventArgs e)
        {
            _hoverSeg = -1;
            Invalidate();
            base.OnMouseLeave(e);
        }

        protected override void OnMouseDown(MouseEventArgs e)
        {
            if (e.Button == MouseButtons.Left && Enabled)
            {
                int next = SegmentAtX(e.X);
                if (next != _value)
                {
                    _value = next;
                    Invalidate();
                    if (ValueChanged != null) ValueChanged(this, EventArgs.Empty);
                }
            }
            base.OnMouseDown(e);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
            int gap = 5;
            int count = MaxSegments;
            if (count <= 0) return;
            int segW = (Width - gap * (count - 1)) / count;

            for (int i = 1; i <= count; i++)
            {
                var r = new Rectangle((i - 1) * (segW + gap), 2, segW, Height - 5);
                bool active = i <= _value;
                bool hovered = Enabled && _hoverSeg >= i && i > _value;

                Color fill = active ? ActiveColor : (hovered ? Color.FromArgb(46, 76, 108) : Theme.BgInput);
                using (var path = Theme.RoundedRect(r, 4))
                using (var br = new SolidBrush(fill))
                    e.Graphics.FillPath(br, path);
            }
        }
    }

    public class LogoPanel : Panel
    {
        public LogoPanel()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.SupportsTransparentBackColor, true);
            Size = new Size(196, 62);
            BackColor = Color.Transparent;
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
            // Mini glowing waveform badge
            var badge = new Rectangle(12, 12, 38, 38);
            using (var path = Theme.RoundedRect(badge, 9))
            using (var br = new LinearGradientBrush(badge, Color.FromArgb(20, 48, 76), Color.FromArgb(30, 64, 102), 45f))
            using (var border = new Pen(Theme.AccentCyan, 1.5f))
            {
                e.Graphics.FillPath(br, path);
                e.Graphics.DrawPath(border, path);
            }
            var pts = new[]
            {
                new Point(16, 32), new Point(22, 32), new Point(25, 22),
                new Point(29, 41), new Point(34, 19), new Point(38, 36),
                new Point(41, 32), new Point(46, 32)
            };
            using (var pen = new Pen(Theme.AccentCyan, 2f))
                e.Graphics.DrawLines(pen, pts);

            TextRenderer.DrawText(e.Graphics, "PulseSave", new Font("Segoe UI", 13f, FontStyle.Bold), new Rectangle(58, 10, 132, 24), Theme.TextPrimary, TextFormatFlags.Left | TextFormatFlags.VerticalCenter);
            TextRenderer.DrawText(e.Graphics, "v1.1.0  •  oOLuckyOo", new Font("Segoe UI", 8f), new Rectangle(58, 34, 132, 18), Theme.TextMuted, TextFormatFlags.Left | TextFormatFlags.VerticalCenter);
        }
    }
}
