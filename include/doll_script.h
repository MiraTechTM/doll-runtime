#ifndef DOLL_SCRIPT_H
#define DOLL_SCRIPT_H

#include "doll_engine.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Compat bind. The engine keeps the doll and the samples.
   A script tells it where to stand. The stage leaves a scripted channel alone.
   New code uses doll_runtime.h. These names stay so the old calls still compile. */

void doll_script_bind_engine(DollEngine* engine);
DollEngine* doll_script_engine(void);

void doll_script_set_sound_root(const char* directory);
int doll_script_loop_sound(const char* name);

int doll_script_spawn(const char* name);
void doll_script_despawn(const char* name);
int doll_script_move(const char* name, float x, float y, float z);
int doll_script_turn(const char* name, float rx, float ry, float rz);
int doll_script_resize(const char* name, float sx, float sy, float sz);
int doll_script_stance(const char* name, const char* stance);
int doll_script_place(const char* name, float x, float y, float z, float rx, float ry, float rz, float sx, float sy,
                      float sz);
int doll_script_at(const char* name, float pos[3], float rot[3], float scale[3]);
int doll_script_wrote(const char* name);

#ifdef __cplusplus
}
#endif

#endif
