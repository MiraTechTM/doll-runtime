#include "doll_runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails;

static void check(int cond, const char* message) {
    if (!cond) {
        fprintf(stderr, "page fail: %s\n", message);
        fails++;
    }
}

int main(void) {
    DollPageCue cues[8];
    int n;
    char dir[512];

    n = doll_page_parse("[@Witch] One.\n\nStill the witch.\n\n[@Mira] Now Mira.\n", cues, 8);
    check(n == 3, "three cards");
    if (n == 3) {
        check(strcmp(cues[0].speaker, "Witch") == 0 && strcmp(cues[0].text, "One.") == 0, "witch one");
        check(strcmp(cues[1].speaker, "Witch") == 0 && strcmp(cues[1].text, "Still the witch.") == 0, "still witch");
        check(strcmp(cues[2].speaker, "Mira") == 0 && strcmp(cues[2].text, "Now Mira.") == 0, "now mira");
    }

    n = doll_page_parse("[@Witch] The wand is awake. [!spark]\n", cues, 8);
    check(n == 1 && strcmp(cues[0].call, "spark") == 0 && strcmp(cues[0].text, "The wand is awake.") == 0, "spark");

    n = doll_page_parse("[&applause 3]\nThank you.\n", cues, 8);
    check(n == 1 && strcmp(cues[0].sound, "applause") == 0 && cues[0].sound_secs == 3.f &&
              strcmp(cues[0].text, "Thank you.") == 0,
          "applause");

    n = doll_page_parse("# Flying\n\n[@Mira] Up.\n", cues, 8);
    check(n == 1 && strcmp(cues[0].title, "Flying") == 0 && strcmp(cues[0].text, "Up.") == 0, "heading");

    n = doll_page_parse("Hello.\n", cues, 8);
    check(n == 1 && strcmp(cues[0].speaker, "Mira") == 0 && strcmp(cues[0].text, "Hello.") == 0, "default mira");

    n = doll_page_parse("[@Witch] Hi. [/] Back.\n", cues, 8);
    check(n == 2 && strcmp(cues[0].speaker, "Witch") == 0 && strcmp(cues[1].speaker, "Mira") == 0 &&
              strcmp(cues[1].text, "Back.") == 0,
          "close tag");

    n = doll_page_parse("[&drum roll]\n", cues, 8);
    check(n == 1 && strcmp(cues[0].sound, "drumroll") == 0 && cues[0].sound_secs == 0.f, "drumroll");

    n = doll_page_parse("Before.\n\n```\nfn greet()\n  dsSay(\"hello\")\nend\n```\n", cues, 8);
    check(n == 2 && strcmp(cues[0].text, "Before.") == 0 && strstr(cues[1].fence, "dsSay") != NULL, "fence");

    check(doll_runtime_projects_dir(dir, (int)sizeof dir) == 0, "projects dir");
    check(strstr(dir, "Documents/Doll/Projects") != NULL || getenv("DOLL_PROJECTS") != NULL, dir);

    if (fails) return 1;
    printf("page ok\n");
    return 0;
}
