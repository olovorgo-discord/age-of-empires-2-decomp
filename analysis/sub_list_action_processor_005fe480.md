# SubList action processor at 0x005FE480 through 0x005FE65F

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and callable boundary

| Property | Value |
|---|---:|
| Address range | `0x005FE480` through `0x005FE65F` |
| Size | 480 bytes |
| Linear Capstone instruction count | 169 |
| Raw-code SHA-256 | `0021A27309DE7A7348DDEBB6FA7671BA4CE743D806BB913913E8388DD59AB343` |
| Raw-code SHA-1 | `A43A50B75A55D92712D91469BC6C5A327F104EE0` |

The complete raw listing is
[`sub_list_action_processor_005fe480_disassembly.txt`](sub_list_action_processor_005fe480_disassembly.txt).

The routine is a 32-bit x86 thiscall method. It occupies derived `SubList`
vtable slot `+0x28`. The derived vtable begins at `0x006499EC`, placing this
entry at `0x00649A14`. The PlayStation 2 corpus identifies the corresponding
method as `func_0013BE90`, the validation and nested-node execution method.

The method computes `action - 1`, bounds it to thirteen entries, indexes a
dispatch byte at `0x005FE650`, and enters an indirect jump table at
`0x005FE638`. Only the relevant branch semantics are reconstructed as a switch
over the byte at `+0x0C`.

## Action dispatch

### Done at action 1

Done stores no state and makes no native calls. It returns one.

### Goto at action 4

Goto invokes the collection method at `+0x34` through its vtable slot `+0x10`.
A result from one through five calls this object's action setter at slot
`+0x5C` with action `2`, Wait. A zero result and a result above five retain
the current action. The method returns zero in every Goto case.

The reconstruction names the collection boundary
`CallSubListCollectionEvaluate_00601BD0`. Evaluation occurs before the
decision to set Wait.

### Work at action 6

Work first resolves a primary point through `0x005FE910`. If that point is
not `-1`, it calls `0x004D3740` with the context at `+0x08`, the point, and
mask `0x40000000`. A zero result notifies resolver slot `+0x124` with event
`0x207`, category `0x266`, and two zero arguments, then sets Wait. A non-zero
result continues.

Before invoking virtual slot `+0x60`, Work requires both context `+0x24` and
the signed count at that object's `+0x04` to be non-null and positive. A
missing or non-positive counter skips slot `+0x60`, all later resolver
notifications, and sets Wait directly.

If slot `+0x60` returns non-zero, Work resolves a secondary point and calls
`0x004D3070` with the context and point. A false result notifies resolver slot
`+0x124` with event `0x207` and sets Wait. A true result rechecks context
`+0x24` and its count, then notifies resolver slot `+0x124` with event `0x206`
and sets Wait. If either counter check fails, all resolver notifications are
suppressed and the method sets Wait.

The double counter check is deliberate. Slot `+0x60` can mutate the context,
and the native fixture contains a case where it clears context `+0x24`.

### Work terrain path

If slot `+0x60` returns zero, Work follows the terrain path. It loads the
resolver source from context `+0x0C`, reads the lookup context at resolver
source `+0x8C`, and reads the terrain object from terrain source `+0x34`.

If the raw `+0x20` field equals the IEEE-754 bits of `-1.0f`, the method
performs no float conversion or terrain query, notifies resolver slot `+0x124`
with event `0x207`, and sets Wait.

Otherwise Work converts `+0x24` to an integer through `0x006139E4`, converts
`+0x20` through the same helper, and calls `0x00584E00` with the terrain
object, converted X, and converted Y. The conversion order is Y then X, while
the terrain query receives X then Y.

The path repeats this conversion-and-query sequence at most three times. It
stops after a terminal terrain result of `1`, `0x16`, or `0x17`. Only a third
non-terminal result sends event `0x207` to resolver slot `+0x124`. The method
then sets Wait regardless of the terminal or non-terminal terrain outcome.

### Failed at action 13

Failed calls context slot `+0x170` with the context object, two copies of the
raw context field at `+0x04`, event `0x1F9`, category `0x266`, and two zero
arguments. It then calls the action setter at slot `+0x5C` with action `2`,
Wait, and returns three.

### Unrecognized actions

Every other action, including Move at action `11`, returns zero and performs
no native calls.

## Reconstruction and regression evidence

The production source is
[`../src/pc/core/sub_list_action_processor_005fe480.cpp`](../src/pc/core/sub_list_action_processor_005fe480.cpp).
The native test is
[`../src/pc/core/pc_sub_list_action_processor_005fe480_test.cpp`](../src/pc/core/pc_sub_list_action_processor_005fe480_test.cpp).
CMake registers the executable as `aoe2_pc_sub_list_action_processor_test` and
the test as `aoe2_pc_sub_list_action_processor_tests`.

The native fixture exercises eleven unrecognized action values, Done, both
boundary classes of Goto, Failed, the complete successful Work path, each Work
early-exit case, every terminal terrain result, the third non-terminal terrain
result, and the exact `-1.0f` sentinel. It records native-call order and the
action byte observed at each call.

The clean MSVC x86 build completed with 1,420 Ninja build edges, 1,239
production reconstruction translation units, and 45 test translation units.
The focused test executable passed. The complete modern PC-native gate passed
all 30 tests with zero failures.

```text
17/30 Test #17: aoe2_pc_sub_list_action_processor_tests ... Passed
100% tests passed, 0 tests failed out of 30
```

## Limits

- `ValidateAndExecute_005FE480` and every native-seam name are observational.
- The original uses an indexed dispatch table. The reconstruction models only
  the action semantics and does not guarantee linked instruction placement.
- `0x005FE910`, `0x004D3740`, `0x004D3070`, `0x006139E4`, `0x00584E00`, and
  both resolver/context virtual slots are native call boundaries.
- The `0x00601BD0` collection method is a call boundary, not a fully
  reconstructed callee.
- No synthetic null guard is added for the context, collection, counter,
  resolver source, terrain source, or terrain object.
- Final linked-image placement and byte equivalence remain pending.