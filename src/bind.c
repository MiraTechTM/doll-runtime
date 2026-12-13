#include "doll_script.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static DollEngine* bound;
static char root[1024];

void doll_script_bind_engine(DollEngine* engine) { bound = engine; }

DollEngine* doll_script_engine(void) {
    if (!bound) bound = doll_engine_create();
    return bound;
}

void doll_script_set_sound_root(const char* directory) {
    size_t n;
    root[0] = 0;
    if (!directory || !directory[0]) return;
    snprintf(root, sizeof root, "%s", directory);
    n = strlen(root);
    while (n > 1 && root[n - 1] == '/') {
        root[n - 1] = 0;
        n--;
    }
}

static int plain_name(const char* name) {
    const char* p;
    if (!name || !name[0] || strlen(name) >= 64) return 0;
    for (p = name; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (!(isalnum(c) || c == '_' || c == '-')) return 0;
    }
    return 1;
}

int doll_script_loop_sound(const char* name) {
    char path[1280];
    DollEngine* engine = doll_script_engine();
    if (!engine || !plain_name(name) || !root[0]) return -1;
    /* A clip that is already playing keeps its place. A second loop joins it. */
    if (doll_engine_playing(engine, name)) return 0;
    snprintf(path, sizeof path, "%s/%s.wav", root, name);
    if (doll_engine_load_wav(engine, name, path) != 0) return -1;
    return doll_engine_play(engine, name, 1, 0.55f);
}

int doll_script_spawn(const char* name) {
    DollEngine* engine = doll_script_engine();
    if (!engine) return -1;
    return doll_engine_doll_spawn(engine, name);
}

void doll_script_despawn(const char* name) {
    DollEngine* engine = doll_script_engine();
    if (!engine) return;
    doll_engine_doll_despawn(engine, name);
}

int doll_script_move(const char* name, float x, float y, float z) {
    DollEngine* engine = doll_script_engine();
    if (!engine) return -1;
    return doll_engine_doll_set_pos(engine, name, x, y, z);
}

int doll_script_turn(const char* name, float rx, float ry, float rz) {
    DollEngine* engine = doll_script_engine();
    if (!engine) return -1;
    return doll_engine_doll_set_rot(engine, name, rx, ry, rz);
}

int doll_script_resize(const char* name, float sx, float sy, float sz) {
    DollEngine* engine = doll_script_engine();
    if (!engine) return -1;
    return doll_engine_doll_set_scale(engine, name, sx, sy, sz);
}

int doll_script_stance(const char* name, const char* stance) {
    DollEngine* engine = doll_script_engine();
    if (!engine) return -1;
    return doll_engine_doll_set_stance(engine, name, stance);
}

int doll_script_place(const char* name, float x, float y, float z, float rx, float ry, float rz, float sx, float sy,
                      float sz) {
    DollEngine* engine = doll_script_engine();
    if (!engine) return -1;
    return doll_engine_doll_place(engine, name, x, y, z, rx, ry, rz, sx, sy, sz);
}

int doll_script_at(const char* name, float pos[3], float rot[3], float scale[3]) {
    DollEngine* engine = doll_script_engine();
    if (!engine) return -1;
    return doll_engine_doll_get(engine, name, pos, rot, scale);
}

int doll_script_wrote(const char* name) {
    DollEngine* engine = doll_script_engine();
    if (!engine) return 0;
    return doll_engine_doll_wrote(engine, name);
}
