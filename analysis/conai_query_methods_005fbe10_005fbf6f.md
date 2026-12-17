# ConAI query methods at 0x005FBE10, 0x005FBE60, and 0x005FBEE0

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and callable boundaries

| Property | Value |
|---|---:|
| Address range | `0x005FBE10` through `0x005FBF6F` |
| Size | 352 bytes |
| Capstone instruction count | 158 |
| Raw-code SHA-256 | `071521642FE8F617121EE80FCC8A7AE20D5AC3792A1309A6B73C4700EACC439F` |
| First callable | `0x005FBE10` |
| Second callable | `0x005FBE60` |
| Third callable | `0x005FBEE0` |
| First two terminators | `RET 8` |
| Third terminator | `RET 0xC` |
| Final instruction | Fourteen trailing NOP bytes through `0x005FBF6F` |

The complete raw listing is
[`conai_query_methods_005fbe10_005fbf6f_disassembly.txt`](conai_query_methods_005fbe10_005fbf6f_disassembly.txt).

Parallel vtable slots independently establish all three boundaries:

| Vtable slots | Method |
|---|---|
| `0x00639ECC` and `0x0064950C` | `0x005FBE10` |
| `0x00639ED0` and `0x00649510` | `0x005FBEE0` |
| `0x00639ED4` and `0x00649514` | `0x005FBE60` |

The vtable order is `0x005FBE10`, `0x005FBEE0`, and `0x005FBE60`. The machine-code
address order places `0x005FBE60` before `0x005FBEE0`. The retail image has no
usable RTTI or exported C++ symbol for this family, so all method names here are
observational reconstruction names.

## Shared traversal rule

All three methods walk only the first list. They begin at the inline sentinel's
oldest link, component offset `+0x160`, and stop when the current pointer equals
the inline sentinel at `+0xF4` or is null.

The signed count at `+0xF0` is neither read nor changed. The second list and its
count at `+0x174` are untouched. No method detects cycles.

## Query-and-set method `0x005FBE10`

`0x005FBE10` is a two-argument thiscall method. Its first argument is a pointer
to a `ConAIObject` used as a query object. Its second argument is a four-byte
value.

For each visited item, it calls equality helper `0x005FC270` with the current
item and the query object. That helper compares `+0x50` and `+0x54` and returns
true only when both fields are equal.

On the first match, `0x005FBE10` stores its second argument in the matched
item's `+0x78` field through setter `0x005FC2C0` and returns immediately.
Later duplicate matches are not visited. If no item matches, no item is changed.

## Query-and-return method `0x005FBE60`

`0x005FBE60` uses the same `0x005FC270` query-object match rule. Its second
argument is compared with the value one.

On the first match it:

1. Clears `+0x74` through `0x005FC2B0`.
2. Clears `+0x78` through `0x005FC2C0`.
3. Reads `+0x0C` through external getter `0x005812D0`.
4. Passes `-1` to external method `0x005CA680`.
5. Decrements `+0x7C` through `0x005FC2E0` only when its second argument is one.
6. Returns the value read from `+0x0C`.

The getter call happens before the method call. If no item matches, it returns
`0xFFFFFFFF`.

## Position-and-return method `0x005FBEE0`

`0x005FBEE0` takes three stack arguments: two floats and a four-byte flag. It
replaces the query-object comparison with direct comparisons of each item's
`+0x50` and `+0x54` fields, obtained through getters `0x005FD7D0` and
`0x005FD7E0`.

Its match action and return behavior are identical to `0x005FBE60`, including
the two external calls, their order, the `-1` method argument, the conditional
decrement of `+0x7C`, and the `0xFFFFFFFF` no-match return.

## Native regression evidence

The promoted production source is
[`src/pc/ai/conai_query_methods_005fbe10_005fbf6f.cpp`](../src/pc/ai/conai_query_methods_005fbe10_005fbf6f.cpp).
The native behavior test is
[`src/pc/ai/pc_conai_query_methods_test.cpp`](../src/pc/ai/pc_conai_query_methods_test.cpp).
CMake registers it as `aoe2_pc_conai_query_methods_tests`, and the Windows build
script runs it with the other PC-native gates.

The test links three first-list items while deliberately storing a count of zero.
The first two items have matching `+0x50` and `+0x54` values, proving that all
three methods stop at the first match. The third item has a different position.

The test checks:

- `0x005FBE10` updates only the first duplicate match's `+0x78`.
- `0x005FBE10` makes no external calls and changes nothing on a missed query.
- `0x005FBE60` returns the first match's `+0x0C`.
- `0x005FBE60` clears `+0x74` and `+0x78`.
- `0x005FBE60` calls `0x005812D0` before `0x005CA680`.
- `0x005CA680` receives `-1`.
- `0x005FBE60` decrements `+0x7C` only when its flag is one.
- `0x005FBEE0` gives the same results for direct position matches.
- Missed query and position searches return `0xFFFFFFFF` and make no external
  calls.
- The first-list count remains zero and the second list remains unchanged.

The required red state was reproduced before implementation. The new executable
failed to link with exactly three unresolved external methods:

```text
ConAIComponent::MatchQuerySetField78_005FBE10
ConAIComponent::MatchQueryGetField0C_005FBE60
ConAIComponent::MatchPositionGetField0C_005FBEE0
```

After implementation, the authoritative Windows build passed all registered
PC-native tests.

## Cross-edition relationships

The PlayStation 2 corpus contains three structurally corresponding routines in
`src/ai/con_ai_query.cpp`:

| PC method | PS2 routine |
|---|---|
| `0x005FBE10` | `func_0013F190` |
| `0x005FBE60` | `func_0013F220` |
| `0x005FBEE0` | `func_0013F2F0` |

The PS2 routines use the same first-list walk, first-match stop behavior, reset
sequence, external getter and method order, conditional decrement, and
`-1` no-match result. This independent edition corroborates the PC behavior but
does not establish retail symbol names.

## Limits

- `ConAIComponent`, `ConAIObject`, all method names, and all positional field
  names remain observational.
- The higher-level meanings of `+0x0C`, `+0x50`, `+0x54`, `+0x74`, `+0x78`,
  and `+0x7C` remain unknown.
- `0x005CA680` remains outside this slice and is represented only by its
  observed call interface.
- The methods trust the first-list links and do not detect cycles.
- The first-list count is never consulted.
- Final linked-image placement and byte equivalence remain pending.
