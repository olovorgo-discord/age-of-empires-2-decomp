# Shared-base registry selection and deletion 0x00560320 through 0x005606B0

This slice reconstructs four 32-bit thiscall methods in the shared-base and
screen-registry family. The names are provisional because the readable image
has no RTTI or exported symbol table.

| Callable | Grouping | Bytes | Instructions | SHA-256 |
|---|---|---:|---:|---|
| `0x00560320` through `0x00560364` | through `0x00560370` | 80 | 31 | `65AD8776B139B3D511FAE759D5F013658712D94539DD21898BAEFFFB17CF007A` |
| `0x00560490` through `0x005604BB` | through `0x005604C0` | 48 | 25 | `D2E5D7DAF5210F35F1010F1D9E0121DA9073B64CE5393DF95F32EC5BB236D754` |
| `0x00560510` through `0x00560569` | through `0x00560570` | 96 | 44 | `F00671031F18F3AAAB7D6F2903FF0286897580F3CAA8FA99E2937EE6C22BD236` |
| `0x005606B0` through `0x0056070A` | through `0x00560710` | 96 | 37 | `8D235E8F14249255E0C3D1FF1AB277242F1D09A37B73AB8A923CC09305830CA8` |
| `0x004392D0` through `0x004392D7` | through `0x004392E0` | 16 | 9 | `7A5CFDC09810A355C63713540AE122EBD582FCD6B27C3D2E25B50CBEE36696CB` |

The first four callables are reconstructed. `0x004392D0` is pinned and
represented by the direct write at selected object `+0x08` inside
`0x00560490`.

## 0x00560320 SelectObjectByName

The original callable ends with `RET 8`, so it takes one 16-bit-code-unit name
and one additional 32-bit stack argument. It walks the reconstructed registry
node search at `0x00560600`.

A null or missing name returns zero without modifying the registry. On a hit
it reads the object reference at `+0x04`, calls captured-input cleanup at
`0x00562850` when that reference is non-null, clears `+0x0C`, clears `+0x08`,
and forwards the found object plus the original second argument to
`SelectObject` at `0x005606B0`. It then returns one.

The method does not change the node count at `+0x18`, the sentinel at `+0x14`,
or the reference at `+0x04`.

The second argument is represented as `void *postSelection`. Callers pass raw
32-bit values, including zero, and `0x005606B0` tests it only for zero or
non-zero before calling `0x00560490`.

## 0x005606B0 SelectObject

This selection method takes the new object and `postSelection` as stack
arguments and returns with `RET 8`.

Its exact state transitions are:

1. Read the currently selected object from registry `+0x10`.
2. Store that old object at new object `+0x04`, reproducing the write made by
   `0x004370B0`.
3. If the old object is non-null, call its vtable slot `+0xD0` with state `0`.
4. Store the new object at registry `+0x10`.
5. Call the new object's vtable slot `+0xD0` with state `1`.
6. Call the new object's vtable slot `+0x20` with argument `2`.
7. Read the window handle from `0x007911D8`.
8. Call `USER32!UpdateWindow` through IAT entry `0x006352B4`.
9. Test `postSelection`. If it is non-null, call `0x00560490`.
10. Return without setting an explicit result.

The import at `0x006352B4` is confirmed as `USER32.dll!UpdateWindow`.

The raw vtable slots are represented with `SharedBaseObject` member-function
callbacks. The native test fills raw vtables at offsets `+0xD0` and `+0x20`
and verifies the exact receiver and argument sequence. Callback storage is
sized to the full pointer-to-member representation and copies the raw vtable
word into its first pointer word. This supports four-byte MSVC member pointers
without assuming that every 32-bit C++ ABI uses the same representation. It
also preserves the member calling convention without adding a
compiler-generated vtable pointer to the reconstructed `0xF8`-byte object
layout.

## 0x00560490 RefreshObjectSelection

This method takes no stack argument and returns with plain `RET`. It reads
the prior object from registry `+0x0C` and the selected object from `+0x10`.

When the prior object is null, the selected object is copied to `+0x0C`. When
the two objects differ, the prior object is stored at selected object
`+0x08`, reproducing the write made by `0x004392D0`, and the selected object is
copied to `+0x0C`. When the two objects are equal, the same assignment leaves
`+0x0C` unchanged in effect.

The reconstructed call order in `SelectObjectByName` matters. `0x00560320`
clears `+0x0C` before `0x005606B0` runs. With a non-null transition argument,
`0x00560490` then copies the new selected object back into `+0x0C` and leaves
the new object's `+0x08` field unchanged from its pre-selection value.

## 0x00560510 DeleteObjectByName

This callable ends with `RET 4`, so it takes one 16-bit-code-unit name. A null
or missing name returns zero without changing the registry.

On a hit it decrements the count at `+0x18`, unlinks the node, conditionally
invokes vtable slot `+0x00` on the referenced object with argument `1`, passes
the node to `ReleaseMemory_006139B4`, and returns one.

Unlike `0x00560290`, this method deletes the referenced object through
vtable slot zero. `0x00560290` only unlinks and releases the node, without
calling the referenced object's deleting destructor.

## Regression evidence

The red command was `powershell -ExecutionPolicy Bypass -File
tools/build_windows.ps1 -Configuration RelWithDebInfo -SkipRetailData`.

For the first transition slice, with declarations and the native harness in
place but no method definitions, MSVC failed linking with exactly two
unresolved 32-bit thiscall symbols:

- `aoe2::pc::SharedBaseRegistry::SelectObjectByName(char16_t const *, void *)`
- `aoe2::pc::SharedBaseRegistry::DeleteObjectByName(char16_t const *)`

The link ended with `LNK1120` and two unresolved externals.

For the direct selection slice, after rewiring `0x00560320` away from its test
seam but before defining the two selection methods, MSVC again failed linking
with exactly two unresolved 32-bit thiscall symbols:

- `aoe2::pc::SharedBaseRegistry::SelectObject(SharedBaseObject *, void *)`
- `aoe2::pc::SharedBaseRegistry::RefreshObjectSelection()`

That link also ended with `LNK1120` and two unresolved externals.

After adding only the two definitions, the same command compiled 38 promoted
PC-native translation units and 25 recovered and PC-native test translation
units. CTest ran all ten registered PC-native executables and passed all ten.

The subsequent clean retail-data run
`tools/build_windows.ps1 -Configuration RelWithDebInfo -CleanConfigure`
completed with exit code zero using MSVC 14.50 for x86. It executed 1,298
Ninja build edges, verified all three pinned 1.0c reference images, passed all
ten CTest executables, passed the retail render-data loader with 411
allocations, and passed the retail edge loader at `0x00418BD0`.

The first native execution of the expanded selection test exposed two test
fixtures rather than reconstructed-code defects:

- A miss-case registry node initially had a null name pointer. The original
  `0x00560600` calls `0x00438F30` and immediately compares through the
  returned pointer, so valid fixtures need a non-null candidate name. The
  fixture now uses `u"valid-miss-name"`.
- A post-selection assertion incorrectly checked the intermediate cleared
  state of `+0x0C` after `0x00560490` had already copied the new object into
  that field. The assertion now checks the final `+0x0C` value and uses the
  unchanged new-object `+0x08` field to prove that the old `+0x0C` value was
  cleared before refresh.

The native test covers:

- `0x00560320` missing-name return and retained `+0x04`, `+0x08`, and
  `+0x0C` references.
- Captured-input cleanup for a non-null old `+0x04` object.
- Clearing `+0x0C` and `+0x08` while retaining the node count.
- Storing the old selected object at new object `+0x04`.
- Installing the new object at registry `+0x10`.
- Refreshing registry `+0x0C` only for a non-null transition argument.
- The exact old activation, new activation, notification, and `UpdateWindow`
  event order.
- A null old selected object.
- `0x00560490` with a null prior object, an equal prior object, and a
  differing prior object.
- Storing the differing prior object at selected object `+0x08`.
- `0x00560510` null and missing names with no count or event changes.
- Count decrement, bidirectional unlink, deleting-destructor flags argument
  `1`, node release, and event order on a hit.

Machine-code equivalence is still pending. The reconstructed methods preserve
observed state transitions, call order, raw vtable offsets, the `UpdateWindow`
import, and the original reference image hashes, but final linked-image
placement remains unpinned.
