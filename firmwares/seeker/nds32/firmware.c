/* Fuzz et Seeker, côté contrôles et écran. Réglages aussi à distance : docs/seeker/ (Bluetooth).
 *
 *   pied, appui court     effet on / off, au relâchement ; le motif est quand même calé sur l'instant de l'appui
 *   pied, maintenu 0,6 s  tap tempo : taper des noires. Chaque appui recale aussi le motif au premier pas.
 *                         Fin après 2 s sans appui (ou un clic de PARA) ; tourner PARA ajuste d'un BPM
 *   tourner PARA          choisir une ligne ; cliquer pour régler, cliquer encore pour finir
 *   maintenir PARA        accordeur (un appui sur un contrôle le ferme)
 *   volume                niveau de sortie (géré par la plateforme) */
#include "gp5_firmware.h"
#include "gp5_params.h"
#include "gp5_ui.h"
#include "fonts/sans_16.h"
#include "fonts/sans_40.h"
#include "tap.h"

static const uint8_t rows[] = { GP5_P_FUZZ, GP5_P_FGAIN, GP5_P_FTONE, GP5_P_FMIX, GP5_P_FLEVEL,
                                GP5_P_SEEKER, GP5_P_BPM, GP5_P_SUBDIV, GP5_P_STEPS, GP5_P_RESO,
                                GP5_P_MINHZ, GP5_P_MAXHZ, GP5_P_MIX, GP5_P_LEVEL };
static const int16_t steps[] = { 0, 1, 100, 5, 5,  0, 1, 0, 1, 1, 5, 100, 5, 5 };    /* par cran ; niveaux : 0,5 dB */
static gp5_ui_page_t page = { .rows = rows, .n = sizeof rows, .steps = steps, .font = &gp5_font_sans_16, .row_h = 20 };

static void show_on(void)
{
    gp5_led(gp5_param(GP5_P_ON) ? GP5_LED_ON : GP5_LED_BYPASS);
    page.faded = !gp5_param(GP5_P_ON);
}

/* le motif est parti au premier pas il y a ms millisecondes (params.h, SYNC) */
static void sync_pattern(uint32_t ms)
{
    int32_t turn = (gp5_param(GP5_P_SYNC) / 1000 + 1) % 32;
    gp5_param_set(GP5_P_SYNC, turn * 1000 + (int32_t)(ms > 999u ? 999u : ms));
}

/* ---- le pied et le tap tempo ---- */
#define HOLD_MS    600u
#define TAP_END_MS 2000u
#define BLINK_MS   80u
static tap_t tap;
static uint8_t foot_down, tapping, tap_row, tap_lit, page_again;     /* tap_row : prochaine bande de l'écran à dessiner */
static uint32_t foot_t0, tap_last, beat_t0;

static void tap_start(uint32_t now)
{
    tapping = 1;
    tap.n = 0;
    tap_row = 0;
    tap_lit = 2;                                                     /* ni allumé ni éteint : le voyant est à mettre */
    tap_last = beat_t0 = now;
}
static void tap_stop(void)
{
    if (!tapping) return;
    tapping = 0;
    page_again = 1;
    show_on();
}

void fw_foot_down(void)
{
    uint32_t now = gp5_ms();
    foot_down = 1;
    foot_t0 = now;
    if (!tapping) return;
    int32_t bpm = tap_add(&tap, now);
    if (bpm && gp5_param_set(GP5_P_BPM, bpm)) tap_row = 0;
    sync_pattern(0);
    tap_last = beat_t0 = now;
}

void fw_foot_up(void)
{
    if (foot_down && !tapping) {
        gp5_param_set(GP5_P_ON, !gp5_param(GP5_P_ON));
        if (gp5_param(GP5_P_ON)) sync_pattern(gp5_ms() - foot_t0);
        show_on();
    }
    foot_down = 0;
}

void fw_tick(void)
{
    uint32_t now = gp5_ms();
    if (foot_down && !tapping && now - foot_t0 >= HOLD_MS) tap_start(now);
    if (!tapping) return;
    if (foot_down) tap_last = now;                                   /* le délai court à partir du relâchement */
    if (now - tap_last >= TAP_END_MS) { tap_stop(); return; }
    uint8_t lit = (now - beat_t0) % (60000u / (uint32_t)gp5_param(GP5_P_BPM)) < BLINK_MS;
    if (lit != tap_lit) { tap_lit = lit; gp5_led(lit ? GP5_LED_RGB(32, 32, 32) : GP5_LED_RGB(0, 0, 0)); }
}

/* "TAP" et le tempo en grand, par bandes de 10 lignes, deux par passage */
static int tap_draw(void)
{
    static uint16_t band[GP5_SCREEN_W * 10];
    char s[4];
    unsigned n = 0, v = (unsigned)gp5_param(GP5_P_BPM);
    if (v >= 100u) s[n++] = (char)('0' + v / 100u);
    s[n++] = (char)('0' + v / 10u % 10u);
    s[n++] = (char)('0' + v % 10u);
    s[n] = 0;
    for (unsigned k = 0; k < 2u && tap_row < 8u; k++, tap_row++) {
        int y = tap_row * 10, w = gp5_text_width(&gp5_font_sans_40, s);
        for (unsigned i = 0; i < GP5_SCREEN_W * 10u; i++) band[i] = gp5_color(0x111419);
        gp5_draw_text(band, GP5_SCREEN_W, 10, 6, 2 - y, &gp5_font_sans_16, "TAP", 0x2EC4B6);
        gp5_draw_text(band, GP5_SCREEN_W, 10, 154 - gp5_text_width(&gp5_font_sans_16, "BPM"), 2 - y, &gp5_font_sans_16, "BPM", 0x9AA3B2);
        gp5_draw_text(band, GP5_SCREEN_W, 10, (GP5_SCREEN_W - w) / 2, 24 - y, &gp5_font_sans_40, s, 0xFFFFFF);
        gp5_blit(0, (unsigned)y, GP5_SCREEN_W, 10, band);
    }
    return tap_row < 8u;
}

void fw_init(void) { show_on(); }
void fw_param_changed(unsigned id)                                   /* depuis le téléphone ou l'ordinateur */
{
    if (id == GP5_P_ON && !tapping) show_on();
    if (id == GP5_P_BPM) tap_row = 0;
}
void fw_para_turn(int d)
{
    if (!tapping) { gp5_ui_page_turn(&page, d); return; }
    if (gp5_param_set(GP5_P_BPM, gp5_param(GP5_P_BPM) + d)) tap_row = 0;
    tap_last = gp5_ms();
}
void fw_para_click(void)
{
    if (tapping) tap_stop();
    else gp5_ui_page_click(&page);
}
void fw_para_hold(void)
{
    tap_stop();
    foot_down = 0;
    gp5_tuner_show();
}
int fw_draw(int force)
{
    if (tapping) { if (force) tap_row = 0; return tap_draw(); }
    if (page_again) { page_again = 0; force = 1; }
    return gp5_ui_page_draw(&page, force);
}
