# SubList target handling at 0x005FDDF0 through 0x005FDF8F

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and callable boundaries

| Property | Value |
|---|---:|
| Address range | `0x005FDDF0` through `0x005FDF8F` |
| Size | 416 bytes |
| Capstone instruction count | 204 |
| Raw-code SHA-256 | `BCD3EEDF2E67DDDBCAC4E92C8EAFB1EAC328A7673704FDB40D88F4862209E5BF` |
| Raw-code SHA-1 | `CBF9116E065CCB5B03246E9EE7E207A52765B97A` |

The complete raw listing is
[`sub_list_targets_005fddf0_005fdf8f_disassembly.txt`](sub_list_targets_005fddf0_005fdf8f_disassembly.txt).

| Callable | Bytes | Instructions | Terminator |
|---|---:|---:|---|
| `0x005FDDF0` through `0x005FDDFF` | 16 | 13 | `RET 8` at `0x005FDDF2`, followed by eleven NOP bytes |
| `0x005FDE00` through `0x005FDE3F` | 64 | 36 | `RET` at `0x005FDE32`, followed by thirteen NOP bytes |
| `0x005FDE40` through `0x005FDE8F` | 80 | 39 | `RET` at `0x005FDE89`, preceded by `CMP AL,1` and `SETE AL` |
| `0x005FDE90` through `0x005FDF0F` | 128 | 58 | `RET 4` at `0x005FDEFF`, followed by fourteen NOP bytes |
| `0x005FDF10` through `0x005FDF8F` | 128 | 58 | `RET 4` at `0x005FDF7F`, followed by fourteen NOP bytes |

PC vtable `0x00649908` places `0x005FDDF0`, `0x005FDE00`,
`0x005FDE40`, `0x005FDE90`, and `0x005FDF10` at offsets `+0x3C`, `+0x20`,
`+0x28`, `+0x54`, and `+0x58` respectively. The image has no usable RTTI or
exported C++ symbols for this family, so all method and field names below
remain observational.

## Constant false method at 0x005FDDF0

`0x005FDDF0` clears `AL` and removes eight stack bytes. It ignores both stack
arguments and always returns false.

## Conditional target invalidation at 0x005FDE00

For each of the two stored target fields, `0x005FDE00` first tests the pointer
itself. A null pointer skips that field. For a non-null pointer, it compares
the unsigned byte at target `+0x48` with seven. If that byte is below seven,
the field is skipped.

An eligible `+0x10` target is passed null through this object's virtual slot
at `+0x54`. An eligible `+0x14` target is passed null through virtual slot
`+0x58`. In retail these slots resolve to `0x005FDE90` and `0x005FDF10`.

The method always returns true, regardless of eligibility or how many target
setter calls occurred.

## Invalidated targets and collection evaluation at 0x005FDE40

`0x005FDE40` first performs exactly the same two conditional invalidation
checks and setter calls as `0x005FDE00`.

It then loads `+0x34` and dereferences collection `+0x08` without testing
`+0x34` for null. A null first-item pointer causes the method to return
whether byte `+0x0C` equals one.

For a non-null first-item pointer, the method invokes that object's virtual
method at `+0x10` and returns the resulting `AL`. There is no explicit
collection length or cycle guard in this callable.

## Parallel target setters

`0x005FDE90` owns `+0x10` and `+0x18`. `0x005FDF10` owns `+0x14` and
`+0x1C`. The two callables have identical instruction structure, with field
offsets translated by four bytes.

If the current target pointer is non-null and differs from the proposed
target, the setter resolves the current identifier through `0x00411460`. The
resolution context comes from:

1. `SubList +0x08`
2. Pointer at context `+0x0C`
3. Pointer at that object `+0x8C`

If resolution returns non-null, the resolved old target is detached through
its virtual slot `+0xD0`, with `SubList +0x08` as its stack argument. A null
resolution result skips only this detach call.

After the optional old-target work, retail compares the stored target field
with the proposed target again. If they now match, the method returns without
changing either field. This preserves the case where old-target detachment
mutates the stored field.

Otherwise the setter stores the proposed pointer. A null proposed pointer
stores `-1` in the identifier field and performs no attach call.

A non-null proposed pointer stores the dword at proposed target `+0x04` in
the identifier field and invokes proposed target virtual slot `+0xCC` with:

1. `SubList +0x08`
2. Low word at `SubList +0x04`
3. Zero

There are no null guards for `+0x08`, context `+0x0C`, or lookup context
`+0x8C`, matching retail behavior.

## Native regression evidence

The promoted production source is
[`sub_list_targets_005fddf0_005fdf8f.cpp`](../src/pc/core/sub_list_targets_005fddf0_005fdf8f.cpp).
The native behavior test is
[`pc_sub_list_targets_test.cpp`](../src/pc/core/pc_sub_list_targets_test.cpp).
CMake registers it as `aoe2_pc_sub_list_targets_tests`.

The required red state was reproduced before implementation. The focused
MSVC build reported these five unresolved methods.

```text
SubList::ReturnFalseTwoArguments_005FDDF0
SubList::InvalidateTargets_005FDE00
SubList::InvalidateTargetsAndEvaluateCollection_005FDE40
SubList::SetField10_005FDE90
SubList::SetField14_005FDF10
```

The linker result was `fatal error LNK1120: 5 unresolved externals`.

The first implementation compiled and ran, but the native test caught a real
argument bug. The setter attached its target with word zero instead of the
low word at `+0x04`.

```text
FAIL: 0x005FDE90 attaches the new target with context, +0x04, and zero
```

The correction passes `m_field4_short` into the shared target-store helper.
The focused executable then passed.

The fixture checks both constant-false argument forms, state-six and
state-seven eligibility for both targets, setter invocation order, both
setter identities, old-target resolution and detach order, the second
comparison after detach, null-target sentinel storage, non-null target
identifier storage, the exact attach arguments, empty-collection boolean
fallback, and first-item method propagation. It stores target pointers in
the retail 32-bit integer fields through explicit conversions.

## Limits

- `0x00411460`, old-target virtual slot `+0xD0`, new-target virtual slot
  `+0xCC`, first-item virtual slot `+0x10`, and the two setter virtual slots
  remain unreconstructed.
- `0x005FDE40` assumes `+0x34` is non-null. No synthetic null guard is added.
- The setters do not guard the context or lookup-context chain.
- No collection cycle or length guard absent from retail code is added.
- Final linked-image placement and byte equivalence remain pending.