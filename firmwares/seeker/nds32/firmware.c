/* Fuzz et Seeker, côté contrôles et écran. Réglages aussi à distance : docs/seeker/ (Bluetooth).
 *
 *   tourner PARA    choisir une ligne ; cliquer pour régler, cliquer encore pour finir
 *   maintenir PARA  accordeur (un appui sur un contrôle le ferme)
 *   pied            effet on / off, dès l'appui ; à l'allumage de l'effet, le motif repart au premier pas
 *   volume          niveau de sortie (géré par la plateforme) */
#include "gp5_firmware.h"
#include "gp5_params.h"
#include "gp5_ui.h"
#include "fonts/sans_16.h"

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

void fw_init(void) { show_on(); }
void fw_foot_down(void) { gp5_param_set(GP5_P_ON, !gp5_param(GP5_P_ON)); show_on(); }
void fw_param_changed(unsigned id) { if (id == GP5_P_ON) show_on(); }
void fw_para_turn(int d) { gp5_ui_page_turn(&page, d); }
void fw_para_click(void) { gp5_ui_page_click(&page); }
void fw_para_hold(void) { gp5_tuner_show(); }
int fw_draw(int force) { return gp5_ui_page_draw(&page, force); }
