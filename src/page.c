#include "doll_runtime.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct PageBuild {
    char title[128];
    char stack[8][64];
    int depth;
    char text[1024];
    int text_n;
    char sound[32];
    float sound_secs;
    char call[128];
    char fence[1024];
    int fence_n;
    int in_fence;
    DollPageCue* out;
    int cap;
    int count;
} PageBuild;

static void copy_fit(char* dst, size_t cap, const char* src) {
    size_t i = 0;
    if (!src) src = "";
    if (cap == 0) return;
    while (src[i] && i + 1 < cap) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}

static void clear_body(PageBuild* page) {
    page->text[0] = 0;
    page->text_n = 0;
    page->sound[0] = 0;
    page->sound_secs = -1.f;
    page->call[0] = 0;
    page->fence[0] = 0;
    page->fence_n = 0;
}

static void flush(PageBuild* page) {
    DollPageCue* cue;
    if (page->text_n == 0 && !page->sound[0] && !page->call[0] && page->fence_n == 0) return;
    if (page->count >= page->cap) return;
    cue = &page->out[page->count++];
    memset(cue, 0, sizeof *cue);
    snprintf(cue->title, sizeof cue->title, "%s", page->title);
    snprintf(cue->speaker, sizeof cue->speaker, "%s", page->stack[page->depth]);
    snprintf(cue->text, sizeof cue->text, "%s", page->text);
    snprintf(cue->sound, sizeof cue->sound, "%s", page->sound);
    cue->sound_secs = page->sound_secs;
    snprintf(cue->call, sizeof cue->call, "%s", page->call);
    snprintf(cue->fence, sizeof cue->fence, "%s", page->fence);
    clear_body(page);
}

static void add_text(PageBuild* page, const char* word, int n) {
    int i;
    if (n <= 0) return;
    if (page->text_n > 0 && page->text_n + 1 < (int)sizeof page->text) page->text[page->text_n++] = ' ';
    for (i = 0; i < n && page->text_n + 1 < (int)sizeof page->text; i++) page->text[page->text_n++] = word[i];
    page->text[page->text_n] = 0;
}

static void set_speaker(PageBuild* page, const char* name) {
    if (!name || !name[0]) return;
    if (strcmp(page->stack[page->depth], name) == 0) return;
    flush(page);
    if (page->depth + 1 < 8) {
        page->depth++;
        snprintf(page->stack[page->depth], sizeof page->stack[page->depth], "%s", name);
    } else {
        snprintf(page->stack[page->depth], sizeof page->stack[page->depth], "%s", name);
    }
}

static void pop_speaker(PageBuild* page) {
    flush(page);
    if (page->depth > 0) page->depth--;
}

static void set_sound(PageBuild* page, const char* name, float secs) {
    if (page->sound[0]) flush(page);
    copy_fit(page->sound, sizeof page->sound, name);
    page->sound_secs = secs;
}

static void set_call(PageBuild* page, const char* name) {
    if (page->call[0]) flush(page);
    snprintf(page->call, sizeof page->call, "%s", name);
}

static void add_fence(PageBuild* page, const char* line) {
    size_t n = strlen(line);
    size_t i;
    if (page->fence_n > 0 && page->fence_n + 1 < (int)sizeof page->fence) page->fence[page->fence_n++] = '\n';
    for (i = 0; i < n && page->fence_n + 1 < (int)sizeof page->fence; i++) page->fence[page->fence_n++] = line[i];
    page->fence[page->fence_n] = 0;
}

static void take_mark(PageBuild* page, const char* body) {
    char name[128];
    int n = 0;
    const char* p = body;
    while (*p == ' ') p++;
    if (p[0] == '@') {
        char call[128];
        int cn = 0;
        int saw_bang = 0;
        p++;
        while (*p == ' ') p++;
        while (*p && *p != '!' && *p != ']' && *p != ' ' && n + 1 < (int)sizeof name) name[n++] = *p++;
        name[n] = 0;
        while (*p == ' ') p++;
        if (*p == '!') {
            saw_bang = 1;
            p++;
            while (*p == ' ') p++;
            while (*p && *p != ']' && cn + 1 < (int)sizeof call) call[cn++] = *p++;
            call[cn] = 0;
        }
        if (name[0]) set_speaker(page, name);
        if (saw_bang && call[0]) set_call(page, call);
        return;
    }
    if (p[0] == '/' && (p[1] == 0 || p[1] == ' ')) {
        pop_speaker(page);
        return;
    }
    if (p[0] == '&') {
        char raw[64];
        int rn = 0;
        char last[32];
        int ln = 0;
        float secs = 0.f;
        int has_num = 0;
        p++;
        while (*p == ' ') p++;
        while (*p && *p != ']' && rn + 1 < (int)sizeof raw) raw[rn++] = *p++;
        while (rn > 0 && raw[rn - 1] == ' ') rn--;
        raw[rn] = 0;
        for (n = rn - 1; n >= 0 && raw[n] != ' '; n--) last[ln++] = raw[n];
        last[ln] = 0;
        for (n = 0; n < ln / 2; n++) {
            char swap = last[n];
            last[n] = last[ln - 1 - n];
            last[ln - 1 - n] = swap;
        }
        if (ln > 0 && (isdigit((unsigned char)last[0]) || last[0] == '.')) {
            char* stop = NULL;
            secs = strtof(last, &stop);
            if (stop && *stop == 0) {
                has_num = 1;
                if (rn > ln) raw[rn - ln - 1] = 0;
            }
        }
        if (strcmp(raw, "drum roll") == 0) snprintf(raw, sizeof raw, "drumroll");
        if (!has_num) secs = 0.f;
        if (raw[0]) set_sound(page, raw, secs);
        return;
    }
    if (p[0] == '!') {
        p++;
        while (*p == ' ') p++;
        while (*p && *p != ']' && *p != '(' && n + 1 < (int)sizeof name) {
            if (*p == ' ') break;
            name[n++] = *p++;
        }
        name[n] = 0;
        if (name[0]) set_call(page, name);
    }
}

static void scan_line(PageBuild* page, const char* line) {
    const char* p = line;
    char word[256];
    int n = 0;
    while (*p == ' ' || *p == '\t') p++;
    if (p[0] == '`' && p[1] == '`' && p[2] == '`') return;
    if (p[0] == '#') {
        while (*p == '#') p++;
        while (*p == ' ') p++;
        flush(page);
        copy_fit(page->title, sizeof page->title, p);
        return;
    }
    if (isupper((unsigned char)p[0])) {
        int i = 0;
        char who[64];
        while (isalpha((unsigned char)p[i]) && i + 1 < (int)sizeof who) {
            who[i] = p[i];
            i++;
        }
        who[i] = 0;
        if (i > 0 && p[i] == ':') {
            set_speaker(page, who);
            p += i + 1;
            while (*p == ' ') p++;
        }
    }
    while (*p) {
        if (*p == '[') {
            const char* end;
            char body[160];
            int bn;
            if (n) {
                add_text(page, word, n);
                n = 0;
            }
            end = strchr(p, ']');
            if (!end) {
                p++;
                continue;
            }
            bn = (int)(end - (p + 1));
            if (bn >= (int)sizeof body) bn = (int)sizeof body - 1;
            memcpy(body, p + 1, (size_t)bn);
            body[bn] = 0;
            take_mark(page, body);
            p = end + 1;
            continue;
        }
        if (*p == ' ' || *p == '\t') {
            if (n) {
                add_text(page, word, n);
                n = 0;
            }
            p++;
            continue;
        }
        if (n + 1 < (int)sizeof word) word[n++] = *p;
        p++;
    }
    if (n) add_text(page, word, n);
}

int doll_page_parse(const char* markdown, DollPageCue* out, int cap) {
    PageBuild page;
    const char* p;
    if (!markdown || !out || cap <= 0) return 0;
    memset(&page, 0, sizeof page);
    page.out = out;
    page.cap = cap;
    page.sound_secs = -1.f;
    snprintf(page.stack[0], sizeof page.stack[0], "Mira");
    p = markdown;
    while (*p) {
        char line[1024];
        int n = 0;
        int fence_mark;
        while (*p && *p != '\n' && n + 1 < (int)sizeof line) {
            if (*p != '\r') line[n++] = *p;
            p++;
        }
        line[n] = 0;
        if (*p == '\n') p++;
        fence_mark = strncmp(line, "```", 3) == 0;
        if (fence_mark) {
            page.in_fence = !page.in_fence;
            continue;
        }
        if (page.in_fence) {
            add_fence(&page, line);
            continue;
        }
        if (line[0] == 0) {
            flush(&page);
            continue;
        }
        scan_line(&page, line);
    }
    flush(&page);
    return page.count;
}
