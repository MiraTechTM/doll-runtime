#ifndef DOLL_RUNTIME_H
#define DOLL_RUNTIME_H

#include "doll_engine.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The runtime is the glue. It holds one engine, the show clock, and the
   compiled scripts. It does not open a window and it does not own a second
   doll table. The engine does. */

typedef struct DollRuntime DollRuntime;

DollRuntime* doll_runtime_create(DollEngine* engine);
void doll_runtime_destroy(DollRuntime* runtime);
DollEngine* doll_runtime_engine(DollRuntime* runtime);

/* Folder of loop wavs. A script calls dsLoopSound("rain") and the clip is
   <root>/rain.wav. The engine keeps the samples. */
void doll_runtime_set_sound_root(DollRuntime* runtime, const char* directory);

void doll_runtime_set_clock(DollRuntime* runtime, double seconds);
void doll_runtime_set_speaking(DollRuntime* runtime, int speaking);
void doll_runtime_set_chapter(DollRuntime* runtime, const char* title);
void doll_runtime_set_mouth(DollRuntime* runtime, double mouth);
void doll_runtime_set_speaker(DollRuntime* runtime, const char* name);

/* Compile source for one doll or prop. A later load replaces it.
   0 on success. err receives a message. */
int doll_runtime_load(DollRuntime* runtime, const char* self_name, const char* source, char* err, int err_len);
int doll_runtime_load_file(DollRuntime* runtime, const char* self_name, const char* path, char* err, int err_len);

/* Run init, start, stop, destroy, chapterStart, chapterEnd, always, pose,
   timer, attach, touch, or listen. A script with no such function is success.
   0 on success, -1 when the call fails. */
int doll_runtime_event(DollRuntime* runtime, const char* self_name, const char* event, char* err, int err_len);

/* $DOLL_PROJECTS, or $DOLL_HOME/Projects, or $HOME/Documents/Doll/Projects.
   Templates use $DOLL_TEMPLATES the same way. */
int doll_runtime_projects_dir(char* dst, int dst_len);
int doll_runtime_templates_dir(char* dst, int dst_len);

/* One spoken card from a markdown page. sound_secs is -1 when the card has
   no cue, 0 when the whole clip plays, and a positive number of seconds otherwise. */
typedef struct DollPageCue {
    char title[128];
    char speaker[64];
    char text[1024];
    char sound[32];
    float sound_secs;
    char call[128];
    char fence[1024];
} DollPageCue;

int doll_page_parse(const char* markdown, DollPageCue* out, int cap);

#ifdef __cplusplus
}
#endif

#endif
