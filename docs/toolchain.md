# Toolchain

**Status.** The local PC target and its readable image are identified and a modern MSVC x86 reconstruction build is verified. Original PC byte matching still needs the historical Visual C++ 6.0 toolchain and a trusted function map. The legacy `configure.py` route remains intentionally strict about original compilers.

## What the build needs

| Platform | Compiler                 | Assembler / linker       | How it is provided                       |
|----------|--------------------------|--------------------------|------------------------------------------|
| PC       | Visual C++ 6.0 family, historical build still needed | MSVC 6 `link`, PDB output | `--compilers <DIR>`. Historical tooling is user-supplied. |
| PC       | MSVC 14.50 for x86 | CMake and Ninja | Used by `tools/build_windows.ps1` for the verified reconstruction corpus. |
| PC       | (run under wibo on Linux) | wibo 1.2.0 (auto-downloaded) | `ninja tools`                        |
| PS2      | EE GCC (version TBD)     | MIPS binutils 2.45       | `--compilers <DIR>` for EE GCC. binutils is downloaded. |

`configure.py` refuses to run without `--compilers` (see `require_toolchain`),
because the Microsoft and EE toolchains are licensed. The MIPS binutils is
downloaded from the `dbalatoni13/mips-binutils` release (see `mips_binutils_url`
in `tools/download_tool.py`). It is a generic MIPS binutils, not the original EE
toolchain.

## Splitting the PC binary needs IDA exports

The PC split uses `delink` v0.16.1, downloaded from `dbalatoni13/delink` (see
`delink_url` in `tools/download_tool.py`). It runs `delink ida-split` on the
exe, and that command reads two files exported from IDA Pro:

- `config/<VERSION>/symbols.json`: the IDA database export (`delink_ida_version`)
- `config/<VERSION>/splits.json`: function and section ranges per source unit

Neither file can be generated from the binary alone. Until both exist, `ninja`
stops with:

```
ninja: error: rebuilding 'build.ninja': 'config/<VERSION>/splits.json', needed by ..., missing and no known rule to make it
```

This is expected for a fresh bootstrap. IDA Pro is commercial, so the PC target
depends on access to it, or to an equivalent exporter that writes the same
format.

The PS2 split does not need IDA. `splat` reads `config.yml` directly, and its
`ninja -n` dry run resolves.

## Identified local PC target and toolchain evidence

The retail expansion loader has the following properties.

| Property | Value |
|---|---|
| Image size | 344,863 bytes |
| SHA-256 | `83F79C176160C2F246BB61ADBAE665753AFF66DCFB72011FBE9D8D5F225E6B9F` |
| Linker | 5.10 |
| Executable sections | `.txt`, `.text`, `.txt2` |
| Code size | About 159 KB |

The protected retail `.icd` has the following properties.

| Property | Value |
|---|---|
| Image size | 2,699,309 bytes |
| SHA-256 | `A57EE3B6B2A0E5AC566DB215F846E73FC659E69FA0CAAF72E111167777514E11` |
| Linker | 6.0 |
| PE timestamp | 997471212 |
| Executable sections | `.text`, `THIS_COD` |
| Protected `.text` entropy | 8.000 |
| Rich compiler build | 8447 |

A direct file comparison against the readable local 1.0c image shows 2,442,480 differing bytes out of 2,699,309. The differing bytes cover 90.485 percent of the file and coincide with the executable and SafeDisc-related sections. This resolves the earlier loader-versus-game ambiguity for this installation.

The readable local image is now `target_path` in `config/AGE2_X1_1_0C_EN/config.yml`.

| Property | Value |
|---|---|
| Image size | 2,699,309 bytes |
| SHA-256 | `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E` |
| Image base | `0x00400000` |
| Entry point | `0x00617522` |
| `.text` virtual size | 2,257,305 bytes |
| `THIS_COD` virtual size | 47,481 bytes |
| Readable `.text` entropy | 6.514 |
| String-backed semantic anchor candidates | 122 |

The Rich header points to the Visual C++ 6.0 family, with compiler build 8447, MASM 6.13/6.14, and cvtres 1735. The exact original optimization flags have not yet been reproduced. The current modern build uses MSVC 14.50 for x86 with `include/reconstruction_compat.h`. That build proves the recovered corpus compiles, and it does not by itself establish byte equivalence with the original image.

The highest-value remaining PC toolchain work is acquiring or identifying an exact Visual C++ 6.0 installation, reproducing the original optimizer settings, and validating reconstructed functions against the readable image with objdiff.

## Identifying the PS2 compiler

The ELF `.comment` section records the compiler version string:

```sh
readelf -p .comment orig/SLES-50282/AOK.ELF
readelf -S orig/SLES-50282/AOK.ELF | grep -E 'symtab|debug'
```

- **Result for SLES-50282 (`AOK.ELF` / `EN/AGE2_PS2.ELF`): Hybrid Toolchain Architecture:**
  - Detailed binary instruction analysis revealed that `AOK.ELF` combines two distinct toolchains linked by Metrowerks Linker (`mwldps2.exe`):
    1. **Age of Empires II Game Code (`0x137800` – `0x380000`, ~2.4 MB C++):**
       - **Compiler:** Metrowerks CodeWarrior for PlayStation 2, compiler version 2.3.1.01 (`mwccps2.exe`).
       - **Optimisation flags:** `-O3 -inline on -msext on -char signed -sym off -Iinclude -lang=c++`.
       - **Characteristics:** Uses 128-bit quadword register saving (`sq`/`lq`) in stack frames, `paddub $dst, $src, $zero` for 128-bit moves, and Metrowerks C++ ABI/symbol mangling. Delay-slot filling requires `-O3` (or `-opt level=3`).
       - **Inline assembly note:** MWCCPS2 rejects GNU-style `%hi(symbol)` and `%lo(symbol)` operands in inline assembly. Existing matching sources therefore use literal `.word` encodings for address loads when necessary; this can preserve instruction bytes but does not preserve the reference object's relocation metadata.
       - **Standalone assembly exception:** When relocation metadata is part of the matching target, use a `.s` source assembled by the project's GNU assembler. The matching stream, tactical-AI, and build-AI modules now use this route where needed; for example, `src/sub_list_action_save.s` preserves the reference `R_MIPS_HI16`/`R_MIPS_LO16` entries for `D_10B68F0` while retaining the exact instruction bytes. Keep this limited to cases where MWCC inline assembly cannot express the required relocations.
       - **Verification:**
         - `ScreenObj::AspectRatio()` (`src/screen_obj.cpp`): **100.0% byte-for-byte match** (24 bytes, FPU `div.s` scheduled in `jr $ra` delay slot).
         - `BaseList::Reset()` (`src/base_list.cpp`): **100.0% byte-for-byte match** (12 bytes, virtual method).
         - `BaseList::Clear()` (`src/base_list.cpp`): **100.0% byte-for-byte match** (44 bytes, 128-bit frame saves and quadword register restoration).
    2. **KCET Hardware Abstraction Layer (`0x100000` – `0x137800`, ~73 KiB C):**
       - **Compiler:** Sony PlayStation 2 SDK 1.6.5 EE-GCC 2.9-991111 (`ee-gcc.exe`).
       - **Optimisation flags:** `-O2 -G0 -Iinclude`.
       - **Characteristics:** Uses standard 64-bit doubleword register saving (`sd`/`ld`) with GCC delay-slot scheduling.
       - **Verification:**
         - 9 functions (332 bytes) in `kt_mouse.c` matched at **100.0% byte-for-byte** with EE-GCC 2.9-991111 (`func_00134F18`, `func_00134F20`, `func_00134F50`, `func_00134F90`, `func_00134FB8`, `func_00135BE8`, `func_00135D60`, `func_00135D98`, `func_00135DA0`).
  - Distribution: Available from decomp.me/compilers archive (`mwcps2-2.3.3-000906.tar.gz` and `ee-gcc2.9-991111.tar.gz`).
  - Runner: `wibo` 1.2.0 runs both `mwccps2.exe` and `ee-gcc.exe` natively on Linux x86_64 without full Wine installation.

## Expected `--compilers` layout

`--compilers <DIR>` points at the directory the compiler binaries come from. For
PC this is the Microsoft tools root, so `cl.exe` and `link.exe` are inside it.
For PS2 it contains `PS2/mwcc-2.3.1.01` and `PS2/ee-gcc2.9-991111`.

`configure.py` automatically detects and defaults to `compilers/` if present in the
repository root, making `--compilers` optional once tools are installed.

To install the PS2 compilers automatically:
```sh
.venv/bin/python tools/download_tool.py mwccps2 compilers/PS2/mwcc-2.3.1.01
.venv/bin/python tools/download_tool.py ee-gcc compilers/PS2/ee-gcc2.9-991111
```

The `compilers/` directory is gitignored and must never be committed.

## Checklist before any object is added

- [x] Local PC images identified, pinned, and verified with SHA-1 and SHA-256
- [x] Modern MSVC x86 reconstruction build verified
- [~] Historical Visual C++ 6.0 compiler and original optimization flags still
      need reproduction for byte matching
- [~] Seven PC-native render routines at `0x00419400`, `0x00419E40`, `0x00419E60`,
      `0x00419F00`, `0x00419F40`, `0x0041A440`, and `0x0041A470` were translated to C++. Their
      native behavior test passes, and byte-equivalence verification is still
      pending
- [x] PS2 compiler identified from `.comment`, `linker_version` updated (`MW MIPS C Compiler 2.3.1.01`)
- [x] PS2 compiler downloaded and verified (`compilers/PS2/mwcc-2.3.1.01/mwccps2.exe` and `compilers/PS2/ee-gcc2.9-991111` with wibo)
- [x] Optimisation and debug flags confirmed by compiling known functions and
      matching 100% against the original binary in objdiff (MWCC `-O3` for C++ game code and EE-GCC `-O2 -G0` for KCET C code)
- [x] `--compilers` path and automatic detection documented
