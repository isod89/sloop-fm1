/* SPDX-License-Identifier: GPL-3.0-only */
/* The tables SPOOL builds at power-on (dsp.c tables_init) hold exactly the values the generator would have stored:
 * every sound that reads them stays as it was, bit for bit. */
#define TABLES_PLAIN
#define main hostsim_main
#include "hostsim.c"
#undef main
int main(void)
{
    int bad = 0;
    memset(SINE, 0, sizeof SINE);
    memset(FM6_EXP2, 0, sizeof FM6_EXP2);
    tables_init();
    for (int i = 0; i <= 1024; i++) {
        if (SINE[i] != SINE_REF[i] && bad++ < 5)
            printf("SINE[%d] %d, designed %d\n", i, SINE[i], SINE_REF[i]);
        if (FM6_EXP2[i] != FM6_EXP2_REF[i] && bad++ < 5)
            printf("FM6_EXP2[%d] %u, designed %u\n", i, FM6_EXP2[i], FM6_EXP2_REF[i]);
    }
    printf("tables: %d of 2050 values differ: %s\n", bad, bad ? "FAIL" : "ok");
    return bad != 0;
}
