#include "doll_runtime.h"

#include <stdio.h>
#include <string.h>

static int fail(const char* message) {
    fprintf(stderr, "show fail: %s\n", message);
    return 1;
}

static int near(float got, float want) {
    float d = got - want;
    if (d < 0.f) d = -d;
    return d < 0.002f;
}

int main(void) {
    DollEngine* engine;
    DollRuntime* runtime;
    float pos[3];
    float rot[3];
    float scale[3];
    char err[256];
    char channel[16];
    char who[32];
    char text[64];
    char body[64];
    char clip[32];
    int space = -1;
    int pri = -1;
    float at[3];
    const char* source =
        "fn init()\n"
        "  dsSetPos(self, -0.62, 0.16, 0)\n"
        "  dsSetStance(self, \"ground\")\n"
        "  dsText2D(\"title\", \"Doll\", 0.1, 0.2)\n"
        "  dsText3D(\"sign\", \"hello\", 0, 1.6, 0)\n"
        "  dsSay(\"hello\")\n"
        "  dsSetAnim(self, \"talk\", 4)\n"
        "end\n"
        "fn always()\n"
        "  if dsSpeaking() then\n"
        "    dsSetAnim(self, \"stand\", 1)\n"
        "  end\n"
        "end\n";

    engine = doll_engine_create();
    if (!engine) return fail("create");
    runtime = doll_runtime_create(engine);
    if (!runtime) return fail("runtime");
    if (doll_runtime_load(runtime, "mira", source, err, (int)sizeof err) != 0) return fail(err[0] ? err : "load");
    if (doll_runtime_event(runtime, "mira", "init", err, (int)sizeof err) != 0) return fail(err[0] ? err : "init");
    if (doll_engine_doll_get(engine, "mira", pos, rot, scale) != 0) return fail("get");
    if (pos[0] != -0.62f || pos[1] != 0.16f) return fail("script place");
    if (doll_engine_doll_place(engine, "mira", 9.f, 9.f, 9.f, 0.f, 0.f, 1.f, 2.f, 2.f, 2.f) != 0) return fail("place");
    doll_engine_doll_get(engine, "mira", pos, rot, scale);
    if (pos[0] != -0.62f || pos[1] != 0.16f) return fail("stage overwrote the script");
    if (rot[2] != 1.f || scale[0] != 2.f) return fail("stage wrote the open channels");
    if (doll_engine_chat_at(engine, 0, channel, (int)sizeof channel, who, (int)sizeof who, text, (int)sizeof text) != 0)
        return fail("chat");
    if (strcmp(channel, "say") != 0 || strcmp(who, "mira") != 0 || strcmp(text, "hello") != 0) return fail("hello");
    if (doll_engine_text_count(engine) != 2) return fail("texts");
    if (doll_engine_text_at(engine, 0, who, (int)sizeof who, body, (int)sizeof body, &space, at) != 0) return fail("text");
    if (strcmp(body, "Doll") != 0 || space != DOLL_TEXT_SCREEN) return fail("screen text");
    if (doll_engine_anim_get(engine, "mira", clip, (int)sizeof clip, &pri) != 0 || strcmp(clip, "talk") != 0 || pri != 4)
        return fail("talk");
    doll_runtime_set_speaking(runtime, 1);
    if (doll_runtime_event(runtime, "mira", "always", err, (int)sizeof err) != 0) return fail("always");
    if (doll_engine_anim_get(engine, "mira", clip, (int)sizeof clip, &pri) != 0 || strcmp(clip, "talk") != 0)
        return fail("lower priority replaced the talk");
    if (doll_runtime_event(runtime, "mira", "pose", err, (int)sizeof err) != 0) return fail("missing pose is fine");
    if (doll_runtime_load_file(runtime, "mira", "../doll-script/examples/hello.ds", err, (int)sizeof err) != 0)
        return fail(err[0] ? err : "file");

    if (doll_runtime_load_file(runtime, "russian", "../doll-assets/dolls/russian/script.ds", err, (int)sizeof err) != 0)
        return fail(err[0] ? err : "russian");
    if (doll_runtime_load_file(runtime, "russian.mosin", "../doll-assets/props/mosin/script.ds", err, (int)sizeof err) != 0)
        return fail(err[0] ? err : "mosin");
    if (doll_runtime_load_file(runtime, "russian.vodka", "../doll-assets/props/vodka/script.ds", err, (int)sizeof err) != 0)
        return fail(err[0] ? err : "vodka");
    if (doll_runtime_load_file(runtime, "fella.m16", "../doll-assets/props/m16/script.ds", err, (int)sizeof err) != 0)
        return fail(err[0] ? err : "m16");
    if (doll_runtime_event(runtime, "russian", "init", err, (int)sizeof err) != 0) return fail(err[0] ? err : "wear");
    doll_runtime_set_clock(runtime, 0);
    doll_runtime_set_speaking(runtime, 0);
    doll_runtime_set_speaker(runtime, "");
    if (doll_runtime_event(runtime, "russian", "always", err, (int)sizeof err) != 0) return fail("russian always");
    if (doll_runtime_event(runtime, "russian.mosin", "always", err, (int)sizeof err) != 0) return fail("mosin always");
    if (doll_runtime_event(runtime, "russian.vodka", "always", err, (int)sizeof err) != 0) return fail("vodka always");
    if (doll_runtime_event(runtime, "fella.m16", "always", err, (int)sizeof err) != 0) return fail("m16 always");
    {
        char point[32];
        char hands[8];
        float hand[3];
        float pose[3];
        if (doll_engine_doll_attach_get(engine, "russian.mosin", point, (int)sizeof point, hands, (int)sizeof hands) != 0)
            return fail("mosin attach");
        if (strcmp(point, "Back") != 0 || hands[0] != 0) return fail("rifle not on the back");
        if (doll_engine_doll_get(engine, "russian.mosin", pos, rot, scale) != 0) return fail("mosin pose");
        if (!near(pos[0], -0.04f) || !near(rot[2], 0.9f)) return fail("sling");
        if (doll_engine_doll_attach_get(engine, "russian.vodka", point, (int)sizeof point, hands, (int)sizeof hands) != 0)
            return fail("vodka attach");
        if (strcmp(point, "Right Hand") != 0 || strcmp(hands, "right") != 0) return fail("bottle hand");
        if (doll_engine_hand_get(engine, "russian", "right", hand) != 0 || !near(hand[2], -0.195f)) return fail("drinks");
        doll_runtime_set_speaker(runtime, "Russian");
        if (doll_runtime_event(runtime, "russian.vodka", "always", err, (int)sizeof err) != 0) return fail("hold line");
        if (doll_engine_hand_get(engine, "russian", "right", hand) != 0 || !near(hand[0], 0.20f) || !near(hand[2], -0.08f))
            return fail("holds while he speaks");
        if (doll_engine_doll_get(engine, "russian.vodka", pos, rot, scale) != 0 || !near(rot[0], 3.1416f))
            return fail("bottle at the chest");
        doll_runtime_set_speaker(runtime, "fella");
        if (doll_runtime_event(runtime, "russian.vodka", "always", err, (int)sizeof err) != 0) return fail("other line");
        if (doll_engine_hand_get(engine, "russian", "right", hand) != 0 || !near(hand[2], -0.195f))
            return fail("drinks on another line");
        if (doll_engine_anim_get(engine, "russian", clip, (int)sizeof clip, &pri) != 0 || strcmp(clip, "drunk") != 0 ||
            pri != 4)
            return fail("drunk");
        if (doll_engine_doll_pose(engine, "russian", pose) != 0 || !near(pose[0], 0.16f) || !near(pose[1], -0.125f))
            return fail("sway");
        doll_runtime_set_speaking(runtime, 1);
        if (doll_runtime_event(runtime, "russian", "always", err, (int)sizeof err) != 0) return fail("talking drunk");
        if (doll_engine_anim_get(engine, "russian", clip, (int)sizeof clip, &pri) != 0 || strcmp(clip, "drunk_talk") != 0)
            return fail("drunk talk");
        if (doll_engine_doll_attach_get(engine, "fella.m16", point, (int)sizeof point, hands, (int)sizeof hands) != 0)
            return fail("m16 attach");
        if (strcmp(point, "Both Hands") != 0 || strcmp(hands, "both") != 0) return fail("m16 both");
        if (doll_engine_hand_get(engine, "fella", "left", hand) != 0 || !near(hand[1], 0.12f)) return fail("m16 left");
        if (doll_engine_hand_get(engine, "fella", "right", hand) != 0 || !near(hand[1], -0.08f)) return fail("m16 right");
    }

    doll_runtime_destroy(runtime);
    doll_engine_destroy(engine);
    printf("show ok\n");
    return 0;
}
