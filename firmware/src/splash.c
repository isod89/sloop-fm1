/* SPDX-License-Identifier: GPL-3.0-only */
/* SPOOL boot splash: the logo (ui_vis.c spool_logo) */
#ifndef UI_SMALL                 /* (2.7) compiled for size: not the audio path (gfx.c UI_SMALL); the host tests: nothing */
#define UI_SMALL
#endif
/* the boot screen: the logo, the version, where it comes from */
UI_SMALL static void sloop_splash(void)
{
    static const int16_t none[4] = {500, 300, 0, 300};      /* (the tape: more on the first reel) */
    const char *v = FELUCCA_VERSION;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    cv_begin(240, 60, C_BLACK);
    cv_oy = -90;
    spool_logo(85, none);
    cv_oy = 0;
    cv_blit(0, 70);
    if (v[0] == 'S' && v[1] == 'P' && v[5] == ' ')
        v += 6;                                         /* "SPOOL 1.0" -> "1.0" under the wordmark */
    cv_begin(240, 36, C_BLACK);
    cv_text(120 - text_w(&FONT_S, v) / 2, 0, &FONT_S, v, RGB(196, 196, 204));
    cv_text(120 - text_w(&FONT_S, "based on sloop, felucca") / 2, 18, &FONT_S, "based on sloop, felucca", RGB(96, 96, 104));
    cv_blit(0, 202);
}
