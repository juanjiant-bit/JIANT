/* ROOM's impulse responses (JIANT FM V10.8.81's tests/ir.c, BYTE v1.3b4): a click into ROOM at SIZE 0 .. 127, 12 s of
 * its left and right (stereo float, ir_<SIZE>.raw in the directory given, "." without one). Checks: the tail longer as
 * SIZE grows (its -30 dB point), left and right apart (ROOM stereo always), SIZE 0's tail at exact 0 before its end */
#define main hostsim_main
#include "hostsim.c"
#undef main
int main(int argc, char **argv)
{
    static int32_t in[CTL], out[CTL]; uint32_t b, i; int sizes[] = {0, 60, 90, 115, 127}, d, bad = 0;
    const char *dir = argc > 1 ? argv[1] : ".";
    double t30_prev = 0;
    for (d = 0; d < 5; d++) {
        double e0 = 0, et = 0, side = 0, mid = 0; uint32_t t30 = 0, last = 0; FILE *f; char p[512];
        static double env[44100u * 12u / CTL];
        memset(trk, 0, sizeof trk); host_tracks_init(); rev_clear(); fx.rtype = 0; song.g[G_RTYPE] = 0;
        song.g[G_RSIZE] = sizes[d]; song.g[G_RDAMP] = 40; song.g[G_RWIDE] = 0; song.g[G_RMOD] = 0;
        snprintf(p, sizeof p, "%s/ir_%d.raw", dir, sizes[d]); f = fopen(p, "wb");
        for (b = 0; b < 44100u * 12u / CTL; b++) {
            double e = 0;
            for (i = 0; i < CTL; i++) { in[i] = b == 4 && i == 0 ? 20000 : 0; out[i] = 0; fx_sl[i] = 0; }
            rev_run(0, in, out, CTL);
            for (i = 0; i < CTL; i++) {
                float v[2] = {(float)(out[i] + fx_sl[i]), (float)(out[i] - fx_sl[i])};
                if (f) fwrite(v, 4, 2, f);
                e += (double)out[i] * out[i] + (double)fx_sl[i] * fx_sl[i];
                mid += (double)out[i] * out[i];
                side += (double)fx_sl[i] * fx_sl[i];
                if (out[i] || fx_sl[i]) last = b;
            }
            env[b] = e;
        }
        if (f) fclose(f);
        for (b = 0; b < 44100u * 12u / CTL; b++) e0 += env[b];
        for (b = 44100u * 12u / CTL; b-- > 0 && et < e0 * 1e-3;) { et += env[b]; t30 = b; }   /* (the energy left: -30 dB) */
        printf("ir: SIZE %3d  -30 dB at %5.2f s, side/mid %.2f, last sound %5.2f s\n", sizes[d],
               t30 * (double)CTL / 44100.0, mid > 0 ? side / mid : 0, last * (double)CTL / 44100.0);
        if (t30 * (double)CTL / 44100.0 < t30_prev) { printf("ir: FAIL the tail shorter at SIZE %d\n", sizes[d]); bad = 1; }
        if (side < mid * 0.05) { printf("ir: FAIL no side at SIZE %d\n", sizes[d]); bad = 1; }
        if (!d && last + 8u >= 44100u * 12u / CTL) { printf("ir: FAIL SIZE 0's tail not at exact 0\n"); bad = 1; }
        t30_prev = t30 * (double)CTL / 44100.0;
    }
    printf(bad ? "ir: FAILED\n" : "ir: ok\n");
    return bad;
}
