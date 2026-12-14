# Shared-base object and name getter

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

The type name `SharedBaseObject` is a reconstruction-level name. No original
RTTI type descriptor was recovered. The address names, 41 direct callers of
`0x00438F30`, shared `0x00560F60` cleanup calls, and common constructor
geometry establish the family.

## Common object layout

The constructor at `0x005611E0` and its caller `0x0041A2B0` establish a common
32-bit object prefix shared by render and UI objects.

| Field | Offset | Evidence |
|---|---:|---|
| Vtable pointer | `+0x00` | `0x00560F60` writes `0x00642A90` |
| Left | `+0x0C` | `0x005611E0` stores constructor argument 1 |
| Top | `+0x10` | `0x005611E0` stores constructor argument 3 |
| Width or horizontal extent | `+0x14` | Stores argument 2; argument 1 plus this value minus one forms the opposite edge |
| Height or vertical extent | `+0x18` | Stores argument 4; argument 3 plus this value minus one forms the opposite edge |
| 16-bit name pointer | `+0x1C` | Returned by `0x00438F30`; compared in two-byte units |
| Primary render target | `+0x20` | Consumed by the full-map and terrain-buffer construction routines |
| Unknown field | `+0x34` | Zero-initialized by `0x00560E20` |
| Mode or enum field | `+0x38` | `0x00560E20` stores `2` |
| Unknown field | `+0x3C` | Zero-initialized by `0x00560E20` |
| Linked-object owner | `+0x40` | `0x00560F60` loads it into `ECX` before calling `0x00561180` and its vtable slot `+0x20` |
| Linked-object node | `+0x54` | `0x00560F60` loads it into `EAX` before detachment and release |
| Unknown field | `+0x58` | `0x00560F60` unconditionally clears this field |
| Captured-input participation field | `+0x68` | Tested and cleared by `0x00562850` |
| GDI object | `+0x8C` | Passed to the `USER32.DeleteObject` import at `0x0063539C` only when non-null |
| Prefix size | `0xF8` | `0x00560E20` initializes through byte `+0xF6`, and four-byte alignment pads the object to `0xF8` |

The exact original field names are not known. `left`, `top`, `width`, and
`height` describe the argument pairing verified in `0x005611E0`; the derived
bounds are formed as `left + width - 1` and `top + height - 1`.
`0x0041A470` independently consumes the values at `+0x14` and `+0x18` as the
terrain width and height.

The default-construction block at `0x00560E20` initializes fields from `+0x04`
through `+0xF6`, writes the vtable at `+0x00`, stores `2` at `+0x38`, stores
one at `+0x6C`, `+0x7C`, `+0x80`, and `+0x88`, stores `0xFA` at `+0xC0`, and
stores `-1` at `+0xE8` and `+0xEC`. The highest initialized byte is `+0xF6`;
natural four-byte object alignment therefore produces a `0xF8`-byte prefix.
`RenderManager` inherits this prefix and begins its derived fields after it,
while the recovered `renderSupportObject` remains at `+0x110`.

The name at `+0x1C` is not an eight-bit C string. Registry search `0x00560600`
compares the value returned by `0x00438F30` two bytes at a time and treats any
non-zero 16-bit code unit as a continuation. The reconstruction therefore uses
`const char16_t *`.

### Getter at 0x00438F30

- Inventory grouping `0x00438F30` through `0x00438F40`
- Callable code `0x00438F30` through `0x00438F33`
- Twelve NOP bytes `0x00438F34` through `0x00438F3F`
- Following method begins at `0x00438F40`
- Grouping size 16 bytes
- Callable-code size 4 bytes
- Grouping instruction count 14
- Callable-code instruction count 2
- Grouping SHA-256 `73A9D9F6200E41975C4A518EDED1B1A7B3B3E14046665B5C8C32FC13E2A14A6B`

The exact grouping listing is preserved in
[`shared_base_name_438f30_disassembly.txt`](shared_base_name_438f30_disassembly.txt).
The promoted source slice is
[`src/pc/render/shared_base_name_438f30.cpp`](../src/pc/render/shared_base_name_438f30.cpp).

## Supporting cleanup cluster

The complete shared-base cleanup method at `0x00560F60` has grouping
`0x00560F60` through `0x00561010`. Its callable code runs through
`0x00561004`, followed by eleven NOP bytes through `0x0056100F`. Earlier
inspection stopped at `0x00560FA0` and therefore missed the registry removal,
reference clearing, GDI-object deletion, virtual notification, and name
release after the first three calls.

The complete grouping has 176 bytes and 69 instructions. Its callable code has
165 bytes and 58 instructions.

The immediate prerequisites are:

- `0x00560290` through `0x005602D9`, reconstructed in
  [`shared_base_registry_remove_560290.md`](shared_base_registry_remove_560290.md):
  find a linked node by object name, decrement the count, unlink it, and release
  it through `0x006139B4`.
- `0x005602E0` through `0x00560314`: clear five references in the global owner
  at `0x007861B8` when they equal the object being destroyed.
- `0x00560570` through `0x0056059A`, reconstructed in
  [`shared_base_registry_contains_560570.md`](shared_base_registry_contains_560570.md):
  reject a null object, obtain its `+0x1C` name through `0x00438F30`, and look
  it up through `0x00560600`.
- `0x00560600` through `0x005606A3`: walk a circular doubly linked node list
  starting after the sentinel at owner `+0x14`, compare each referenced
  object's `+0x1C` name two bytes at a time, and return the matching node.
- `0x00561180` through `0x005611D8`, reconstructed in
  [`doubly_linked_object_detach_561180.md`](doubly_linked_object_detach_561180.md):
  remove a node from the list and repair its neighbors.
- `0x00562850` through `0x00562882`, reconstructed in
  [`input_capture_release_562850.md`](input_capture_release_562850.md):
  release captured input only when the object at `+0x68` is the active capture
  target. Its direct accessors at `0x00553EA0` and `0x004370B0` are
  reconstructed in
  [`shared_base_registry_active_object_553ea0_4370b0.md`](shared_base_registry_active_object_553ea0_4370b0.md).

These dependencies and `0x00560F60` itself are promoted source slices. The
complete cleanup method is reconstructed in
[`shared_base_object_destroy_560f60.md`](shared_base_object_destroy_560f60.md).

## Verification

The first Python red run exposed an incorrect grouping expectation of 16
instructions. The 16-byte grouping contains 14 instructions, with two callable
instructions and twelve NOP bytes. The next Python red failed because
`shared_base_name_438f30.cpp` was missing.

The native harness then declared the getter and failed to link with this
unresolved symbol.

- `?GetSharedBaseName@RenderManager@pc@aoe2@@QBEPBDXZ`

Later evidence from `0x00560600` showed that the name is 16 bits per unit. The
getter moved to `SharedBaseObject`, the return type became
`const char16_t *`, and the final symbol is:

- `?GetSharedBaseName@SharedBaseObject@pc@aoe2@@QBEPB_SXZ`

The native test checks equality against `u"shared-base-name"`, verifies that
the pointer at `+0x1C` survives `RenderManager::Destroy`, and verifies the
layout of the complete common prefix.

The final MSVC COFF callable contains exactly these four bytes.

```text
8B 41 1C C3
```

Moving the getter from `RenderManager` to `SharedBaseObject` did not change
those bytes or its const `thiscall` ABI. The corrected public symbol is:

```text
?GetSharedBaseName@SharedBaseObject@pc@aoe2@@QBEPB_SXZ
```

The first compile attempt after widening the name type rejected a mechanically
split `u "shared-base-name"` literal. The valid `u"shared-base-name"` spelling
was restored.

The latest clean MSVC x86 build, after adding `0x00560F60`, completed with
1,282 Ninja edges, 33 promoted PC-native units, 1,203 production
reconstruction units, all eight PC-native CTest executables, both
retail-data checks, and all three pinned reference-binary digests.

## Limits

Final linked-image placement and target-linker verification remain pending.
`0x00560F60` is reconstructed in
[`shared_base_object_destroy_560f60.md`](shared_base_object_destroy_560f60.md).
The supporting registry, linked-node, capture, and notification methods are
promoted source
slices. The
`SharedBaseObject` name and field names are reconstruction-level names derived
from machine code and call-site behavior, while the original image has no
recovered RTTI type name.
