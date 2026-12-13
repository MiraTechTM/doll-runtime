#include "doll_engine.h"
#include "doll_script.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail(const char* message) {
    fprintf(stderr, "sound fail: %s\n", message);
    return 1;
}

static int write_tone(const char* path, int rate, int frames, float freq) {
    FILE* file = fopen(path, "wb");
    unsigned char header[44];
    uint32_t data_bytes;
    uint32_t riff;
    if (!file) return -1;
    data_bytes = (uint32_t)frames * 2;
    riff = 36 + data_bytes;
    memset(header, 0, sizeof header);
    memcpy(header, "RIFF", 4);
    header[4] = (unsigned char)(riff);
    header[5] = (unsigned char)(riff >> 8);
    header[6] = (unsigned char)(riff >> 16);
    header[7] = (unsigned char)(riff >> 24);
    memcpy(header + 8, "WAVEfmt ", 8);
    header[16] = 16;
    header[20] = 1;
    header[22] = 1;
    header[24] = (unsigned char)(rate);
    header[25] = (unsigned char)(rate >> 8);
    header[26] = (unsigned char)(rate >> 16);
    header[27] = (unsigned char)(rate >> 24);
    {
        uint32_t byte_rate = (uint32_t)rate * 2;
        header[28] = (unsigned char)(byte_rate);
        header[29] = (unsigned char)(byte_rate >> 8);
        header[30] = (unsigned char)(byte_rate >> 16);
        header[31] = (unsigned char)(byte_rate >> 24);
    }
    header[32] = 2;
    header[34] = 16;
    memcpy(header + 36, "data", 4);
    header[40] = (unsigned char)(data_bytes);
    header[41] = (unsigned char)(data_bytes >> 8);
    header[42] = (unsigned char)(data_bytes >> 16);
    header[43] = (unsigned char)(data_bytes >> 24);
    if (fwrite(header, 1, 44, file) != 44) {
        fclose(file);
        return -1;
    }
    for (int i = 0; i < frames; i++) {
        double t = (double)i / (double)rate;
        int sample = (int)(sinf((float)(2.0 * 3.141592653589793 * freq * t)) * 16000.0);
        unsigned char pcm[2];
        pcm[0] = (unsigned char)(sample & 255);
        pcm[1] = (unsigned char)((sample >> 8) & 255);
        if (fwrite(pcm, 1, 2, file) != 2) {
            fclose(file);
            return -1;
        }
    }
    fclose(file);
    return 0;
}

static long energy(const int16_t* pcm, int frames) {
    long sum = 0;
    for (int i = 0; i < frames * 2; i++) sum += pcm[i] < 0 ? -pcm[i] : pcm[i];
    return sum;
}

int main(int argc, char** argv) {
    const char* tone_path = "/tmp/doll-engine-tone.wav";
    DollEngine* engine;
    int16_t* mix;
    double cursor;
    int frames = 4800;
    if (write_tone(tone_path, 24000, 24000, 440.f) != 0) return fail("write tone");
    engine = doll_engine_create();
    if (!engine) return fail("create");
    if (doll_engine_rate(engine) != 48000) return fail("rate");
    if (doll_engine_load_wav(engine, "tone", tone_path) != 0) return fail("load");
    if (doll_engine_load_wav(engine, "tone", tone_path) != 0) return fail("reload");
    if (doll_engine_play(engine, "tone", 1, 0.8f) != 0) return fail("play");
    mix = calloc((size_t)frames * 2, sizeof(int16_t));
    if (!mix) return fail("alloc");
    doll_engine_mix(engine, mix, frames);
    if (energy(mix, frames) < 100000) return fail("silent loop");
    cursor = doll_engine_cursor(engine, "tone");
    if (cursor <= 0) return fail("cursor");
    if (doll_engine_play(engine, "tone", 1, 0.8f) != 0) return fail("play again");
    if (doll_engine_cursor(engine, "tone") != cursor) return fail("restarted a playing loop");
    doll_engine_stop(engine, "tone");
    memset(mix, 1, (size_t)frames * 2 * sizeof(int16_t));
    doll_engine_mix(engine, mix, 64);
    if (energy(mix, 64) != 0) return fail("stop left energy");
    if (argc > 1) {
        if (doll_engine_load_wav(engine, "room", argv[1]) != 0) return fail("room wav");
        if (doll_engine_play(engine, "room", 1, 0.6f) != 0) return fail("room play");
        doll_engine_mix(engine, mix, frames);
        if (energy(mix, frames) < 1000) return fail("room silent");
    }
    if (write_tone("/tmp/doll-loops-rain.wav", 24000, 24000, 220.f) != 0) return fail("rain wav");
    if (write_tone("/tmp/doll-loops-hearth.wav", 24000, 24000, 330.f) != 0) return fail("hearth wav");
    doll_script_set_sound_root("/tmp");
    if (doll_script_loop_sound("doll-loops-rain") != 0) return fail("rain loop");
    if (doll_script_loop_sound("doll-loops-hearth") != 0) return fail("hearth loop");
    if (doll_script_loop_sound("doll-loops-rain") != 0) return fail("rain again");
    {
        DollEngine* loops = doll_script_engine();
        if (!doll_engine_playing(loops, "doll-loops-rain") || !doll_engine_playing(loops, "doll-loops-hearth"))
            return fail("second loop stopped the first");
        int16_t* both = calloc((size_t)frames * 2, sizeof(int16_t));
        if (!both) return fail("alloc loops");
        doll_engine_mix(loops, both, frames);
        if (energy(both, frames) < 100000) return fail("joined loops silent");
        free(both);
    }
    free(mix);
    doll_engine_destroy(engine);
    printf("sound ok\n");
    return 0;
}
