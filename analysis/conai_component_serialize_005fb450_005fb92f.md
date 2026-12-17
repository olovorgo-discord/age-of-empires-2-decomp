# ConAI component serializer at 0x005FB450

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and boundaries

| Property | Value |
|---|---:|
| Address range | `0x005FB450` through `0x005FB92F` |
| Size | 1,248 bytes |
| Capstone instruction count | 428 |
| Raw-code SHA-256 | `815559DFC6AC5962FEDE16232B7EBEF3C19364E2F30EB7081A019ED8C49FC9E2` |
| Entry type | Data pointer |
| Terminator | `RET 4` at `0x005FB926` |
| Final instruction | Seven trailing NOP bytes through `0x005FB92F` |

The complete raw listing is
[`conai_component_method_005fb450_005fb92f_disassembly.txt`](conai_component_method_005fb450_005fb92f_disassembly.txt).

The entry address is referenced by two parallel vtables at `0x00639EC0` and
`0x00649500`. The next vtable slot in both tables is `0x005FB930`. This pairing
gives a strong independent right boundary for the method. No internal callable
boundary is placed between the two addresses by the current inventory evidence.

The adjacent method in the next vtable slots is now reconstructed as plan
loader `0x005FB930` in
[`conai_plan_loader_005fb930_005fbc0f.md`](conai_plan_loader_005fb930_005fbc0f.md).

The term serializer describes the observed transfer behavior. The retail image
has no usable RTTI or exported C++ symbol for this family, so `Serialize005FB450`
is still an observational reconstruction name.

## Calling convention and frame

`0x005FB450` is a 32-bit x86 thiscall method. `ECX` holds `this`. It reserves
`0x114` stack bytes, saves `EBX`, `EBP`, `ESI`, and `EDI`, and cleans four stack
bytes on return. Its sole four-byte stack argument is retained in `EBX`.

The function always sets `EAX` to one before returning. It performs no observed
mutation of the component or any list item.

## Transfer helper relationship

Every outward data transfer calls `0x00542AA0`. The reconstruction represents
that outside callee as an external three-argument function:

```text
0x00542AA0(serializer, source, byteCount)
```

The first argument is the method's stack argument. For direct component fields,
the source is the field address. For getter results, the retail code first stores
each return value in a stack temporary and then passes the temporary's address to
the transfer helper.

The internals of `0x00542AA0` remain outside this slice. The native test observes
only the transfer order, source value, and byte count presented by this method.

## Fixed component transfer order

The method emits eight fixed component transfers before walking either list.

| Order | Source | Bytes |
|---:|---|---:|
| 1 | Signed first-list count at `ConAIComponent +0xF0` | 4 |
| 2 | Length of text at `+0x1F8`, excluding its terminator | 4 |
| 3 | Text bytes at `+0x1F8`, excluding its terminator | Length |
| 4 | Float at `+0x2FC` | 4 |
| 5 | Float at `+0x300` | 4 |
| 6 | Float at `+0x304` | 4 |
| 7 | Value at `+0x308` | 4 |
| 8 | Value at `+0x30C` | 4 |

The value at `+0x310` is not transferred by this method.

## First-list traversal

Traversal begins at the first inline object's oldest link, which is the `+0x6C`
field of the sentinel at `ConAIComponent +0xF4`. Equivalently, the first load is
from component offset `+0x160`.

For every item, the loop:

1. Stops when the current pointer equals the inline sentinel.
2. Stops when the current pointer is null.
3. Otherwise processes the current `ConAIObject`.
4. Advances through the current item's `+0x6C` link.

The loop does not read `+0xF0` to decide whether an item exists. The count at
`+0xF0` is only the first raw transfer. Consequently, a mismatched count does not
truncate or extend the item walk. The method trusts the ring's sentinel and null
termination and provides no cycle protection.

## Fifteen transfers per item

Every visited list item contributes exactly fifteen transfers.

| Order | Source | Retail path |
|---:|---|---|
| 1 | Item text length, excluding terminator | Stack temporary |
| 2 | Item text bytes, excluding terminator | Getter `0x005FD7C0`, then a stack buffer |
| 3 | Value at `+0x04` | Getter `0x00553EA0` |
| 4 | Value at `+0x08` | Getter `0x00439380` |
| 5 | Value at `+0x0C` | Getter `0x005812D0` |
| 6 | Float at `+0x50` | Getter `0x005FD7D0` |
| 7 | Float at `+0x54` | Getter `0x005FD7E0` |
| 8 | Float at `+0x58` | Getter `0x005FD7F0` |
| 9 | Float at `+0x5C` | Getter `0x005FD800` |
| 10 | Float at `+0x60` | Getter `0x005FD810` |
| 11 | Float at `+0x64` | Getter `0x005FD820` |
| 12 | Value at `+0x68` | Getter `0x005FD830` |
| 13 | Value at `+0x74` | Getter `0x005FD4D0` |
| 14 | Value at `+0x78` | Getter `0x005629D0` |
| 15 | Value at `+0x7C` | Getter `0x005FC2A0` |

Each getter return is stored in a stack temporary before the corresponding
four-byte transfer. The text path copies the source text to a `0x104`-byte stack
buffer with `strlen`/`strcpy` semantics, computes the length without the
terminator, transfers that length, and then transfers exactly that many text
bytes. It does not transfer the NUL terminator. It also does not add a new bound
to the retail copy.

## Second-list count and traversal

Immediately after the first-list walk, the method transfers the signed
second-list count at `ConAIComponent +0x174`. It then begins at the second
inline object's oldest link, which is the `+0x6C` field of the sentinel at
`+0x178`, or component offset `+0x1E4`.

The second traversal has the same fifteen-transfer item order and the same
sentinel-or-null termination rule. It does not treat a zero `+0x174` as an
empty-list special case. The raw count is transferred regardless of the linked
ring's contents.

For `N1` first-list items and `N2` second-list items, the complete transfer count
is:

```text
8 fixed component transfers
+ 15 * N1 first-list item transfers
+ 1 second-list count transfer
+ 15 * N2 second-list item transfers
```

The native fixture uses three first-list items and two second-list items. It
therefore expects `8 + 45 + 1 + 30 = 84` transfers.

## Cross-family evidence

The already recovered PlayStation 2 corpus contains a structurally corresponding
ConAI save routine in `src/ai/con_ai_save.cpp`. It has the same component order
of one count, text, three floats, and two values, followed by the first list, a
second count, and the second list. It also emits the same fifteen values per
item. This independent edition provides supporting evidence for the transfer
order. It does not substitute for the PC machine code and does not establish a
retail symbol name.

## Reconstruction and verification

The promoted production source is
[`src/pc/ai/conai_component_serialize_005fb450_005fb92f.cpp`](../src/pc/ai/conai_component_serialize_005fb450_005fb92f.cpp).
The native behavior test is
[`src/pc/ai/pc_conai_component_serialize_test.cpp`](../src/pc/ai/pc_conai_component_serialize_test.cpp).
CMake registers it as `aoe2_pc_conai_component_serialize_tests`, and the Windows
build script runs it alongside the other PC-native gates.

The test fixture deliberately sets the first-list count to two while linking
three items, and sets the second-list count to zero while linking two items. It
checks:

- The return value is one.
- Neither the component nor any list item is mutated.
- Eight fixed component transfers precede the first list.
- The raw first count is two, but three first-list items are still emitted.
- The raw second count is zero, but two second-list items are still emitted.
- Each item emits exactly fifteen transfers in the documented order.
- The external getter calls occur once per item in the documented order.
- The complete fixture produces eighty-four transfers and twenty-five external
  getter calls.
- Direct component field transfers use the original field addresses.
- Getter-result transfers are checked by value and order, because their source
  addresses are retail stack temporaries.

The required red state was reproduced before implementation. The new executable
failed to link with exactly one unresolved external:

```text
error LNK2019: unresolved external symbol
"public: unsigned int __thiscall aoe2::pc::ConAIComponent::Serialize005FB450(unsigned int)"
```

After implementation, the Windows build passed all registered PC-native tests.

## Limits

- `Serialize005FB450`, `ConAIComponent`, `ConAIObject`, and every positional
  field name remain observational.
- The retail image provides no usable RTTI or exported C++ symbol for this
  family.
- The higher-level meanings of the text, positional fields, floats, integers,
  list counts, and the three derived item values remain unknown.
- `0x00542AA0` is outside this slice and is represented only by its observed
  call interface.
- The external getter identities at `0x00553EA0`, `0x00439380`,
  `0x005812D0`, `0x005FD4D0`, and `0x005629D0` are recovered from this method's
  call sites and return-value use, not from RTTI.
- Text copies trust that the source buffers are NUL-terminated.
- Both list walks trust sentinel or null termination and do not detect cycles.
- Neither list count controls its traversal.
- Final linked-image placement and byte equivalence remain pending.