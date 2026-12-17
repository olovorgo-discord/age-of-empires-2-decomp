# ConAI plan helpers at 0x005FBC10 and 0x005FBC20

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and callable boundaries

| Property | Value |
|---|---:|
| Address range | `0x005FBC10` through `0x005FBE0F` |
| Size | 512 bytes |
| Capstone instruction count | 156 |
| Raw-code SHA-256 | `302A78D92E1E3C867114F045F076B10F65C0784EA83347D54888D6AC3CD51106` |
| First callable | `0x005FBC10` |
| Second callable | `0x005FBC20` |
| Helper terminator | `RET 0x14` at `0x005FBDFE` |
| Final instruction | One trailing NOP byte at `0x005FBE0F` |

The complete raw listing is
[`conai_component_plan_helpers_005fbc10_005fbe0f_disassembly.txt`](conai_component_plan_helpers_005fbc10_005fbe0f_disassembly.txt).

The range begins with the three-byte getter at `0x005FBC10`. Nine NOP bytes occupy
`0x005FBC17` through `0x005FBC1F`. The five-argument helper begins at
`0x005FBC20`.

The getter has one direct call at `0x0045A4C6`. That caller adds `0x1030` to an
AI object pointer and passes the result to `0x005FBC10`, establishing the text
field at component-offset `+0x1F8`.

The helper has two direct callers:

- `0x0048B7A5`
- `0x005FB978`

Both callers place `this` in `ECX` and push five four-byte arguments before the
call. `RET 0x14` therefore identifies a thiscall helper with five stack
arguments. The call at `0x005FB978` is inside plan loader `0x005FB930`, which
is reconstructed separately.

The retail image has no usable RTTI or exported C++ symbol for this family. The
names `GetText005FBC10` and `UpdateFirstList005FBC20` are observational
reconstruction names.

## Text getter `0x005FBC10`

The complete callable is:

```text
LEA EAX, [ECX + 0x1F8]
RET
```

It returns the address of `ConAIComponent +0x1F8` and does not modify the
component.

## Helper arguments and storage

`0x005FBC20` receives these five stack arguments:

| Stack argument | Reconstruction name | Stored field |
|---:|---|---|
| 1 | `field308` | `+0x308` |
| 2 | `field30C` | `+0x30C` |
| 3 | `field2FC` | `+0x2FC` |
| 4 | `field300` | `+0x300` |
| 5 | `field304` | `+0x304` |

The first two arguments are signed 32-bit integers. The machine code decrements
them and reloads them with signed `FILD`, so the shared model uses
`std::int32_t`. The last three arguments are floats.

All five values are stored before validation. An invalid call therefore leaves
the five new values visible at `+0x2FC`, `+0x300`, `+0x304`, `+0x308`, and
`+0x30C`.

## Validation branches

The helper rejects an argument set before translating any list item when any of
these conditions holds:

1. The first float is zero, negative, or unordered.
2. The second float is zero, negative, or unordered.
3. The first signed integer is less than or equal to the first float.
4. The second signed integer is less than or equal to the second float.

The two float checks compare against the quadword zero at `0x006355D0`. The two
integer checks use signed `FILD` followed by `FCOMP` against the corresponding
float. `FILD` preserves the complete signed 32-bit integer, so the
reconstruction uses a `double` comparison intermediate and does not round the
extent to `float` first. All four checks test x87 condition bits `C0` and `C3`
through `TEST AH, 0x41`; equality and unordered values take the rejection path.

On rejection, `0x005FBC20` calls first-list cleanup helper `0x005FC0C0` and
returns. That cleanup traversal does not inspect the count at `+0xF0`. It visits
every linked item, calls each item's first vtable slot with flags value one,
resets both first-list sentinel links, and clears the count. The second list at
`+0x178` and its count at `+0x174` remain untouched.

## Valid traversal and translation

Valid arguments enter a first-list walk beginning at the sentinel's oldest link,
which is the `+0x6C` field of the inline object at `ConAIComponent +0xF4`. The
first load is from component-offset `+0x160`.

The loop stops only when the current pointer equals the inline sentinel or is
null. The signed count at `+0xF0` does not bound the loop.

For each visited item, the helper:

1. Reads `+0x50` through `0x005FD7D0`.
2. Adds the first float.
3. Writes the sum through `0x005FD840`.
4. Reads `+0x54` through `0x005FD7E0`.
5. Adds the second float.
6. Writes the sum through `0x005FD850`.
7. Reads `+0x58` through `0x005FD7F0`.
8. Adds the third float.
9. Writes the sum through `0x005FD860`.

Thus every visited item receives exactly three external setter calls, in the
order `0x005FD840`, `0x005FD850`, and `0x005FD860`.

## Bounds and removal

After translation, the helper reads the size fields at `+0x5C` and `+0x60`,
multiplies each by the float `0.5` at `0x00635978`, and evaluates four bounds.

An item is removed when any of these conditions holds:

1. Translated `+0x50` minus half of `+0x5C` is below zero.
2. Translated `+0x54` minus half of `+0x60` is below zero.
3. Translated `+0x50` plus half of `+0x5C` exceeds the first signed integer
   minus one.
4. Translated `+0x54` plus half of `+0x60` exceeds the second signed integer
   minus one.

The lower-bound comparisons use `FCOMP` against the zero at `0x006355C8` and
test only condition bit `C0`. Equality is retained. An unordered comparison
takes the removal path.

Each upper-bound comparison reloads the corresponding signed integer, decrements
it, loads that decremented value with signed `FILD`, compares it with the
translated position plus half its size using `FCOMPP`, and tests condition bit
`C0`. The reconstruction keeps that decremented signed integer in a `double`
comparison intermediate, preserving all 32 bits before the comparison. Again,
equality is retained and an unordered comparison removes the item.

When an item is removed:

1. The signed count at `+0xF0` is decremented once with raw 32-bit `DEC`
   semantics. An `INT_MIN` count therefore wraps to `INT_MAX`.
2. The item's `+0x70` predecessor and `+0x6C` successor are loaded.
3. The predecessor's `+0x6C` becomes the successor.
4. The successor's `+0x70` becomes the predecessor.
5. The item's first vtable slot is invoked with one stack argument and flags
   value one.
6. Traversal resumes at the removed item's former successor.

The count is not consulted before removal and is not clamped. It can become
negative if it was already inconsistent with the linked ring, and an `INT_MIN`
count wraps to `INT_MAX` after one removal. The helper trusts
both links and does not add cycle detection.

## Native regression evidence

The promoted production source is
[`src/pc/ai/conai_plan_helpers_005fbc10_005fbe0f.cpp`](../src/pc/ai/conai_plan_helpers_005fbc10_005fbe0f.cpp).
The native behavior test is
[`src/pc/ai/pc_conai_plan_helpers_test.cpp`](../src/pc/ai/pc_conai_plan_helpers_test.cpp).
CMake registers the executable as `aoe2_pc_conai_plan_helpers_tests`, and the
Windows build script runs it with the other PC-native gates.

The valid-argument fixture links eight items while storing a deliberate count
of nine. It uses extent values `100` and `80`, translation values `10.0f`,
`20.0f`, and `30.0f`, and item size `10.0f` by `10.0f`.

The eight items cover:

- One interior retained item.
- One lower-X failure.
- Exact lower-X equality.
- Exact lower-Y equality.
- Exact upper-X equality.
- Exact upper-Y equality.
- One upper-Y failure.
- One upper-X failure.

The test first checks an `INT_MIN` count. One lower-bound removal wraps that
count to `INT_MAX`, matching the retail 32-bit `DEC` instruction.

The test also checks two large-integer precision cases:

- Extent `16777217` is accepted when compared with `16777216.0f`, proving that
  the signed 32-bit value is not rounded to `float` before validation.
- Extent `16777220` removes an item whose translated upper edge is
  `16777220.5`, proving that the upper bound uses the exact decremented signed
  integer rather than a value first rounded to `float`.

The test checks:

- `0x005FBC10` returns `+0x1F8` without mutation.
- All five arguments are stored before any branch is taken.
- All three setter calls occur once per visited item, producing twenty-four
  setter calls for eight items.
- Translation happens before removal.
- Exactly three items are deleted, in traversal order, with flags value one.
- The count changes from nine to six, proving it is not a loop bound.
- The five retained items remain one bidirectional ring with the sentinel.
- The second-list count and both second-list sentinel links remain unchanged.
- Each of the four invalid branches stores its arguments, clears the first list,
  leaves the item untranslated, and leaves the second list unchanged.

The required red state was reproduced before implementation. The new executable
failed to link with exactly two unresolved external methods:

```text
ConAIComponent::GetText005FBC10
ConAIComponent::UpdateFirstList005FBC20
```

After implementation, the authoritative Windows build passed all registered
PC-native tests.

## Cross-edition relationship

The PlayStation 2 corpus contains a structurally corresponding helper in
`src/ai/con_ai_plan_setup.cpp`, function `func_0013EEF0`. It stores two integer
dimensions and three float offsets, rejects invalid dimensions or offsets,
translates each first-list item, and removes items below the lower bounds or
above each dimension minus one. This independent edition corroborates the
interpretation of the PC argument order and comparison directions. It does not
replace the PC machine-code evidence and does not establish retail symbol names.

## Limits

- `GetText005FBC10`, `UpdateFirstList005FBC20`, `ConAIComponent`, and every
  positional field name remain observational.
- The higher-level gameplay meanings of `+0x1F8`, `+0x2FC`, `+0x300`, `+0x304`,
  `+0x308`, and `+0x30C` remain unknown.
- The two signed integers behave as extents in the bounds comparisons, but the
  retail image does not provide a semantic field name.
- The three floats behave as translation offsets, but their higher-level meaning
  remains unknown.
- The four invalid branches store all five inputs before clearing the first
  list.
- The valid walk is controlled solely by the first-list `+0x6C` links and does
  not detect cycles.
- The signed count is only decremented and is not used as a loop bound.
- Final linked-image placement and byte equivalence remain pending.
