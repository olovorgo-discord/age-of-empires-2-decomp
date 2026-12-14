# Shared-base registry transitions 0x00560320 and 0x00560510

This slice reconstructs two 32-bit thiscall methods in the shared-base/screen
registry family. The names are provisional because the readable image has no
RTTI or exported symbol table.

| Callable | Grouping | Bytes | Instructions | SHA-256 |
|---|---|---:|---:|---|
| `0x00560320` through `0x00560364` | through `0x00560370` | 80 | 31 | `65AD8776B139B3D511FAE759D5F013658712D94539DD21898BAEFFFB17CF007A` |
| `0x00560510` through `0x00560569` | through `0x00560570` | 96 | 44 | `F00671031F18F3AAAB7D6F2903FF0286897580F3CAA8FA99E2937EE6C22BD236` |
| `0x005606B0` through `0x0056070A` | through `0x00560710` | 96 | 37 | `8D235E8F14249255E0C3D1FF1AB277242F1D09A37B73AB8A923CC09305830CA8` |

`0x00560320` and `0x00560510` are reconstructed. `0x005606B0` is not yet
reconstructed; its listing is pinned because it is the direct dependency that
will let `0x00560320` drop its current address-named seam.

## 0x00560320: SelectObjectByName

The original callable ends with `RET 8`, so it takes one 16-bit-code-unit name
and one additional 32-bit stack argument. It walks the existing registry node
search at `0x00560600`.

A null or missing name returns zero without modifying the registry. On a hit:

1. Read the object reference at `+0x04`.
2. When that reference is non-null, call captured-input cleanup at
   `0x00562850` with the reference as the implicit `this`.
3. Clear `+0x0C`.
4. Clear `+0x08`.
5. Read the object from the matching node.
6. Pass the original second argument and that node object to `0x005606B0`
   with the registry as implicit `this`.
7. Return one.

The method does not change the node count at `+0x18`, the sentinel at
`+0x14`, or the reference at `+0x04`.

The second argument is represented as `void *postSelection` because callers
pass raw 32-bit values, including zero, and `0x005606B0` tests it only for
zero or non-zero before deciding whether to call `0x00560490`. Its full
higher-level type remains unknown.

The current source calls an explicit address-named
`SelectSharedBaseObject_005606B0` seam. Eliminating that seam is the next
step.

## 0x00560510: DeleteObjectByName

The original callable ends with `RET 4`, so it takes one 16-bit-code-unit
name. A null or missing name returns zero without changing the registry.

On a hit, the method performs these operations in order:

1. Decrement the count at `+0x18`.
2. Read the matching node's `previous` and `next` links.
3. Set `previous->next = next`.
4. Set `next->previous = previous`.
5. Read the node's referenced object.
6. If that object is non-null, call vtable slot `+0x00` with argument `1`.
7. Pass the node to `ReleaseMemory_006139B4`.
8. Return one.

Unlike `0x00560290`, this method deletes the referenced object through
vtable slot zero. `0x00560290` only unlinks and releases the node, without
calling the referenced object's deleting destructor.

The reconstruction represents raw vtable slot zero as a pointer to
`SharedBaseObject::SharedBaseDeletingDestroyCallback`, a member function with
one 32-bit argument. This preserves the member calling convention without
adding a second vtable pointer or changing the verified `0xF8`-byte object
layout. The native test supplies the callback through a raw one-entry vtable
and checks that it receives the node object and flags value `1`.

## Pinned dependency: 0x005606B0

The 96-byte grouping at `0x005606B0` contains the object-selection behavior
needed to remove the seam from `0x00560320`.

It receives the registry as implicit `this`, the new node object as its first
stack argument, and `postSelection` as its second stack argument. Observed
behavior:

1. Save the current selected object at `+0x10`.
2. Pass the current selected object to `0x004370B0` with the new object as
   implicit `this`, storing the old selected object at new object `+0x04`.
3. If the old selected object is non-null, call old vtable slot `+0xD0` with
   argument `0`.
4. Store the new object at registry `+0x10`.
5. Call new vtable slot `+0xD0` with argument `1`.
6. Call new vtable slot `+0x20` with argument `2`.
7. Load the window handle from `0x007911D8`.
8. Call `USER32!UpdateWindow` through the IAT entry at `0x006352B4`.
9. Test `postSelection`; when it is non-zero, call `0x00560490` on the
   registry.
10. Return with `RET 8`.

The import at `0x006352B4` is confirmed as `USER32.dll!UpdateWindow`. The
0x60-byte `0x00560490` follower decides whether to select a fallback object
using registry fields `+0x0C` and `+0x10`. It is the next dependency to map
before implementing `0x005606B0`.

## Regression evidence

The red command was `powershell -ExecutionPolicy Bypass -File
tools/build_windows.ps1 -Configuration RelWithDebInfo -SkipRetailData`.
With the native test and method declarations in place but no definitions, MSVC
compiled the harness and linked failure reported exactly two unresolved
32-bit thiscall symbols:

- `aoe2::pc::SharedBaseRegistry::SelectObjectByName(char16_t const *, void *)`
- `aoe2::pc::SharedBaseRegistry::DeleteObjectByName(char16_t const *)`

The link ended with `LNK1120` and two unresolved externals.

After adding only the two definitions, the same command compiled 37 promoted
PC-native translation units and 25 recovered and PC-native test translation
units. CTest ran all ten registered PC-native executables and passed all ten.

The subsequent clean retail-data run
`tools/build_windows.ps1 -Configuration RelWithDebInfo -CleanConfigure`
completed with exit code zero using MSVC 14.50 for x86. It executed 1,296
Ninja build edges, verified all three pinned 1.0c reference images, passed all
ten CTest executables, passed the retail render-data loader with 411
allocations, and passed the retail edge loader at `0x00418BD0`.

The native test covers:

- `0x00560320` missing-name return and retained `+0x04`, `+0x08`, and
  `+0x0C` references.
- Captured-input cleanup for a non-null old `+0x04` object.
- Clearing `+0x0C` and `+0x08` while retaining the node count.
- Forwarding the receiver, matched node object, and second argument to
  `0x005606B0`.
- A null old `+0x04` object.
- `0x00560510` null and missing names with no count or event changes.
- Count decrement, bidirectional unlink, deleting-destructor flags argument
  `1`, and node release on a hit.
- The exact event order: deleting destruction first, node release second.

Machine-code equivalence is still pending. `0x00560320` still uses the
explicit `SelectSharedBaseObject_005606B0` dependency, and the final linked
image remains unpinned.
