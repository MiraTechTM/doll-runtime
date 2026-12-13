# Doll runtime

The glue. One engine, the show clock, the compiled scripts, the page parser, the DML widgets, and the project paths. It does not open a window and it does not own a second doll table.

```
make test
```

Expected lines: `script doll ok`, `sound ok`, `page ok`, `show ok`. The suite links `doll-engine` and `doll-script`.

| Header | Use |
| --- | --- |
| `include/doll_runtime.h` | New code. `DollRuntime`, page cues, storage |
| `include/doll_script.h` | Compat. The old `doll_script_*` names |

## Runtime

`doll_runtime_create` takes an engine the caller owns. `doll_runtime_destroy` frees scripts and does not free the engine. `doll_runtime_engine` returns that pointer.

```c
DollEngine* engine = doll_engine_create();
DollRuntime* runtime = doll_runtime_create(engine);
doll_runtime_set_sound_root(runtime, "/path/to/doll-assets/loops");
doll_runtime_load_file(runtime, "mira", "stage.ds", err, sizeof err);
doll_runtime_set_speaking(runtime, 0);
doll_runtime_event(runtime, "mira", "init", err, sizeof err);
doll_runtime_event(runtime, "mira", "always", err, sizeof err);
```

`doll_runtime_load` compiles source for one name. A later load replaces that program. `doll_runtime_load_file` reads the file and does the same. `0` is success.

`doll_runtime_event` runs a function of that name on that doll's program. The names the studio uses:

`init`, `start`, `stop`, `destroy`, `chapterStart`, `chapterEnd`, `always`, `pose`, `timer`, `attach`, `touch`, `listen`.

A program with no such function returns `0`. A missing program returns `-1`. `self` inside the function is the name passed here, so `dsSay` attributes the line to that doll.

Before the event, the client may set:

| Call | What `ds` reads |
| --- | --- |
| `doll_runtime_set_clock` | `dsClock` |
| `doll_runtime_set_speaking` | `dsSpeaking` |
| `doll_runtime_set_chapter` | `dsChapter` |
| `doll_runtime_set_mouth` | `dsMouth` |
| `doll_runtime_set_speaker` | `dsSpeaker` |

`dsWearer` is the doll id of `self`. A worn piece `russian.vodka` reads `russian`. `dsAttach`, `dsHold`, and `dsHand` write the doll row. The runtime does not keep a second attachment list.

`doll_runtime_set_sound_root` is the folder of loop and one-shot wavs. `dsLoopSound("rain")` loads `<root>/rain.wav`. The engine keeps the samples. A name that contains `/` is rejected. A loop that is already playing returns success and keeps its cursor. Loop gain is `0.55`. A one-shot plays at `1`.

The host in `src/runtime.c` is the only place a new `ds` call should touch the engine. The table of calls is in [../doll-script/README.md](../doll-script/README.md).

## Page marks

`doll_page_parse(markdown, out, cap)` fills `DollPageCue` cards and returns how many it wrote.

| Field | Cap | Meaning |
| --- | --- | --- |
| `title` | 128 | Last `# heading` |
| `speaker` | 64 | Who says the card |
| `text` | 1024 | Spoken words, marks removed |
| `sound` | 32 | Cue id. Empty when there is none |
| `sound_secs` | | `-1` no cue, `0` the whole clip, otherwise seconds |
| `call` | 128 | Function the cue names |
| `fence` | 1024 | The backtick block that belongs to this card. Not spoken |

The default speaker is Mira. A blank line flushes a card. The mark table, and how to add one, is in [../docs/modules.md](../docs/modules.md).

`[&applause 3]` stores `3`. The fade of the last second is the client's job when it plays the cue. `[&drum roll]` is stored as `drumroll`.

The studio calls this function. One parser.

## Storage

`doll_runtime_projects_dir` and `doll_runtime_templates_dir` resolve the folders. The ladder is in [../docs/storage.md](../docs/storage.md). The runtime does not create the directory and does not write a project.

## DML

Qt Quick module `Doll.Dml`, in `qml/Doll/Dml/`.

```
module Doll.Dml
PieMenu 1.0 PieMenu.qml
Glyph 1.0 Glyph.qml
```

PieMenu is the menu. Glyph is the icon set it draws. The client adds `doll-runtime/qml` to the QML import path and imports `Doll.Dml`.

PieMenu's surface: `items` (each with `text`, `tip`, `children`, `icon`), `title`, `openAt(x, y)`, signal `triggered(item)`. It imports Qt Quick and Qt Quick Controls.

A new widget goes in this folder and in `qmldir`. A textual `.dml` file, if one is added later, lowers to these types. It is not a second toolkit.

## Compat layer

`doll_script.h` is the old bind. `doll_script_bind_engine` stores one process-global `DollEngine*`. `doll_script_loop_sound`, `doll_script_move`, `doll_script_place`, and the rest forward to it. When nothing is bound, the old tests create a lazy engine. That leak is the old behavior, and `test_sound` still depends on it.

New code uses `DollRuntime`. Do not send the compat calls through the runtime. The two can point at different engines on purpose: a test may destroy the bound engine while the lazy one is a separate pointer.

`doll_script_set_sound_root` is the compat twin of `doll_runtime_set_sound_root`.

## Tests

| Binary | What it holds still |
| --- | --- |
| `test_script_doll` | Compat spawn, move, place, wrote-bits |
| `test_sound` | Same-name loop does not restart. A second name joins |
| `test_page` | Speakers, sounds, fences, the drum-roll alias |
| `test_show` | `stage` pose, text, chat, anim priority, then `hello.ds` |

`test_show` places mira at `-0.62, 0.16, 0`, stance `ground`, and checks that a later `place` does not overwrite the position. It sets talk at priority 4, then stand at priority 1, and checks that stand does not replace talk.

## License

MIT. See [LICENSE](LICENSE).
