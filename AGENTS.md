# doll-runtime

Glue. One `DollEngine`, the scripts, the page parser, DML, and the storage paths.

- Do not keep a second doll table, a mixer, or a copy of pose. The engine owns those. Read them back through `doll_engine.h`.
- New code uses `DollRuntime` and `doll_runtime.h`. `doll_script.h` is the compat bind, a process-global pointer. Do not route it through `DollRuntime`. The lazy engine in the compat layer stays, including its leak in `test_sound`.
- Host calls live in `src/runtime.c`. A new `ds` name also needs a row in `doll-script`. Copy strings before returning.
- Page marks have one parser, `doll_page_parse`. The studio calls it. Do not port `Doll_org/doll/src/app/page.cpp` as a second reader.
- PieMenu and Glyph stay in `qml/Doll/Dml/`. Do not fork a second pie menu or a second icon font. Register engine-facing state as a QML singleton in the client, the way `Studio` is registered.
- This library does not open a window and does not start `speak.py`.

`make test` is the check.
