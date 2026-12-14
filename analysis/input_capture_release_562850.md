# Input-capture release

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

### Inventory grouping 0x00562850 through 0x00562890

- Grouping size 64 bytes
- Grouping instruction count 29
- Grouping SHA-256 `BB6C36B9C56B25572DBB7120F3F6DBF6EA7D71D58A5104A836FE665B5B4F2650`

The exact grouping listing is preserved in
[`input_capture_release_562850_disassembly.txt`](input_capture_release_562850_disassembly.txt).

The grouping contains two regions.

| Region | Range | Size | Instructions | SHA-256 |
|---|---|---:|---:|---|
| Input-capture cleanup method | `0x00562850` through `0x00562882` | 51 bytes | 16 | `EE69B3576E97AC79F653206352A3C8E3AB0F966896BB60AB2AA95E314B877E46` |
| Alignment NOP bytes | `0x00562883` through `0x0056288F` | 13 bytes | 13 | `AFF312C80E826834EED3E424180D0B1150CD49AB4454E19D6D9CD884A2178915` |

The final `RET` instruction is one byte at `0x00562882`. A full-image scan for
direct near transfers found 47 references to `0x00562850`, including the call
at `0x00560F6A`. The promoted source slice is
[`src/pc/render/input_capture_release_562850.cpp`](../src/pc/render/input_capture_release_562850.cpp).

## Calling convention

`0x00562850` is a 32-bit x86 non-const `thiscall` method with no stack
argument.

- `ECX` holds the input-capture receiver
- The method returns no value
- Plain `RET` returns without cleaning a stack argument

The provisional public symbol is:

```text
?ReleaseCapturedInput@SharedBaseObject@pc@aoe2@@QAEXXZ
```

## Recovered dependencies and object layout

The method uses the shared-base registry object at fixed address `0x007861B8`.

| Dependency | Purpose |
|---|---|
| `0x00553EA0` | Return the registry active object at `+0x04` |
| `0x004370B0` | Replace the registry active object at `+0x04` |
| `0x0063539C` | `USER32.ReleaseCapture` import slot |

The receiver uses the recovered `SharedBaseObject` layout:

| Receiver field | Offset |
|---|---:|
| Input-capture participation field | `+0x68` |

The field at `+0x68` is tested only for zero or non-zero. Its value is never
compared with the registry's active object. The registry object is compared with
the receiver pointer itself.

## Release behavior

When the field at receiver `+0x68` is null, the method returns without calling
either registry accessor or the import.

For a non-null `+0x68` value, the method performs these operations in order:

1. Read the fixed registry object at `0x007861B8`.
2. Call `0x00553EA0` to obtain the active object at registry `+0x04`.
3. Compare the returned target with the receiver pointer.
4. If they differ, skip the setter and the `ReleaseCapture` import.
5. If they match:
   1. Push zero.
   2. Restore `ECX` to the fixed registry object.
   3. Call `0x004370B0` to store null at registry `+0x04`.
   4. Indirectly call `USER32.ReleaseCapture` through IAT slot `0x0063539C`.
6. Store null at receiver `+0x68`.
7. Pop `ESI` and return.

Therefore a non-null receiver field is cleared in both the matching and
non-matching registry-object cases. The registry object and `ReleaseCapture` are
changed only in the matching case.

## Regression evidence

The first focused Python run failed on two points:

1. A mistyped grouping hash inserted `A510` where the image digest contains
   `A`. The digest had already been computed from the pinned image, so the
   expected value was corrected.
2. `src/pc/render/input_capture_release_562850.cpp` was missing.

After correcting the hash, the focused test produced the intended single red:

```text
AssertionError: ('render', 'input_capture_release_562850.cpp')
```

An inert translation-unit scaffold then produced the intended native link red:

```text
?ReleaseCapturedInput@SharedBaseObject@pc@aoe2@@QAEXXZ
```

The first implemented source failed one source-scope token because its comment
named the setter and import addresses but omitted the getter address
`0x00553EA0`. That dependency was added before the native test was allowed to
run.

The native test verifies:

- A null receiver `+0x68` field does not call `ReleaseCapture`.
- A non-null receiver field is cleared even when the registry object differs.
- A differing registry object is retained.
- A differing registry object does not call `ReleaseCapture`.
- A matching registry object is cleared before `ReleaseCapture` is called.
- `ReleaseCapture` is called while the receiver's `+0x68` field is still
  non-null.
- The receiver field is cleared after `ReleaseCapture` returns.
- Matching cleanup calls `ReleaseCapture` exactly once.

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

The final MSVC COFF object contains one public `.text$mn` section.

| Property | Value |
|---|---:|
| Public symbol | `?ReleaseCapturedInput@SharedBaseObject@pc@aoe2@@QAEXXZ` |
| `.text$mn` size | `0x31` bytes |
| Instructions | 15 |
| Relocations in `.text$mn` | 5 |

The original callable is `0x33` bytes and contains 16 instructions. The
reconstruction is two bytes smaller because MSVC emits one four-byte
`CMP DWORD PTR [ESI + 0x68], 0`, while the original emits a three-byte load
into `EAX` followed by a two-byte `TEST EAX, EAX`.

The five `.text$mn` relocations are:

1. `DIR32` for the fixed registry object before the getter call.
2. `REL32` for `SharedBaseRegistry::GetActiveObject`.
3. `DIR32` for the fixed registry object before the setter call.
4. `REL32` for `SharedBaseRegistry::SetActiveObject`.
5. `REL32` for `_Import_ReleaseCapture_0063539C@0`.

The original embeds `0x007861B8` directly and calls through the IAT slot at
`0x0063539C`. The reconstruction models the global object as an address-named
external symbol and the import as an address-named function seam. These are
object-model differences, and machine-code equivalence remains pending.

The object preserves the non-const `thiscall` ABI, void return, plain `RET`,
receiver offset `+0x68`, fixed-registry dependency, getter-before-comparison
order, setter-before-import order, import-before-local-clear order, and the
distinction between matching and non-matching registry objects.

The latest clean MSVC x86 build, after adding `0x00560F60`, completed with
exit code 0. It reported 33 promoted PC-native source units, 1,203 production
reconstruction translation units, and 23 recovered and PC-native test
translation units. The graph executed 1,282 Ninja edges, passed all eight
PC-native CTest executables, verified all three pinned reference binaries, and
passed both retail-data checks. Moving the method did not change its `0x31`
byte object size, five relocations, or observable behavior.

## Limits

`capturedInput068` and `reference004` are provisional names. The original type
and member names are not yet recovered. `0x00560F60` is reconstructed in
[`shared_base_object_destroy_560f60.md`](shared_base_object_destroy_560f60.md),
but the two calls in `0x00418810` still route through the
`InvokeSharedBaseCleanup_00560F60` test seam.
