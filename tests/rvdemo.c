/* Reverb listening demos: the same scenes through whatever fx.c is on the include path */
#define main hostsim_main
#include "hostsim.c"
#undef main
static void scene(const char *dir, const char *name, int kind, int size, int damp, int wide, int mod)
{
    static const uint8_t PL[16] = {64, 0, 67, 0, 71, 0, 0, 74, 72, 0, 67, 0, 64, 0, 62, 0};
    char path[512]; FILE *f; uint32_t t, i, frames = 9u * FS; int32_t o[2 * CTL]; track_t *tr = &trk[0];
    memset(trk, 0, sizeof trk); host_tracks_init(); rev_clear();
    fx.rtype = 0; song.g[G_RTYPE] = 0; song.g[G_BPM] = kind == 2 ? 70 : 96;
    song.g[G_RSIZE] = size; song.g[G_RDAMP] = damp; song.g[G_RWIDE] = wide; song.g[G_RMOD] = mod;
    if (kind == 1) { host_preset(tr, 0, 8); for (i = 0; i < 16u; i++) put_step(tr, i, PL[i] ? 1u : 0u, &PL[i], PL[i] ? ST_NOTE : ST_REST, 0); }
    else if (kind == 2) {                                   /* sparse snare + rim: the tail alone between hits */
        host_drums(tr);
        for (i = 0; i < 16u; i++) { uint8_t dn[1] = {i == 0u ? 38 : 37}; uint32_t on = i == 0u || i == 8u; put_step(tr, i, on, dn, on ? ST_NOTE : ST_REST, 0); }
    } else {
        host_drums(tr);
        for (i = 0; i < 16u; i++) { uint8_t dn[3], k = 0;
            if (i % 4u == 0u || i == 10u) dn[k++] = 36; if (i == 4u || i == 12u) dn[k++] = 38; if (i % 2u == 0u) dn[k++] = 42;
            put_step(tr, i, k, dn, k ? ST_NOTE : ST_REST, 0); }
    }
    tr->p[P_REV] = 100; tr->p[P_DLY] = tr->p[P_CHOR] = 0;
    snprintf(path, sizeof path, "%s/%s.wav", dir, name);
    if (!(f = fopen(path, "wb"))) return;
    wav_hdr(f, frames); transport_req = 1;
    for (t = 0; t < frames; t += CTL) { if (t == 6u * FS) transport_req = 2; mix_block(o, CTL); for (i = 0; i < CTL; i++) wav_put(f, o[2 * i], o[2 * i + 1]); }
    fclose(f); printf("%s\n", path);
}
int main(int argc, char **argv)
{
    const char *d = argc > 1 ? argv[1] : ".";
    scene(d, "1_drums_size90", 0, 90, 60, 0, 0);
    scene(d, "2_snare_size115", 2, 115, 40, 0, 0);
    scene(d, "3_pluck_size110", 1, 110, 50, 0, 0);
    scene(d, "4_snare_size115_wide80", 2, 115, 40, 80, 0);
    return 0;
}
