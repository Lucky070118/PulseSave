using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Windows.Forms;

namespace PulseSave
{
    public class MainForm : Form
    {
        public const string AppName = "PulseSave";
        public const string AppVersion = "1.1.0";
        public const string DonationUrl = "https://ko-fi.com/oOLuckyOo";
        public const string RepoUrl = "https://github.com/Lucky070118/PulseSave";

        private SaveFile _save;
        private bool _loadingUi = false;
        private int _activePage = 0;
        private int _selectedChar = 0;
        private int _selectedWepChar = 0;

        private CharacterStats[] _charCache = new CharacterStats[6];
        private List<InventoryEntry> _items = new List<InventoryEntry>();
        private List<InventoryEntry> _components = new List<InventoryEntry>();

        // Layout containers
        private Panel _sidebar;
        private Panel _topBar;
        private Panel _contentHost;
        private Panel _toastBar;
        private Label _lblToast;
        private Timer _toastTimer;

        // Sidebar nav (7 pages)
        private SidebarNavButton[] _navBtns = new SidebarNavButton[7];
        private ModernButton _btnDonate;

        // Topbar
        private ModernButton _btnOpen, _btnSave, _btnSaveAs;
        private CheckBox _chkBackup;
        private Label _lblSaveTitle, _lblSaveSub;

        // Pages
        private Panel[] _pages = new Panel[7];
        private Panel _welcomeOverlay;

        // Page 0: Général
        private Label _lblCrystTitle, _lblTpVal;
        private NumericUpDown _numGil, _numTp;
        private SegmentBar _segCrystarium, _segTp;

        // Page 1: Personnages
        private ModernButton[] _charPills = new ModernButton[6];
        private ModernCard _charCard;
        private Label _lblCharHeader, _lblAtbVal;
        private NumericUpDown _numCp, _numHp, _numStr, _numMag;
        private SegmentBar _segAtb;
        private DataGridView _gridCharSummary;

        // Page 2: Armes & Amélioration
        private ModernButton[] _wepCharPills = new ModernButton[6];
        private ModernCard _wepCard;
        private Label _lblWepHeader, _lblWepTierBadge, _lblWepSlotInfo;
        private ComboBox _cmbWeaponSelect;
        private NumericUpDown _numWepLevel, _numWepExp;
        private DataGridView _gridWepSummary;

        // Page 3: Équipe
        private ComboBox[] _cmbParty = new ComboBox[6];
        private ComboBox[] _cmbBattle = new ComboBox[3];
        private ComboBox _cmbLeader;

        // Page 4 & 5: Objets & Matériaux
        private ComboBox _cmbAddItem, _cmbAddComp;
        private NumericUpDown _numAddItemQty, _numAddCompQty;
        private TextBox _txtSearchItems, _txtSearchComps;
        private DataGridView _gridItems, _gridComponents;

        private class PartyChoice
        {
            public int Id;
            public string Label;
            public PartyChoice(int id, string label) { Id = id; Label = label; }
            public override string ToString() { return Label; }
        }

        private readonly List<PartyChoice> _partyChoices = new List<PartyChoice>
        {
            new PartyChoice(-1, "— Vide —"),
            new PartyChoice(13, "Lightning"),
            new PartyChoice(16, "Snow"),
            new PartyChoice(17, "Vanille"),
            new PartyChoice(14, "Sazh"),
            new PartyChoice(11, "Hope"),
            new PartyChoice(9,  "Fang")
        };

        public MainForm()
        {
            Text = AppName + " v" + AppVersion + " — Éditeur de sauvegarde (Switch / PC)";
            Size = new Size(1120, 725);
            MinimumSize = new Size(1020, 660);
            StartPosition = FormStartPosition.CenterScreen;
            BackColor = Theme.BgCanvas;
            ForeColor = Theme.TextPrimary;
            Font = new Font("Segoe UI", 9.5f);
            DoubleBuffered = true;

            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }

            for (int i = 0; i < 6; i++)
                _charCache[i] = new CharacterStats { Name = SaveFile.Characters[i].Name, Hp = 100, Str = 10, Mag = 10, AtbSegments = 3 };

            BuildShell();
            BuildWelcomeOverlay();
            BuildGeneralPage();
            BuildCharactersPage();
            BuildWeaponsPage();
            BuildPartyPage();
            BuildItemsPage();
            BuildComponentsPage();
            BuildAboutPage();

            _toastTimer = new Timer { Interval = 3800 };
            _toastTimer.Tick += delegate { _toastTimer.Stop(); _toastBar.Visible = false; };

            SwitchPage(0);
            SetEditingEnabled(false);
        }

        private void BuildShell()
        {
            _sidebar = new Panel { Dock = DockStyle.Left, Width = 224, BackColor = Theme.BgSidebar };
            _sidebar.Paint += delegate(object s, PaintEventArgs e)
            {
                using (var p = new Pen(Theme.BorderSubtle, 1f))
                    e.Graphics.DrawLine(p, _sidebar.Width - 1, 0, _sidebar.Width - 1, _sidebar.Height);
            };

            var logo = new LogoPanel { Location = new Point(10, 12) };
            _sidebar.Controls.Add(logo);

            string[] glyphs = { "◆", "★", "⚔", "❖", "◈", "✦", "♥" };
            string[] labels = { "Général", "Personnages", "Armes", "Équipe", "Objets", "Matériaux", "À propos" };
            for (int i = 0; i < 7; i++)
            {
                int idx = i;
                var nav = new SidebarNavButton
                {
                    Glyph = glyphs[i],
                    Text = labels[i],
                    Location = new Point(14, 88 + i * 46),
                    Width = 196,
                    Height = 40
                };
                nav.Click += delegate { SwitchPage(idx); };
                _navBtns[i] = nav;
                _sidebar.Controls.Add(nav);
            }

            _btnDonate = new ModernButton
            {
                Text = "♥  Soutenir (Ko-fi)",
                FillColor = Theme.AccentPink,
                HoverColor = Color.FromArgb(255, 88, 118),
                Size = new Size(196, 40),
                Anchor = AnchorStyles.Bottom | AnchorStyles.Left,
                Location = new Point(14, ClientSize.Height - 58)
            };
            _btnDonate.Click += delegate { OpenUrl(DonationUrl); };
            _sidebar.Controls.Add(_btnDonate);

            _topBar = new Panel { Dock = DockStyle.Top, Height = 76, BackColor = Theme.BgSidebar };
            _topBar.Paint += delegate(object s, PaintEventArgs e)
            {
                using (var p = new Pen(Theme.BorderSubtle, 1f))
                    e.Graphics.DrawLine(p, 0, _topBar.Height - 1, _topBar.Width, _topBar.Height - 1);
            };

            _btnOpen = new ModernButton
            {
                Text = "Ouvrir...",
                FillColor = Theme.AccentCyan,
                HoverColor = Color.FromArgb(90, 206, 255),
                ForeColor = Color.FromArgb(10, 18, 30),
                Size = new Size(118, 36),
                Location = new Point(22, 20)
            };
            _btnOpen.Click += OnOpenClick;

            _btnSave = new ModernButton
            {
                Text = "Enregistrer",
                FillColor = Theme.AccentGreen,
                HoverColor = Color.FromArgb(34, 208, 150),
                ForeColor = Color.FromArgb(8, 24, 18),
                Size = new Size(122, 36),
                Location = new Point(150, 20)
            };
            _btnSave.Click += OnSaveClick;

            _btnSaveAs = new ModernButton
            {
                Text = "Enregistrer sous...",
                Outlined = true,
                ForeColor = Theme.TextPrimary,
                Size = new Size(148, 36),
                Location = new Point(282, 20)
            };
            _btnSaveAs.Click += OnSaveAsClick;

            _chkBackup = new CheckBox
            {
                Text = "Copie .bak auto",
                Checked = true,
                AutoSize = true,
                ForeColor = Theme.TextMuted,
                Location = new Point(446, 28)
            };

            _lblSaveTitle = new Label
            {
                Text = "Aucune sauvegarde ouverte",
                Location = new Point(575, 14),
                Size = new Size(290, 24),
                Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right,
                ForeColor = Theme.TextPrimary,
                Font = new Font("Segoe UI", 9.5f, FontStyle.Bold),
                TextAlign = ContentAlignment.MiddleRight,
                AutoEllipsis = true
            };

            _lblSaveSub = new Label
            {
                Text = "Format supporté : ff13-##.dat (Switch / PC)",
                Location = new Point(575, 38),
                Size = new Size(290, 22),
                Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right,
                ForeColor = Theme.TextMuted,
                Font = new Font("Segoe UI", 8.5f),
                TextAlign = ContentAlignment.MiddleRight,
                AutoEllipsis = true
            };

            _topBar.Controls.AddRange(new Control[] { _btnOpen, _btnSave, _btnSaveAs, _chkBackup, _lblSaveTitle, _lblSaveSub });

            _contentHost = new Panel { Dock = DockStyle.Fill, BackColor = Theme.BgCanvas, Padding = new Padding(22) };
            for (int i = 0; i < 7; i++)
            {
                _pages[i] = new Panel { Dock = DockStyle.Fill, BackColor = Theme.BgCanvas, Visible = false, AutoScroll = true };
                _contentHost.Controls.Add(_pages[i]);
            }

            _toastBar = new Panel { Dock = DockStyle.Bottom, Height = 36, BackColor = Color.FromArgb(20, 62, 52), Visible = false };
            _lblToast = new Label { Dock = DockStyle.Fill, ForeColor = Color.FromArgb(167, 243, 208), Font = new Font("Segoe UI", 9.5f, FontStyle.Bold), TextAlign = ContentAlignment.MiddleCenter };
            _toastBar.Controls.Add(_lblToast);

            Controls.Add(_contentHost);
            Controls.Add(_toastBar);
            Controls.Add(_topBar);
            Controls.Add(_sidebar);
        }

        private void BuildWelcomeOverlay()
        {
            _welcomeOverlay = new Panel { Dock = DockStyle.Fill, BackColor = Theme.BgCanvas };

            var card = new ModernCard { Size = new Size(540, 260), ShowTopAccent = true, TopAccent = Theme.AccentCyan };
            var lblT = new Label
            {
                Text = "Bienvenue dans PulseSave",
                Location = new Point(28, 34),
                Size = new Size(484, 38),
                ForeColor = Theme.TextPrimary,
                Font = new Font("Segoe UI", 16.5f, FontStyle.Bold),
                TextAlign = ContentAlignment.MiddleCenter
            };
            var lblS = new Label
            {
                Text = "Éditeur de sauvegarde autonome et open-source (Switch / PC).\nModifiez vos stats, changez et améliorez vos armes, ajoutez des objets et catalyseurs.",
                Location = new Point(28, 82),
                Size = new Size(484, 66),
                ForeColor = Theme.TextMuted,
                Font = new Font("Segoe UI", 10f),
                TextAlign = ContentAlignment.MiddleCenter
            };
            var btn = new ModernButton
            {
                Text = "Ouvrir une sauvegarde...",
                FillColor = Theme.AccentCyan,
                HoverColor = Color.FromArgb(90, 206, 255),
                ForeColor = Color.FromArgb(10, 18, 30),
                Size = new Size(230, 44),
                Location = new Point(155, 174),
                Font = new Font("Segoe UI", 10.5f, FontStyle.Bold)
            };
            btn.Click += OnOpenClick;

            card.Controls.AddRange(new Control[] { lblT, lblS, btn });
            _welcomeOverlay.Controls.Add(card);
            _welcomeOverlay.Resize += delegate { card.Location = new Point((_welcomeOverlay.Width - card.Width) / 2, (_welcomeOverlay.Height - card.Height) / 2); };

            _contentHost.Controls.Add(_welcomeOverlay);
            _welcomeOverlay.BringToFront();
        }

        private NumericUpDown MakeNum(decimal min, decimal max, int x, int y, int w)
        {
            return new NumericUpDown
            {
                Minimum = min,
                Maximum = max,
                Value = min,
                Location = new Point(x, y),
                Width = w,
                BackColor = Theme.BgInput,
                ForeColor = Theme.TextPrimary,
                BorderStyle = BorderStyle.FixedSingle,
                Font = new Font("Segoe UI", 10.5f, FontStyle.Bold)
            };
        }

        // =====================================================================
        // PAGE 0 : GÉNÉRAL
        // =====================================================================
        private void BuildGeneralPage()
        {
            var p = _pages[0];

            p.Controls.Add(new Label
            {
                Text = "Ressources globales",
                Location = new Point(4, 4),
                Size = new Size(500, 30),
                ForeColor = Theme.TextPrimary,
                Font = new Font("Segoe UI", 13.5f, FontStyle.Bold)
            });

            var cardGil = new ModernCard { Location = new Point(4, 44), Size = new Size(400, 118), ShowTopAccent = true, TopAccent = Theme.AccentAmber };
            cardGil.Controls.Add(new Label { Text = "GILS  (0 – 999 999 999)", Location = new Point(18, 16), Size = new Size(340, 24), ForeColor = Theme.TextMuted, Font = new Font("Segoe UI", 9.5f, FontStyle.Bold) });
            _numGil = MakeNum(0, 999999999, 18, 52, 245);
            var btnMaxGil = new ModernButton { Text = "MAX", FillColor = Theme.AccentAmber, HoverColor = Color.FromArgb(255, 180, 45), ForeColor = Color.FromArgb(24, 16, 4), Size = new Size(96, 30), Location = new Point(282, 51) };
            btnMaxGil.Click += delegate { _numGil.Value = 999999999; };
            cardGil.Controls.AddRange(new Control[] { _numGil, btnMaxGil });

            var cardCryst = new ModernCard { Location = new Point(420, 44), Size = new Size(406, 118), ShowTopAccent = true, TopAccent = Theme.AccentCyan };
            _lblCrystTitle = new Label { Text = "NIVEAU DU CRISTARIUM  •  1 / 10", Location = new Point(18, 16), Size = new Size(370, 24), ForeColor = Theme.TextMuted, Font = new Font("Segoe UI", 9.5f, FontStyle.Bold) };
            _segCrystarium = new SegmentBar { MinSegments = 1, MaxSegments = 10, Value = 1, ActiveColor = Theme.AccentCyan, Location = new Point(18, 56), Size = new Size(370, 30) };
            _segCrystarium.ValueChanged += delegate { _lblCrystTitle.Text = "NIVEAU DU CRISTARIUM  •  " + _segCrystarium.Value + " / 10"; };
            cardCryst.Controls.AddRange(new Control[] { _lblCrystTitle, _segCrystarium });

            var cardTp = new ModernCard { Location = new Point(4, 178), Size = new Size(822, 112), ShowTopAccent = true, TopAccent = Theme.AccentViolet };
            cardTp.Controls.Add(new Label { Text = "POINTS TACTIQUES (PT)", Location = new Point(18, 16), Size = new Size(300, 24), ForeColor = Theme.TextMuted, Font = new Font("Segoe UI", 9.5f, FontStyle.Bold) });
            _lblTpVal = new Label { Text = "0  (0,00 / 5,00)", Location = new Point(340, 16), Size = new Size(460, 24), ForeColor = Theme.AccentViolet, Font = new Font("Segoe UI", 10f, FontStyle.Bold), TextAlign = ContentAlignment.MiddleRight };
            _segTp = new SegmentBar { MinSegments = 0, MaxSegments = 5, Value = 0, ActiveColor = Theme.AccentViolet, Location = new Point(18, 54), Size = new Size(492, 28) };
            _segTp.ValueChanged += delegate { if (!_loadingUi) _numTp.Value = _segTp.Value * 1000; };
            _numTp = MakeNum(0, 5000, 528, 53, 145);
            _numTp.Increment = 100;
            _numTp.ValueChanged += delegate
            {
                _segTp.Value = (int)(_numTp.Value / 1000);
                _lblTpVal.Text = string.Format("{0}  ({1:0.00} / 5,00)", (int)_numTp.Value, (double)_numTp.Value / 1000.0);
            };
            var btnMaxTp = new ModernButton { Text = "MAX", FillColor = Theme.AccentViolet, HoverColor = Color.FromArgb(156, 166, 255), ForeColor = Color.White, Size = new Size(110, 30), Location = new Point(692, 52) };
            btnMaxTp.Click += delegate { _numTp.Value = 5000; };
            cardTp.Controls.AddRange(new Control[] { _lblTpVal, _segTp, _numTp, btnMaxTp });

            p.Controls.Add(new Label
            {
                Text = "Actions rapides en 1 clic",
                Location = new Point(4, 312),
                Size = new Size(500, 28),
                ForeColor = Theme.TextPrimary,
                Font = new Font("Segoe UI", 12f, FontStyle.Bold)
            });

            var cardQuick = new ModernCard { Location = new Point(4, 348), Size = new Size(822, 164) };

            var btnMaxCp = new ModernButton { Text = "MAX PC (CP) pour les 6 persos", FillColor = Theme.AccentBlue, HoverColor = Color.FromArgb(88, 154, 255), Size = new Size(382, 48), Location = new Point(20, 22) };
            btnMaxCp.Click += delegate
            {
                for (int i = 0; i < 6; i++) _charCache[i].Cp = 999999999U;
                RefreshCharacterEditorUi();
                ShowToast("PC mis à 999 999 999 pour les 6 personnages !", false);
            };

            var btnAllItems = new ModernButton { Text = "Ajouter tous les objets de combat (x99)", FillColor = Theme.AccentGreen, HoverColor = Color.FromArgb(34, 211, 153), ForeColor = Color.FromArgb(8, 24, 18), Size = new Size(382, 48), Location = new Point(420, 22) };
            btnAllItems.Click += delegate
            {
                foreach (var it in CatalogFr.BattleItems)
                    _save.AddOrUpdateInventory(SaveFile.OffsetItems, SaveFile.MaxItemSlots, it.Id, 99);
                ReloadInventoriesUi();
                ShowToast("Les 14 objets de combat ont été ajoutés à x99 !", false);
            };

            var btnPackMat = new ModernButton { Text = "Ajouter Pack Catalyseurs & Réacteurs (x99)", FillColor = Theme.AccentViolet, HoverColor = Color.FromArgb(156, 166, 255), Size = new Size(382, 48), Location = new Point(20, 90) };
            btnPackMat.Click += delegate
            {
                foreach (var id in CatalogFr.UpgradePackComponentIds)
                    _save.AddOrUpdateInventory(SaveFile.OffsetComponents, SaveFile.MaxComponentSlots, id, 99);
                ReloadInventoriesUi();
                ShowToast("Pack Catalyseurs (Trapézoèdre, Matière noire...) + Réacteurs ajouté x99 !", false);
            };

            var btnMaxWeps = new ModernButton { Text = "Évoluer les 6 armes équipées en Ultime ★", FillColor = Theme.AccentAmber, HoverColor = Color.FromArgb(255, 180, 45), ForeColor = Color.FromArgb(24, 16, 4), Size = new Size(382, 48), Location = new Point(420, 90) };
            btnMaxWeps.Click += delegate
            {
                for (int i = 0; i < 6; i++)
                {
                    var cur = _save.GetEquippedWeapon(i);
                    WeaponCatalogEntry cat = null;
                    if (cur != null) CatalogFr.WeaponById.TryGetValue(cur.WeaponId, out cat);
                    if (cat == null) cat = CatalogFr.WeaponsByChar[i][0];
                    while (cat.Tier < 3) cat = CatalogFr.GetEvolvedWeapon(cat);
                    _save.SetEquippedWeapon(i, cat.Id, 100, 0);
                }
                RefreshWeaponsUi();
                ShowToast("Les 6 armes équipées ont été évoluées en Palier 3 Ultime (Niv. 100) !", false);
            };

            cardQuick.Controls.AddRange(new Control[] { btnMaxCp, btnAllItems, btnPackMat, btnMaxWeps });
            p.Controls.AddRange(new Control[] { cardGil, cardCryst, cardTp, cardQuick });
        }

        // =====================================================================
        // PAGE 1 : PERSONNAGES
        // =====================================================================
        private void BuildCharactersPage()
        {
            var p = _pages[1];

            for (int i = 0; i < 6; i++)
            {
                int idx = i;
                var pill = new ModernButton
                {
                    Text = SaveFile.Characters[i].Name,
                    Location = new Point(4 + i * 138, 6),
                    Size = new Size(128, 38),
                    CornerRadius = 10,
                    Outlined = true
                };
                pill.Click += delegate { CommitCurrentCharFromInputs(); _selectedChar = idx; RefreshCharacterEditorUi(); };
                _charPills[i] = pill;
                p.Controls.Add(pill);
            }

            _charCard = new ModernCard { Location = new Point(4, 58), Size = new Size(822, 232), ShowTopAccent = true, TopAccent = Theme.CharAccents[0] };
            _lblCharHeader = new Label { Location = new Point(20, 16), Size = new Size(380, 30), ForeColor = Theme.TextPrimary, Font = new Font("Segoe UI", 13.5f, FontStyle.Bold) };

            var btnMaxCp = new ModernButton { Text = "MAX PC", FillColor = Theme.AccentBlue, HoverColor = Color.FromArgb(88, 154, 255), Size = new Size(110, 32), Location = new Point(550, 16) };
            btnMaxCp.Click += delegate { _numCp.Value = 999999999; CommitCurrentCharFromInputs(); RefreshCharSummaryGrid(); };

            var btnMaxAll = new ModernButton { Text = "MAX STATS", FillColor = Theme.AccentCyan, HoverColor = Color.FromArgb(90, 206, 255), ForeColor = Color.FromArgb(10, 18, 30), Size = new Size(130, 32), Location = new Point(672, 16) };
            btnMaxAll.Click += delegate
            {
                _numCp.Value = 999999999; _numHp.Value = 99999; _numStr.Value = 9999; _numMag.Value = 9999; _segAtb.Value = 6;
                CommitCurrentCharFromInputs(); RefreshCharacterEditorUi();
            };

            _charCard.Controls.Add(new Label { Text = "PC (CP)", Location = new Point(20, 62), Size = new Size(170, 22), ForeColor = Theme.TextMuted });
            _numCp = MakeNum(0, 999999999, 20, 86, 180);

            _charCard.Controls.Add(new Label { Text = "PV de base", Location = new Point(220, 62), Size = new Size(170, 22), ForeColor = Theme.TextMuted });
            _numHp = MakeNum(1, 999999, 220, 86, 180);

            _charCard.Controls.Add(new Label { Text = "Force de base", Location = new Point(420, 62), Size = new Size(170, 22), ForeColor = Theme.TextMuted });
            _numStr = MakeNum(1, 99999, 420, 86, 180);

            _charCard.Controls.Add(new Label { Text = "Magie de base", Location = new Point(620, 62), Size = new Size(170, 22), ForeColor = Theme.TextMuted });
            _numMag = MakeNum(1, 99999, 620, 86, 180);

            EventHandler onStatEdit = delegate { if (!_loadingUi) { CommitCurrentCharFromInputs(); RefreshCharSummaryGrid(); } };
            _numCp.ValueChanged += onStatEdit;
            _numHp.ValueChanged += onStatEdit;
            _numStr.ValueChanged += onStatEdit;
            _numMag.ValueChanged += onStatEdit;

            _charCard.Controls.Add(new Label { Text = "SEGMENTS ATB (cliquez pour choisir)", Location = new Point(20, 144), Size = new Size(320, 22), ForeColor = Theme.TextMuted });
            _lblAtbVal = new Label { Location = new Point(640, 144), Size = new Size(160, 22), ForeColor = Theme.AccentCyan, Font = new Font("Segoe UI", 10f, FontStyle.Bold), TextAlign = ContentAlignment.MiddleRight };
            _segAtb = new SegmentBar { MinSegments = 2, MaxSegments = 6, Value = 4, ActiveColor = Theme.AccentCyan, Location = new Point(20, 172), Size = new Size(780, 34) };
            _segAtb.ValueChanged += delegate { if (!_loadingUi) { CommitCurrentCharFromInputs(); RefreshCharacterEditorUi(); } };

            _charCard.Controls.AddRange(new Control[] { _lblCharHeader, btnMaxCp, btnMaxAll, _numCp, _numHp, _numStr, _numMag, _lblAtbVal, _segAtb });

            var gridCard = new ModernCard { Location = new Point(4, 304), Size = new Size(822, 240), Padding = new Padding(10) };
            _gridCharSummary = new DataGridView { Dock = DockStyle.Fill, ReadOnly = true };
            StyleModernGrid(_gridCharSummary);
            _gridCharSummary.Columns.Add("Name", "Personnage");
            _gridCharSummary.Columns.Add("CP", "PC");
            _gridCharSummary.Columns.Add("HP", "PV");
            _gridCharSummary.Columns.Add("STR", "Force");
            _gridCharSummary.Columns.Add("MAG", "Magie");
            _gridCharSummary.Columns.Add("ATB", "ATB");
            _gridCharSummary.CellClick += delegate(object s, DataGridViewCellEventArgs e)
            {
                if (e.RowIndex >= 0 && e.RowIndex < 6) { CommitCurrentCharFromInputs(); _selectedChar = e.RowIndex; RefreshCharacterEditorUi(); }
            };
            gridCard.Controls.Add(_gridCharSummary);

            p.Controls.AddRange(new Control[] { _charCard, gridCard });
        }

        // =====================================================================
        // PAGE 2 : ARMES & AMÉLIORATION
        // =====================================================================
        private void BuildWeaponsPage()
        {
            var p = _pages[2];

            for (int i = 0; i < 6; i++)
            {
                int idx = i;
                var pill = new ModernButton
                {
                    Text = SaveFile.Characters[i].Name,
                    Location = new Point(4 + i * 138, 6),
                    Size = new Size(128, 38),
                    CornerRadius = 10,
                    Outlined = true
                };
                pill.Click += delegate { _selectedWepChar = idx; RefreshWeaponsUi(); };
                _wepCharPills[i] = pill;
                p.Controls.Add(pill);
            }

            _wepCard = new ModernCard { Location = new Point(4, 58), Size = new Size(822, 248), ShowTopAccent = true, TopAccent = Theme.CharAccents[0] };
            _lblWepHeader = new Label { Location = new Point(20, 16), Size = new Size(420, 30), ForeColor = Theme.TextPrimary, Font = new Font("Segoe UI", 13.5f, FontStyle.Bold) };
            _lblWepTierBadge = new Label { Location = new Point(460, 18), Size = new Size(340, 26), ForeColor = Theme.AccentAmber, Font = new Font("Segoe UI", 10f, FontStyle.Bold), TextAlign = ContentAlignment.MiddleRight };

            _wepCard.Controls.Add(new Label { Text = "Choisir l'arme équipée (24 modèles : Palier 1, 2 et 3 Ultime)", Location = new Point(20, 56), Size = new Size(460, 22), ForeColor = Theme.TextMuted });
            _cmbWeaponSelect = new ComboBox
            {
                Location = new Point(20, 82),
                Width = 440,
                DropDownStyle = ComboBoxStyle.DropDownList,
                BackColor = Theme.BgInput,
                ForeColor = Theme.TextPrimary,
                FlatStyle = FlatStyle.Flat,
                Font = new Font("Segoe UI", 10f)
            };

            _wepCard.Controls.Add(new Label { Text = "Niveau (1 – 100)", Location = new Point(480, 56), Size = new Size(140, 22), ForeColor = Theme.TextMuted });
            _numWepLevel = MakeNum(1, 100, 480, 82, 130);

            _wepCard.Controls.Add(new Label { Text = "EXP de l'arme", Location = new Point(628, 56), Size = new Size(165, 22), ForeColor = Theme.TextMuted });
            _numWepExp = MakeNum(0, 9999999, 628, 82, 172);

            _lblWepSlotInfo = new Label { Location = new Point(20, 122), Size = new Size(780, 22), ForeColor = Theme.TextMuted, Font = new Font("Segoe UI", 8.5f) };

            var btnApplyWep = new ModernButton { Text = "Appliquer changement & niveau", FillColor = Theme.AccentCyan, HoverColor = Color.FromArgb(90, 206, 255), ForeColor = Color.FromArgb(10, 18, 30), Location = new Point(20, 156), Size = new Size(245, 42) };
            btnApplyWep.Click += delegate
            {
                var chosen = _cmbWeaponSelect.SelectedItem as WeaponCatalogEntry;
                if (chosen == null || _save == null) return;
                _save.SetEquippedWeapon(_selectedWepChar, chosen.Id, (int)_numWepLevel.Value, (uint)_numWepExp.Value);
                RefreshWeaponsUi();
                ShowToast(SaveFile.Characters[_selectedWepChar].Name + " : " + chosen.NameFr + " (Niv. " + (int)_numWepLevel.Value + ") appliquée !", false);
            };

            var btnEvolve = new ModernButton { Text = "★ Évoluer au palier supérieur", FillColor = Theme.AccentViolet, HoverColor = Color.FromArgb(156, 166, 255), Location = new Point(280, 156), Size = new Size(225, 42) };
            btnEvolve.Click += delegate
            {
                var chosen = _cmbWeaponSelect.SelectedItem as WeaponCatalogEntry;
                if (chosen == null || _save == null) return;
                var evolved = CatalogFr.GetEvolvedWeapon(chosen);
                int lvl = (evolved.Tier == 3) ? 100 : (evolved.Tier == 2 ? 61 : 26);
                _save.SetEquippedWeapon(_selectedWepChar, evolved.Id, lvl, 0);
                RefreshWeaponsUi();
                ShowToast("Arme évoluée vers : " + evolved.NameFr + " (Niv. " + lvl + " ★) !", false);
            };

            var btnMaxLvl = new ModernButton { Text = "Niveau MAX ★", FillColor = Theme.AccentAmber, HoverColor = Color.FromArgb(255, 180, 45), ForeColor = Color.FromArgb(24, 16, 4), Location = new Point(520, 156), Size = new Size(134, 42) };
            btnMaxLvl.Click += delegate
            {
                var chosen = _cmbWeaponSelect.SelectedItem as WeaponCatalogEntry;
                if (chosen == null || _save == null) return;
                _numWepLevel.Value = chosen.MaxLevel;
                _save.SetEquippedWeapon(_selectedWepChar, chosen.Id, chosen.MaxLevel, (uint)_numWepExp.Value);
                RefreshWeaponsUi();
                ShowToast(chosen.NameFr + " montée au Niveau " + chosen.MaxLevel + " ★ !", false);
            };

            var btnAddBag = new ModernButton { Text = "+ Sac", Outlined = true, ForeColor = Theme.TextPrimary, Location = new Point(668, 156), Size = new Size(132, 42) };
            btnAddBag.Click += delegate
            {
                var chosen = _cmbWeaponSelect.SelectedItem as WeaponCatalogEntry;
                if (chosen == null || _save == null) return;
                int slot = _save.AddWeaponToInventory(chosen.Id, (int)_numWepLevel.Value, (uint)_numWepExp.Value);
                if (slot >= 0) ShowToast(chosen.NameFr + " ajoutée dans le sac (emplacement #" + slot + ") !", false);
                else ShowToast("Inventaire d'équipement plein (512 emplacements).", true);
            };

            _wepCard.Controls.AddRange(new Control[]
            {
                _lblWepHeader, _lblWepTierBadge, _cmbWeaponSelect, _numWepLevel, _numWepExp,
                _lblWepSlotInfo, btnApplyWep, btnEvolve, btnMaxLvl, btnAddBag
            });

            var gridCard = new ModernCard { Location = new Point(4, 320), Size = new Size(822, 224), Padding = new Padding(10) };
            _gridWepSummary = new DataGridView { Dock = DockStyle.Fill, ReadOnly = true };
            StyleModernGrid(_gridWepSummary);
            _gridWepSummary.Columns.Add("Char", "Personnage");
            _gridWepSummary.Columns.Add("Wep", "Arme équipée");
            _gridWepSummary.Columns.Add("Tier", "Palier");
            _gridWepSummary.Columns.Add("Lvl", "Niveau");
            _gridWepSummary.Columns.Add("Exp", "EXP");
            _gridWepSummary.CellClick += delegate(object s, DataGridViewCellEventArgs e)
            {
                if (e.RowIndex >= 0 && e.RowIndex < 6) { _selectedWepChar = e.RowIndex; RefreshWeaponsUi(); }
            };
            gridCard.Controls.Add(_gridWepSummary);

            p.Controls.AddRange(new Control[] { _wepCard, gridCard });
        }

        // =====================================================================
        // PAGE 3 : ÉQUIPE
        // =====================================================================
        private void BuildPartyPage()
        {
            var p = _pages[3];

            var cardRoster = new ModernCard { Location = new Point(4, 10), Size = new Size(402, 355), ShowTopAccent = true, TopAccent = Theme.AccentCyan };
            cardRoster.Controls.Add(new Label { Text = "Membres de l'équipe (6 emplacements)", Location = new Point(20, 18), Size = new Size(360, 26), ForeColor = Theme.TextPrimary, Font = new Font("Segoe UI", 11.5f, FontStyle.Bold) });
            for (int i = 0; i < 6; i++)
            {
                cardRoster.Controls.Add(new Label { Text = "Empl. " + (i + 1), Location = new Point(20, 62 + i * 46), Width = 78, ForeColor = Theme.TextMuted });
                _cmbParty[i] = MakePartyCombo(104, 58 + i * 46, 274);
                cardRoster.Controls.Add(_cmbParty[i]);
            }

            var cardBattle = new ModernCard { Location = new Point(424, 10), Size = new Size(402, 355), ShowTopAccent = true, TopAccent = Theme.AccentViolet };
            cardBattle.Controls.Add(new Label { Text = "Équipe active en combat & Leader", Location = new Point(20, 18), Size = new Size(360, 26), ForeColor = Theme.TextPrimary, Font = new Font("Segoe UI", 11.5f, FontStyle.Bold) });
            for (int i = 0; i < 3; i++)
            {
                cardBattle.Controls.Add(new Label { Text = "Combat " + (i + 1), Location = new Point(20, 66 + i * 52), Width = 86, ForeColor = Theme.TextMuted });
                _cmbBattle[i] = MakePartyCombo(112, 62 + i * 52, 266);
                cardBattle.Controls.Add(_cmbBattle[i]);
            }
            cardBattle.Controls.Add(new Label { Text = "★ Leader", Location = new Point(20, 246), Width = 86, ForeColor = Theme.AccentAmber, Font = new Font("Segoe UI", 10f, FontStyle.Bold) });
            _cmbLeader = MakePartyCombo(112, 242, 266);
            cardBattle.Controls.Add(_cmbLeader);

            var warnCard = new ModernCard { Location = new Point(4, 382), Size = new Size(822, 68), CardColor = Color.FromArgb(38, 32, 24), BorderColor = Color.FromArgb(120, 86, 32) };
            warnCard.Controls.Add(new Label
            {
                Text = "⚠ Conseil : évitez de modifier la composition de l'équipe pendant les chapitres où le scénario impose un groupe précis afin d'éviter un blocage de cinématique.",
                Location = new Point(18, 12),
                Size = new Size(786, 44),
                ForeColor = Color.FromArgb(253, 224, 71),
                Font = new Font("Segoe UI", 9.5f)
            });

            p.Controls.AddRange(new Control[] { cardRoster, cardBattle, warnCard });
        }

        private ComboBox MakePartyCombo(int x, int y, int w)
        {
            var cmb = new ComboBox { Location = new Point(x, y), Width = w, DropDownStyle = ComboBoxStyle.DropDownList, BackColor = Theme.BgInput, ForeColor = Theme.TextPrimary, FlatStyle = FlatStyle.Flat, Font = new Font("Segoe UI", 10f) };
            foreach (var c in _partyChoices) cmb.Items.Add(c);
            cmb.SelectedIndex = 0;
            return cmb;
        }

        // =====================================================================
        // PAGE 4 : OBJETS (+ AJOUTER)
        // =====================================================================
        private void BuildItemsPage()
        {
            var p = _pages[4];

            var addCard = new ModernCard { Location = new Point(4, 4), Size = new Size(822, 92), ShowTopAccent = true, TopAccent = Theme.AccentGreen };
            addCard.Controls.Add(new Label { Text = "Ajouter un objet de combat dans votre inventaire", Location = new Point(18, 12), Size = new Size(460, 22), ForeColor = Theme.TextMuted, Font = new Font("Segoe UI", 9f, FontStyle.Bold) });

            _cmbAddItem = new ComboBox { Location = new Point(18, 42), Width = 340, DropDownStyle = ComboBoxStyle.DropDownList, BackColor = Theme.BgInput, ForeColor = Theme.TextPrimary, FlatStyle = FlatStyle.Flat, Font = new Font("Segoe UI", 10f) };
            foreach (var it in CatalogFr.BattleItems) _cmbAddItem.Items.Add(it);
            _cmbAddItem.SelectedIndex = 0;

            _numAddItemQty = MakeNum(1, 99, 372, 42, 82);
            _numAddItemQty.Value = 99;

            var btnAdd = new ModernButton { Text = "+ Ajouter", FillColor = Theme.AccentGreen, HoverColor = Color.FromArgb(40, 212, 154), ForeColor = Color.FromArgb(8, 24, 18), Location = new Point(468, 40), Size = new Size(124, 34) };
            btnAdd.Click += delegate
            {
                var cat = _cmbAddItem.SelectedItem as CatalogEntry;
                if (cat == null || _save == null) return;
                if (_save.AddOrUpdateInventory(SaveFile.OffsetItems, SaveFile.MaxItemSlots, cat.Id, (uint)_numAddItemQty.Value))
                {
                    ReloadInventoriesUi();
                    ShowToast(cat.NameFr + " (x" + (int)_numAddItemQty.Value + ") ajouté !", false);
                }
                else ShowToast("Inventaire d'objets plein (50 emplacements).", true);
            };

            var btnAll = new ModernButton { Text = "Tout ajouter (x99)", Outlined = true, ForeColor = Theme.AccentGreen, BorderColor = Theme.AccentGreen, Location = new Point(606, 40), Size = new Size(196, 34) };
            btnAll.Click += delegate
            {
                if (_save == null) return;
                foreach (var it in CatalogFr.BattleItems)
                    _save.AddOrUpdateInventory(SaveFile.OffsetItems, SaveFile.MaxItemSlots, it.Id, 99);
                ReloadInventoriesUi();
                ShowToast("Tous les objets de combat ont été ajoutés à x99 !", false);
            };
            addCard.Controls.AddRange(new Control[] { _cmbAddItem, _numAddItemQty, btnAdd, btnAll });

            p.Controls.Add(new Label { Text = "Rechercher :", Location = new Point(6, 114), Size = new Size(92, 24), ForeColor = Theme.TextMuted });
            _txtSearchItems = new TextBox { Location = new Point(102, 110), Size = new Size(520, 28), BackColor = Theme.BgInput, ForeColor = Theme.TextPrimary, BorderStyle = BorderStyle.FixedSingle, Font = new Font("Segoe UI", 10f) };
            var btnMax99 = new ModernButton { Text = "Possédés à x99", FillColor = Theme.AccentBlue, HoverColor = Color.FromArgb(88, 154, 255), Location = new Point(642, 108), Size = new Size(184, 32) };
            btnMax99.Click += delegate { MaxInventoryList(_items, _gridItems); ShowToast("Tous vos objets possédés sont passés à x99 !", false); };

            var card = new ModernCard { Location = new Point(4, 150), Size = new Size(822, 394), Padding = new Padding(10) };
            _gridItems = CreateInventoryGrid(_items, true);
            _txtSearchItems.TextChanged += delegate { PopulateInventoryGrid(_items, _gridItems, _txtSearchItems.Text); };
            card.Controls.Add(_gridItems);

            p.Controls.AddRange(new Control[] { addCard, _txtSearchItems, btnMax99, card });
        }

        // =====================================================================
        // PAGE 5 : MATÉRIAUX (+ AJOUTER CATALYSEURS & RÉACTEURS)
        // =====================================================================
        private void BuildComponentsPage()
        {
            var p = _pages[5];

            var addCard = new ModernCard { Location = new Point(4, 4), Size = new Size(822, 92), ShowTopAccent = true, TopAccent = Theme.AccentViolet };
            addCard.Controls.Add(new Label { Text = "Ajouter un matériau, catalyseur (Trapézoèdre, Matière noire...) ou objet de revente", Location = new Point(18, 12), Size = new Size(680, 22), ForeColor = Theme.TextMuted, Font = new Font("Segoe UI", 9f, FontStyle.Bold) });

            _cmbAddComp = new ComboBox { Location = new Point(18, 42), Width = 360, DropDownStyle = ComboBoxStyle.DropDownList, BackColor = Theme.BgInput, ForeColor = Theme.TextPrimary, FlatStyle = FlatStyle.Flat, Font = new Font("Segoe UI", 9.5f) };
            foreach (var c in CatalogFr.Components) _cmbAddComp.Items.Add(c);
            _cmbAddComp.SelectedIndex = 0;

            _numAddCompQty = MakeNum(1, 99, 390, 42, 76);
            _numAddCompQty.Value = 99;

            var btnAdd = new ModernButton { Text = "+ Ajouter", FillColor = Theme.AccentViolet, HoverColor = Color.FromArgb(156, 166, 255), Location = new Point(478, 40), Size = new Size(114, 34) };
            btnAdd.Click += delegate
            {
                var cat = _cmbAddComp.SelectedItem as CatalogEntry;
                if (cat == null || _save == null) return;
                if (_save.AddOrUpdateInventory(SaveFile.OffsetComponents, SaveFile.MaxComponentSlots, cat.Id, (uint)_numAddCompQty.Value))
                {
                    ReloadInventoriesUi();
                    ShowToast(cat.NameFr + " (x" + (int)_numAddCompQty.Value + ") ajouté !", false);
                }
                else ShowToast("Inventaire de matériaux plein (200 emplacements).", true);
            };

            var btnPack = new ModernButton { Text = "Pack Amélioration x99", Outlined = true, ForeColor = Theme.AccentViolet, BorderColor = Theme.AccentViolet, Location = new Point(604, 40), Size = new Size(198, 34) };
            btnPack.Click += delegate
            {
                if (_save == null) return;
                foreach (var id in CatalogFr.UpgradePackComponentIds)
                    _save.AddOrUpdateInventory(SaveFile.OffsetComponents, SaveFile.MaxComponentSlots, id, 99);
                ReloadInventoriesUi();
                ShowToast("Pack Catalyseurs + Réacteurs + Lingots ajouté x99 !", false);
            };
            addCard.Controls.AddRange(new Control[] { _cmbAddComp, _numAddCompQty, btnAdd, btnPack });

            p.Controls.Add(new Label { Text = "Rechercher :", Location = new Point(6, 114), Size = new Size(92, 24), ForeColor = Theme.TextMuted });
            _txtSearchComps = new TextBox { Location = new Point(102, 110), Size = new Size(520, 28), BackColor = Theme.BgInput, ForeColor = Theme.TextPrimary, BorderStyle = BorderStyle.FixedSingle, Font = new Font("Segoe UI", 10f) };
            var btnMax99 = new ModernButton { Text = "Possédés à x99", FillColor = Theme.AccentBlue, HoverColor = Color.FromArgb(88, 154, 255), Location = new Point(642, 108), Size = new Size(184, 32) };
            btnMax99.Click += delegate { MaxInventoryList(_components, _gridComponents); ShowToast("Tous vos matériaux possédés sont passés à x99 !", false); };

            var card = new ModernCard { Location = new Point(4, 150), Size = new Size(822, 394), Padding = new Padding(10) };
            _gridComponents = CreateInventoryGrid(_components, false);
            _txtSearchComps.TextChanged += delegate { PopulateInventoryGrid(_components, _gridComponents, _txtSearchComps.Text); };
            card.Controls.Add(_gridComponents);

            p.Controls.AddRange(new Control[] { addCard, _txtSearchComps, btnMax99, card });
        }

        private DataGridView CreateInventoryGrid(List<InventoryEntry> backing, bool isItems)
        {
            var grid = new DataGridView { Dock = DockStyle.Fill };
            StyleModernGrid(grid);
            grid.Columns.Add(new DataGridViewTextBoxColumn { Name = "Slot", HeaderText = "#", ReadOnly = true, FillWeight = 28 });
            grid.Columns.Add(new DataGridViewTextBoxColumn { Name = "Name", HeaderText = isItems ? "Objet" : "Matériau", ReadOnly = true, FillWeight = 200 });
            grid.Columns.Add(new DataGridViewTextBoxColumn { Name = "Qty", HeaderText = "Quantité (1-99)", FillWeight = 58 });

            grid.CellEndEdit += delegate(object s, DataGridViewCellEventArgs e)
            {
                if (e.RowIndex < 0 || e.ColumnIndex != 2) return;
                var entry = grid.Rows[e.RowIndex].Tag as InventoryEntry;
                if (entry == null) return;
                uint parsed = ParseUInt(grid.Rows[e.RowIndex].Cells[2].Value, 1, 99);
                entry.Quantity = parsed;
                if (_save != null) _save.WriteInventoryQuantity(entry, parsed);
                grid.Rows[e.RowIndex].Cells[2].Value = parsed;
            };
            return grid;
        }

        // =====================================================================
        // PAGE 6 : À PROPOS
        // =====================================================================
        private void BuildAboutPage()
        {
            var p = _pages[6];

            var infoCard = new ModernCard { Location = new Point(4, 10), Size = new Size(822, 224), ShowTopAccent = true, TopAccent = Theme.AccentCyan };
            infoCard.Controls.Add(new Label { Text = "PulseSave v" + AppVersion + " — par oOLuckyOo", Location = new Point(24, 22), Size = new Size(760, 32), ForeColor = Theme.TextPrimary, Font = new Font("Segoe UI", 15f, FontStyle.Bold) });
            infoCard.Controls.Add(new Label
            {
                Text = "Éditeur de sauvegarde autonome, 100 % gratuit, en français et open-source (licence MIT).\n"
                     + "Disponible en application Windows (.exe) et en Homebrew natif Nintendo Switch (.nro).\n\n"
                     + "• Déchiffrement / chiffrement direct de ff13-##.dat + recalcul automatique du checksum\n"
                     + "• Changement d'arme, évolution (Palier 1 → 2 → 3 Ultime ★) et niveau d'arme (1 à 100)\n"
                     + "• Ajout direct d'objets, matériaux, catalyseurs rares (Trapézoèdre, Matière noire...)\n"
                     + "• Copie de secours (.bak) automatique avant toute modification",
                Location = new Point(24, 62),
                Size = new Size(774, 150),
                ForeColor = Theme.TextMuted,
                Font = new Font("Segoe UI", 10f)
            });

            var supCard = new ModernCard { Location = new Point(4, 252), Size = new Size(822, 134), ShowTopAccent = true, TopAccent = Theme.AccentPink };
            supCard.Controls.Add(new Label
            {
                Text = "Toutes les fonctionnalités sont 100 % gratuites. Si cet outil vous a aidé, vous pouvez soutenir le développement volontairement :",
                Location = new Point(24, 20),
                Size = new Size(774, 44),
                ForeColor = Theme.TextPrimary,
                Font = new Font("Segoe UI", 10f)
            });
            var btnKofi = new ModernButton { Text = "♥  ko-fi.com/oOLuckyOo", FillColor = Theme.AccentPink, HoverColor = Color.FromArgb(255, 88, 118), Location = new Point(24, 74), Size = new Size(235, 40) };
            btnKofi.Click += delegate { OpenUrl(DonationUrl); };
            var btnGh = new ModernButton { Text = "GitHub — Lucky070118/PulseSave", Outlined = true, ForeColor = Theme.TextPrimary, Location = new Point(276, 74), Size = new Size(255, 40) };
            btnGh.Click += delegate { OpenUrl(RepoUrl); };
            supCard.Controls.AddRange(new Control[] { btnKofi, btnGh });

            var discCard = new ModernCard { Location = new Point(4, 404), Size = new Size(822, 110) };
            discCard.Controls.Add(new Label
            {
                Text = "Mentions légales : PulseSave est un outil communautaire non officiel et gratuit, non affilié à Square Enix ni à Nintendo.\n"
                     + "Aucun fichier du jeu, image ou clé console n'est inclus. Crédits documentation format communautaire : Jappi88, Shademp, Bucanero.\n"
                     + "Conservez toujours une copie de secours de vos sauvegardes.",
                Location = new Point(24, 18),
                Size = new Size(774, 76),
                ForeColor = Theme.TextMuted,
                Font = new Font("Segoe UI", 9f)
            });

            p.Controls.AddRange(new Control[] { infoCard, supCard, discCard });
        }

        private void StyleModernGrid(DataGridView grid)
        {
            grid.BackgroundColor = Theme.BgCard;
            grid.BorderStyle = BorderStyle.None;
            grid.GridColor = Theme.BorderSubtle;
            grid.CellBorderStyle = DataGridViewCellBorderStyle.SingleHorizontal;
            grid.EnableHeadersVisualStyles = false;
            grid.ColumnHeadersBorderStyle = DataGridViewHeaderBorderStyle.None;
            grid.ColumnHeadersDefaultCellStyle.BackColor = Theme.BgSidebar;
            grid.ColumnHeadersDefaultCellStyle.ForeColor = Theme.TextMuted;
            grid.ColumnHeadersDefaultCellStyle.Font = new Font("Segoe UI", 9f, FontStyle.Bold);
            grid.ColumnHeadersHeight = 34;
            grid.DefaultCellStyle.BackColor = Theme.BgCard;
            grid.DefaultCellStyle.ForeColor = Theme.TextPrimary;
            grid.DefaultCellStyle.SelectionBackColor = Color.FromArgb(30, 64, 96);
            grid.DefaultCellStyle.SelectionForeColor = Color.White;
            grid.AlternatingRowsDefaultCellStyle.BackColor = Color.FromArgb(30, 39, 59);
            grid.RowHeadersVisible = false;
            grid.AllowUserToAddRows = false;
            grid.AllowUserToDeleteRows = false;
            grid.RowTemplate.Height = 31;
            grid.AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode.Fill;
            grid.SelectionMode = DataGridViewSelectionMode.FullRowSelect;
        }

        private void SwitchPage(int idx)
        {
            if (_activePage == 1 && _save != null) CommitCurrentCharFromInputs();
            _activePage = idx;
            for (int i = 0; i < 7; i++)
            {
                _navBtns[i].Active = (i == idx);
                _pages[i].Visible = (i == idx);
            }
            _welcomeOverlay.Visible = (_save == null && idx != 6);
            if (_welcomeOverlay.Visible) _welcomeOverlay.BringToFront();
        }

        private void SetEditingEnabled(bool enabled)
        {
            _btnSave.Enabled = enabled;
            _btnSaveAs.Enabled = enabled;
            _welcomeOverlay.Visible = (!enabled && _activePage != 6);
            if (_welcomeOverlay.Visible) _welcomeOverlay.BringToFront();
        }

        private void ShowToast(string msg, bool isError)
        {
            _toastBar.BackColor = isError ? Color.FromArgb(88, 28, 36) : Color.FromArgb(16, 68, 56);
            _lblToast.ForeColor = isError ? Color.FromArgb(254, 202, 202) : Color.FromArgb(167, 243, 208);
            _lblToast.Text = msg;
            _toastBar.Visible = true;
            _toastTimer.Stop();
            _toastTimer.Start();
        }

        private void OnOpenClick(object sender, EventArgs e)
        {
            using (var dlg = new OpenFileDialog())
            {
                dlg.Title = "Ouvrir une sauvegarde (ff13-##.dat)";
                dlg.Filter = "Sauvegardes (*.dat;*.bin)|*.dat;*.bin|Tous les fichiers (*.*)|*.*";
                if (dlg.ShowDialog(this) != DialogResult.OK) return;

                try
                {
                    _save = SaveFile.Load(dlg.FileName);
                    LoadSaveIntoUi();
                    SetEditingEnabled(true);
                    if (_activePage == 6) SwitchPage(0);
                    ShowToast("Sauvegarde chargée : " + Path.GetFileName(dlg.FileName), false);
                }
                catch (Exception ex)
                {
                    ShowToast(ex.Message, true);
                    MessageBox.Show(this, ex.Message, AppName, MessageBoxButtons.OK, MessageBoxIcon.Error);
                }
            }
        }

        private void LoadSaveIntoUi()
        {
            _loadingUi = true;
            try
            {
                string fmt = (_save.FormatKind == SaveFormatKind.EncryptedXboxSwitch) ? "Switch / PC" :
                             (_save.FormatKind == SaveFormatKind.EncryptedPs3Pc ? "PS3 / PC" : "Brut");
                _lblSaveTitle.Text = Path.GetFileName(_save.FilePath) + "  [" + fmt + "]";
                _lblSaveSub.Text = _save.HeaderSummary;

                _numGil.Value = Math.Min(_numGil.Maximum, _save.Gil);
                _segCrystarium.Value = _save.CrystariumStage;
                _lblCrystTitle.Text = "NIVEAU DU CRISTARIUM  •  " + _segCrystarium.Value + " / 10";
                _numTp.Value = Math.Min(_numTp.Maximum, _save.TpRaw);
                _segTp.Value = (int)(_numTp.Value / 1000);
                _lblTpVal.Text = string.Format("{0}  ({1:0.00} / 5,00)", (int)_numTp.Value, (double)_numTp.Value / 1000.0);

                for (int i = 0; i < 6; i++) _charCache[i] = _save.GetCharacterStats(i);
                RefreshCharacterEditorUi();
                RefreshWeaponsUi();

                for (int i = 0; i < 6; i++) SelectPartyChoice(_cmbParty[i], _save.GetPartySlot(i));
                for (int i = 0; i < 3; i++) SelectPartyChoice(_cmbBattle[i], _save.GetBattleSlot(i));
                SelectPartyChoice(_cmbLeader, _save.GetPartyLeader());

                ReloadInventoriesUi();
            }
            finally
            {
                _loadingUi = false;
            }
        }

        private void ReloadInventoriesUi()
        {
            if (_save == null) return;
            _items = _save.ReadInventory(SaveFile.OffsetItems, SaveFile.MaxItemSlots, true);
            _components = _save.ReadInventory(SaveFile.OffsetComponents, SaveFile.MaxComponentSlots, false);
            PopulateInventoryGrid(_items, _gridItems, _txtSearchItems.Text);
            PopulateInventoryGrid(_components, _gridComponents, _txtSearchComps.Text);
        }

        private void RefreshCharacterEditorUi()
        {
            _loadingUi = true;
            try
            {
                for (int i = 0; i < 6; i++)
                {
                    bool active = (i == _selectedChar);
                    _charPills[i].Outlined = !active;
                    _charPills[i].FillColor = Theme.CharAccents[i];
                    _charPills[i].HoverColor = ControlPaint.Light(Theme.CharAccents[i], 0.15f);
                    _charPills[i].ForeColor = active ? Color.FromArgb(14, 18, 28) : Theme.TextPrimary;
                    _charPills[i].Invalidate();
                }

                var st = _charCache[_selectedChar];
                Color accent = Theme.CharAccents[_selectedChar];
                _charCard.TopAccent = accent;
                _charCard.Invalidate();
                _lblCharHeader.Text = st.Name;
                _lblCharHeader.ForeColor = accent;

                _numCp.Value = Math.Min(_numCp.Maximum, st.Cp);
                _numHp.Value = Math.Max(_numHp.Minimum, Math.Min(_numHp.Maximum, st.Hp));
                _numStr.Value = Math.Max(_numStr.Minimum, Math.Min(_numStr.Maximum, st.Str));
                _numMag.Value = Math.Max(_numMag.Minimum, Math.Min(_numMag.Maximum, st.Mag));
                _segAtb.ActiveColor = accent;
                _segAtb.Value = st.AtbSegments;
                _lblAtbVal.ForeColor = accent;
                _lblAtbVal.Text = st.AtbSegments + " / 6";

                RefreshCharSummaryGrid();
            }
            finally { _loadingUi = false; }
        }

        private void RefreshWeaponsUi()
        {
            if (_save == null) return;
            for (int i = 0; i < 6; i++)
            {
                bool active = (i == _selectedWepChar);
                _wepCharPills[i].Outlined = !active;
                _wepCharPills[i].FillColor = Theme.CharAccents[i];
                _wepCharPills[i].HoverColor = ControlPaint.Light(Theme.CharAccents[i], 0.15f);
                _wepCharPills[i].ForeColor = active ? Color.FromArgb(14, 18, 28) : Theme.TextPrimary;
                _wepCharPills[i].Invalidate();
            }

            Color accent = Theme.CharAccents[_selectedWepChar];
            _wepCard.TopAccent = accent;
            _wepCard.Invalidate();

            var info = _save.GetEquippedWeapon(_selectedWepChar);
            _lblWepHeader.Text = SaveFile.Characters[_selectedWepChar].Name + " — " + (info != null ? info.DisplayName : "(Aucune)");
            _lblWepHeader.ForeColor = accent;

            _cmbWeaponSelect.Items.Clear();
            var list = CatalogFr.WeaponsByChar[_selectedWepChar];
            int selIdx = 0;
            for (int i = 0; i < list.Length; i++)
            {
                _cmbWeaponSelect.Items.Add(list[i]);
                if (info != null && string.Equals(list[i].Id, info.WeaponId, StringComparison.OrdinalIgnoreCase))
                    selIdx = i;
            }
            _cmbWeaponSelect.SelectedIndex = selIdx;

            if (info != null)
            {
                _lblWepTierBadge.Text = (info.Tier == 3 ? "Palier 3 ★ Ultime" : ("Palier " + info.Tier)) + "  •  Niv. " + info.Level + " / " + info.MaxLevel;
                _numWepLevel.Value = Math.Max(1, Math.Min(100, info.Level));
                _numWepExp.Value = Math.Min(9999999, info.Exp);
                _lblWepSlotInfo.Text = string.Format("Emplacement équipement #{0}  •  ID interne : {1}", info.EquipSlotIndex, info.WeaponId);
            }
            else
            {
                _lblWepTierBadge.Text = "";
                _numWepLevel.Value = 1;
                _numWepExp.Value = 0;
                _lblWepSlotInfo.Text = "Aucune arme équipée détectée.";
            }

            _gridWepSummary.Rows.Clear();
            for (int i = 0; i < 6; i++)
            {
                var w = _save.GetEquippedWeapon(i);
                string tierTxt = (w != null && w.Tier == 3) ? "Palier 3 ★" : (w != null ? "Palier " + w.Tier : "—");
                int r = _gridWepSummary.Rows.Add(
                    SaveFile.Characters[i].Name,
                    w != null ? w.DisplayName : "—",
                    tierTxt,
                    w != null ? ("Niv. " + w.Level + " / " + w.MaxLevel) : "—",
                    w != null ? w.Exp.ToString("N0") : "0");
                if (i == _selectedWepChar) _gridWepSummary.Rows[r].Selected = true;
            }
        }

        private void CommitCurrentCharFromInputs()
        {
            var st = _charCache[_selectedChar];
            st.Cp = (uint)_numCp.Value;
            st.Hp = (uint)_numHp.Value;
            st.Str = (uint)_numStr.Value;
            st.Mag = (uint)_numMag.Value;
            st.AtbSegments = _segAtb.Value;
        }

        private void RefreshCharSummaryGrid()
        {
            _gridCharSummary.Rows.Clear();
            for (int i = 0; i < 6; i++)
            {
                var st = _charCache[i];
                int row = _gridCharSummary.Rows.Add(st.Name, st.Cp.ToString("N0"), st.Hp.ToString("N0"), st.Str, st.Mag, st.AtbSegments + " ATB");
                if (i == _selectedChar) _gridCharSummary.Rows[row].Selected = true;
            }
        }

        private void PopulateInventoryGrid(List<InventoryEntry> list, DataGridView grid, string filter)
        {
            grid.Rows.Clear();
            string q = (filter ?? "").Trim();
            for (int i = 0; i < list.Count; i++)
            {
                var entry = list[i];
                if (q.Length > 0 && entry.DisplayName.IndexOf(q, StringComparison.OrdinalIgnoreCase) < 0) continue;
                int r = grid.Rows.Add(i + 1, entry.DisplayName, entry.Quantity);
                grid.Rows[r].Tag = entry;
            }
        }

        private void MaxInventoryList(List<InventoryEntry> list, DataGridView grid)
        {
            for (int i = 0; i < list.Count; i++)
            {
                list[i].Quantity = 99;
                if (_save != null) _save.WriteInventoryQuantity(list[i], 99);
            }
            for (int r = 0; r < grid.Rows.Count; r++) grid.Rows[r].Cells[2].Value = 99;
        }

        private void SelectPartyChoice(ComboBox cmb, int partyId)
        {
            for (int i = 0; i < cmb.Items.Count; i++)
                if (((PartyChoice)cmb.Items[i]).Id == partyId) { cmb.SelectedIndex = i; return; }
            cmb.SelectedIndex = 0;
        }

        private int GetSelectedPartyId(ComboBox cmb)
        {
            var c = cmb.SelectedItem as PartyChoice;
            return (c != null) ? c.Id : -1;
        }

        private void ApplyUiToSave()
        {
            CommitCurrentCharFromInputs();
            _gridItems.EndEdit();
            _gridComponents.EndEdit();

            _save.Gil = (uint)_numGil.Value;
            _save.CrystariumStage = _segCrystarium.Value;
            _save.TpRaw = (uint)_numTp.Value;

            for (int i = 0; i < 6; i++) _save.SetCharacterStats(i, _charCache[i]);
            for (int i = 0; i < 6; i++) _save.SetPartySlot(i, GetSelectedPartyId(_cmbParty[i]));
            for (int i = 0; i < 3; i++) _save.SetBattleSlot(i, GetSelectedPartyId(_cmbBattle[i]));
            _save.SetPartyLeader(GetSelectedPartyId(_cmbLeader));
            _save.RecalculatePartySizes();
        }

        private static uint ParseUInt(object val, uint min, uint max)
        {
            uint parsed;
            if (val != null && uint.TryParse(val.ToString().Trim(), out parsed))
                return Math.Max(min, Math.Min(max, parsed));
            return min;
        }

        private void OnSaveClick(object sender, EventArgs e)
        {
            if (_save != null) SaveToPath(_save.FilePath);
        }

        private void OnSaveAsClick(object sender, EventArgs e)
        {
            if (_save == null) return;
            using (var dlg = new SaveFileDialog())
            {
                dlg.Title = "Enregistrer la sauvegarde sous...";
                dlg.FileName = Path.GetFileName(_save.FilePath);
                dlg.Filter = "Sauvegardes (*.dat;*.bin)|*.dat;*.bin|Tous les fichiers (*.*)|*.*";
                if (dlg.ShowDialog(this) == DialogResult.OK) SaveToPath(dlg.FileName);
            }
        }

        private void SaveToPath(string targetPath)
        {
            try
            {
                ApplyUiToSave();
                _save.Save(targetPath, _chkBackup.Checked);
                ShowToast("✔ Sauvegarde enregistrée + checksum recalculé : " + Path.GetFileName(targetPath), false);
            }
            catch (Exception ex)
            {
                ShowToast(ex.Message, true);
                MessageBox.Show(this, ex.Message, AppName, MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private static void OpenUrl(string url)
        {
            try { Process.Start(new ProcessStartInfo(url) { UseShellExecute = true }); }
            catch { }
        }
    }
}
