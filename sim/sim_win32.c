/* Aperçu PC de Nova : implémente les fonctions EADK utilisées par main.c avec Windows GDI.
   Écran 320x240 affiché en x2 (x3 sur un grand écran). Les pixels vont dans une image mémoire (DIB) :
   rapide, et fidèle à la calculatrice (RGB565). Texte : les polices NumWorks si output/simfont.h existe
   (python3 tools/simfont.py output/simfont.h), sinon Consolas sur la même grille. Touches : flèches, Entrée = OK, Maj+Entrée = EXE, Échap = Retour,
   Retour arrière = effacer, Suppr = vider, Tab = boîte à outils, chiffres . - / a-f. F12 = capture PNG dans output/captures.
   Variable REVIA_KEYS="down,ok,shot,..." : rejoue des touches sans fenêtre (captures auto). */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <eadk.h>
#if defined(__has_include)
#if __has_include("simfont.h")
#include "simfont.h"
#define HAVE_SIMFONT 1
#endif
#endif

#define W 320
#define H 240
static int SCALE = 2;

static HDC mem;
static HBITMAP bmp;
static unsigned int *fb; /* 0x00RRGGBB, W x H, ligne 0 en haut */
static HWND win;
static HFONT fonts[2];
static int shot_n;
static char *script, *script_pos;

#ifndef HAVE_SIMFONT
static COLORREF cref(eadk_color_t c) {
  int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
  return RGB(r * 255 / 31, g * 255 / 63, b * 255 / 31);
}
#endif

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l);

static void init(void) {
  if (mem) return;
  SetProcessDPIAware(); /* sinon Windows agrandit la fenêtre en flou */
  HDC screen = GetDC(NULL);
  mem = CreateCompatibleDC(screen);
  BITMAPINFO bi;
  memset(&bi, 0, sizeof bi);
  bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bi.bmiHeader.biWidth = W;
  bi.bmiHeader.biHeight = -H; /* ligne 0 en haut */
  bi.bmiHeader.biPlanes = 1;
  bi.bmiHeader.biBitCount = 32;
  bi.bmiHeader.biCompression = BI_RGB;
  bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, (void **)&fb, NULL, 0);
  if (GetSystemMetrics(SM_CYSCREEN) >= 1000) SCALE = 3;
  ReleaseDC(NULL, screen);
  SelectObject(mem, bmp);
  /* Grille fixe 7x14 / 10x18 comme les polices NumWorks */
  fonts[0] = CreateFontW(14, 7, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, FIXED_PITCH, L"Consolas");
  fonts[1] = CreateFontW(18, 10, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, FIXED_PITCH, L"Consolas");
  script = getenv("REVIA_KEYS");
  if (script) { script = _strdup(script); script_pos = script; return; }
  WNDCLASSW wc = {0};
  wc.lpfnWndProc = proc;
  wc.hInstance = GetModuleHandle(NULL);
  wc.lpszClassName = L"revia";
  wc.hCursor = LoadCursor(NULL, IDC_ARROW);
  RegisterClassW(&wc);
  RECT r = {0, 0, W * SCALE, H * SCALE};
  AdjustWindowRect(&r, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);
  win = CreateWindowW(L"revia", L"Nova - aperçu  (Entrée = OK, Maj+Entrée = EXE, Échap = Retour, Tab = Toolbox, F12 = capture)",
                      WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                      r.right - r.left, r.bottom - r.top, NULL, NULL, wc.hInstance, NULL);
}

static unsigned int rgb32(eadk_color_t c) {
  int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
  return (unsigned)(r * 255 / 31) << 16 | (unsigned)(g * 255 / 63) << 8 | (unsigned)(b * 255 / 31);
}
static void put(int x, int y, unsigned int c) { if (x >= 0 && x < W && y >= 0 && y < H) fb[y * W + x] = c; }

void eadk_display_push_rect_uniform(eadk_rect_t r, eadk_color_t c) {
  init();
  GdiFlush();
  unsigned int v = rgb32(c);
  for (int y = r.y; y < r.y + r.height; y++)
    for (int x = r.x; x < r.x + r.width; x++) put(x, y, v);
}

void eadk_display_pull_rect(eadk_rect_t r, eadk_color_t *px) { /* (relire l'écran : le texte posé sur du verre) */
  init();
  GdiFlush();
  for (int y = 0; y < r.height; y++)
    for (int x = 0; x < r.width; x++) {
      int X = r.x + x, Y = r.y + y;
      unsigned c = X >= 0 && X < W && Y >= 0 && Y < H ? fb[Y * W + X] : 0;
      px[y * r.width + x] = (eadk_color_t)((c >> 19 & 31) << 11 | (c >> 10 & 63) << 5 | (c >> 3 & 31));
    }
}
void eadk_display_push_rect(eadk_rect_t r, const eadk_color_t *px) {
  init();
  GdiFlush();
  for (int y = 0; y < r.height; y++)
    for (int x = 0; x < r.width; x++) put(r.x + x, r.y + y, rgb32(px[y * r.width + x]));
}

#ifdef HAVE_SIMFONT
static unsigned decode(const char **s) {
  const unsigned char *p = (const unsigned char *)*s;
  unsigned c = *p;
  int n = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
  if (n > 1) { c &= 0xFF >> (n + 1); for (int i = 1; i < n && p[i]; i++) c = c << 6 | (p[i] & 0x3F); }
  *s += n;
  return c;
}
static int glyph_index(unsigned cp) {
  for (unsigned i = 0; i < sizeof sf_cp / sizeof sf_cp[0]; i++) if (sf_cp[i] == cp) return (int)i;
  return -1;
}
/* Même rendu que l'aperçu Linux : glyphes 7x14 / 10x18 mélangés entre l'encre et le fond. */
void eadk_display_draw_string(const char *s, eadk_point_t p, bool large, eadk_color_t fg, eadk_color_t bg) {
  init();
  GdiFlush();
  int cw = large ? 10 : 7, ch = large ? 18 : 14, x = p.x;
  unsigned f = rgb32(fg), b = rgb32(bg);
  while (*s) {
    unsigned cp = decode(&s);
    while ((unsigned char)*s == 0xCC || (unsigned char)*s == 0xCD) {
      unsigned m = decode(&s);
      for (unsigned i = 0; i < sizeof sf_comp / sizeof sf_comp[0]; i++)
        if (sf_comp[i][0] == cp && sf_comp[i][1] == m) { cp = sf_comp[i][2]; break; }
    }
    int g = glyph_index(cp);
    if (g < 0) g = glyph_index('?');
    const unsigned char *a = large ? sf_large[g] : sf_small[g];
    for (int yy = 0; yy < ch; yy++)
      for (int xx = 0; xx < cw; xx++) {
        unsigned k = a[yy * cw + xx], c = 0;
        for (int sh = 0; sh < 24; sh += 8) c |= ((((f >> sh) & 255) * k + ((b >> sh) & 255) * (255 - k)) / 255) << sh;
        put(x + xx, p.y + yy, c);
      }
    x += cw;
  }
}
#else

void eadk_display_draw_string(const char *s, eadk_point_t p, bool large, eadk_color_t fg, eadk_color_t bg) {
  init();
  int cw = large ? 10 : 7, ch = large ? 18 : 14, x = p.x;
  SelectObject(mem, fonts[large ? 1 : 0]);
  SetTextColor(mem, cref(fg));
  SetBkColor(mem, cref(bg));
  while (*s) {
    /* un caractère + ses accents combinants = une case */
    const char *e = s;
    do {
      unsigned char c = (unsigned char)*e;
      e += c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
    } while ((unsigned char)*e == 0xCC || (unsigned char)*e == 0xCD);
    wchar_t wbuf[8];
    int n = MultiByteToWideChar(CP_UTF8, 0, s, (int)(e - s), wbuf, 8);
    wchar_t norm[8];
    int m = NormalizeString(NormalizationC, wbuf, n, norm, 8); /* e + ´ -> é pour la police Windows */
    RECT rc = {x, p.y, x + cw, p.y + ch};
    ExtTextOutW(mem, x, p.y, ETO_OPAQUE | ETO_CLIPPED, &rc, m > 0 ? norm : wbuf, m > 0 ? m : n, NULL);
    x += cw;
    s = e;
  }
}
#endif

static void save_png(void) {
  CreateDirectoryA("output", NULL);
  CreateDirectoryA("output\\captures", NULL);
  char bmpname[64], cmd[512];
  shot_n++;
  snprintf(bmpname, sizeof bmpname, "output\\captures\\ecran%02d.bmp", shot_n);
  GdiFlush();
  BITMAPINFOHEADER bi = {sizeof bi, W, -H, 1, 24, BI_RGB};
  int stride = (W * 3 + 3) & ~3;
  unsigned char *px = malloc(stride * H);
  GetDIBits(mem, bmp, 0, H, px, (BITMAPINFO *)&bi, DIB_RGB_COLORS);
  BITMAPFILEHEADER fh = {0x4D42, sizeof fh + sizeof bi + stride * H, 0, 0, sizeof fh + sizeof bi};
  FILE *f = fopen(bmpname, "wb");
  if (!f) { free(px); return; }
  fwrite(&fh, sizeof fh, 1, f);
  fwrite(&bi, sizeof bi, 1, f);
  fwrite(px, stride * H, 1, f);
  fclose(f);
  free(px);
  snprintf(cmd, sizeof cmd,
           "powershell -NoProfile -Command \"Add-Type -AssemblyName System.Drawing; $i=[Drawing.Image]::FromFile((Resolve-Path '%s'));"
           "$i.Save(((Resolve-Path '%s') -replace 'bmp$','png'),[Drawing.Imaging.ImageFormat]::Png); $i.Dispose(); Remove-Item '%s'\"",
           bmpname, bmpname, bmpname);
  system(cmd);
  printf("Capture : %s\n", bmpname);
}

static eadk_event_t pending = 0xFFFF;

static int key_to_event(WPARAM k) {
  int shift = GetKeyState(VK_SHIFT) < 0;
  switch (k) {
    case VK_UP: return shift ? eadk_event_shift_up : eadk_event_up;
    case VK_DOWN: return shift ? eadk_event_shift_down : eadk_event_down;
    case VK_LEFT: return eadk_event_left;
    case VK_RIGHT: return eadk_event_right;
    case VK_RETURN: return shift ? eadk_event_exe : eadk_event_ok;
    case VK_ESCAPE: return eadk_event_back;
    case VK_BACK: return eadk_event_backspace;
    case VK_DELETE: return eadk_event_clear;
    case VK_TAB: return eadk_event_toolbox;
    case VK_F12: save_png(); return -1;
  }
  return -1;
}

static int char_to_event(WPARAM c) {
  static const eadk_event_t d[10] = {eadk_event_zero, eadk_event_one, eadk_event_two, eadk_event_three, eadk_event_four,
                                     eadk_event_five, eadk_event_six, eadk_event_seven, eadk_event_eight, eadk_event_nine};
  if (c >= '0' && c <= '9') return d[c - '0'];
  if (c == '.' || c == ',') return eadk_event_dot;
  if (c == '-') return eadk_event_minus;
  if (c == '/') return eadk_event_division;
  if (c == '^') return eadk_event_power;
  if (c == '(') return eadk_event_left_parenthesis;
  if (c == ')') return eadk_event_right_parenthesis;
  if (c == '*') return eadk_event_multiplication;
  if (c == '+') return eadk_event_plus;
  static const eadk_event_t lo[26] = {eadk_event_lower_a, eadk_event_lower_b, eadk_event_lower_c, eadk_event_lower_d, eadk_event_lower_e,
    eadk_event_lower_f, eadk_event_lower_g, eadk_event_lower_h, eadk_event_lower_i, eadk_event_lower_j, eadk_event_lower_k, eadk_event_lower_l,
    eadk_event_lower_m, eadk_event_lower_n, eadk_event_lower_o, eadk_event_lower_p, eadk_event_lower_q, eadk_event_lower_r, eadk_event_lower_s,
    eadk_event_lower_t, eadk_event_lower_u, eadk_event_lower_v, eadk_event_lower_w, eadk_event_lower_x, eadk_event_lower_y, eadk_event_lower_z};
  if (c >= 'a' && c <= 'z') return lo[c - 'a'];
  if (c >= 'A' && c <= 'F') return eadk_event_upper_a + (int)(c - 'A');
  if (c == ' ') return eadk_event_space;
  return -1;
}

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_PAINT: {
      PAINTSTRUCT ps;
      HDC dc = BeginPaint(h, &ps);
      SetStretchBltMode(dc, COLORONCOLOR); /* agrandi sans lissage, comme les pixels de l'écran */
      StretchBlt(dc, 0, 0, W * SCALE, H * SCALE, mem, 0, 0, W, H, SRCCOPY);
      EndPaint(h, &ps);
      return 0;
    }
    case WM_KEYDOWN: { int e = key_to_event(w); if (e >= 0) pending = (eadk_event_t)e; return 0; }
    case WM_CHAR: { int e = char_to_event(w); if (e >= 0) pending = (eadk_event_t)e; return 0; }
    case WM_DESTROY: exit(0);
  }
  return DefWindowProcW(h, m, w, l);
}

static int script_event(void) {
  static const struct { const char *name; int ev; } names[] = {
    {"up", eadk_event_up}, {"down", eadk_event_down}, {"left", eadk_event_left}, {"right", eadk_event_right},
    {"ok", eadk_event_ok}, {"exe", eadk_event_exe}, {"back", eadk_event_back}, {"del", eadk_event_backspace},
    {"clear", eadk_event_clear}, {"pgdn", eadk_event_shift_down}, {"toolbox", eadk_event_toolbox}, {"xnt", eadk_event_xnt},
    {"exp", eadk_event_exp}, {"ln", eadk_event_ln}, {"sin", eadk_event_sine}, {"sqrt", eadk_event_sqrt}};
  for (;;) {
    if (!*script_pos) exit(0);
    char tok[32];
    int n = 0;
    while (*script_pos && *script_pos != ',' && n < 31) tok[n++] = *script_pos++;
    tok[n] = 0;
    if (*script_pos == ',') script_pos++;
    if (!strcmp(tok, "shot")) { save_png(); continue; }
    for (unsigned i = 0; i < sizeof names / sizeof names[0]; i++) if (!strcmp(tok, names[i].name)) return names[i].ev;
    if (n == 1 && char_to_event(tok[0]) >= 0) return char_to_event(tok[0]);
    fprintf(stderr, "touche inconnue : %s\n", tok);
  }
}

eadk_event_t eadk_event_get(int32_t *timeout) {
  (void)timeout;
  init();
  if (script) return (eadk_event_t)script_event();
  InvalidateRect(win, NULL, FALSE);
  pending = 0xFFFF;
  MSG msg;
  while (pending == 0xFFFF && GetMessageW(&msg, NULL, 0, 0)) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  return pending;
}

static uint64_t fake_ms; /* horloge simulée en mode script : 33 ms par lecture du clavier */
void eadk_timing_msleep(uint32_t ms) { init(); if (script) fake_ms += ms; else Sleep(ms); }
uint64_t eadk_timing_millis(void) { init(); return script ? fake_ms : GetTickCount64(); }
uint32_t eadk_random(void) { static int s; if (!s) s = 1, srand((unsigned)time(NULL)); return (uint32_t)rand() << 16 ^ (uint32_t)rand(); }
bool eadk_usb_is_plugged(void) { return true; }

/* Clavier lu en continu (jeux). Script : un mot par image, "-" = rien, "wN" = N images sans touche. */
eadk_keyboard_state_t eadk_keyboard_scan(void) {
  static int wait;
  init();
  if (script) {
    fake_ms += 33;
    if (wait > 0) { wait--; return 0; }
    for (;;) {
      if (!*script_pos) exit(0);
      if (*script_pos == 'w' && script_pos[1] >= '0' && script_pos[1] <= '9') {
        wait = atoi(script_pos + 1);
        while (*script_pos && *script_pos != ',') script_pos++;
        if (*script_pos) script_pos++;
        return 0;
      }
      if (*script_pos == '-') { script_pos++; if (*script_pos == ',') script_pos++; return 0; }
      if (!strncmp(script_pos, "shot", 4)) { script_pos += 4; if (*script_pos == ',') script_pos++; save_png(); continue; }
      int e = script_event(); /* les touches de base ont le même numéro que l'événement */
      return e < 53 ? (eadk_keyboard_state_t)1 << e : 0;
    }
  }
  InvalidateRect(win, NULL, FALSE);
  MSG msg;
  while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
  pending = 0xFFFF;
  if (GetForegroundWindow() != win) return 0;
  static const struct { int vk, key; } map[] = {{VK_LEFT, eadk_key_left}, {VK_UP, eadk_key_up}, {VK_DOWN, eadk_key_down},
    {VK_RIGHT, eadk_key_right}, {VK_RETURN, eadk_key_ok}, {VK_ESCAPE, eadk_key_back}, {VK_SPACE, eadk_key_exe}};
  eadk_keyboard_state_t st = 0;
  for (unsigned i = 0; i < sizeof map / sizeof map[0]; i++) if (GetAsyncKeyState(map[i].vk) & 0x8000) st |= (eadk_keyboard_state_t)1 << map[i].key;
  return st;
}

/* Animations : on affiche l'image intermédiaire (rien en mode script). */
bool eadk_display_wait_for_vblank(void) {
  init();
  if (script) return true;
  InvalidateRect(win, NULL, FALSE);
  UpdateWindow(win);
  Sleep(16);
  return true;
}
