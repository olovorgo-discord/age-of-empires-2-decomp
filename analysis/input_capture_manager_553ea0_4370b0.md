# Input-capture manager accessors

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Active-target getter at 0x00553EA0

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
[`input_capture_manager_get_553ea0_disassembly.txt`](input_capture_manager_get_553ea0_disassembly.txt).
The promoted source slice is
[`src/pc/render/input_capture_manager_get_553ea0.cpp`](../src/pc/render/input_capture_manager_get_553ea0.cpp).

A full-image scan for direct near transfers found 303 references to
`0x00553EA0`.

## Active-target setter at 0x004370B0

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
[`input_capture_manager_set_4370b0_disassembly.txt`](input_capture_manager_set_4370b0_disassembly.txt).
The promoted source slice is
[`src/pc/render/input_capture_manager_set_4370b0.cpp`](../src/pc/render/input_capture_manager_set_4370b0.cpp).

A full-image scan for direct near transfers found ten references to
`0x004370B0`, including both calls in the reconstructed `0x00562850` path.

## Calling conventions and layout

`0x00553EA0` is a 32-bit x86 const `thiscall` method with no stack argument.

- `ECX` holds the input-capture manager
- `EAX` returns the active-target pointer from manager `+0x04`
- Plain `RET` returns because there is no stack argument

`0x004370B0` is a 32-bit x86 non-const `thiscall` method with one stack
argument.

- `ECX` holds the input-capture manager
- `ESP + 0x04` holds a target pointer
- The method returns no value
- `RET 4` removes the target argument

The provisional reconstructed symbols are:

```text
?GetActiveTarget@InputCaptureManager@pc@aoe2@@QBEPAXXZ
?SetActiveTarget@InputCaptureManager@pc@aoe2@@QAEXPAX@Z
```

The manager used by `0x00562850` is the fixed global object at
`0x007861B8`. The name `InputCaptureManager` and the field name
`activeTarget004` are provisional; the original type and member names are not
yet known.

## Regression evidence

The focused Python red run failed on the exact missing production source:

```text
AssertionError: ('render', 'input_capture_manager_get_553ea0.cpp')
```

The 16-byte grouping, 14 instructions, and SHA-256 were pinned before
implementation.

With inert translation-unit scaffolds, the native link red reported both
intended unresolved methods:

```text
?GetActiveTarget@InputCaptureManager@pc@aoe2@@QBEPAXXZ
?SetActiveTarget@InputCaptureManager@pc@aoe2@@QAEXPAX@Z
```

The native test verifies that:

- The setter stores its argument at manager `+0x04`.
- The getter returns that field.
- The getter does not modify the field.
- The setter replaces an existing target.
- The setter clears the target when passed null.

The first green source-scope run failed because the general source assertion
required the phrase `Byte-equivalence verification is still pending`, while
these two methods have explicitly observed four-byte and ten-byte callable
sequences. The source checker now recognizes those exact opcode strings and
requires `Final linked-image placement remains pending.` for them. All other
sources continue to require the explicit byte-equivalence limitation.

The final focused gate passed:

```powershell
python -m flake8 tests\test_pc_target.py
python -m pytest -q tests\test_pc_target.py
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
| Public symbol | `?GetActiveTarget@InputCaptureManager@pc@aoe2@@QBEPAXXZ` | `?SetActiveTarget@InputCaptureManager@pc@aoe2@@QAEXPAX@Z` |
| `.text$mn` size | `0x04` bytes | `0x0A` bytes |
| Relocations | 0 | 0 |
| Observed bytes | `8B 41 04 C3` | `8B 44 24 04 89 41 04 C2 04 00` |
| Original callable bytes | `8B 41 04 C3` | `8B 44 24 04 89 41 04 C2 04 00` |

The MSVC object bytes reproduce the two original callable sequences exactly.
Final linked-image placement remains pending. The original global object's
full type and the surrounding input-manager behavior remain future
reconstruction targets.

The clean MSVC x86 build after adding these two accessors completed with exit
code 0. It reported 31 promoted PC-native source units, 1,201 production
reconstruction translation units, and 23 recovered and PC-native test
translation units. The graph executed 1,278 Ninja edges, passed all eight
PC-native CTest executables, verified all three pinned reference binaries, and
passed both retail-data checks.

## Relationship to reconstructed 0x00562850

`0x00562850` calls the getter to compare the manager's active target with
`this`. It is reconstructed in
[`input_capture_release_562850.md`](input_capture_release_562850.md). If they match, it calls the setter with null and invokes the
`USER32.ReleaseCapture` import slot at `0x0063539C`. Reconstructing these two accessors first made that cleanup routine
independently testable without weakening its direct-call behavior.
