# zlib + toolchains_llvm `c_standard` reproducer

Minimal reproducer for `zlib@1.3.2` failing to compile `gzread.c` / `gzwrite.c` when `toolchains_llvm` sets a strict ISO C standard (e.g. `c_standard = {"": "c2y"}`) without `-DZ_HAVE_UNISTD_H` / `-D_DEFAULT_SOURCE`.

## Reproduce

```sh
bazel build @zlib//:z
```
