# oppai-ng

Single file C89 implementation of an osu! difficulty and pp calculator.

- Upstream: https://github.com/Francesco149/oppai-ng
- Version: 4.1.0
- License: Unlicense (public domain), see `UNLICENSE`

`oppai.c` is used as a single header library: the declarations are at the
top of the file, the implementation is guarded by `OPPAI_IMPLEMENTATION`.
This project compiles the file once as a static library with
`OPPAI_IMPLEMENTATION` defined and includes the declaration-only part in
`src/engine/beatmap/RosuPP.cpp`.

Only the taiko gamemode is used by Taikos, the other modes are compiled in
because the file is vendored unmodified.
