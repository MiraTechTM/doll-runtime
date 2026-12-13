#include "doll_script.h"

#include <stdio.h>
#include <string.h>

static int fail(const char* message) {
    fprintf(stderr, "script doll fail: %s\n", message);
    return 1;
}

int main(void) {
    DollEngine* engine;
    float pos[3];
    float rot[3];
    float scale[3];
    char stance[16];

    engine = doll_engine_create();
    if (!engine) return fail("create");
    doll_script_bind_engine(engine);

    if (doll_script_move("mira", -0.62f, 0.16f, 0.f) != 0) return fail("move");
    if (doll_script_turn("mira", 0.f, 0.f, 0.16f) != 0) return fail("turn");
    if (doll_script_resize("mira", 1.f, 1.f, 1.f) != 0) return fail("resize");
    if (doll_script_stance("mira", "ground") != 0) return fail("stance");
    if (doll_script_at("mira", pos, rot, scale) != 0) return fail("at");
    if (pos[0] != -0.62f || pos[1] != 0.16f || rot[2] != 0.16f || scale[0] != 1.f) return fail("pose");
    if (doll_engine_doll_stance(engine, "mira", stance, (int)sizeof stance) != 0) return fail("engine stance");
    if (strcmp(stance, "ground") != 0) return fail("ground");
    if ((doll_script_wrote("mira") & (DOLL_WROTE_POS | DOLL_WROTE_ROT | DOLL_WROTE_SCALE | DOLL_WROTE_STANCE)) !=
        (DOLL_WROTE_POS | DOLL_WROTE_ROT | DOLL_WROTE_SCALE | DOLL_WROTE_STANCE))
        return fail("wrote");

    if (doll_script_place("mira", 3.f, 3.f, 3.f, 1.f, 1.f, 1.f, 2.f, 2.f, 2.f) != 0) return fail("place");
    doll_script_at("mira", pos, rot, scale);
    if (pos[0] != -0.62f || rot[2] != 0.16f || scale[0] != 1.f) return fail("stage overwrote the script");

    if (doll_script_move("witch", 0.62f, -0.16f, 0.f) != 0) return fail("witch");
    doll_script_at("mira", pos, NULL, NULL);
    if (pos[0] != -0.62f) return fail("witch moved mira");
    if (doll_engine_doll_count(engine) != 2) return fail("count");

    doll_engine_destroy(engine);
    printf("script doll ok\n");
    return 0;
}
