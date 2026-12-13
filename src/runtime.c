#include "doll_runtime.h"

#include "ds.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DOLL_RT_SLOTS 64
#define DOLL_RT_SRC (256 * 1024)

typedef struct Slot {
    int used;
    char name[64];
    DsProgram* program;
} Slot;

struct DollRuntime {
    DollEngine* engine;
    char sound_root[1024];
    char self[64];
    double clock;
    int speaking;
    double mouth;
    char chapter[128];
    char speaker[64];
    Slot slots[DOLL_RT_SLOTS];
};

static int token_ok(const char* name) {
    size_t n;
    size_t i;
    if (!name) return 0;
    n = strlen(name);
    if (n == 0 || n >= 64) return 0;
    for (i = 0; i < n; i++) {
        unsigned char c = (unsigned char)name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' ||
              c == '.'))
            return 0;
    }
    return 1;
}

DollRuntime* doll_runtime_create(DollEngine* engine) {
    DollRuntime* runtime;
    if (!engine) return NULL;
    runtime = calloc(1, sizeof *runtime);
    if (!runtime) return NULL;
    runtime->engine = engine;
    return runtime;
}

void doll_runtime_destroy(DollRuntime* runtime) {
    int i;
    if (!runtime) return;
    for (i = 0; i < DOLL_RT_SLOTS; i++) ds_program_free(runtime->slots[i].program);
    free(runtime);
}

DollEngine* doll_runtime_engine(DollRuntime* runtime) { return runtime ? runtime->engine : NULL; }

void doll_runtime_set_sound_root(DollRuntime* runtime, const char* directory) {
    size_t n;
    if (!runtime) return;
    runtime->sound_root[0] = 0;
    if (!directory || !directory[0]) return;
    snprintf(runtime->sound_root, sizeof runtime->sound_root, "%s", directory);
    n = strlen(runtime->sound_root);
    while (n > 1 && runtime->sound_root[n - 1] == '/') {
        runtime->sound_root[n - 1] = 0;
        n--;
    }
}

void doll_runtime_set_clock(DollRuntime* runtime, double seconds) {
    if (runtime) runtime->clock = seconds;
}

void doll_runtime_set_speaking(DollRuntime* runtime, int speaking) {
    if (runtime) runtime->speaking = speaking ? 1 : 0;
}

void doll_runtime_set_chapter(DollRuntime* runtime, const char* title) {
    if (!runtime) return;
    snprintf(runtime->chapter, sizeof runtime->chapter, "%s", title ? title : "");
}

void doll_runtime_set_mouth(DollRuntime* runtime, double mouth) {
    if (runtime) runtime->mouth = mouth;
}

void doll_runtime_set_speaker(DollRuntime* runtime, const char* name) {
    if (!runtime) return;
    snprintf(runtime->speaker, sizeof runtime->speaker, "%s", name ? name : "");
}

static Slot* find_slot(DollRuntime* runtime, const char* name) {
    int i;
    for (i = 0; i < DOLL_RT_SLOTS; i++) {
        if (runtime->slots[i].used && strcmp(runtime->slots[i].name, name) == 0) return &runtime->slots[i];
    }
    return NULL;
}

static Slot* take_slot(DollRuntime* runtime, const char* name) {
    Slot* slot = find_slot(runtime, name);
    int i;
    if (slot) return slot;
    for (i = 0; i < DOLL_RT_SLOTS; i++) {
        if (!runtime->slots[i].used) {
            runtime->slots[i].used = 1;
            snprintf(runtime->slots[i].name, sizeof runtime->slots[i].name, "%s", name);
            return &runtime->slots[i];
        }
    }
    return NULL;
}

int doll_runtime_load(DollRuntime* runtime, const char* self_name, const char* source, char* err, int err_len) {
    Slot* slot;
    DsProgram* program;
    if (err && err_len > 0) err[0] = 0;
    if (!runtime || !token_ok(self_name) || !source) {
        if (err && err_len > 0) snprintf(err, (size_t)err_len, "missing script");
        return -1;
    }
    program = ds_compile(source, err, err_len);
    if (!program) return -1;
    slot = take_slot(runtime, self_name);
    if (!slot) {
        ds_program_free(program);
        if (err && err_len > 0) snprintf(err, (size_t)err_len, "too many scripts");
        return -1;
    }
    ds_program_free(slot->program);
    slot->program = program;
    return 0;
}

int doll_runtime_load_file(DollRuntime* runtime, const char* self_name, const char* path, char* err, int err_len) {
    FILE* file;
    long n;
    char* buf;
    int rc;
    if (err && err_len > 0) err[0] = 0;
    if (!path) return -1;
    file = fopen(path, "rb");
    if (!file) {
        if (err && err_len > 0) snprintf(err, (size_t)err_len, "cannot open %s", path);
        return -1;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return -1;
    }
    n = ftell(file);
    if (n < 0 || n > DOLL_RT_SRC) {
        fclose(file);
        if (err && err_len > 0) snprintf(err, (size_t)err_len, "script is too large");
        return -1;
    }
    if (fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return -1;
    }
    buf = malloc((size_t)n + 1);
    if (!buf) {
        fclose(file);
        return -1;
    }
    if (n && fread(buf, 1, (size_t)n, file) != (size_t)n) {
        free(buf);
        fclose(file);
        return -1;
    }
    fclose(file);
    buf[n] = 0;
    rc = doll_runtime_load(runtime, self_name, buf, err, err_len);
    free(buf);
    return rc;
}

static const char* arg_str(const DsValue* value) {
    if (!value || value->kind != DS_STR || !value->s) return NULL;
    return value->s;
}

static int arg_num(const DsValue* value, double* out) {
    if (!value || value->kind != DS_NUM) return -1;
    *out = value->n;
    return 0;
}

static int host_fail(char* err, int err_len, const char* msg) {
    if (err && err_len > 0) snprintf(err, (size_t)err_len, "%s", msg);
    return -1;
}

static int play_named(DollRuntime* runtime, const char* name, int loop) {
    char path[1280];
    if (!name || !name[0] || strchr(name, '/')) return -1;
    if (loop && doll_engine_playing(runtime->engine, name)) return 0;
    if (runtime->sound_root[0]) {
        snprintf(path, sizeof path, "%s/%s.wav", runtime->sound_root, name);
        doll_engine_load_wav(runtime->engine, name, path);
    }
    return doll_engine_play(runtime->engine, name, loop, loop ? 0.55f : 1.f);
}

static int host_call(void* user, int id, int argc, DsValue* args, DsValue* out, char* err, int err_len) {
    DollRuntime* runtime = user;
    DollEngine* engine = runtime->engine;
    const char* text;
    double x = 0;
    double y = 0;
    double z = 0;
    double yaw = 0;
    double pitch = 0;
    float pos[3];
    float rot[3];
    float scale[3];
    float cam[5];
    char buf[128];
    (void)argc;
    ds_set_null(out);
    switch (id) {
    case DS_SAY:
    case DS_WHISPER:
    case DS_SHOUT:
        text = arg_str(&args[0]);
        if (!text) return host_fail(err, err_len, "expected text");
        return doll_engine_say(engine, id == DS_WHISPER ? "whisper" : id == DS_SHOUT ? "shout" : "say", runtime->self,
                               text);
    case DS_SPAWN:
        text = arg_str(&args[0]);
        if (!text || doll_engine_doll_spawn(engine, text) != 0) return host_fail(err, err_len, "spawn failed");
        return 0;
    case DS_DESPAWN:
        text = arg_str(&args[0]);
        if (!text) return host_fail(err, err_len, "expected a name");
        doll_engine_doll_despawn(engine, text);
        return 0;
    case DS_SET_POS:
    case DS_SET_ROT:
    case DS_SET_SCALE:
        text = arg_str(&args[0]);
        if (!text || arg_num(&args[1], &x) || arg_num(&args[2], &y) || arg_num(&args[3], &z))
            return host_fail(err, err_len, "expected a name and three numbers");
        if (id == DS_SET_POS) return doll_engine_doll_set_pos(engine, text, (float)x, (float)y, (float)z);
        if (id == DS_SET_ROT) return doll_engine_doll_set_rot(engine, text, (float)x, (float)y, (float)z);
        return doll_engine_doll_set_scale(engine, text, (float)x, (float)y, (float)z);
    case DS_SET_STANCE:
        text = arg_str(&args[0]);
        if (!text || !arg_str(&args[1]) || doll_engine_doll_set_stance(engine, text, arg_str(&args[1])) != 0)
            return host_fail(err, err_len, "stance failed");
        return 0;
    case DS_POS:
    case DS_ROT:
    case DS_SCALE:
        text = arg_str(&args[0]);
        if (!text || doll_engine_doll_get(engine, text, pos, rot, scale) != 0)
            return host_fail(err, err_len, "no such doll");
        if (id == DS_POS) ds_set_vec(out, pos[0], pos[1], pos[2]);
        else if (id == DS_ROT) ds_set_vec(out, rot[0], rot[1], rot[2]);
        else ds_set_vec(out, scale[0], scale[1], scale[2]);
        return 0;
    case DS_STANCE:
        text = arg_str(&args[0]);
        if (!text || doll_engine_doll_stance(engine, text, buf, (int)sizeof buf) != 0)
            return host_fail(err, err_len, "no such doll");
        return ds_set_str(out, buf);
    case DS_LOOP_SOUND:
        text = arg_str(&args[0]);
        if (!text || play_named(runtime, text, 1) != 0) return host_fail(err, err_len, "loop failed");
        return 0;
    case DS_PLAY_SOUND:
        text = arg_str(&args[0]);
        if (!text || play_named(runtime, text, 0) != 0) return host_fail(err, err_len, "play failed");
        return 0;
    case DS_STOP_SOUND:
        text = arg_str(&args[0]);
        if (!text) return host_fail(err, err_len, "expected a name");
        doll_engine_stop(engine, text);
        return 0;
    case DS_TEXT2D:
        text = arg_str(&args[0]);
        if (!text || !arg_str(&args[1]) || arg_num(&args[2], &x) || arg_num(&args[3], &y) ||
            doll_engine_text_set(engine, text, arg_str(&args[1]), DOLL_TEXT_SCREEN, (float)x, (float)y, 0.f) != 0)
            return host_fail(err, err_len, "text failed");
        return 0;
    case DS_TEXT3D:
        text = arg_str(&args[0]);
        if (!text || !arg_str(&args[1]) || arg_num(&args[2], &x) || arg_num(&args[3], &y) || arg_num(&args[4], &z) ||
            doll_engine_text_set(engine, text, arg_str(&args[1]), DOLL_TEXT_WORLD, (float)x, (float)y, (float)z) != 0)
            return host_fail(err, err_len, "text failed");
        return 0;
    case DS_CLEAR_TEXT:
        text = arg_str(&args[0]);
        if (!text) return host_fail(err, err_len, "expected a name");
        doll_engine_text_clear(engine, text);
        return 0;
    case DS_REGION:
        if (doll_engine_region_name(engine, buf, (int)sizeof buf) != 0) return host_fail(err, err_len, "no region");
        return ds_set_str(out, buf);
    case DS_SET_REGION:
        text = arg_str(&args[0]);
        if (!text || doll_engine_region_set(engine, text) != 0) return host_fail(err, err_len, "region failed");
        return 0;
    case DS_PARCEL:
        if (arg_num(&args[0], &x) || arg_num(&args[1], &y) ||
            doll_engine_parcel_at(engine, (float)x, (float)y, buf, (int)sizeof buf) != 0)
            return host_fail(err, err_len, "parcel failed");
        return ds_set_str(out, buf);
    case DS_SET_ANIM:
        text = arg_str(&args[0]);
        if (!text || !arg_str(&args[1]) || arg_num(&args[2], &x) ||
            doll_engine_anim_set(engine, text, arg_str(&args[1]), (int)x) != 0)
            return host_fail(err, err_len, "anim failed");
        return 0;
    case DS_ANIM: {
        int pri = 0;
        text = arg_str(&args[0]);
        if (!text || doll_engine_anim_get(engine, text, buf, (int)sizeof buf, &pri) != 0)
            return host_fail(err, err_len, "no such doll");
        return ds_set_str(out, buf);
    }
    case DS_CLOCK:
        ds_set_num(out, runtime->clock);
        return 0;
    case DS_SPEAKING:
        ds_set_bool(out, runtime->speaking);
        return 0;
    case DS_CHAPTER:
        return ds_set_str(out, runtime->chapter);
    case DS_MOUTH:
        ds_set_num(out, runtime->mouth);
        return 0;
    case DS_SPEAKER:
        return ds_set_str(out, runtime->speaker);
    case DS_IMPORT_PACK:
        text = arg_str(&args[0]);
        if (!text || !arg_str(&args[1]) || doll_engine_pack_load(engine, text, arg_str(&args[1])) != 0)
            return host_fail(err, err_len, "pack failed");
        return 0;
    case DS_SET_CAMERA:
        if (arg_num(&args[0], &x) || arg_num(&args[1], &y) || arg_num(&args[2], &z) || arg_num(&args[3], &yaw) ||
            arg_num(&args[4], &pitch) ||
            doll_engine_camera_set(engine, (float)x, (float)y, (float)z, (float)yaw, (float)pitch) != 0)
            return host_fail(err, err_len, "camera failed");
        return 0;
    case DS_CAMERA:
        if (doll_engine_camera_get(engine, cam) != 0) return host_fail(err, err_len, "camera failed");
        ds_set_vec(out, cam[0], cam[1], cam[2]);
        return 0;
    case DS_CAMERA_YAW:
    case DS_CAMERA_PITCH:
        if (doll_engine_camera_get(engine, cam) != 0) return host_fail(err, err_len, "camera failed");
        ds_set_num(out, id == DS_CAMERA_YAW ? cam[3] : cam[4]);
        return 0;
    case DS_ATTACH:
    case DS_HOLD: {
        int rc;
        text = arg_str(&args[0]);
        if (!text || !arg_str(&args[1])) return host_fail(err, err_len, id == DS_ATTACH ? "attach failed" : "hold failed");
        rc = id == DS_ATTACH ? doll_engine_doll_attach(engine, text, arg_str(&args[1]))
                             : doll_engine_doll_hold(engine, text, arg_str(&args[1]));
        if (rc == -2) return host_fail(err, err_len, "hand taken");
        if (rc != 0) return host_fail(err, err_len, id == DS_ATTACH ? "attach failed" : "hold failed");
        return 0;
    }
    case DS_ATTACH_POINT:
    case DS_HOLDS: {
        char point[32];
        char hands[8];
        text = arg_str(&args[0]);
        if (!text || doll_engine_doll_attach_get(engine, text, point, (int)sizeof point, hands, (int)sizeof hands) != 0)
            return host_fail(err, err_len, "no such doll");
        return ds_set_str(out, id == DS_ATTACH_POINT ? point : hands);
    }
    case DS_HAND:
        text = arg_str(&args[0]);
        if (!text || !arg_str(&args[1]) || arg_num(&args[2], &x) || arg_num(&args[3], &y) || arg_num(&args[4], &z) ||
            doll_engine_hand_set(engine, text, arg_str(&args[1]), (float)x, (float)y, (float)z) != 0)
            return host_fail(err, err_len, "hand failed");
        return 0;
    case DS_HAND_POS:
        text = arg_str(&args[0]);
        if (!text || !arg_str(&args[1]) || doll_engine_hand_get(engine, text, arg_str(&args[1]), pos) != 0)
            return host_fail(err, err_len, "hand failed");
        ds_set_vec(out, pos[0], pos[1], pos[2]);
        return 0;
    case DS_SET_POSE:
        text = arg_str(&args[0]);
        if (!text || arg_num(&args[1], &x) || arg_num(&args[2], &y) || arg_num(&args[3], &z) ||
            doll_engine_doll_set_pose(engine, text, (float)x, (float)y, (float)z) != 0)
            return host_fail(err, err_len, "pose failed");
        return 0;
    case DS_POSE:
        text = arg_str(&args[0]);
        if (!text || doll_engine_doll_pose(engine, text, pos) != 0) return host_fail(err, err_len, "no such doll");
        ds_set_vec(out, pos[0], pos[1], pos[2]);
        return 0;
    case DS_WEARER: {
        char wear[64];
        char* dot;
        snprintf(wear, sizeof wear, "%s", runtime->self);
        dot = strchr(wear, '.');
        if (dot) *dot = 0;
        return ds_set_str(out, wear);
    }
    default:
        return host_fail(err, err_len, "unknown call");
    }
}

int doll_runtime_event(DollRuntime* runtime, const char* self_name, const char* event, char* err, int err_len) {
    Slot* slot;
    int fn;
    DsHost host;
    DsValue result;
    int rc;
    if (err && err_len > 0) err[0] = 0;
    if (!runtime || !token_ok(self_name) || !event || !event[0]) return -1;
    slot = find_slot(runtime, self_name);
    if (!slot || !slot->program) {
        if (err && err_len > 0) snprintf(err, (size_t)err_len, "no script for %s", self_name);
        return -1;
    }
    fn = ds_find(slot->program, event);
    if (fn < 0) return 0;
    snprintf(runtime->self, sizeof runtime->self, "%s", self_name);
    host.user = runtime;
    host.builtin = host_call;
    rc = ds_call(slot->program, fn, &host, self_name, &result, err, err_len);
    ds_value_free(&result);
    return rc;
}

static int storage_dir(char* dst, int dst_len, const char* env_name, const char* leaf) {
    const char* env = getenv(env_name);
    const char* home;
    if (!dst || dst_len < 2) return -1;
    if (env && env[0]) {
        snprintf(dst, (size_t)dst_len, "%s", env);
        return 0;
    }
    home = getenv("DOLL_HOME");
    if (home && home[0]) {
        snprintf(dst, (size_t)dst_len, "%s/%s", home, leaf);
        return 0;
    }
    home = getenv("HOME");
    if (!home || !home[0]) return -1;
    snprintf(dst, (size_t)dst_len, "%s/Documents/Doll/%s", home, leaf);
    return 0;
}

int doll_runtime_projects_dir(char* dst, int dst_len) { return storage_dir(dst, dst_len, "DOLL_PROJECTS", "Projects"); }

int doll_runtime_templates_dir(char* dst, int dst_len) {
    return storage_dir(dst, dst_len, "DOLL_TEMPLATES", "Templates");
}
