# ConAI position lookups at 0x005FBF70 through 0x005FC0BF

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and callable boundaries

| Property | Value |
|---|---:|
| Address range | `0x005FBF70` through `0x005FC0BF` |
| Size | 336 bytes |
| Capstone instruction count | 145 |
| Raw-code SHA-256 | `4DB0CFC1BF3E39A38611C214E56F11F739271AAFE1C7737423E36F93597F2EA6` |

The complete raw listing is
[`conai_position_lookups_005fbf70_005fc0bf_disassembly.txt`](conai_position_lookups_005fbf70_005fc0bf_disassembly.txt).

| Address range | Size | Instructions | Final instruction |
|---|---:|---:|---|
| `0x005FBF70` through `0x005FBF9F` | 48 | 22 | `RET 0xC` followed by two NOP bytes |
| `0x005FBFA0` through `0x005FBFCF` | 48 | 22 | `RET 0xC` followed by two NOP bytes |
| `0x005FBFD0` through `0x005FC06F` | 160 | 69 | `RET 8` followed by thirteen NOP bytes |
| `0x005FC070` through `0x005FC0BF` | 80 | 32 | `RET 8` followed by eight NOP bytes |

Parallel vtable slots establish the first two methods.

| Vtable slots | Method |
|---|---|
| `0x00639ED8` and `0x00649518` | `0x005FBF70` |
| `0x00639EDC` and `0x0064951C` | `0x005FBFA0` |

The second two callables are absent from those vtable slots. Direct calls
establish their boundaries and reuse.

| Caller | Callee |
|---|---|
| `0x00493975` | `0x005FC070` |
| `0x004A69AE` | `0x005FBFD0` |
| `0x004A7599` | `0x005FBFD0` |
| `0x005FBAF0` | `0x005FBFD0` |
| `0x005FBF7C` | `0x005FBFD0` |
| `0x005FBFAC` | `0x005FBFD0` |

The retail image has no usable RTTI or exported C++ symbol for this family.
All method names here are observational reconstruction names.

## Counter wrappers

`0x005FBF70` and `0x005FBFA0` are parallel three-stack-argument methods. The
first two arguments are the float values compared with each item's `+0x50` and
`+0x54` fields. The third argument is a signed 32-bit repeat count.

Both wrappers pass their first two arguments to lookup helper `0x005FBFD0`.
The helper's result is tested for null before the repeat count is read. A
missing position therefore returns safely even when the repeat count is
positive.

For a found item, a positive count invokes one accessor once per repetition.
`0x005FBF70` calls increment helper `0x005FC2D0`, while `0x005FBFA0` calls
decrement helper `0x005FC2E0`. A zero or negative count performs no repetitions.
The decrement helper clamps a negative result to zero after each call.

## Position lookup helpers

`0x005FBFD0` searches the first list starting at component offset `+0x160`,
which is the first inline sentinel's `+0x6C` link. For every item it reads
`+0x50` through getter `0x005FD7D0` and compares that value with the first
float argument. Only when that comparison reports equality does it read
`+0x54` through getter `0x005FD7E0` and compare the second float. A partial
coordinate match is therefore a miss and advances to the next item.

If the first list reaches its inline sentinel at `+0xF4` or a null link without
a match, `0x005FBFD0` repeats the same search on the second list. The second
traversal starts at component offset `+0x1E4`, the second inline sentinel's
`+0x6C` link, and stops at the inline sentinel at `+0x178` or a null link. The
first match found in either list is returned. When both lists miss, the helper
clears `EAX` and returns a null pointer.

`0x005FC070` performs only the second-list search. It uses the same getter pair,
ordered comparisons, first-match stop behavior, sentinel test, and null-link
test as the second half of `0x005FBFD0`.

Neither lookup reads the signed count at `+0xF0`, the signed count at `+0x174`,
or either sentinel's `+0x70` link. No lookup mutates a list, repairs a link, or
detects a cycle.

## Native regression evidence

The promoted production source is
[`src/pc/ai/conai_position_lookups_005fbf70_005fc0bf.cpp`](../src/pc/ai/conai_position_lookups_005fbf70_005fc0bf.cpp).
The native behavior test is
[`src/pc/ai/pc_conai_position_lookup_test.cpp`](../src/pc/ai/pc_conai_position_lookup_test.cpp).
CMake registers it as `aoe2_pc_conai_position_lookup_tests`.

The required red state was reproduced before implementation. After initializing
the MSVC x86 environment, the new test executable failed to link with exactly
four unresolved external methods.

```text
ConAIComponent::MatchPositionIncrementField7C_005FBF70
ConAIComponent::MatchPositionDecrementField7C_005FBFA0
ConAIComponent::FindPositionFirstOrSecondList_005FBFD0
ConAIComponent::FindPositionSecondList_005FC070
```

The linker result was `fatal error LNK1120: 4 unresolved externals`.

The green native fixture links two first-list items and two second-list items
and deliberately stores counts of `-11` and `13`. The first items and first
second-list item duplicate the lookup position. The test checks that

- `0x005FBFD0` returns the first-list duplicate before consulting the second
  list.
- `0x005FC070` ignores the first list and returns the first second-list match.
- Partial X-only and Y-only coordinate matches do not select an item.
- `0x005FBF70` and `0x005FBFA0` update only the selected item.
- Positive counts apply the increment or decrement once per repetition.
- Zero and negative repeat counts perform no mutation.
- Both wrappers leave both list counts unchanged.
- Positive-count wrappers miss safely when both lists contain no match.
- A first-list null head lets `0x005FBFD0` reach the second list.
- Null links and self-linked empty sentinels produce a null result.
- Four decrement repetitions reach zero from a value of three, exercising the
  retail clamp in `0x005FC2E0`.

One green-state debugging correction is part of the evidence. An initial
implementation omitted the retail wrapper's null-result test, which caused a
positive-count partial-coordinate miss to dereference a null item. The native
test exposed that difference before integration.

## Limits

- `ConAIComponent`, `ConAIObject`, all method names, and all positional field
  names remain observational.
- The higher-level meanings of `+0x50`, `+0x54`, `+0x7C`, `+0xF0`, and `+0x174`
  remain unknown.
- The helpers trust every list link and do not detect cycles.
- The two list counts are never consulted.
- Final linked-image placement and byte equivalence remain pending.
