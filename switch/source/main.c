#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>
#include <dirent.h>
#include <sys/stat.h>

#include <switch.h>
#include <SDL.h>
#include <SDL_ttf.h>

#include "save_file.h"

#define SCREEN_W 1280
#define SCREEN_H 720
#define SIDEBAR_W 252
#define TOPBAR_H 76
#define FOOTER_H 52

#define APP_VERSION "1.1.0"
#define MAX_DIR_ENTRIES 256
#define BROWSER_ROWS 11
#define INV_ROWS 8

/* ============================================================================
 * PALETTE SOMBRE MODERNE (Identique à la version Windows)
 * ============================================================================ */
typedef struct { uint8_t r, g, b, a; } Col;

static const Col COL_BG       = {  13,  17,  26, 255 };
static const Col COL_SIDEBAR  = {  19,  25,  38, 255 };
static const Col COL_CARD     = {  26,  34,  52, 255 };
static const Col COL_CARD_SEL = {  30,  48,  74, 255 };
static const Col COL_INPUT    = {  34,  44,  66, 255 };
static const Col COL_BORDER   = {  43,  56,  84, 255 };

static const Col COL_CYAN     = {  56, 189, 248, 255 };
static const Col COL_BLUE     = {  59, 130, 246, 255 };
static const Col COL_VIOLET   = { 129, 140, 248, 255 };
static const Col COL_GREEN    = {  16, 185, 129, 255 };
static const Col COL_PINK     = { 244,  63,  94, 255 };
static const Col COL_AMBER    = { 245, 158,  11, 255 };
static const Col COL_RED      = { 239,  68,  68, 255 };

static const Col COL_TEXT     = { 241, 245, 249, 255 };
static const Col COL_MUTED    = { 148, 163, 184, 255 };
static const Col COL_DARK_TXT = {  12,  18,  30, 255 };

static const Col CHAR_COLORS[PS_CHAR_COUNT] = {
    { 244, 114, 182, 255 }, /* Lightning */
    {  56, 189, 248, 255 }, /* Snow */
    { 251, 146,  60, 255 }, /* Vanille */
    { 250, 204,  21, 255 }, /* Sazh */
    {  52, 211, 153, 255 }, /* Hope */
    { 167, 139, 250, 255 }  /* Fang */
};

/* ============================================================================
 * ÉTAT DE L'APPLICATION (100 % FRANÇAIS)
 * ============================================================================ */
typedef enum {
    SCREEN_BROWSER = 0,
    SCREEN_EDITOR  = 1
} AppScreen;

typedef enum {
    TAB_GENERAL = 0,
    TAB_CHARS   = 1,
    TAB_WEAPONS = 2,
    TAB_PARTY   = 3,
    TAB_ITEMS   = 4,
    TAB_COMPS   = 5,
    TAB_ABOUT   = 6,
    TAB_COUNT   = 7
} EditorTab;

typedef struct {
    char   name[256];
    bool   is_dir;
    size_t size;
} DirEntry;

typedef struct {
    AppScreen   screen;
    EditorTab   tab;
    bool        auto_backup;
    bool        dirty;

    char        cur_dir[512];
    DirEntry    entries[MAX_DIR_ENTRIES];
    int         entry_count;
    int         browser_sel;
    int         browser_scroll;
    int         shortcut_idx;

    PsSaveFile *save;
    PsInvEntry  items[PS_MAX_ITEMS];
    int         item_count;
    PsInvEntry  comps[PS_MAX_COMPONENTS];
    int         comp_count;

    /* Curseurs */
    int         general_sel;     /* 0..7 */
    int         char_idx;
    int         char_field_sel;  /* 0..5 */
    int         wep_char_idx;
    int         wep_field_sel;   /* 0..4 */
    int         party_sel;       /* 0..9 */

    /* Objets & Matériaux : mode Inventaire vs mode Ajouter depuis catalogue */
    bool        item_add_mode;
    int         item_sel;
    int         item_scroll;
    int         item_cat_sel;
    int         item_cat_scroll;

    bool        comp_add_mode;
    int         comp_sel;
    int         comp_scroll;
    int         comp_cat_sel;
    int         comp_cat_scroll;

    char        toast[180];
    bool        toast_err;
    uint32_t    toast_until;

    u64         hold_btn;
    uint32_t    hold_next_ms;
} AppState;

typedef struct {
    SDL_Window   *win;
    SDL_Renderer *ren;
    TTF_Font     *f_xl;
    TTF_Font     *f_lg;
    TTF_Font     *f_md;
    TTF_Font     *f_sm;
} Gfx;

/* ============================================================================
 * PRIMITIVES GRAPHIQUES 2D
 * ============================================================================ */
static void set_col(SDL_Renderer *r, Col c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

static void draw_filled_rrect(SDL_Renderer *ren, int x, int y, int w, int h, int rad, Col c) {
    if (w <= 0 || h <= 0) return;
    if (rad < 0) rad = 0;
    if (rad * 2 > w) rad = w / 2;
    if (rad * 2 > h) rad = h / 2;
    set_col(ren, c);

    if (rad == 0) {
        SDL_Rect rc = { x, y, w, h };
        SDL_RenderFillRect(ren, &rc);
        return;
    }

    SDL_Rect mid = { x, y + rad, w, h - 2 * rad };
    SDL_RenderFillRect(ren, &mid);

    for (int dy = 0; dy < rad; dy++) {
        int dy_c = rad - dy;
        int dx = (int)floor(sqrt((double)(rad * rad - dy_c * dy_c)));
        int inset = rad - dx;
        SDL_RenderDrawLine(ren, x + inset, y + dy, x + w - 1 - inset, y + dy);
        SDL_RenderDrawLine(ren, x + inset, y + h - 1 - dy, x + w - 1 - inset, y + h - 1 - dy);
    }
}

static void draw_outline_rrect(SDL_Renderer *ren, int x, int y, int w, int h, int rad, Col c) {
    if (w <= 2 || h <= 2) return;
    if (rad * 2 > w) rad = w / 2;
    if (rad * 2 > h) rad = h / 2;
    set_col(ren, c);

    SDL_RenderDrawLine(ren, x + rad, y, x + w - 1 - rad, y);
    SDL_RenderDrawLine(ren, x + rad, y + h - 1, x + w - 1 - rad, y + h - 1);
    SDL_RenderDrawLine(ren, x, y + rad, x, y + h - 1 - rad);
    SDL_RenderDrawLine(ren, x + w - 1, y + rad, x + w - 1, y + h - 1 - rad);

    for (int dy = 0; dy < rad; dy++) {
        int dy_c = rad - dy;
        int dx = (int)floor(sqrt((double)(rad * rad - dy_c * dy_c)));
        int inset = rad - dx;
        SDL_RenderDrawPoint(ren, x + inset, y + dy);
        SDL_RenderDrawPoint(ren, x + w - 1 - inset, y + dy);
        SDL_RenderDrawPoint(ren, x + inset, y + h - 1 - dy);
        SDL_RenderDrawPoint(ren, x + w - 1 - inset, y + h - 1 - dy);
    }
}

static void draw_card(SDL_Renderer *ren, int x, int y, int w, int h, int rad, Col fill, Col border, bool accent_top, Col accent) {
    draw_filled_rrect(ren, x, y, w, h, rad, fill);
    if (accent_top) {
        SDL_Rect bar = { x + rad, y, w - 2 * rad, 3 };
        set_col(ren, accent);
        SDL_RenderFillRect(ren, &bar);
    }
    draw_outline_rrect(ren, x, y, w, h, rad, border);
}

static void draw_text(Gfx *g, TTF_Font *font, const char *txt, int x, int y, Col c, int align, int max_w) {
    if (!font || !txt || !txt[0]) return;
    SDL_Color sc = { c.r, c.g, c.b, c.a };
    SDL_Surface *surf = TTF_RenderUTF8_Blended(font, txt, sc);
    if (!surf) return;
    SDL_Texture *tex = SDL_CreateTextureFromSurface(g->ren, surf);
    if (tex) {
        int tw = surf->w, th = surf->h;
        SDL_Rect src = { 0, 0, tw, th };
        if (max_w > 0 && tw > max_w) { src.w = max_w; tw = max_w; }
        int dx = x;
        if (align == 1) dx = x - tw / 2;
        else if (align == 2) dx = x - tw;
        SDL_Rect dst = { dx, y, tw, th };
        SDL_RenderCopy(g->ren, tex, &src, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surf);
}

static void draw_segment_bar(SDL_Renderer *ren, int x, int y, int w, int h, int total, int active, Col fill_col) {
    int gap = 6;
    if (total <= 0) return;
    int sw = (w - gap * (total - 1)) / total;
    for (int i = 0; i < total; i++)
        draw_filled_rrect(ren, x + i * (sw + gap), y, sw, h, 5, (i < active) ? fill_col : COL_INPUT);
}

static void draw_progress_bar(SDL_Renderer *ren, int x, int y, int w, int h, double ratio, Col fill_col) {
    if (ratio < 0.0) ratio = 0.0;
    if (ratio > 1.0) ratio = 1.0;
    draw_filled_rrect(ren, x, y, w, h, h / 2, COL_INPUT);
    int fw = (int)(w * ratio);
    if (fw > 4) draw_filled_rrect(ren, x, y, fw, h, h / 2, fill_col);
}

static void draw_logo(Gfx *g, int x, int y) {
    draw_card(g->ren, x, y, 46, 46, 10, (Col){ 20, 48, 76, 255 }, COL_CYAN, false, COL_CYAN);
    SDL_Point pts[8] = {
        { x + 6,  y + 25 }, { x + 13, y + 25 }, { x + 17, y + 14 },
        { x + 22, y + 36 }, { x + 27, y + 10 }, { x + 32, y + 30 },
        { x + 36, y + 25 }, { x + 40, y + 25 }
    };
    set_col(g->ren, COL_CYAN);
    SDL_RenderDrawLines(g->ren, pts, 8);
    for (int i = 0; i < 8; i++) pts[i].y += 1;
    SDL_RenderDrawLines(g->ren, pts, 8);

    draw_text(g, g->f_lg, "PulseSave", x + 58, y + 2, COL_TEXT, 0, 175);
    draw_text(g, g->f_sm, "v" APP_VERSION "  •  oOLuckyOo", x + 58, y + 28, COL_MUTED, 0, 175);
}

/* ============================================================================
 * EXPLORATEUR SD & SAUVEGARDE
 * ============================================================================ */
static void show_toast(AppState *st, const char *msg, bool err) {
    snprintf(st->toast, sizeof(st->toast), "%.175s", msg);
    st->toast_err = err;
    st->toast_until = SDL_GetTicks() + 3400;
}

static int cmp_dir_entry(const void *a, const void *b) {
    const DirEntry *da = (const DirEntry *)a;
    const DirEntry *db = (const DirEntry *)b;
    if (da->is_dir != db->is_dir) return da->is_dir ? -1 : 1;
    return strcasecmp(da->name, db->name);
}

static bool dir_exists(const char *path) {
    struct stat st;
    return (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
}

static void browser_load_dir(AppState *st, const char *dir_path) {
    snprintf(st->cur_dir, sizeof(st->cur_dir), "%.510s", dir_path);
    st->entry_count = 0;
    st->browser_sel = 0;
    st->browser_scroll = 0;

    DIR *d = opendir(st->cur_dir);
    if (!d) { show_toast(st, "Impossible d'ouvrir ce dossier.", true); return; }

    struct dirent *ent;
    while ((ent = readdir(d)) != NULL && st->entry_count < MAX_DIR_ENTRIES) {
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;

        char full[780];
        size_t dlen = strlen(st->cur_dir);
        if (dlen > 0 && st->cur_dir[dlen - 1] == '/')
            snprintf(full, sizeof(full), "%s%s", st->cur_dir, ent->d_name);
        else
            snprintf(full, sizeof(full), "%s/%s", st->cur_dir, ent->d_name);

        struct stat info;
        bool is_dir = false;
        size_t fsize = 0;
        if (stat(full, &info) == 0) {
            is_dir = S_ISDIR(info.st_mode);
            fsize = is_dir ? 0 : (size_t)info.st_size;
        }

        DirEntry *de = &st->entries[st->entry_count++];
        snprintf(de->name, sizeof(de->name), "%.254s", ent->d_name);
        de->is_dir = is_dir;
        de->size = fsize;
    }
    closedir(d);

    if (st->entry_count > 1)
        qsort(st->entries, (size_t)st->entry_count, sizeof(DirEntry), cmp_dir_entry);
}

static void browser_go_up(AppState *st) {
    if (strcmp(st->cur_dir, "sdmc:/") == 0) return;
    char parent[512];
    snprintf(parent, sizeof(parent), "%.510s", st->cur_dir);
    size_t len = strlen(parent);
    if (len > 6 && parent[len - 1] == '/') parent[--len] = '\0';
    char *slash = strrchr(parent, '/');
    if (!slash || slash <= parent + 5) browser_load_dir(st, "sdmc:/");
    else { *slash = '\0'; browser_load_dir(st, parent); }
}

static void browser_cycle_shortcut(AppState *st) {
    static const char *SC[4] = { "sdmc:/JKSV", "sdmc:/switch/Checkpoint/saves", "sdmc:/switch", "sdmc:/" };
    for (int tries = 0; tries < 4; tries++) {
        st->shortcut_idx = (st->shortcut_idx + 1) % 4;
        if (dir_exists(SC[st->shortcut_idx])) {
            browser_load_dir(st, SC[st->shortcut_idx]);
            show_toast(st, SC[st->shortcut_idx], false);
            return;
        }
    }
    browser_load_dir(st, "sdmc:/");
}

static void refresh_inventories(AppState *st) {
    st->item_count = ps_read_inventory(st->save, PS_OFF_ITEMS, PS_MAX_ITEMS, true, st->items);
    st->comp_count = ps_read_inventory(st->save, PS_OFF_COMPONENTS, PS_MAX_COMPONENTS, false, st->comps);
    if (st->item_sel >= st->item_count) st->item_sel = (st->item_count > 0) ? st->item_count - 1 : 0;
    if (st->comp_sel >= st->comp_count) st->comp_sel = (st->comp_count > 0) ? st->comp_count - 1 : 0;
}

static void do_save_file(AppState *st) {
    char err[160] = {0};
    ps_recalc_party_sizes(st->save);
    if (ps_save_write(st->save, st->save->path, st->auto_backup, err, sizeof(err))) {
        st->dirty = false;
        show_toast(st, "✔ Sauvegarde enregistrée + checksum OK (copie .bak créée) !", false);
    } else {
        show_toast(st, err, true);
    }
}

static void adjust_u32(uint32_t *val, int64_t delta, uint32_t min_v, uint32_t max_v) {
    int64_t next = (int64_t)(*val) + delta;
    if (next < (int64_t)min_v) next = (int64_t)min_v;
    if (next > (int64_t)max_v) next = (int64_t)max_v;
    *val = (uint32_t)next;
}

static void adjust_scroll(int sel, int *scroll, int visible) {
    if (sel < *scroll) *scroll = sel;
    if (sel >= *scroll + visible) *scroll = sel - visible + 1;
    if (*scroll < 0) *scroll = 0;
}

/* ============================================================================
 * RENDU GRAPHIQUE 720p (100 % FRANÇAIS)
 * ============================================================================ */
static void render_sidebar(Gfx *g, const AppState *st) {
    SDL_Rect sb = { 0, 0, SIDEBAR_W, SCREEN_H - FOOTER_H };
    set_col(g->ren, COL_SIDEBAR);
    SDL_RenderFillRect(g->ren, &sb);
    set_col(g->ren, COL_BORDER);
    SDL_RenderDrawLine(g->ren, SIDEBAR_W - 1, 0, SIDEBAR_W - 1, SCREEN_H - FOOTER_H);

    draw_logo(g, 18, 16);

    if (st->screen == SCREEN_EDITOR) {
        const char *nav[TAB_COUNT] = {
            "Général", "Personnages", "Armes", "Équipe", "Objets", "Matériaux", "À propos"
        };
        for (int i = 0; i < TAB_COUNT; i++) {
            int y = 92 + i * 50;
            bool active = ((int)st->tab == i);
            if (active) {
                draw_filled_rrect(g->ren, 14, y, SIDEBAR_W - 28, 42, 10, (Col){ 24, 52, 76, 255 });
                draw_filled_rrect(g->ren, 14, y + 8, 5, 26, 2, COL_CYAN);
            }
            draw_text(g, g->f_md, nav[i], 36, y + 10, active ? COL_TEXT : COL_MUTED, 0, 190);
        }
    } else {
        draw_text(g, g->f_sm, "RACCOURCIS CARTE SD", 20, 100, COL_MUTED, 0, 210);
        const char *sc_lbl[4] = { "Sauvegardes JKSV", "Checkpoint", "Dossier /switch", "Racine SD" };
        const char *sc_dir[4] = { "sdmc:/JKSV", "sdmc:/switch/Checkpoint/saves", "sdmc:/switch", "sdmc:/" };
        for (int i = 0; i < 4; i++) {
            int y = 130 + i * 50;
            bool cur = (strncmp(st->cur_dir, sc_dir[i], strlen(sc_dir[i])) == 0 && (i < 3 || strcmp(st->cur_dir, "sdmc:/") == 0));
            draw_card(g->ren, 16, y, SIDEBAR_W - 32, 42, 9,
                      cur ? (Col){ 24, 52, 76, 255 } : COL_CARD,
                      cur ? COL_CYAN : COL_BORDER, false, COL_CYAN);
            draw_text(g, g->f_md, sc_lbl[i], 30, y + 10, cur ? COL_TEXT : COL_MUTED, 0, 192);
        }
        draw_text(g, g->f_sm, "Bouton [Y] pour alterner", 20, 342, COL_MUTED, 0, 210);
    }

    draw_filled_rrect(g->ren, 16, SCREEN_H - FOOTER_H - 60, SIDEBAR_W - 32, 44, 10, (Col){ 66, 24, 42, 255 });
    draw_outline_rrect(g->ren, 16, SCREEN_H - FOOTER_H - 60, SIDEBAR_W - 32, 44, 10, COL_PINK);
    draw_text(g, g->f_sm, "♥  ko-fi.com/oOLuckyOo", SIDEBAR_W / 2, SCREEN_H - FOOTER_H - 47, COL_TEXT, 1, 212);
}

static void render_topbar(Gfx *g, const AppState *st) {
    SDL_Rect tb = { SIDEBAR_W, 0, SCREEN_W - SIDEBAR_W, TOPBAR_H };
    set_col(g->ren, COL_SIDEBAR);
    SDL_RenderFillRect(g->ren, &tb);
    set_col(g->ren, COL_BORDER);
    SDL_RenderDrawLine(g->ren, SIDEBAR_W, TOPBAR_H - 1, SCREEN_W, TOPBAR_H - 1);

    int x0 = SIDEBAR_W + 26;
    if (st->screen == SCREEN_BROWSER) {
        draw_text(g, g->f_lg, "Explorateur de carte SD — Sélectionnez ff13-##.dat", x0, 12, COL_TEXT, 0, 740);
        draw_text(g, g->f_sm, st->cur_dir, x0, 44, COL_CYAN, 0, 960);
    } else {
        const char *fname = strrchr(st->save->path, '/');
        fname = fname ? (fname + 1) : st->save->path;
        char title[128];
        snprintf(title, sizeof(title), "%s%.110s", st->dirty ? "●  " : "", fname);
        draw_text(g, g->f_lg, title, x0, 12, st->dirty ? COL_AMBER : COL_TEXT, 0, 560);
        draw_text(g, g->f_sm, st->save->summary[0] ? st->save->summary : st->save->path, x0, 44, COL_MUTED, 0, 680);

        const char *fmt = (st->save->format == PS_FMT_XBOX_SWITCH) ? "Switch / PC" :
                          (st->save->format == PS_FMT_PS3_PC ? "PS3 / PC" : "Brut");
        draw_card(g->ren, SCREEN_W - 294, 20, 120, 36, 9, COL_CARD, COL_CYAN, false, COL_CYAN);
        draw_text(g, g->f_sm, fmt, SCREEN_W - 234, 29, COL_CYAN, 1, 110);

        draw_filled_rrect(g->ren, SCREEN_W - 160, 20, 136, 36, 9, COL_GREEN);
        draw_text(g, g->f_sm, "[-] Sauver", SCREEN_W - 92, 29, COL_DARK_TXT, 1, 128);
    }
}

static void render_footer(Gfx *g, const AppState *st) {
    SDL_Rect ft = { 0, SCREEN_H - FOOTER_H, SCREEN_W, FOOTER_H };
    set_col(g->ren, COL_SIDEBAR);
    SDL_RenderFillRect(g->ren, &ft);
    set_col(g->ren, COL_BORDER);
    SDL_RenderDrawLine(g->ren, 0, SCREEN_H - FOOTER_H, SCREEN_W, SCREEN_H - FOOTER_H);

    if (st->screen == SCREEN_BROWSER) {
        draw_text(g, g->f_sm, "[A] Ouvrir     [B] Dossier parent     [Y] Raccourcis JKSV / Checkpoint     [+] Quitter",
                  24, SCREEN_H - 34, COL_MUTED, 0, SCREEN_W - 48);
    } else if (st->tab == TAB_ITEMS || st->tab == TAB_COMPS) {
        draw_text(g, g->f_sm, "[L/R] Onglets   [Y] Mode Inventaire / Ajouter   [A] Ajouter x99   [←/→] Qté   [X] Pack/Max   [-] Sauver   [+] Quitter",
                  24, SCREEN_H - 34, COL_MUTED, 0, SCREEN_W - 48);
    } else {
        draw_text(g, g->f_sm, "[L/R] Onglets    [←/→] Modifier    [ZL/ZR] Grand pas    [X] Max    [A] Valider    [-] Sauver    [B] Fichiers    [+] Quitter",
                  24, SCREEN_H - 34, COL_MUTED, 0, SCREEN_W - 48);
    }

    if (st->toast[0] && SDL_GetTicks() < st->toast_until) {
        int tw = 700, th = 44;
        int tx = SIDEBAR_W + (SCREEN_W - SIDEBAR_W - tw) / 2;
        int ty = SCREEN_H - FOOTER_H - th - 14;
        Col bg = st->toast_err ? (Col){ 88, 28, 36, 245 } : (Col){ 16, 72, 58, 245 };
        Col bd = st->toast_err ? COL_RED : COL_GREEN;
        draw_card(g->ren, tx, ty, tw, th, 11, bg, bd, false, bd);
        draw_text(g, g->f_md, st->toast, tx + tw / 2, ty + 11, COL_TEXT, 1, tw - 24);
    }
}

static void render_browser(Gfx *g, const AppState *st) {
    int x0 = SIDEBAR_W + 26, w = SCREEN_W - SIDEBAR_W - 52, y0 = TOPBAR_H + 18;
    if (st->entry_count == 0) {
        draw_card(g->ren, x0, y0, w, 120, 12, COL_CARD, COL_BORDER, false, COL_CYAN);
        draw_text(g, g->f_lg, "Dossier vide", x0 + w / 2, y0 + 44, COL_MUTED, 1, w - 40);
        return;
    }

    int end = st->browser_scroll + BROWSER_ROWS;
    if (end > st->entry_count) end = st->entry_count;
    for (int i = st->browser_scroll; i < end; i++) {
        const DirEntry *e = &st->entries[i];
        int y = y0 + (i - st->browser_scroll) * 50;
        bool sel = (i == st->browser_sel);
        bool is_save = (!e->is_dir && (e->size == PS_FULL_FILE_SIZE || e->size == PS_PAYLOAD_SIZE));

        draw_card(g->ren, x0, y, w, 44, 10, sel ? COL_CARD_SEL : COL_CARD, sel ? COL_CYAN : (is_save ? COL_GREEN : COL_BORDER), false, COL_CYAN);
        if (e->is_dir) {
            draw_filled_rrect(g->ren, x0 + 12, y + 9, 58, 26, 6, (Col){ 64, 48, 20, 255 });
            draw_text(g, g->f_sm, "DOSS", x0 + 41, y + 13, COL_AMBER, 1, 54);
            draw_text(g, g->f_md, e->name, x0 + 82, y + 11, COL_TEXT, 0, w - 110);
        } else {
            draw_filled_rrect(g->ren, x0 + 12, y + 9, 58, 26, 6, is_save ? (Col){ 16, 66, 52, 255 } : COL_INPUT);
            draw_text(g, g->f_sm, is_save ? "SAVE" : "FICH", x0 + 41, y + 13, is_save ? COL_GREEN : COL_MUTED, 1, 54);
            draw_text(g, g->f_md, e->name, x0 + 82, y + 11, is_save ? COL_GREEN : COL_TEXT, 0, w - 240);
            char sz[32];
            snprintf(sz, sizeof(sz), "%zu o", e->size);
            draw_text(g, g->f_sm, sz, x0 + w - 18, y + 13, is_save ? COL_GREEN : COL_MUTED, 2, 130);
        }
    }
}

static void render_general(Gfx *g, const AppState *st) {
    int x0 = SIDEBAR_W + 26, w = SCREEN_W - SIDEBAR_W - 52, y0 = TOPBAR_H + 18;
    int half = (w - 18) / 2;

    uint32_t gil = ps_get_gil(st->save);
    int cryst = ps_get_crystarium(st->save);
    uint32_t tp = ps_get_tp(st->save);
    char buf[64];

    bool s0 = (st->general_sel == 0);
    draw_card(g->ren, x0, y0, half, 120, 12, s0 ? COL_CARD_SEL : COL_CARD, s0 ? COL_CYAN : COL_BORDER, true, COL_AMBER);
    draw_text(g, g->f_sm, "GILS  (0 – 999 999 999)", x0 + 20, y0 + 16, COL_MUTED, 0, half - 40);
    snprintf(buf, sizeof(buf), "%u", gil);
    draw_text(g, g->f_xl, buf, x0 + 20, y0 + 44, COL_AMBER, 0, half - 40);
    draw_progress_bar(g->ren, x0 + 20, y0 + 90, half - 40, 12, (double)gil / 999999999.0, COL_AMBER);

    bool s1 = (st->general_sel == 1);
    int rx = x0 + half + 18;
    draw_card(g->ren, rx, y0, half, 120, 12, s1 ? COL_CARD_SEL : COL_CARD, s1 ? COL_CYAN : COL_BORDER, true, COL_CYAN);
    snprintf(buf, sizeof(buf), "NIVEAU DU CRISTARIUM  •  %d / 10", cryst);
    draw_text(g, g->f_sm, buf, rx + 20, y0 + 16, COL_MUTED, 0, half - 40);
    draw_segment_bar(g->ren, rx + 20, y0 + 54, half - 40, 36, 10, cryst, COL_CYAN);

    int y2 = y0 + 136;
    bool s2 = (st->general_sel == 2);
    draw_card(g->ren, x0, y2, w, 104, 12, s2 ? COL_CARD_SEL : COL_CARD, s2 ? COL_CYAN : COL_BORDER, true, COL_VIOLET);
    draw_text(g, g->f_sm, "POINTS TACTIQUES (PT)", x0 + 20, y2 + 14, COL_MUTED, 0, 340);
    snprintf(buf, sizeof(buf), "%u  (%.2f / 5,00)", tp, tp / 1000.0);
    draw_text(g, g->f_lg, buf, x0 + w - 20, y2 + 12, COL_VIOLET, 2, 300);
    draw_segment_bar(g->ren, x0 + 20, y2 + 52, w - 40, 32, 5, (int)(tp / 1000U), COL_VIOLET);

    int y3 = y2 + 122;
    draw_text(g, g->f_md, "Actions rapides (appuyez sur [A])", x0, y3, COL_TEXT, 0, 500);

    const char *qa[4] = {
        "MAX PC (CP) Tous",
        "Tous les objets (x99)",
        "Pack Catalyseurs & Réacteurs x99",
        "6 Armes en Ultime ★ (Niv. 100)"
    };
    Col qa_col[4] = { COL_BLUE, COL_GREEN, COL_VIOLET, COL_AMBER };
    for (int i = 0; i < 4; i++) {
        int col = i % 2;
        int row = i / 2;
        int qx = x0 + col * (half + 18);
        int qy = y3 + 30 + row * 64;
        bool sel = (st->general_sel == 3 + i);
        draw_card(g->ren, qx, qy, half, 54, 10, sel ? COL_CARD_SEL : COL_CARD, sel ? COL_CYAN : qa_col[i], false, qa_col[i]);
        draw_text(g, g->f_md, qa[i], qx + half / 2, qy + 16, sel ? COL_TEXT : qa_col[i], 1, half - 18);
    }

    int y7 = y3 + 168;
    bool s7 = (st->general_sel == 7);
    draw_card(g->ren, x0, y7, w, 54, 12, s7 ? COL_GREEN : (Col){ 18, 62, 50, 255 }, s7 ? COL_TEXT : COL_GREEN, false, COL_GREEN);
    draw_text(g, g->f_lg, "Enregistrer la sauvegarde (+ copie .bak & checksum)", x0 + w / 2, y7 + 14, s7 ? COL_DARK_TXT : COL_TEXT, 1, w - 32);
}

static void render_characters(Gfx *g, const AppState *st) {
    int x0 = SIDEBAR_W + 26, w = SCREEN_W - SIDEBAR_W - 52, y0 = TOPBAR_H + 18;
    int pill_w = (w - 50) / 6;
    for (int i = 0; i < PS_CHAR_COUNT; i++) {
        int px = x0 + i * (pill_w + 10);
        bool cur = (i == st->char_idx);
        draw_card(g->ren, px, y0, pill_w, 44, 10, cur ? CHAR_COLORS[i] : COL_CARD, cur ? COL_TEXT : COL_BORDER, false, CHAR_COLORS[i]);
        draw_text(g, g->f_md, PS_CHARS[i].name, px + pill_w / 2, y0 + 11, cur ? COL_DARK_TXT : COL_TEXT, 1, pill_w - 8);
    }

    PsCharStats cs;
    ps_get_char_stats(st->save, st->char_idx, &cs);
    Col ac = CHAR_COLORS[st->char_idx];

    int cy = y0 + 60;
    draw_card(g->ren, x0, cy, w, 470, 14, COL_CARD, COL_BORDER, true, ac);
    draw_text(g, g->f_xl, PS_CHARS[st->char_idx].name, x0 + 24, cy + 18, ac, 0, 320);
    draw_text(g, g->f_sm, "Ligne 1 : ←/→ changer de perso  •  [X] Valeur MAX", x0 + w - 24, cy + 26, COL_MUTED, 2, 540);

    const char *lbl[6] = { "Personnage actif", "PC (CP)", "PV de base", "Force de base", "Magie de base", "Segments ATB" };
    for (int i = 0; i < 6; i++) {
        int ry = cy + 72 + i * 62;
        bool sel = (i == st->char_field_sel);
        draw_card(g->ren, x0 + 20, ry, w - 40, 52, 10, sel ? COL_CARD_SEL : COL_SIDEBAR, sel ? ac : COL_BORDER, false, ac);
        draw_text(g, g->f_md, lbl[i], x0 + 38, ry + 14, sel ? COL_TEXT : COL_MUTED, 0, 250);

        char val[64];
        if (i == 0) {
            snprintf(val, sizeof(val), "<  %s  >", PS_CHARS[st->char_idx].name);
            draw_text(g, g->f_lg, val, x0 + w - 38, ry + 12, ac, 2, 300);
        } else if (i == 1) {
            draw_progress_bar(g->ren, x0 + 300, ry + 20, 400, 12, (double)cs.cp / 999999999.0, ac);
            snprintf(val, sizeof(val), "%u", cs.cp);
            draw_text(g, g->f_lg, val, x0 + w - 38, ry + 12, COL_TEXT, 2, 220);
        } else if (i == 2) {
            draw_progress_bar(g->ren, x0 + 300, ry + 20, 400, 12, (double)cs.hp / 30000.0, ac);
            snprintf(val, sizeof(val), "%u", cs.hp);
            draw_text(g, g->f_lg, val, x0 + w - 38, ry + 12, COL_TEXT, 2, 220);
        } else if (i == 3) {
            draw_progress_bar(g->ren, x0 + 300, ry + 20, 400, 12, (double)cs.str / 5000.0, ac);
            snprintf(val, sizeof(val), "%u", cs.str);
            draw_text(g, g->f_lg, val, x0 + w - 38, ry + 12, COL_TEXT, 2, 220);
        } else if (i == 4) {
            draw_progress_bar(g->ren, x0 + 300, ry + 20, 400, 12, (double)cs.mag / 5000.0, ac);
            snprintf(val, sizeof(val), "%u", cs.mag);
            draw_text(g, g->f_lg, val, x0 + w - 38, ry + 12, COL_TEXT, 2, 220);
        } else {
            draw_segment_bar(g->ren, x0 + 300, ry + 12, 470, 28, 6, cs.atb_segments, ac);
            snprintf(val, sizeof(val), "%d / 6", cs.atb_segments);
            draw_text(g, g->f_lg, val, x0 + w - 38, ry + 12, ac, 2, 120);
        }
    }
}

static void render_weapons(Gfx *g, const AppState *st) {
    int x0 = SIDEBAR_W + 26, w = SCREEN_W - SIDEBAR_W - 52, y0 = TOPBAR_H + 18;
    int pill_w = (w - 50) / 6;
    for (int i = 0; i < PS_CHAR_COUNT; i++) {
        int px = x0 + i * (pill_w + 10);
        bool cur = (i == st->wep_char_idx);
        draw_card(g->ren, px, y0, pill_w, 44, 10, cur ? CHAR_COLORS[i] : COL_CARD, cur ? COL_TEXT : COL_BORDER, false, CHAR_COLORS[i]);
        draw_text(g, g->f_md, PS_CHARS[i].name, px + pill_w / 2, y0 + 11, cur ? COL_DARK_TXT : COL_TEXT, 1, pill_w - 8);
    }

    PsEquippedWeapon winfo;
    bool has_wep = ps_get_equipped_weapon(st->save, st->wep_char_idx, &winfo);
    Col ac = CHAR_COLORS[st->wep_char_idx];

    int cy = y0 + 60;
    draw_card(g->ren, x0, cy, w, 466, 14, COL_CARD, COL_BORDER, true, ac);
    char head[128];
    snprintf(head, sizeof(head), "%s — %s", PS_CHARS[st->wep_char_idx].name, has_wep ? winfo.display_name : "(Aucune)");
    draw_text(g, g->f_xl, head, x0 + 24, cy + 18, ac, 0, 620);

    if (has_wep) {
        char tier_s[64];
        snprintf(tier_s, sizeof(tier_s), "%s  •  Niv. %d / %d",
                 winfo.tier == 3 ? "Palier 3 ★ Ultime" : (winfo.tier == 2 ? "Palier 2" : "Palier 1"),
                 winfo.level, winfo.max_level);
        draw_text(g, g->f_md, tier_s, x0 + w - 24, cy + 24, COL_AMBER, 2, 320);
    }

    const char *lbl[5] = {
        "Personnage (←/→)",
        "Changer d'arme (←/→ : 24 armes  •  [X] Ultime)",
        "Niveau de l'arme (1 – 100  •  [X] Niveau ★)",
        "EXP de l'arme (←/→ ±10k  •  ZL/ZR ±250k)",
        "[Action A] ★ Évoluer au palier supérieur (+ Niv. ★)"
    };

    for (int i = 0; i < 5; i++) {
        int ry = cy + 78 + i * 70;
        bool sel = (i == st->wep_field_sel);
        Col row_fill = (i == 4) ? (sel ? COL_VIOLET : (Col){ 44, 38, 78, 255 }) : (sel ? COL_CARD_SEL : COL_SIDEBAR);
        Col row_bd   = sel ? (i == 4 ? COL_TEXT : ac) : (i == 4 ? COL_VIOLET : COL_BORDER);
        draw_card(g->ren, x0 + 20, ry, w - 40, 56, 10, row_fill, row_bd, false, ac);

        if (i == 4) {
            draw_text(g, g->f_lg, lbl[i], x0 + w / 2, ry + 15, COL_TEXT, 1, w - 70);
        } else {
            draw_text(g, g->f_md, lbl[i], x0 + 36, ry + 16, sel ? COL_TEXT : COL_MUTED, 0, 460);
            char val[96];
            if (i == 0) {
                snprintf(val, sizeof(val), "<  %s  >", PS_CHARS[st->wep_char_idx].name);
                draw_text(g, g->f_lg, val, x0 + w - 36, ry + 14, ac, 2, 260);
            } else if (i == 1) {
                snprintf(val, sizeof(val), "<  %s  >", has_wep ? winfo.display_name : "—");
                draw_text(g, g->f_lg, val, x0 + w - 36, ry + 14, COL_CYAN, 2, 420);
            } else if (i == 2) {
                draw_progress_bar(g->ren, x0 + 520, ry + 22, 240, 12, has_wep ? (double)winfo.level / (double)winfo.max_level : 0.0, COL_AMBER);
                snprintf(val, sizeof(val), "Niv. %d / %d", has_wep ? winfo.level : 1, has_wep ? winfo.max_level : 100);
                draw_text(g, g->f_lg, val, x0 + w - 36, ry + 14, COL_AMBER, 2, 180);
            } else {
                snprintf(val, sizeof(val), "%u EXP", has_wep ? winfo.exp : 0U);
                draw_text(g, g->f_lg, val, x0 + w - 36, ry + 14, COL_TEXT, 2, 240);
            }
        }
    }
}

static void render_party(Gfx *g, const AppState *st) {
    int x0 = SIDEBAR_W + 26, w = SCREEN_W - SIDEBAR_W - 52, half = (w - 20) / 2, y0 = TOPBAR_H + 22;

    draw_card(g->ren, x0, y0, half, 412, 12, COL_CARD, COL_BORDER, true, COL_CYAN);
    draw_text(g, g->f_lg, "Équipe (6 emplacements)", x0 + 20, y0 + 18, COL_TEXT, 0, half - 40);
    for (int i = 0; i < 6; i++) {
        int ry = y0 + 62 + i * 54;
        bool sel = (st->party_sel == i);
        char lbl[32], val[48];
        snprintf(lbl, sizeof(lbl), "Empl. %d", i + 1);
        snprintf(val, sizeof(val), "<  %s  >", ps_party_id_name(ps_get_party_slot(st->save, i)));
        draw_card(g->ren, x0 + 18, ry, half - 36, 44, 9, sel ? COL_CARD_SEL : COL_SIDEBAR, sel ? COL_CYAN : COL_BORDER, false, COL_CYAN);
        draw_text(g, g->f_md, lbl, x0 + 34, ry + 11, COL_MUTED, 0, 120);
        draw_text(g, g->f_md, val, x0 + half - 34, ry + 11, sel ? COL_CYAN : COL_TEXT, 2, 240);
    }

    int rx = x0 + half + 20;
    draw_card(g->ren, rx, y0, half, 412, 12, COL_CARD, COL_BORDER, true, COL_VIOLET);
    draw_text(g, g->f_lg, "Combat actif & Leader", rx + 20, y0 + 18, COL_TEXT, 0, half - 40);
    for (int i = 0; i < 4; i++) {
        int ry = y0 + 68 + i * 74 + (i == 3 ? 18 : 0);
        bool sel = (st->party_sel == 6 + i);
        char lbl[32], val[48];
        int pid = (i < 3) ? ps_get_battle_slot(st->save, i) : ps_get_party_leader(st->save);
        if (i < 3) snprintf(lbl, sizeof(lbl), "Combat %d", i + 1);
        else       snprintf(lbl, sizeof(lbl), "★ Leader");
        snprintf(val, sizeof(val), "<  %s  >", ps_party_id_name(pid));
        draw_card(g->ren, rx + 18, ry, half - 36, 52, 9, sel ? COL_CARD_SEL : COL_SIDEBAR, sel ? COL_VIOLET : COL_BORDER, false, COL_VIOLET);
        draw_text(g, g->f_md, lbl, rx + 34, ry + 15, i == 3 ? COL_AMBER : COL_MUTED, 0, 150);
        draw_text(g, g->f_md, val, rx + half - 34, ry + 15, sel ? COL_VIOLET : COL_TEXT, 2, 240);
    }

    draw_card(g->ren, x0, y0 + 432, w, 64, 11, (Col){ 42, 34, 22, 255 }, COL_AMBER, false, COL_AMBER);
    draw_text(g, g->f_sm, "⚠ Conseil : évitez de modifier l'équipe pendant les chapitres imposés par le scénario.",
              x0 + 20, y0 + 454, (Col){ 253, 224, 71, 255 }, 0, w - 40);
}

static void render_inventory_tab(Gfx *g, const AppState *st, bool is_items) {
    int x0 = SIDEBAR_W + 26, w = SCREEN_W - SIDEBAR_W - 52, y0 = TOPBAR_H + 16;
    Col accent = is_items ? COL_GREEN : COL_VIOLET;
    bool add_mode = is_items ? st->item_add_mode : st->comp_add_mode;

    /* Mode toggle header pills */
    int half = (w - 16) / 2;
    draw_card(g->ren, x0, y0, half, 44, 10, !add_mode ? accent : COL_CARD, !add_mode ? COL_TEXT : COL_BORDER, false, accent);
    draw_text(g, g->f_md, is_items ? "Mes objets possédés" : "Mes matériaux possédés",
              x0 + half / 2, y0 + 11, !add_mode ? COL_DARK_TXT : COL_MUTED, 1, half - 16);

    draw_card(g->ren, x0 + half + 16, y0, half, 44, 10, add_mode ? accent : COL_CARD, add_mode ? COL_TEXT : COL_BORDER, false, accent);
    draw_text(g, g->f_md, is_items ? "+ Ajouter un objet [Y]" : "+ Ajouter un matériau / catalyseur [Y]",
              x0 + half + 16 + half / 2, y0 + 11, add_mode ? COL_DARK_TXT : COL_MUTED, 1, half - 16);

    int ly = y0 + 60;
    if (!add_mode) {
        const PsInvEntry *arr = is_items ? st->items : st->comps;
        int count = is_items ? st->item_count : st->comp_count;
        int sel = is_items ? st->item_sel : st->comp_sel;
        int scroll = is_items ? st->item_scroll : st->comp_scroll;

        if (count == 0) {
            draw_card(g->ren, x0, ly, w, 120, 12, COL_CARD, COL_BORDER, false, accent);
            draw_text(g, g->f_lg, "Aucun élément — appuyez sur [Y] pour en ajouter !", x0 + w / 2, ly + 44, COL_MUTED, 1, w - 40);
            return;
        }

        int end = scroll + INV_ROWS;
        if (end > count) end = count;
        for (int i = scroll; i < end; i++) {
            int y = ly + (i - scroll) * 58;
            bool is_sel = (i == sel);
            draw_card(g->ren, x0, y, w, 48, 10, is_sel ? COL_CARD_SEL : COL_CARD, is_sel ? accent : COL_BORDER, false, accent);
            char idx_s[16], qty[24];
            snprintf(idx_s, sizeof(idx_s), "#%02d", i + 1);
            snprintf(qty, sizeof(qty), "x%2u", arr[i].quantity);
            draw_text(g, g->f_sm, idx_s, x0 + 18, y + 15, COL_MUTED, 0, 52);
            draw_text(g, g->f_md, arr[i].display_name, x0 + 74, y + 13, COL_TEXT, 0, 480);
            draw_progress_bar(g->ren, x0 + 580, y + 18, 260, 12, (double)arr[i].quantity / 99.0, accent);
            draw_text(g, g->f_lg, qty, x0 + w - 22, y + 11, is_sel ? accent : COL_TEXT, 2, 90);
        }
    } else {
        const PsCatalogItem *cat = is_items ? PS_BATTLE_ITEMS : PS_COMPONENTS_CATALOG;
        int count = is_items ? PS_BATTLE_ITEMS_COUNT : PS_COMPONENTS_CATALOG_COUNT;
        int sel = is_items ? st->item_cat_sel : st->comp_cat_sel;
        int scroll = is_items ? st->item_cat_scroll : st->comp_cat_scroll;

        int end = scroll + INV_ROWS;
        if (end > count) end = count;
        for (int i = scroll; i < end; i++) {
            int y = ly + (i - scroll) * 58;
            bool is_sel = (i == sel);
            draw_card(g->ren, x0, y, w, 48, 10, is_sel ? COL_CARD_SEL : COL_CARD, is_sel ? accent : COL_BORDER, false, accent);
            draw_filled_rrect(g->ren, x0 + 14, y + 10, 134, 28, 7, COL_INPUT);
            draw_text(g, g->f_sm, cat[i].category, x0 + 81, y + 14, accent, 1, 126);
            draw_text(g, g->f_md, cat[i].name_fr, x0 + 164, y + 13, COL_TEXT, 0, 560);
            draw_text(g, g->f_sm, "[A] Ajouter x99", x0 + w - 20, y + 15, is_sel ? accent : COL_MUTED, 2, 160);
        }
    }
}

static void render_about(Gfx *g) {
    int x0 = SIDEBAR_W + 26, w = SCREEN_W - SIDEBAR_W - 52, y0 = TOPBAR_H + 22;

    draw_card(g->ren, x0, y0, w, 210, 14, COL_CARD, COL_BORDER, true, COL_CYAN);
    draw_text(g, g->f_xl, "PulseSave v" APP_VERSION "  —  Homebrew Nintendo Switch", x0 + 26, y0 + 22, COL_TEXT, 0, w - 52);
    draw_text(g, g->f_md, "Auteur : oOLuckyOo  •  Licence MIT (100 % gratuit & open-source)", x0 + 26, y0 + 66, COL_CYAN, 0, w - 52);
    draw_text(g, g->f_md, "Édition complète en français : stats, changement/évolution d'armes, ajout d'objets et catalyseurs.", x0 + 26, y0 + 106, COL_MUTED, 0, w - 52);
    draw_text(g, g->f_md, "GitHub : https://github.com/Lucky070118/PulseSave", x0 + 26, y0 + 148, COL_TEXT, 0, w - 52);

    draw_card(g->ren, x0, y0 + 230, w, 132, 14, COL_CARD, COL_PINK, true, COL_PINK);
    draw_text(g, g->f_lg, "♥  Soutenir le développement (100 % volontaire)", x0 + 26, y0 + 250, COL_PINK, 0, w - 52);
    draw_text(g, g->f_md, "Ko-fi : https://ko-fi.com/oOLuckyOo", x0 + 26, y0 + 292, COL_TEXT, 0, w - 52);
    draw_text(g, g->f_sm, "Toutes les fonctionnalités sont gratuites et sans restriction.", x0 + 26, y0 + 326, COL_MUTED, 0, w - 52);

    draw_card(g->ren, x0, y0 + 382, w, 120, 14, COL_CARD, COL_BORDER, false, COL_BORDER);
    draw_text(g, g->f_sm, "Mentions légales :", x0 + 26, y0 + 400, COL_AMBER, 0, w - 52);
    draw_text(g, g->f_sm, "Outil communautaire non officiel et gratuit, non affilié à Square Enix ni à Nintendo.", x0 + 26, y0 + 428, COL_MUTED, 0, w - 52);
    draw_text(g, g->f_sm, "Aucun fichier du jeu ni clé console inclus. Crédits format : Jappi88, Shademp, Bucanero.", x0 + 26, y0 + 454, COL_MUTED, 0, w - 52);
}

static void render_frame(Gfx *g, const AppState *st) {
    set_col(g->ren, COL_BG);
    SDL_RenderClear(g->ren);

    render_sidebar(g, st);
    render_topbar(g, st);

    if (st->screen == SCREEN_BROWSER) {
        render_browser(g, st);
    } else {
        switch (st->tab) {
            case TAB_GENERAL: render_general(g, st); break;
            case TAB_CHARS:   render_characters(g, st); break;
            case TAB_WEAPONS: render_weapons(g, st); break;
            case TAB_PARTY:   render_party(g, st); break;
            case TAB_ITEMS:   render_inventory_tab(g, st, true); break;
            case TAB_COMPS:   render_inventory_tab(g, st, false); break;
            case TAB_ABOUT:   render_about(g); break;
            default: break;
        }
    }

    render_footer(g, st);
    SDL_RenderPresent(g->ren);
}

/* ============================================================================
 * ENTRÉES MANETTE & ÉCRAN TACTILE
 * ============================================================================ */
static void open_selected_browser_entry(AppState *st) {
    if (st->entry_count <= 0) return;
    const DirEntry *e = &st->entries[st->browser_sel];
    char full[780];
    size_t dlen = strlen(st->cur_dir);
    if (dlen > 0 && st->cur_dir[dlen - 1] == '/')
        snprintf(full, sizeof(full), "%s%s", st->cur_dir, e->name);
    else
        snprintf(full, sizeof(full), "%s/%s", st->cur_dir, e->name);

    if (e->is_dir) {
        browser_load_dir(st, full);
    } else {
        char err[160] = {0};
        if (ps_save_load(st->save, full, err, sizeof(err))) {
            refresh_inventories(st);
            st->screen = SCREEN_EDITOR;
            st->tab = TAB_GENERAL;
            st->dirty = false;
            show_toast(st, e->name, false);
        } else {
            show_toast(st, err, true);
        }
    }
}

static void handle_browser_input(AppState *st, u64 kDown) {
    if (kDown & HidNpadButton_AnyUp) {
        if (st->browser_sel > 0) st->browser_sel--;
        adjust_scroll(st->browser_sel, &st->browser_scroll, BROWSER_ROWS);
    }
    if (kDown & HidNpadButton_AnyDown) {
        if (st->browser_sel + 1 < st->entry_count) st->browser_sel++;
        adjust_scroll(st->browser_sel, &st->browser_scroll, BROWSER_ROWS);
    }
    if (kDown & HidNpadButton_B) browser_go_up(st);
    if (kDown & HidNpadButton_Y) browser_cycle_shortcut(st);
    if (kDown & HidNpadButton_A) open_selected_browser_entry(st);
}

static void handle_editor_input(AppState *st, u64 kDown) {
    if (kDown & HidNpadButton_L)     { st->tab = (EditorTab)(((int)st->tab - 1 + TAB_COUNT) % TAB_COUNT); return; }
    if (kDown & HidNpadButton_R)     { st->tab = (EditorTab)(((int)st->tab + 1) % TAB_COUNT); return; }
    if (kDown & HidNpadButton_Minus) { do_save_file(st); return; }
    if (kDown & HidNpadButton_B)     { st->screen = SCREEN_BROWSER; return; }

    int dir = 0, big = 0;
    if (kDown & HidNpadButton_AnyLeft)  dir = -1;
    if (kDown & HidNpadButton_AnyRight) dir =  1;
    if (kDown & HidNpadButton_ZL)       big = -1;
    if (kDown & HidNpadButton_ZR)       big =  1;
    bool press_a = (kDown & HidNpadButton_A) != 0;
    bool press_x = (kDown & HidNpadButton_X) != 0;
    bool press_y = (kDown & HidNpadButton_Y) != 0;

    if (st->tab == TAB_GENERAL) {
        if (kDown & HidNpadButton_AnyUp)   st->general_sel = (st->general_sel + 7) % 8;
        if (kDown & HidNpadButton_AnyDown) st->general_sel = (st->general_sel + 1) % 8;

        if (st->general_sel == 0) {
            uint32_t g = ps_get_gil(st->save);
            if (dir) { adjust_u32(&g, (int64_t)dir * 10000, 0, 999999999U); ps_set_gil(st->save, g); st->dirty = true; }
            if (big) { adjust_u32(&g, (int64_t)big * 1000000, 0, 999999999U); ps_set_gil(st->save, g); st->dirty = true; }
            if (press_x) { ps_set_gil(st->save, 999999999U); st->dirty = true; }
        } else if (st->general_sel == 1) {
            int c = ps_get_crystarium(st->save);
            if (dir || big) { ps_set_crystarium(st->save, c + dir + big); st->dirty = true; }
            if (press_x) { ps_set_crystarium(st->save, 10); st->dirty = true; }
        } else if (st->general_sel == 2) {
            uint32_t t = ps_get_tp(st->save);
            if (dir) { adjust_u32(&t, (int64_t)dir * 100, 0, 5000U); ps_set_tp(st->save, t); st->dirty = true; }
            if (big) { adjust_u32(&t, (int64_t)big * 1000, 0, 5000U); ps_set_tp(st->save, t); st->dirty = true; }
            if (press_x) { ps_set_tp(st->save, 5000U); st->dirty = true; }
        } else if (st->general_sel == 3 && press_a) {
            for (int i = 0; i < PS_CHAR_COUNT; i++) {
                PsCharStats cs; ps_get_char_stats(st->save, i, &cs); cs.cp = 999999999U; ps_set_char_stats(st->save, i, &cs);
            }
            st->dirty = true;
            show_toast(st, "PC (CP) mis au MAX pour les 6 personnages !", false);
        } else if (st->general_sel == 4 && press_a) {
            for (int i = 0; i < PS_BATTLE_ITEMS_COUNT; i++)
                ps_add_or_update_inv(st->save, PS_OFF_ITEMS, PS_MAX_ITEMS, PS_BATTLE_ITEMS[i].id, 99);
            refresh_inventories(st); st->dirty = true;
            show_toast(st, "Les 14 objets de combat ont été ajoutés à x99 !", false);
        } else if (st->general_sel == 5 && press_a) {
            for (int i = 0; i < PS_UPGRADE_PACK_COUNT; i++)
                ps_add_or_update_inv(st->save, PS_OFF_COMPONENTS, PS_MAX_COMPONENTS, PS_UPGRADE_PACK_IDS[i], 99);
            refresh_inventories(st); st->dirty = true;
            show_toast(st, "Pack Catalyseurs (Trapézoèdre...) + Réacteurs ajouté x99 !", false);
        } else if (st->general_sel == 6 && press_a) {
            for (int i = 0; i < PS_CHAR_COUNT; i++) {
                PsEquippedWeapon w;
                const PsWeaponDef *def = NULL;
                if (ps_get_equipped_weapon(st->save, i, &w)) def = ps_find_weapon_by_id(w.weapon_id);
                if (!def) def = &ps_get_char_weapons(i)[0];
                while (def->tier < 3) def = ps_evolve_weapon_def(def);
                ps_set_equipped_weapon(st->save, i, def->id, 100, 0);
            }
            st->dirty = true;
            show_toast(st, "Les 6 armes équipées sont passées en Ultime ★ Niv. 100 !", false);
        } else if (st->general_sel == 7 && press_a) {
            do_save_file(st);
        }
    } else if (st->tab == TAB_CHARS) {
        if (kDown & HidNpadButton_AnyUp)   st->char_field_sel = (st->char_field_sel + 5) % 6;
        if (kDown & HidNpadButton_AnyDown) st->char_field_sel = (st->char_field_sel + 1) % 6;

        if (st->char_field_sel == 0) {
            if (dir || big) st->char_idx = (st->char_idx + dir + big + PS_CHAR_COUNT) % PS_CHAR_COUNT;
        } else {
            PsCharStats cs;
            ps_get_char_stats(st->save, st->char_idx, &cs);
            bool changed = false;
            if (st->char_field_sel == 1) {
                if (dir) { adjust_u32(&cs.cp, (int64_t)dir * 10000, 0, 999999999U); changed = true; }
                if (big) { adjust_u32(&cs.cp, (int64_t)big * 1000000, 0, 999999999U); changed = true; }
                if (press_x) { cs.cp = 999999999U; changed = true; }
            } else if (st->char_field_sel == 2) {
                if (dir) { adjust_u32(&cs.hp, (int64_t)dir * 100, 1, 999999U); changed = true; }
                if (big) { adjust_u32(&cs.hp, (int64_t)big * 5000, 1, 999999U); changed = true; }
                if (press_x) { cs.hp = 99999U; changed = true; }
            } else if (st->char_field_sel == 3) {
                if (dir) { adjust_u32(&cs.str, (int64_t)dir * 10, 1, 99999U); changed = true; }
                if (big) { adjust_u32(&cs.str, (int64_t)big * 500, 1, 99999U); changed = true; }
                if (press_x) { cs.str = 9999U; changed = true; }
            } else if (st->char_field_sel == 4) {
                if (dir) { adjust_u32(&cs.mag, (int64_t)dir * 10, 1, 99999U); changed = true; }
                if (big) { adjust_u32(&cs.mag, (int64_t)big * 500, 1, 99999U); changed = true; }
                if (press_x) { cs.mag = 9999U; changed = true; }
            } else if (st->char_field_sel == 5) {
                if (dir || big) { cs.atb_segments += (dir + big); changed = true; }
                if (press_x) { cs.atb_segments = 6; changed = true; }
            }
            if (changed) { ps_set_char_stats(st->save, st->char_idx, &cs); st->dirty = true; }
        }
    } else if (st->tab == TAB_WEAPONS) {
        if (kDown & HidNpadButton_AnyUp)   st->wep_field_sel = (st->wep_field_sel + 4) % 5;
        if (kDown & HidNpadButton_AnyDown) st->wep_field_sel = (st->wep_field_sel + 1) % 5;

        if (st->wep_field_sel == 0) {
            if (dir || big) st->wep_char_idx = (st->wep_char_idx + dir + big + PS_CHAR_COUNT) % PS_CHAR_COUNT;
        } else {
            PsEquippedWeapon w;
            const PsWeaponDef *char_weps = ps_get_char_weapons(st->wep_char_idx);
            int cur_idx = 0;
            int cur_lvl = 1;
            uint32_t cur_exp = 0;
            if (ps_get_equipped_weapon(st->save, st->wep_char_idx, &w)) {
                cur_lvl = w.level;
                cur_exp = w.exp;
                for (int i = 0; i < PS_WEAPONS_PER_CHAR; i++) {
                    if (strcmp(char_weps[i].id, w.weapon_id) == 0) { cur_idx = i; break; }
                }
            }

            if (st->wep_field_sel == 1) {
                if (dir || big) {
                    int step = dir ? dir : (big * 4);
                    cur_idx = (cur_idx + step + PS_WEAPONS_PER_CHAR * 4) % PS_WEAPONS_PER_CHAR;
                    ps_set_equipped_weapon(st->save, st->wep_char_idx, char_weps[cur_idx].id, cur_lvl, cur_exp);
                    st->dirty = true;
                } else if (press_x) {
                    const PsWeaponDef *ult = &char_weps[cur_idx];
                    while (ult->tier < 3) ult = ps_evolve_weapon_def(ult);
                    ps_set_equipped_weapon(st->save, st->wep_char_idx, ult->id, 100, 0);
                    st->dirty = true;
                    show_toast(st, ult->name_fr, false);
                }
            } else if (st->wep_field_sel == 2) {
                int max_l = char_weps[cur_idx].max_level;
                int next_l = cur_lvl + dir + big * 10;
                if (press_x) next_l = max_l;
                if (next_l < 1) next_l = 1;
                if (next_l > 100) next_l = 100;
                if (next_l != cur_lvl) {
                    ps_set_equipped_weapon(st->save, st->wep_char_idx, char_weps[cur_idx].id, next_l, cur_exp);
                    st->dirty = true;
                }
            } else if (st->wep_field_sel == 3) {
                uint32_t next_e = cur_exp;
                if (dir) adjust_u32(&next_e, (int64_t)dir * 10000, 0, 9999999U);
                if (big) adjust_u32(&next_e, (int64_t)big * 250000, 0, 9999999U);
                if (press_x) next_e = 999999U;
                if (next_e != cur_exp) {
                    ps_set_equipped_weapon(st->save, st->wep_char_idx, char_weps[cur_idx].id, cur_lvl, next_e);
                    st->dirty = true;
                }
            } else if (st->wep_field_sel == 4 && press_a) {
                const PsWeaponDef *ev = ps_evolve_weapon_def(&char_weps[cur_idx]);
                ps_set_equipped_weapon(st->save, st->wep_char_idx, ev->id, ev->max_level, 0);
                st->dirty = true;
                char msg[128];
                snprintf(msg, sizeof(msg), "★ Arme évoluée : %s (Niv. %d) !", ev->name_fr, ev->max_level);
                show_toast(st, msg, false);
            }
        }
    } else if (st->tab == TAB_PARTY) {
        if (kDown & HidNpadButton_AnyUp)   st->party_sel = (st->party_sel + 9) % 10;
        if (kDown & HidNpadButton_AnyDown) st->party_sel = (st->party_sel + 1) % 10;
        if (dir || big) {
            int step = dir ? dir : big;
            if (st->party_sel < 6)
                ps_set_party_slot(st->save, st->party_sel, ps_next_party_id(ps_get_party_slot(st->save, st->party_sel), step));
            else if (st->party_sel < 9)
                ps_set_battle_slot(st->save, st->party_sel - 6, ps_next_party_id(ps_get_battle_slot(st->save, st->party_sel - 6), step));
            else
                ps_set_party_leader(st->save, ps_next_party_id(ps_get_party_leader(st->save), step));
            ps_recalc_party_sizes(st->save);
            st->dirty = true;
        }
    } else if (st->tab == TAB_ITEMS) {
        if (press_y) { st->item_add_mode = !st->item_add_mode; return; }
        if (!st->item_add_mode) {
            if (st->item_count > 0) {
                if (kDown & HidNpadButton_AnyUp && st->item_sel > 0) st->item_sel--;
                if (kDown & HidNpadButton_AnyDown && st->item_sel + 1 < st->item_count) st->item_sel++;
                adjust_scroll(st->item_sel, &st->item_scroll, INV_ROWS);
                uint32_t q = st->items[st->item_sel].quantity;
                if (dir) { adjust_u32(&q, dir, 1, 99); ps_write_inv_qty(st->save, &st->items[st->item_sel], q); st->dirty = true; }
                if (big) { adjust_u32(&q, big * 10, 1, 99); ps_write_inv_qty(st->save, &st->items[st->item_sel], q); st->dirty = true; }
                if (press_x) { ps_write_inv_qty(st->save, &st->items[st->item_sel], 99); st->dirty = true; }
            }
        } else {
            if (kDown & HidNpadButton_AnyUp && st->item_cat_sel > 0) st->item_cat_sel--;
            if (kDown & HidNpadButton_AnyDown && st->item_cat_sel + 1 < PS_BATTLE_ITEMS_COUNT) st->item_cat_sel++;
            adjust_scroll(st->item_cat_sel, &st->item_cat_scroll, INV_ROWS);
            if (press_a) {
                const PsCatalogItem *c = &PS_BATTLE_ITEMS[st->item_cat_sel];
                if (ps_add_or_update_inv(st->save, PS_OFF_ITEMS, PS_MAX_ITEMS, c->id, 99)) {
                    refresh_inventories(st); st->dirty = true;
                    char msg[128]; snprintf(msg, sizeof(msg), "+ %s (x99) ajouté !", c->name_fr);
                    show_toast(st, msg, false);
                } else show_toast(st, "Inventaire d'objets plein (50 emplacements).", true);
            } else if (press_x) {
                for (int i = 0; i < PS_BATTLE_ITEMS_COUNT; i++)
                    ps_add_or_update_inv(st->save, PS_OFF_ITEMS, PS_MAX_ITEMS, PS_BATTLE_ITEMS[i].id, 99);
                refresh_inventories(st); st->dirty = true;
                show_toast(st, "Les 14 objets de combat ont été ajoutés à x99 !", false);
            }
        }
    } else if (st->tab == TAB_COMPS) {
        if (press_y) { st->comp_add_mode = !st->comp_add_mode; return; }
        if (!st->comp_add_mode) {
            if (st->comp_count > 0) {
                if (kDown & HidNpadButton_AnyUp && st->comp_sel > 0) st->comp_sel--;
                if (kDown & HidNpadButton_AnyDown && st->comp_sel + 1 < st->comp_count) st->comp_sel++;
                adjust_scroll(st->comp_sel, &st->comp_scroll, INV_ROWS);
                uint32_t q = st->comps[st->comp_sel].quantity;
                if (dir) { adjust_u32(&q, dir, 1, 99); ps_write_inv_qty(st->save, &st->comps[st->comp_sel], q); st->dirty = true; }
                if (big) { adjust_u32(&q, big * 10, 1, 99); ps_write_inv_qty(st->save, &st->comps[st->comp_sel], q); st->dirty = true; }
                if (press_x) { ps_write_inv_qty(st->save, &st->comps[st->comp_sel], 99); st->dirty = true; }
            }
        } else {
            if (kDown & HidNpadButton_AnyUp && st->comp_cat_sel > 0) st->comp_cat_sel--;
            if (kDown & HidNpadButton_AnyDown && st->comp_cat_sel + 1 < PS_COMPONENTS_CATALOG_COUNT) st->comp_cat_sel++;
            adjust_scroll(st->comp_cat_sel, &st->comp_cat_scroll, INV_ROWS);
            if (press_a) {
                const PsCatalogItem *c = &PS_COMPONENTS_CATALOG[st->comp_cat_sel];
                if (ps_add_or_update_inv(st->save, PS_OFF_COMPONENTS, PS_MAX_COMPONENTS, c->id, 99)) {
                    refresh_inventories(st); st->dirty = true;
                    char msg[128]; snprintf(msg, sizeof(msg), "+ %s (x99) ajouté !", c->name_fr);
                    show_toast(st, msg, false);
                } else show_toast(st, "Inventaire de matériaux plein (200 emplacements).", true);
            } else if (press_x) {
                for (int i = 0; i < PS_UPGRADE_PACK_COUNT; i++)
                    ps_add_or_update_inv(st->save, PS_OFF_COMPONENTS, PS_MAX_COMPONENTS, PS_UPGRADE_PACK_IDS[i], 99);
                refresh_inventories(st); st->dirty = true;
                show_toast(st, "Pack Catalyseurs + Réacteurs ajouté à x99 !", false);
            }
        }
    }
}

static void handle_touch(AppState *st, int tx, int ty) {
    if (st->screen == SCREEN_BROWSER) {
        if (tx >= 16 && tx <= SIDEBAR_W - 16 && ty >= 130 && ty < 330) {
            static const char *SC[4] = { "sdmc:/JKSV", "sdmc:/switch/Checkpoint/saves", "sdmc:/switch", "sdmc:/" };
            int idx = (ty - 130) / 50;
            if (idx >= 0 && idx < 4 && dir_exists(SC[idx])) { browser_load_dir(st, SC[idx]); return; }
        }
        int x0 = SIDEBAR_W + 26, y0 = TOPBAR_H + 18;
        if (tx >= x0 && tx <= SCREEN_W - 26 && ty >= y0) {
            int row = (ty - y0) / 50;
            int idx = st->browser_scroll + row;
            if (row >= 0 && row < BROWSER_ROWS && idx < st->entry_count) {
                if (st->browser_sel == idx) open_selected_browser_entry(st);
                else st->browser_sel = idx;
            }
        }
    } else {
        if (tx >= SCREEN_W - 160 && tx <= SCREEN_W - 24 && ty >= 20 && ty <= 56) { do_save_file(st); return; }
        if (tx >= 14 && tx <= SIDEBAR_W - 14 && ty >= 92 && ty < 92 + TAB_COUNT * 50) {
            int idx = (ty - 92) / 50;
            if (idx >= 0 && idx < TAB_COUNT) st->tab = (EditorTab)idx;
            return;
        }
        if ((st->tab == TAB_CHARS || st->tab == TAB_WEAPONS) && ty >= TOPBAR_H + 18 && ty <= TOPBAR_H + 62 && tx >= SIDEBAR_W + 26) {
            int w = SCREEN_W - SIDEBAR_W - 52;
            int pill_w = (w - 50) / 6;
            int idx = (tx - (SIDEBAR_W + 26)) / (pill_w + 10);
            if (idx >= 0 && idx < PS_CHAR_COUNT) {
                if (st->tab == TAB_CHARS) st->char_idx = idx;
                else st->wep_char_idx = idx;
            }
        }
        if ((st->tab == TAB_ITEMS || st->tab == TAB_COMPS) && ty >= TOPBAR_H + 16 && ty <= TOPBAR_H + 60 && tx >= SIDEBAR_W + 26) {
            int mid = SIDEBAR_W + 26 + (SCREEN_W - SIDEBAR_W - 52) / 2;
            bool want_add = (tx >= mid);
            if (st->tab == TAB_ITEMS) st->item_add_mode = want_add;
            else st->comp_add_mode = want_add;
        }
    }
}

int main(int argc, char *argv[]) {
    (void)argc; (void)argv;

    plInitialize(PlServiceType_User);
    if (SDL_Init(SDL_INIT_VIDEO) < 0) { plExit(); return 1; }
    if (TTF_Init() < 0) { SDL_Quit(); plExit(); return 1; }

    Gfx gfx;
    memset(&gfx, 0, sizeof(gfx));
    gfx.win = SDL_CreateWindow("PulseSave", 0, 0, SCREEN_W, SCREEN_H, 0);
    gfx.ren = SDL_CreateRenderer(gfx.win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    SDL_SetRenderDrawBlendMode(gfx.ren, SDL_BLENDMODE_BLEND);

    PlFontData font_data;
    if (R_SUCCEEDED(plGetSharedFontByType(&font_data, PlSharedFontType_Standard))) {
        gfx.f_xl = TTF_OpenFontRW(SDL_RWFromConstMem(font_data.address, (int)font_data.size), 1, 25);
        gfx.f_lg = TTF_OpenFontRW(SDL_RWFromConstMem(font_data.address, (int)font_data.size), 1, 20);
        gfx.f_md = TTF_OpenFontRW(SDL_RWFromConstMem(font_data.address, (int)font_data.size), 1, 17);
        gfx.f_sm = TTF_OpenFontRW(SDL_RWFromConstMem(font_data.address, (int)font_data.size), 1, 14);
    }

    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);

    AppState *st = (AppState *)calloc(1, sizeof(AppState));
    st->save = (PsSaveFile *)calloc(1, sizeof(PsSaveFile));
    st->screen = SCREEN_BROWSER;
    st->auto_backup = true;
    st->shortcut_idx = 3;

    if (dir_exists("sdmc:/JKSV")) browser_load_dir(st, "sdmc:/JKSV");
    else if (dir_exists("sdmc:/switch/Checkpoint/saves")) browser_load_dir(st, "sdmc:/switch/Checkpoint/saves");
    else browser_load_dir(st, "sdmc:/");

    const u64 REPEAT_MASK = HidNpadButton_AnyUp | HidNpadButton_AnyDown | HidNpadButton_AnyLeft | HidNpadButton_AnyRight | HidNpadButton_ZL | HidNpadButton_ZR;

    while (appletMainLoop()) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) goto cleanup;
            if (ev.type == SDL_FINGERDOWN) {
                handle_touch(st, (int)(ev.tfinger.x * SCREEN_W), (int)(ev.tfinger.y * SCREEN_H));
            }
        }

        padUpdate(&pad);
        u64 kDown = padGetButtonsDown(&pad);
        u64 kHeld = padGetButtons(&pad);
        if (kDown & HidNpadButton_Plus) break;

        u64 effective = kDown;
        uint32_t now = SDL_GetTicks();
        u64 held_rep = kHeld & REPEAT_MASK;
        if (kDown & REPEAT_MASK) {
            st->hold_btn = kDown & REPEAT_MASK;
            st->hold_next_ms = now + 340;
        } else if (held_rep && (held_rep & st->hold_btn)) {
            if (now >= st->hold_next_ms) {
                effective |= st->hold_btn;
                st->hold_next_ms = now + 75;
            }
        } else {
            st->hold_btn = 0;
        }

        if (effective != 0) {
            if (st->screen == SCREEN_BROWSER) handle_browser_input(st, effective);
            else handle_editor_input(st, effective);
        }

        render_frame(&gfx, st);
    }

cleanup:
    free(st->save);
    free(st);
    if (gfx.f_xl) TTF_CloseFont(gfx.f_xl);
    if (gfx.f_lg) TTF_CloseFont(gfx.f_lg);
    if (gfx.f_md) TTF_CloseFont(gfx.f_md);
    if (gfx.f_sm) TTF_CloseFont(gfx.f_sm);
    if (gfx.ren)  SDL_DestroyRenderer(gfx.ren);
    if (gfx.win)  SDL_DestroyWindow(gfx.win);
    TTF_Quit();
    SDL_Quit();
    plExit();
    return 0;
}
