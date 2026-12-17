# ConAI plan loader at 0x005FB930 through 0x005FBC0F

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and boundaries

| Property | Value |
|---|---:|
| Address range | `0x005FB930` through `0x005FBC0F` |
| Size | 736 bytes |
| Capstone instruction count | 236 |
| Raw-code SHA-256 | `08785E7E6012D1E63BA9492EBDCA49B751938287912E66EF66F6B28E8DE7EAE4` |
| Terminator | `RET 0x18` at `0x005FBC03` |
| Padding | Ten NOP bytes through `0x005FBC0F` |

The complete raw listing is
[`conai_plan_loader_005fb930_005fbc0f_disassembly.txt`](conai_plan_loader_005fb930_005fbc0f_disassembly.txt).

Parallel vtable slots establish the callable boundary.

| Vtable slots | Method |
|---|---|
| `0x00639EC4` and `0x00649504` | `0x005FB930` |

The prior slots at `0x00639EC0` and `0x00649500` point to serializer
`0x005FB450`, and the next slots at `0x00639EC8` and `0x00649508` point to
`0x00553E90`. The retail image has no usable RTTI or exported C++ symbol for
this family. `LoadPlan005FB930` is therefore an observational reconstruction
name supported by the fully analyzed PlayStation 2 routine
`func_0013EE20`, named `ConAI::LoadPlan` in
`docs/ps2_binary_analysis.md`.

## Inputs and return values

`0x005FB930` is a six-stack-argument thiscall method. Its arguments are

1. A plan-name pointer.
2. A signed extent stored at `+0x308`.
3. A signed extent stored at `+0x30C`.
4. A float stored at `+0x2FC`.
5. A float stored at `+0x300`.
6. A float stored at `+0x304`.

It returns `1` for a `"NONE"` name, an empty name, and a consumed plan stream.
It returns `0` when the plan stream cannot be opened.

The method first calls bounds updater `0x005FBC20` with arguments two through
six. It calls first-list cleanup `0x005FC0C0` only when the current count at
`+0xF0` is greater than zero, then calls second-list cleanup `0x005FC110`
unconditionally.

## Plan-name handling

The original plan-name pointer is copied into the component text buffer at
`+0x1F8` through bounded copier `0x00614D60` with count `0x3F`. The helper
copies or zero-pads exactly `0x3F` bytes and leaves the following byte
unchanged.

A copied name equal to retail string `"NONE"` at `0x0067069C`, or an empty
copied name, sends `"There is no construction plan to load."` at `0x006812F8`
to common history logger `0x005F63A0` and returns one. An empty name is first
replaced with retail string `"NULL"` at `0x00681180`.

Every other copied name first sends
`"Loading construction plan in file '%s'."` at `0x68133C` to `0x005F63A0`.
The original plan-name pointer is the history format argument. The method then
formats the copied name with `"%s"` at `0x66B374` through `0x0061442B`, opens
that result in mode `"r"` at `0x66B0F4` through `0x006139A1`, and returns zero
when the stream result is null.

## Text file parsing

The method reads each line into a 0x100-byte stack buffer through
`0x006156B0`. Every successfully read line is first scanned with
`" %c%c"` at `0x673FDC` through `0x0061567C`. A line is skipped only when both
reported characters are `/`, allowing leading whitespace before a `//` comment.

Every non-comment line is scanned again with
`"%f %f %f %f %f %f %d %s "` at `0x681320`. The eight conversion targets are
positional. The first three parsed floats receive the component fields at
`+0x2FC`, `+0x300`, and `+0x304` respectively. The fourth parsed float remains
unchanged. The row name occupies a `0x40`-byte stack buffer. The retail scanner
return value is ignored.

The duplicate lookup calls `0x005FBFD0` with the transformed first and second
floats, in that order. A match skips the row without allocating or constructing
an object.

A non-duplicate row allocates `0x80` bytes through `0x006137B0` and constructs
a `ConAIObject` through `0x005FC1B0` with

1. Transformed parsed float one.
2. Transformed parsed float two.
3. Transformed parsed float three.
4. Raw parsed float four.
5. Raw parsed float five.
6. Raw parsed float six.
7. The parsed integer.
8. The parsed row-name buffer.

The new item is appended to the first list by setting its `+0x6C` link to the
inline sentinel at `+0xF4`, its `+0x70` link to the old sentinel tail at
`+0x164`, repairing the old tail's `+0x6C` link, updating `+0x164`, and
incrementing `+0xF0` with raw 32-bit `INC` wrap semantics.

At end of stream the method closes the stream through `0x00613896`. It then
searches the copied plan name for `".tmp"` at `0x673FD4` through `0x00614E60`
and, when found, passes the copied name to `0x006146B8`.

## Retail strings and external calls

| Address or callee | Observed role |
|---|---|
| `0x0067069C` | `"NONE"` |
| `0x00681180` | `"NULL"` |
| `0x006812F8` | `"There is no construction plan to load."` |
| `0x0068133C` | `"Loading construction plan in file '%s'."` |
| `0x0066B374` | `"%s"` |
| `0x0066B0F4` | `"r"` |
| `0x00673FDC` | `" %c%c"` |
| `0x00681320` | `"%f %f %f %f %f %f %d %s "` |
| `0x00673FD4` | `".tmp"` |
| `0x005F63A0` | Common AI history logger |
| `0x0061442B` | Text formatter |
| `0x006139A1` | Stream opener |
| `0x006156B0` | Line reader |
| `0x0061567C` | Text scanner |
| `0x00613896` | Stream closer |
| `0x00614E60` | Substring search |
| `0x006146B8` | Text-path method |
| `0x006137B0` | Memory allocator |
| `0x005FBFD0` | Position lookup |
| `0x005FC1B0` | Derived-object constructor |

## Native regression evidence

The promoted production source is
[`src/pc/ai/conai_plan_loader_005fb930_005fbc0f.cpp`](../src/pc/ai/conai_plan_loader_005fb930_005fbc0f.cpp).
The native behavior test is
[`src/pc/ai/pc_conai_plan_loader_test.cpp`](../src/pc/ai/pc_conai_plan_loader_test.cpp).
CMake registers it as `aoe2_pc_conai_plan_loader_tests`.

The valid red state reproduced exactly one unresolved method after two
test-harness compile defects were corrected.

```text
ConAIComponent::LoadPlan005FB930
```

The linker result was `fatal error LNK1120: 1 unresolved externals`.

The green fixture checks

- `"NONE"` and empty-name returns and history records.
- Replacement of an empty name with `"NULL"`.
- Conditional first-list cleanup and unconditional second-list cleanup.
- Deletion order and flags value one for one first-list and two second-list
  items.
- Failed-open return zero with bounds still configured.
- Loading history, `"%s"` formatting, and `"r"` mode.
- Four line reads plus one end-of-stream result.
- Seven scanner calls, consisting of four prefix scans and three row scans.
- Leading-whitespace comment skipping.
- Transformation of parsed fields one, two, and three.
- Preservation of parsed field four as the constructor argument for `+0x5C`.
- Duplicate suppression through `0x005FBFD0`.
- Two `0x80`-byte allocations and two retained constructions.
- Constructor fields, identifiers, names, and ring links.
- Stream closure, `".tmp"` search, and the `0x006146B8` call.

Four green-state corrections were part of the evidence. The first added the
missing scanner and stream records. The second initialized later components'
counts and self-linked sentinels after seeding them, preventing the retail
updater from following a deliberately invalid `0xA5A5A5A5` list head. The
third corrected the duplicate lookup argument order after the native fixture
allocated three items instead of two. The fourth corrected the transformed-row
mapping after rechecking the two pushes before `FSTP`. Those pushes lower
`ESP`, so the transformed third float is stored back into parsed float three
and the raw fourth float remains the constructor argument for `+0x5C`.
Rechecking the retail push order also established that the transformed first
float is passed before the transformed second float.

## Limits

- `ConAIComponent`, `ConAIObject`, `LoadPlan005FB930`, and every field name
  remain observational.
- The higher-level meanings of the parsed row fields and the `0x006146B8` path
  method remain unknown.
- Malformed rows are not rejected, and the scanner return value is ignored.
- Allocation failure is not guarded.
- Exception unwind state around `0x005FC1B0` is not reconstructed.
- Final linked-image placement and byte equivalence remain pending.
