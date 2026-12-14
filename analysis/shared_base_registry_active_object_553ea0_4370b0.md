# Shared-base registry active-object accessors

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Active-object getter at 0x00553EA0

- Inventory grouping `0x00553EA0` through `0x00553EB0`
- Callable code `0x00553EA0` through `0x00553EA3`
- Alignment NOP bytes `0x00553EA4` through `0x00553EAF`
- Grouping size 16 bytes
- Callable-code size 4 bytes
- Grouping instruction count 14
- Callable-code instruction count 2
- Grouping SHA-256 `EDFFA6A9AD2A86D361D0A1C1371CD7428D9DEB7C52CE700D1EFF366E73EC882D`
- Callable-code SHA-256 `F7E0208F5E988AE39C7A45DFDDBD12921D02F9C3DEB5695D4C534C8AB0CCDB0F`
- NOP-range SHA-256 `AB16A4264A14A2FD326C262E20AB7A8D0E67BC1658371FE45C446F311CDB6DBD`

The exact grouping listing is preserved in
[`shared_base_registry_get_active_object_553ea0_disassembly.txt`](shared_base_registry_get_active_object_553ea0_disassembly.txt).
The promoted source slice is
[`src/pc/render/shared_base_registry_get_active_object_553ea0.cpp`](../src/pc/render/shared_base_registry_get_active_object_553ea0.cpp).

A full-image scan for direct near transfers found 303 references to
`0x00553EA0`.

## Active-object setter at 0x004370B0

- Inventory grouping `0x004370B0` through `0x004370C0`
- Callable code `0x004370B0` through `0x004370B9`
- Alignment NOP bytes `0x004370BA` through `0x004370BF`
- Grouping size 16 bytes
- Callable-code size 10 bytes
- Grouping instruction count 9
- Callable-code instruction count 3
- Grouping SHA-256 `C527E3808437AF2A5E839F2A88B1A2D17D6A25569E476174E1625A3AB7988B3D`
- Callable-code SHA-256 `01CAAA228FE4F4C7FE4269994A79702B290762107C5E6B67C17E8D8525FC7585`
- NOP-range SHA-256 `FF35FFE14925642DA6F3A258B35811E08101C03F8B5DB346E5AFCCA448677564`

The exact grouping listing is preserved in
[`shared_base_registry_set_active_object_4370b0_disassembly.txt`](shared_base_registry_set_active_object_4370b0_disassembly.txt).
The promoted source slice is
[`src/pc/render/shared_base_registry_set_active_object_4370b0.cpp`](../src/pc/render/shared_base_registry_set_active_object_4370b0.cpp).

A full-image scan for direct near transfers found ten references to
`0x004370B0`, including both calls in the reconstructed `0x00562850` path.

## Calling conventions and unified layout

`0x00553EA0` is a 32-bit x86 const `thiscall` method with no stack argument.

- `ECX` holds the `SharedBaseRegistry`
- `EAX` returns the active `SharedBaseObject *` stored at `+0x04`
- Plain `RET` returns because there is no stack argument

`0x004370B0` is a 32-bit x86 non-const `thiscall` method with one stack
argument.

- `ECX` holds the `SharedBaseRegistry`
- `ESP + 0x04` holds a `SharedBaseObject *`
- The method returns no value
- `RET 4` removes the object argument

The public symbols after the evidence-driven unification are:

```text
?GetActiveObject@SharedBaseRegistry@pc@aoe2@@QBEPAXXZ
?SetActiveObject@SharedBaseRegistry@pc@aoe2@@QAEXPAUSharedBaseObject@23@@Z
```

These names are provisional reconstructions. The recovered field identity is
not provisional: `0x00560570`, `0x005602E0`, `0x00562850`, and these two
accessors all operate on the `+0x04` field of the fixed registry object at
`0x007861B8`.

## Why the two former types are one type

The earlier reconstruction temporarily called `0x007861B8` an
`InputCaptureManager`. That name was based only on `0x00562850` and its two
accessors.

The wider evidence shows a single `SharedBaseRegistry`:

- `0x00560570` passes a `SharedBaseObject` and reads the same `+0x04` field
  through a name lookup
- `0x005602E0` compares `+0x04`, `+0x08`, `+0x0C`, `+0x10`, and `+0x1C`
  against that object and clears every matching field
- `0x00562850` compares the same `+0x04` field with its receiver before
  calling `USER32.ReleaseCapture`
- `0x00560F60` sends one object through both `0x00560570` and
  `0x005602E0`, proving that this is one registry used throughout the cleanup
  sequence

The reconstruction therefore removed the separate `InputCaptureManager` type
and placed both accessors on `SharedBaseRegistry`.

The getter returns `void *` in C++. This preserves the raw pointer comparison
in `0x00562850`. The setter takes `SharedBaseObject *`, matching the recovered
registry field and avoiding an unchecked cast at the source level.

## Regression evidence

The first focused red run after changing the contract failed on the unified
names:

```text
AssertionError: shared_base_registry_get_active_object_553ea0_disassembly.txt
```

The source-scope test then demanded:

```text
'render', 'shared_base_registry_get_active_object_553ea0.cpp'
'render', 'shared_base_registry_set_active_object_4370b0.cpp'
```

The first unified setter implementation used an explicit cast from `void *`.
The focused source-scope test rejected that weaker field typing and required:

```text
reference004 = object;
```

The setter now accepts `SharedBaseObject *` directly.

The first native compile while widening the receiver type introduced an
`InputCaptureTarget` subtype before its complete `SharedBaseObject` base:

```text
error C2504: 'SharedBaseObject': base class undefined
```

The temporary subtype was then removed. The `+0x68` field is now modeled
directly inside the complete `SharedBaseObject`, whose recovered size is
`0xF8`. No behavior was changed by this declaration-order correction.

The final focused and native gates passed:

```powershell
python -m flake8 tests\test_pc_target.py
python -m pytest -q tests\test_pc_target.py
powershell -NoProfile -ExecutionPolicy Bypass -File tools\build_windows.ps1 -SkipAnalysis -SkipRetailData
ctest --test-dir build\windows-msvc-x86 --output-on-failure
```

Result:

```text
10 passed
100% tests passed, 0 tests failed out of 8
```

## Object evidence

| Property | Getter | Setter |
|---|---:|---:|
| Public symbol | `?GetActiveObject@SharedBaseRegistry@pc@aoe2@@QBEPAXXZ` | `?SetActiveObject@SharedBaseRegistry@pc@aoe2@@QAEXPAUSharedBaseObject@23@@Z` |
| `.text$mn` size | `0x04` bytes | `0x0A` bytes |
| Relocations | 0 | 0 |
| Observed bytes | `8B 41 04 C3` | `8B 44 24 04 89 41 04 C2 04 00` |
| Original callable bytes | `8B 41 04 C3` | `8B 44 24 04 89 41 04 C2 04 00` |

The MSVC object bytes reproduce the two original callable sequences exactly.
A later evidence-driven widening of `SharedBaseObject` to `0xF8` bytes and
promotion of `0x00560F60` did not change these two accessors. The clean MSVC
x86 build completed with 1,282 Ninja edges, 33 promoted PC-native units,
1,203 production reconstruction units, all eight PC-native CTest executables,
all three pinned reference binaries, and both retail-data checks. Final linked-image placement
remains pending.

## Relationship to reconstructed 0x00562850

`0x00562850` calls the getter to compare the registry's active object with
`this`. If they match, it calls the setter with null and invokes the
`USER32.ReleaseCapture` import slot at `0x0063539C`. It is reconstructed in
[`input_capture_release_562850.md`](input_capture_release_562850.md).

Reconstructing these two accessors first made that cleanup routine
independently testable without weakening its direct-call behavior.
