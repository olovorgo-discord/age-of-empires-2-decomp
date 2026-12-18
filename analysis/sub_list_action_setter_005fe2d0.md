# SubList action setter at 0x005FE2D0 through 0x005FE47F

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and callable boundary

| Property | Value |
|---|---:|
| Address range | `0x005FE2D0` through `0x005FE47F` |
| Size | 432 bytes |
| Capstone instruction count | 148 |
| Raw-code SHA-256 | `BFB32043161912E8D71D39C47F748A46B08558B28972A633E51FB4649F9A8FA6` |
| Raw-code SHA-1 | `C10C0B22D4A02DF643D136E97E4357306BD8D3F2` |

The complete raw listing is
[`sub_list_action_setter_005fe2d0_disassembly.txt`](sub_list_action_setter_005fe2d0_disassembly.txt).

`0x005FE2D0` occupies derived `SubList` vtable slot `+0x5C`. The derived vtable
begins at `0x006499EC`, so the vtable entry is `0x00649A48`. The preceding
Move-or-Wait selector at `0x005FE280` calls this slot with action `11` or `2`.

The routine is a 32-bit x86 thiscall method with one low-byte stack argument.
It has three `RET 4` exits at `0x005FE42F`, `0x005FE454`, and `0x005FE476`.
Seven NOP bytes occupy `0x005FE479` through `0x005FE47F`. The method does not
explicitly set a return value, so the reconstruction models it as returning
void.

The routine installs an SEH frame through `FS:[0]`. It pushes handler
`0x00627D36`, starts with try level `-1`, changes a local try-level word to
`0` or `1` around the two construction branches, and restores `-1` before the
failure or success exit. The modern reconstruction does not model exception
unwinding.

## Common path and action dispatch

The method first loads `+0x34` into `ECX` and calls `0x006015E0`. That helper
loops while its argument's `+0x08` field is non-null and calls `0x00601CF0`.
The reconstruction names this boundary `CallSubListCollectionClear_006015E0`.
The collection is cleared before the new action byte is stored.

The method then reads the low byte of its stack argument and stores it at
`+0x0C`. The action comparison subtracts `2`, then `2`, then `7`.

- Action `2` selects the Wait path.
- Action `4` selects the Goto path.
- Action `11` selects the Move path.
- Every other action returns after the common collection clear and action store.

The recovered action-name table maps actions `2`, `4`, and `11` to `"Wait"`,
`"Goto"`, and `"Move"`.

## Wait path at 0x005FE457

For action `2`, the method loads the context at `+0x08`, loads the world pointer
at context `+0x08`, and loads the vtable pointer at context `+0x00`. It then
loads the dword at world `+0x18`, pushes that value, and calls virtual slot
`+0x40` with the context object in `ECX`.

The reconstruction represents this indirect call with
`CallSubListContextObjectSlot40`. It passes the context object and the world
`+0x18` value as explicit arguments. No null guard is added for the context,
world, or context object.

## Goto and Move lookup

Actions `4` and `11` share one path beginning at `0x005FE317`.

1. Load the global state pointer from `0x007912A0`.
2. Load the lookup owner pointer at global state `+0x424`.
3. Load the lookup context pointer at owner `+0x74`.
4. Load the world pointer from `SubList +0x08`, context `+0x08`.
5. Push the world pointer and call `0x0057EE00` with the lookup context in
   `ECX`.

The global state layout therefore gains `lookupOwner424` at offset `0x424`.
That offset lies between the technology-tree fields at `+0x1E0` and `+0x9B1`.
The lookup owner layout gains `lookupContextAt74`.

A stack audit after the first green implementation corrected the source passed
to `0x0057EE00`. It is the world pointer at context `+0x08`, not the context
pointer itself. The final fixture and implementation use the world pointer.

`0x0057EE00` is a thiscall wrapper with one four-byte stack argument and
`RET 4`. A null stack argument returns zero. A non-null argument reaches
`0x0057EE30` through a lookup indexed by the signed word at the argument's
`+0x6E`. Its deeper behavior remains unreconstructed.

## Coordinate transformation

The method copies `+0x20` into two stack locals and copies `+0x24` into two
stack locals. If the `0x0057EE00` result is non-null, it calls `0x0057B7E0`
with these arguments.

| Position | Value |
|---|---|
| `ECX` | Result from `0x0057EE00` |
| Stack argument 1 | Context `+0x38` |
| Stack argument 2 | Context `+0x3C` |
| Stack argument 3 | Raw dword at `+0x20` |
| Stack argument 4 | Raw dword at `+0x24` |
| Stack argument 5 | Pointer to the transformed X local |
| Stack argument 6 | Pointer to the transformed Y local |

`0x0057B7E0` is a thiscall helper with six four-byte stack arguments and
`RET 0x18`. It returns a Boolean in `AL`. The reconstruction preserves the raw
dwords passed for `+0x20` and `+0x24`.

If `AL` is nonzero, the method stores the two output locals back to `+0x20` and
`+0x24`. If `AL` is zero, the callee may still write through its output
pointers, but the method discards those writes and retains the original fields.
If `0x0057EE00` returns null, the method skips `0x0057B7E0` entirely and also
retains the original fields.

The context is a virtual object. Its first four dword-sized fields are the
vtable at `+0x00`, a positional field at `+0x04`, the world pointer at `+0x08`,
and the resolver source at `+0x0C`. Fields `+0x38` and `+0x3C` are raw 32-bit
dwords, not pointers. A later consumer, `0x004D3740` at `0x005FE480`, loads
those two values as floats, confirming the raw representation.

## Action-object construction

The method requests `0x44` bytes from allocator `0x006137B0`. The allocation
size is exactly 68 bytes.

If allocation returns null, no constructor is called. The method instead calls
its own vtable slot `+0x5C` recursively with action `2`. In the same-class
vtable this re-enters `0x005FE2D0`, clears the collection a second time, stores
action `2`, and runs the Wait context call.

After a successful allocation, the sixth constructor argument is selected as
follows.

- A non-null `+0x30` selects the dword at `+0x30` object offset `+0x34`.
- A null `+0x30` selects the dword at world `+0x18`.

The context layout gains `field18` at world offset `+0x18`. The master-side
`+0x34` access remains a raw pointer-sized load through `+0x30`.

The constructor call is `0x005FFCA0`. It is a thiscall constructor with six
four-byte stack arguments and `RET 0x18`.

| Stack argument | Value from `0x005FE2D0` |
|---:|---|
| 1 | Context at `SubList +0x08` |
| 2 | Raw dword at `+0x20` |
| 3 | Raw dword at `+0x24` |
| 4 | Raw dword at `+0x28` |
| 5 | Constant `0.3f` |
| 6 | Master `+0x34` or world `+0x18` |

`0x005FFCA0` passes its first argument and setup value one to `0x005FD9D0`,
installs vtable `0x00649E90`, stores type value one at `+0x04`, and stores its
arguments as follows.

| Constructor argument | Destination field |
|---:|---|
| 2 | `+0x20` |
| 3 | `+0x24` |
| 4 | `+0x28` |
| 5 | `+0x40` |
| 6 | `+0x38` |

The constructor returns its `this` pointer. If it nevertheless returns null, the
caller observes the same recursive Wait fallback as allocation failure. The
native fixture explicitly covers this second null path.

After a non-null construction, the method calls `0x00601C20` with the
collection at `+0x34` in `ECX` and the constructed object as one stack
argument. `0x00601C20` is a thiscall method with one stack argument and
`RET 4`.

In its normal observed branch, `0x00601C20` allocates an eight-byte node, stores
the new object at node `+0x00`, stores the old list head at node `+0x04`, makes
that node the new list head, and invokes the new object's vtable slot `+0x1C`
with argument one. In another branch, when a byte at the object referenced by
list `+0x04` plus `0x48` is greater than two and the passed object is non-null,
it invokes the passed object's vtable slot `+0x00` with argument one. The
reconstruction names its boundary `CallSubListCollectionAdd_00601C20` and does
not claim that either deeper branch is recovered.

Finally, `0x005FE2D0` calls `0x005FE1C0` directly on the constructed object
with value one. That method stores the low byte at object `+0x3C`. Therefore
collection add precedes the explicit write of one to `+0x3C`.

## Reconstruction and regression evidence

The production source is
[`sub_list_action_setter_005fe2d0.cpp`](../src/pc/core/sub_list_action_setter_005fe2d0.cpp).
The native test is
[`pc_sub_list_action_setter_005fe2d0_test.cpp`](../src/pc/core/pc_sub_list_action_setter_005fe2d0_test.cpp).
CMake registers the executable as `aoe2_pc_sub_list_action_setter_test` and the
test as `aoe2_pc_sub_list_action_setter_tests`.

The fixture was written before the production implementation. Two layout defects
were corrected before accepting the red linker state.

The first draft placed `lookupOwner424` after `catalog12AC`. Offset `0x424` is
smaller than `0x12AC`, so that placement produced a negative array length.

```text
one_button_tech_tree.h(86): error C2118: negative subscript
one_button_tech_tree.h(86): error C2148: total size of array must not exceed 0x7fffffff bytes
one_button_tech_tree.h(104): error C2607: static assertion failed
```

The field was moved into the original `+0x1E4` padding interval, before
`field9B1`.

The second draft calculated the context padding from `+0x10`. The first three
context pointers end at `+0x0C`, so two layout assertions failed.

```text
pc_sub_list_action_setter_005fe2d0_test.cpp(224): error C2607: static assertion failed
pc_sub_list_action_setter_005fe2d0_test.cpp(225): error C2607: static assertion failed
```

Changing the padding interval to `0x38 - 0x0C` corrected both offsets.

The clean red link then reported exactly one missing method.

```text
pc_sub_list_action_setter_005fe2d0_test.cpp.obj :
error LNK2019: unresolved external symbol
"public: void __thiscall SubList::SetAction_005FE2D0(unsigned char)"
aoe2_pc_sub_list_action_setter_test.exe :
fatal error LNK1120: 1 unresolved externals
```

After implementing the method, the focused executable linked and the complete
modern PC gate passed all 29 tests.

```text
16/29 Test #16: aoe2_pc_sub_list_action_setter_tests ... Passed
100% tests passed, 0 tests failed out of 29
```

A post-green stack audit corrected the `0x0057EE00` source from the context
pointer to the world pointer. The collection boundary was also renamed from
`Prepend` to `Add` because `0x00601C20` has a second observed branch. The
slot `+0x5C` fixture seam was then strengthened to call back into the
reconstructed setter, so recursive Wait clears the collection again and invokes
context slot `+0x40`. A separate constructor-returns-null case was added. The
complete 29-test gate passed after each correction.

A later cross-slice audit of `0x005FE480` and its calls through `0x004D3740`
corrected three interpretations. Context `+0x00` is the vtable pointer, so
Wait passes the context object itself. Context `+0x38` and `+0x3C` are raw
32-bit dwords. The action-name table also establishes action `4` as `"Goto"`.
The full modern PC gate grew to thirty tests and passed after these
corrections.

The fixture checks unsupported actions, Wait, Goto, and Move. It verifies all
of the following.

- The collection is cleared before the new action byte is stored.
- Unsupported actions perform no lookup, allocation, construction, or recursive
  Wait call.
- Wait passes the context object and world `+0x18` to context slot `+0x40`.
- Goto follows global `+0x424`, owner `+0x74`, and passes world `+0x08` to
  `0x0057EE00`.
- Goto passes the lookup result and raw context dwords `+0x38` and `+0x3C` to
  `0x0057B7E0`.
- A true coordinate transform updates `+0x20` and `+0x24`.
- A false coordinate transform leaves `+0x20` and `+0x24` unchanged.
- A null lookup suppresses `0x0057B7E0`.
- Allocation requests exactly `0x44` bytes.
- Construction receives the context, raw `+0x20`, `+0x24`, and `+0x28` values,
  constant `0.3f`, and either master `+0x34` or world `+0x18`.
- Collection add precedes the write of one to the new object's `+0x3C`.
- Allocation failure and a null constructor result both recursively run Wait,
  clear the collection a second time, and invoke context slot `+0x40`.

## Limits

- `SetAction_005FE2D0` and all native-seam names are observational.
- The original uses SEH and mutable try levels. Exception unwinding is not
  modeled.
- `0x006015E0`, `0x0057EE00`, `0x0057B7E0`, `0x005FFCA0`, and `0x00601C20`
  are native call boundaries, not fully reconstructed callees.
- The original performs indirect virtual calls for context slot `+0x40` and this
  object's slot `+0x5C`. The reconstruction uses explicit native seams.
- No synthetic null guard is added for the global state pointer, lookup owner,
  lookup context, context, world, or context object.
- The `0x00601C20` state-dependent slot `+0x00` branch remains unreconstructed.
- Final linked-image placement and byte equivalence remain pending.
- The next contiguous method begins at `0x005FE480`. Its reconstruction and
  native coverage are documented in
  [`sub_list_action_processor_005fe480.md`](sub_list_action_processor_005fe480.md).
