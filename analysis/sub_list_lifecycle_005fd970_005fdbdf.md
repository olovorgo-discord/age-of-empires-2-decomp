# SubList lifecycle and setup at 0x005FD970 through 0x005FDBDF

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and callable boundaries

| Property | Value |
|---|---:|
| Address range | `0x005FD970` through `0x005FDBDF` |
| Size | 624 bytes |
| Capstone instruction count | 252 |
| Raw-code SHA-256 | `8B121BD182EF365F60B4498F1026D4D610407D6055D35990010FEB346541721C` |
| Raw-code SHA-1 | `A104544A3D4095697C3F662A764D4BCA92F37027` |

The complete raw listing is
[`sub_list_lifecycle_005fd970_005fdbdf_disassembly.txt`](sub_list_lifecycle_005fd970_005fdbdf_disassembly.txt).

| Callable | Bytes | Instructions | Terminator |
|---|---:|---:|---|
| `0x005FD970` through `0x005FD9AF` | 64 | 30 | `RET 0xC` at `0x005FD9A2`, followed by eleven NOP bytes |
| `0x005FD9B0` through `0x005FD9CF` | 32 | 13 | `RET 4` at `0x005FD9CB`, followed by two NOP bytes |
| `0x005FD9D0` through `0x005FD9FF` | 48 | 18 | `RET 8` at `0x005FD9FB`, followed by two NOP bytes |
| `0x005FDA00` through `0x005FDA2F` | 48 | 18 | `RET` at `0x005FDA2E`, followed by one NOP byte |
| `0x005FDA30` through `0x005FDB8F` | 352 | 136 | `RET 8` at `0x005FDB88`, followed by five NOP bytes |
| `0x005FDB90` through `0x005FDBDF` | 80 | 37 | `RET 4` at `0x005FDBD2`, followed by eleven NOP bytes |

The retail image has no usable RTTI or exported C++ symbol for this PC family.
The PlayStation 2 corpus provides the family names and structure. PC
`0x005FD970` corresponds to `SubList::func_0013B710`, and PC `0x005FD9D0`
corresponds to `SubList::func_0013B740`. The PC deleting destructor at
`0x005FD9B0` corresponds to the PS2 deleting destructor around
`func_0013B770`. The scalar teardown at `0x005FDA00` corresponds to the shared
teardown used by PS2 `func_0013B820`. PC vtable `0x00649908` places
`0x005FD9B0` in slot 0, `0x005FDB90` in slot 1, `0x005FDA30` in slot 2, and
`0x005FDBE0` in slot 3. It places `0x005FDE90` and `0x005FDF10` in slots 21
and 22, matching the PS2 teardown call order.

All PC method and positional field names in this slice remain observational.

## Initializers and destruction

`0x005FD970` is a 32-bit x86 thiscall initializer with three four-byte stack
arguments. It stores `-1` at `+0x18` and `+0x1C`, clears the byte at `+0x3D`,
installs vtable `0x00649908`, and returns `this`. If its third argument is
nonzero, it calls setup callable `0x005FDA30` with its first and second
arguments. A zero third argument performs no setup call.

`0x005FD9D0` is a 32-bit x86 thiscall initializer with two four-byte stack
arguments. It makes the same three state writes, installs vtable
`0x00649908`, and returns `this`. If its second argument is nonzero, it calls
setup callable `0x005FDB90` with its first argument. A zero second argument
performs no setup call.

`0x005FD9B0` is the deleting destructor in vtable slot 0. It calls
`0x005FDA00`, tests only bit zero of its flags argument, optionally calls
`0x006137BE`, returns `this`, and removes four stack bytes.

`0x005FDA00` installs vtable `0x00649908`, calls `0x005FDE90` with argument
zero, then calls `0x005FDF10` with argument zero. If the pointer at `+0x34` is
non-null, it invokes that object's first vtable slot with flags value one and
clears `+0x34`. A null `+0x34` performs the first two calls but performs no
indirect item call and does not change the field.

The reconstruction represents the indirect first-vtable-slot call through
`CallSubListItemDeletingDestroy`. That name is a native-fixture calling
adapter, not an inferred retail function name. No object-manager removal call
beyond the observed indirect call is added.

## Streaming setup at 0x005FDA30

`0x005FDA30` is a 32-bit x86 thiscall setup method with two four-byte stack
arguments and returns one. Its first argument is presently unread by the retail
routine. Its second argument is the serialization context consumed by
`0x00542850`, `0x00601510`, `0x004D13A0`, and the `+0x30` reference chain.

The routine clears `+0x04`, stores the serialization context at `+0x08`, and
calls vtable slot 3 at `0x005FDBE0` with that serialization context. It stores
the returned pointer at `+0x34`.

The method performs thirteen guarded reads through `0x00542850`.

1. One byte into `+0x0C`.
2. Four bytes into a temporary for `+0x10`.
3. Four bytes into a temporary for `+0x14`.
4. Four bytes into `+0x18`.
5. Four bytes into `+0x1C`.
6. Four bytes into `+0x20`.
7. Four bytes into `+0x24`.
8. Four bytes into `+0x28`.
9. Four bytes into `+0x2C`.
10. Conditionally one byte into `+0x3D`.
11. Two bytes into a temporary for `+0x30`.
12. One byte into `+0x3C`.
13. Two bytes into a temporary for `+0x38`.

The temporary values for `+0x10` and `+0x14` use `-1` as an explicit null
marker. A value of `-1` stores zero. Every other streamed value is stored
unchanged.

The conditional `+0x3D` access compares the dwords at `0x0066B0F8` and
`0x00649968` as floats. They are `11.76f` and `9.92f`, so the first value is
greater and the guarded byte read runs. If the comparison had ordered the
other way, the retail code would store zero at `+0x3D`.

The `+0x30` temporary is a signed 16-bit index. A low word equal to `0xFFFF`
stores null at `+0x30`. Otherwise the retail code sign-extends the value and
follows this reference chain.

- Context at `+0x08`
- Pointer at context `+0x08`
- Pointer at that object `+0xFC`
- Array pointer at that object `+0x04`
- Element selected with the sign-extended index

The routine reads `+0x3C`, calls `0x00601510` with `+0x34` in `ECX` and the
serialization context on the stack, then reads a signed 16-bit value and calls
`0x004D13A0` with the serialization context in `ECX` and that value on the
stack. The return value becomes `+0x38`. Finally the routine returns one.

## Non-streaming setup at 0x005FDB90

`0x005FDB90` is a 32-bit x86 thiscall setup method with one four-byte stack
argument and returns one.

It clears `+0x04`, stores its argument at `+0x08`, clears `+0x0C`, `+0x10`,
and `+0x14`, clears `+0x20`, `+0x24`, `+0x28`, `+0x2C`, and `+0x30`, and calls
vtable slot 3 at `0x005FDBE0` with its argument. It stores the returned
pointer at `+0x34`, clears `+0x38`, `+0x3C`, and `+0x3D`, and returns one.

The routine leaves `+0x18` and `+0x1C` unchanged. Consequently the common
initializers establish `-1` at those fields, streaming setup replaces them,
and non-streaming setup preserves them.

## Native regression evidence

The promoted production source is
[`sub_list_lifecycle_005fd970_005fdbdf.cpp`](../src/pc/core/sub_list_lifecycle_005fd970_005fdbdf.cpp).
The native behavior test is
[`pc_sub_list_lifecycle_test.cpp`](../src/pc/core/pc_sub_list_lifecycle_test.cpp).
CMake registers it as `aoe2_pc_sub_list_lifecycle_tests`.

The original four lifecycle methods were reproduced test-first. The red
executable reported these four unresolved methods.

```text
SubList::Construct005FD970
SubList::Construct005FD9D0
SubList::DeletingDestroy005FD9B0
SubList::Teardown005FDA00
```

The linker result was `fatal error LNK1120: 4 unresolved externals`.

The two setup methods were then added test-first. The focused MSVC build
failed with these exact unresolved symbols.

```text
error LNK2019: unresolved external symbol "public: int __thiscall SubList::StreamSetup005FDA30(void *,void *)"
error LNK2019: unresolved external symbol "public: int __thiscall SubList::PlayerSetup005FDB90(void *)"
fatal error LNK1120: 2 unresolved externals
```

After implementing them, a stronger constructor test exposed the original
temporary adapter shortcut. The expected red failure was the assertion that
`+0x18` carries the streamed value rather than retaining the initializer's
`-1` sentinel.

```text
FAIL: SubList +0x18 has the setup-dependent expected value
```

Connecting the constructors directly to the recovered setup methods turned
that test green.

The native fixture checks both enabled and disabled setup paths, all thirteen
guarded-read destinations and sizes for `0x005FDA30`, the two `-1` sentinel
conversions, the exact `+0x30` context-reference chain, the arguments passed
to `0x00601510` and `0x004D13A0`, and all in-memory writes performed by
`0x005FDB90`. It also verifies both constructors, the scalar teardown order,
and deleting-destructor flags zero, one, and two.

The fixture cannot dereference raw retail vtable address `0x00649908` inside a
modern native process. It therefore represents the observed virtual slot 3
dispatch through `CallSubListCreateSubList_005FDBE0`. That adapter is a native
calling boundary and does not invent an additional retail operation.

## Limits

- The callable behind vtable slot 3, `0x005FDBE0`, remains unreconstructed.
- `0x005FDE90` and `0x005FDF10` remain unreconstructed and are represented by
  observed external adapters.
- `0x00542850`, `0x00601510`, and `0x004D13A0` remain unreconstructed.
- The first argument of `0x005FDA30` is unread in the examined machine code
  and is intentionally not used by the reconstruction.
- No null, cycle, allocation, or object-manager guards absent from retail code
  are added.
- Final linked-image placement and byte equivalence remain pending.