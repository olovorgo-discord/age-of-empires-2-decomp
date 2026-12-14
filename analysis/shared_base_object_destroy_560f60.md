# Shared-base object cleanup

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

### Inventory grouping 0x00560F60 through 0x00561010

- Grouping size 176 bytes
- Grouping instruction count 69
- Grouping SHA-256 `588CA879851627645DC157FCAFD5E5FFD74AE82609FA1616A0A6735A19632B33`

The exact grouping listing is preserved in
[`shared_base_object_destroy_560f60_disassembly.txt`](shared_base_object_destroy_560f60_disassembly.txt).

The grouping contains two regions.

| Region | Range | Size | Instructions | SHA-256 |
|---|---|---:|---:|---|
| Shared-base cleanup method | `0x00560F60` through `0x00561004` | 165 bytes | 58 | `EEC101D6F62F7A9D4B6DD661EE0DF1972492EED151485F313FC330083D40A451` |
| Alignment NOP bytes | `0x00561005` through `0x0056100F` | 11 bytes | 11 | `19F3C2045194C5D2E45451E3DFE6A203B5E240AEC5A2400A92CDB425C3331137` |

A full-image scan for direct near transfers found 42 unique references to
`0x00560F60`. There are 18 direct calls and 24 direct jumps. The vtable slot at
`0x00642A90` begins with the deleting destructor at `0x00560E00`, which calls
this scalar cleanup routine at `0x00560E03`.

The promoted source slice is
[`src/pc/render/shared_base_object_destroy_560f60.cpp`](../src/pc/render/shared_base_object_destroy_560f60.cpp).

## Calling convention

`0x00560F60` is a 32-bit x86 non-const `thiscall` method with no stack
argument.

- `ECX` holds the `SharedBaseObject`
- The method returns no value
- Plain `RET` returns without cleaning a stack argument

The provisional public symbol is:

```text
?Destroy@SharedBaseObject@pc@aoe2@@QAEXXZ
```

`Destroy` is a reconstruction-level method name. The original image provides no
RTTI type name. The deleting destructor and 42 direct references establish the
callable identity, but the original source-level method name remains unknown.

## Dependencies

| Dependency | Purpose |
|---|---|
| `0x00562850` | Release captured input |
| `0x00560570` | Test whether the fixed registry contains this object |
| `0x00438F30` | Return the object's 16-bit name pointer |
| `0x00560290` | Remove and release the matching registry node |
| `0x005602E0` | Clear matching registry references at five offsets |
| `0x00561180` | Detach the object's linked node and repair its neighbors |
| `0x006139B4` | Release the linked node and the 16-bit name storage |
| `0x00635034` | `USER32.DeleteObject` import for the GDI object |
| `0x007861B8` | Fixed `SharedBaseRegistry` object |
| `0x00642A90` | Shared-base vtable installed at object `+0x00` |

## Relevant object layout

| Field | Offset |
|---|---:|
| Vtable pointer | `+0x00` |
| 16-bit name pointer | `+0x1C` |
| Linked-object owner | `+0x40` |
| Linked-object node | `+0x54` |
| Unknown cleared field | `+0x58` |
| Captured-input participation field | `+0x68` |
| GDI object | `+0x8C` |

## Cleanup behavior

The method installs vtable `0x00642A90` and then releases captured input through
`0x00562850`.

If the name pointer at `+0x1C` is non-null, the method tests registry membership
through `0x00560570`. When membership returns one, it obtains the name through
`0x00438F30` and calls `0x00560290` to remove and release the matching registry
node. Whether or not membership returned one, it then calls `0x005602E0` to
clear all registry references equal to this object.

If the linked node at `+0x54` is non-null, the method performs these operations:

1. Load the linked-object owner from `+0x40`.
2. If the owner is non-null, call `0x00561180` to detach and repair the node.
3. If the owner was non-null, store null at `+0x40`.
4. Reload the node pointer.
5. Call `0x006139B4` to release the node.
6. Store null at `+0x54`.

Consequently, a non-null linked node always causes the owner pointer to be cleared
when an owner exists. A later owner notification therefore does not occur when a
node was detached.

The method then loads the GDI object from `+0x8C` and unconditionally stores
null at `+0x58`. Only when the GDI object is non-null does it call
`USER32.DeleteObject` through import slot `0x00635034` and then store null at
`+0x8C`.

If the owner pointer at `+0x40` is still non-null, the method loads its vtable
and calls slot `+0x20` with stack argument `2`. This is the notification that is
suppressed whenever a linked node caused the owner pointer to be cleared.

Finally, if the name pointer at `+0x1C` is non-null, the method calls
`0x006139B4` on that pointer. It does not clear the name field. This leaves the
released pointer visible in the object after cleanup.

## Regression evidence

The first native red occurred before the method was declared. The C++ harness
reported:

```text
error C2039: 'Destroy': is not a member of 'aoe2::pc::SharedBaseObject'
```

The same run exposed two support-class mistakes. The recording linked-list
subclass omitted the `aoe2::pc::` namespace qualifier on its base class, and
the test event type needed an explicit constructor for its three-element
initializer lists. Those harness fixes did not weaken the cleanup assertions.

After implementing `Destroy`, the first behavior red was:

```text
FAIL: shared-base cleanup removes the matching registry node
```

The cause was in the test, not the implementation. The test seeded a local
registry copy, copied it into the fixed global registry, and then inspected the
unchanged local copy after cleanup. The post-call assertions were corrected to
inspect `SharedBaseRegistry_007861B8`.

The native test now covers two complementary cleanup cases.

### Named registry member with no linked node

The test supplies:

- A non-null name pointer
- Active registry membership
- Matching and differing references at all five cleared offsets
- A non-null captured-input field
- A non-null `+0x58` field
- A non-null GDI object
- A non-null linked-object owner
- A null linked-object node

It verifies:

- The vtable is restored to `0x00642A90`.
- Captured input is released.
- `USER32.ReleaseCapture` is called once.
- The name pointer is released but retains its original value.
- The matching registry node is removed and released.
- The registry count decreases from one to zero.
- The sentinel links return to themselves.
- Matching references at `+0x04`, `+0x0C`, and `+0x1C` are cleared.
- Differing references at `+0x08` and `+0x10` are retained.
- The `+0x58` field is cleared.
- The GDI object is deleted and cleared.
- The owner pointer remains non-null because there was no node to detach.
- Owner vtable slot `+0x20` is called with argument `2`.
- Event order is registry-node release, GDI-object deletion, owner notification,
  then name release.

### Linked-node case

The test supplies:

- A null name pointer
- A null captured-input field
- A non-null `+0x58` field
- A null GDI object
- A non-null linked-object owner
- A non-null linked-object node

It verifies:

- The vtable is restored.
- Null captured-input, name, and GDI fields remain null.
- The linked node is detached and released.
- The node's previous and next links are cleared.
- The owner pointer and node pointer are cleared.
- The `+0x58` field is cleared.
- No owner notification is emitted.
- The only recorded release event is the linked node.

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

The final MSVC COFF object contains one public `.text$mn` section.

| Property | Value |
|---|---:|
| Public symbol | `?Destroy@SharedBaseObject@pc@aoe2@@QAEXXZ` |
| `.text$mn` size | `0xB6` bytes |
| Instruction count | 60 |
| Relocations in `.text$mn` | 12 |

The original callable is `0xA5` bytes and contains 58 instructions. The
reconstruction is `0x11` bytes larger and contains two more instructions.

The 12 `.text$mn` relocations are:

1. `REL32` for `SharedBaseObject::ReleaseCapturedInput`
2. `DIR32` for the fixed registry before `ContainsObject`
3. `REL32` for `SharedBaseRegistry::ContainsObject`
4. `REL32` for `SharedBaseObject::GetSharedBaseName`
5. `DIR32` for the fixed registry before `RemoveNodeByName`
6. `REL32` for `SharedBaseRegistry::RemoveNodeByName`
7. `DIR32` for the fixed registry before `ClearReferencesToObject`
8. `REL32` for `SharedBaseRegistry::ClearReferencesToObject`
9. `REL32` for `DoublyLinkedObjectList::DetachNode`
10. `REL32` for `ReleaseMemory_006139B4` when releasing the linked node
11. `REL32` for `Import_DeleteObject_00635034`
12. `REL32` for `ReleaseMemory_006139B4` when releasing the name

The object performs the owner notification exactly as an indirect x86 virtual
call:

```text
mov eax,dword ptr [ecx]
push 2
call dword ptr [eax+20h]
```

The original loads the owner vtable into `EDX` and calls `[EDX+0x20]`. The
reconstruction uses `EAX` for that vtable. This is a register-allocation
difference, and machine-code equivalence remains pending.

The object preserves the non-const `thiscall` ABI, void return, plain `RET`,
vtable restoration, captured-input cleanup, name-based registry removal,
reference clearing, linked-node detachment and release, unconditional `+0x58`
clearing, conditional GDI deletion, owner-notification suppression after node
detachment, conditional owner notification with argument `2`, name release, and
the uncalled-for but observed retention of the name pointer.

## Limits

`Destroy`, `SharedBaseObject`, `DoublyLinkedObjectOwner`, and
`DoublyLinkedObjectList` are provisional names. The original method, owner, and
field names remain unknown.

The placeholder `DoublyLinkedObjectList::Method020` preserves vtable slot
`+0x20` and has no observable target behavior yet. The original implementation
of that virtual method remains a future reconstruction target. It is not yet safe
to conclude that argument `2` denotes a specific notification mode.

The two calls to `0x00560F60` in `0x00418810` now invoke the reconstructed
`SharedBaseObject::Destroy` directly. The previous address-named test seam is no
longer used. These direct calls leave `0x00642A90` in the RenderManager vtable
slot, correcting the earlier assumption that `0x00635F84` remained the final
value.

Final linked-image placement and target-linker verification remain pending.
