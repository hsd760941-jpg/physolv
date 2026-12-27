#include "cards.h"
#include "config.h"
#include <gint/display.h>
#include <gint/keyboard.h>

extern const bopti_image_t img_p1_matter_waves;
extern const bopti_image_t img_p2_sound_light;
extern const bopti_image_t img_p3_mirrors;
extern const bopti_image_t img_p4_refraction_lenses;
extern const bopti_image_t img_p5_interference_static;
extern const bopti_image_t img_p6_electric_fields;

static const bopti_image_t * const g_card_imgs[PHYS_CARD_COUNT] = {
    &img_p1_matter_waves,
    &img_p2_sound_light,
    &img_p3_mirrors,
    &img_p4_refraction_lenses,
    &img_p5_interference_static,
    &img_p6_electric_fields
};

const bopti_image_t *phys_card_img(int idx)
{
    if (idx < 0 || idx >= PHYS_CARD_COUNT) return g_card_imgs[0];
    return g_card_imgs[idx];
}

void phys_cards_run(void)
{
    int idx = 0;

    for (;;) {
        dclear(COL_BG);
        dimage(6, 4, phys_card_img(idx));
        dupdate();

        key_event_t ev = getkey_opt(GETKEY_DEFAULT | GETKEY_REP_ARROWS, NULL);
        if (ev.type != KEYEV_DOWN && ev.type != KEYEV_HOLD) continue;

        if (ev.key == KEY_EXIT || ev.key == KEY_F5) {
            return;
        } else if (ev.key == KEY_LEFT || ev.key == KEY_F1) {
            idx = (idx + PHYS_CARD_COUNT - 1) % PHYS_CARD_COUNT;
        } else if (ev.key == KEY_RIGHT || ev.key == KEY_F2) {
            idx = (idx + 1) % PHYS_CARD_COUNT;
        }
    }
}
