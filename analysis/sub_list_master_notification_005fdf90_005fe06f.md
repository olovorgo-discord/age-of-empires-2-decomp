# SubList master notification at 0x005FDF90 through 0x005FE06F

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and callable boundary

| Property | Value |
|---|---:|
| Address range | `0x005FDF90` through `0x005FE06F` |
| Size | 224 bytes |
| Capstone instruction count | 95 |
| Raw-code SHA-256 | `F86C4A47F47C8638680C128492ECA580B3A7FF25AABD12344EFA57367E6F6F1E` |
| Raw-code SHA-1 | `2F465FEE6891D8D32B1A8EF301A8309F160CC433` |

The complete raw listing is
[`sub_list_master_notification_005fdf90_005fe06f_disassembly.txt`](sub_list_master_notification_005fdf90_005fe06f_disassembly.txt).

| Callable | Bytes | Instructions | Exit paths |
|---|---:|---:|---|
| `0x005FDF90` through `0x005FE06F` | 224 | 95 | `RET 4` at `0x005FDFDB`, `0x005FE04B`, and `0x005FE06A`, followed by NOP bytes only at the final alignment |

PC vtable `0x00649908` places this method at offset `+0x40`, which is virtual
slot 17. The method is the PC counterpart of PlayStation 2
`SubList::func_0013C0D0`. The PC image has no usable RTTI or exported symbol
for the method, so `UpdateMaster_005FDF90` remains an observational name.

## Input and fallback behavior

`0x005FDF90` is a 32-bit x86 thiscall method with one four-byte stack argument.
That argument is the world or scene context. The method saves the argument in
`ESI`, saves `this` in `EDI`, and removes four stack bytes on every exit.

The method first loads the current master pointer at `SubList +0x30`. If that
pointer is null, it takes the fallback path. The fallback sends three null-safe
values to two virtual calls.

1. `this` virtual slot `+0x44` receives the world argument, null for the current master, and null for the matched record.
2. The pointer at `SubList +0x34` is loaded and its virtual slot `+0x1C` receives the same three values.

The `+0x34` pointer is not tested for null. Both fallback calls happen only
after `this` is known to be valid because the method was entered through
`thiscall`.

A non-null `+0x30` loads the master-object header from world `+0xFC`. A null
header takes the same two-call fallback path. The fallback does not mutate
`+0x30`.

## Backward master lookup

For a non-null `+0x30` and non-null header, the method sign-extends the 16-bit
count at header `+0x08`, subtracts one, and treats a negative starting index as
"No matching record." It loads the pointer-table base at header `+0x04`.

The current master's identifier is the 16-bit value at current `+0x06`. The
method walks the pointer table from the highest index toward zero. At each
position it loads the record pointer, compares the record's 16-bit identifier
at `+0x06`, and stops on equality. A mismatch decrements the index and retries.
If the index becomes negative, the method returns without any virtual call or
mutation of `+0x30`.

The raw code repeats an index-less-than-zero test after an identifier match.
That check cannot reject an index reached by the preceding loop. It is retained
as inert retail control flow rather than being treated as an additional
boundary condition.

## Candidate and notification behavior

After a match, the method interprets `SubList +0x08` as a player-like object
and loads its target field from player `+0x10`. The matched record contributes
four 32-bit candidate values at `+0x34`, `+0x38`, `+0x3C`, and `+0x40`.

The raw sequence behaves like this.

1. Load `+0x34`.
2. Compare it with player `+0x10`.
3. On inequality, replace it with `+0x38` and compare again.
4. On inequality, replace it with `+0x3C` and compare again.
5. On inequality, replace it with `+0x40`.

Therefore the value held after all four comparisons is not initialized to zero.
If no candidate matches and `+0x40` is non-zero, that final value remains in the
register. A non-zero held value invokes the player notification virtual slot
`+0x4C` with that value. A zero held value suppresses only the player
notification. This retention detail is a property of the machine-code control
flow, and the native regression deliberately exercises it.

The remaining event order is fixed.

1. Optional player notification through virtual slot `+0x4C`.
2. `this` event through virtual slot `+0x44` with the world argument, old `+0x30`, and matched record.
3. Collection event through `+0x34` and virtual slot `+0x1C` with the same three values.
4. Replacement of `+0x30` with the matched record.

The collection pointer remains unchecked on the matched-record path.

## Reconstruction and calling adapters

The promoted production source is
[`sub_list_master_notification_005fdf90_005fe06f.cpp`](../src/pc/core/sub_list_master_notification_005fdf90_005fe06f.cpp).
The native behavior test is
[`pc_sub_list_master_notification_test.cpp`](../src/pc/core/pc_sub_list_master_notification_test.cpp).
CMake registers it as `aoe2_pc_sub_list_master_notification_tests`.

Modern native test processes cannot safely dereference raw retail vtable
addresses such as `0x00649908`. The reconstruction represents the three virtual
boundaries with these native calling adapters.

- `CallSubListEventMethod44_005FDF90`
- `CallSubListCollectionEventMethod1C_005FDF90`
- `CallPlayerNotificationMethod4C_005FDF90`

Those names identify observed virtual slots and calling boundaries. They do not
claim to be retail symbol names.

## Regression evidence

The fixture was written before the production method existed. Early red
attempts encountered only fixture blockers and were not accepted as TDD
evidence. A CMake-script edit temporarily produced this command parse failure.

```text
The term '+=' is not recognized as the name of a cmdlet
```

The first compiling fixture also exposed these two type mismatches before a
valid link red.

```text
error C2440: '=': cannot convert from 'PCSubListMasterRecord [3]' to 'PCSubListMasterRecord **'
error C2664: cannot convert argument 6 from 'PCSubListMasterRecord *' to 'int32_t'
```

After those fixture issues were fixed, the focused MSVC build produced the
accepted red state.

```text
error LNK2019: unresolved external symbol "public: void __thiscall SubList::UpdateMaster_005FDF90(void *)" (?UpdateMaster_005FDF90@SubList@@QAEXPAX@Z) referenced in function _main
fatal error LNK1120: 1 unresolved externals
```

The green command built the new focused target and executed it directly.

```text
[3/6] Building CXX object CMakeFiles/aoe2_pc_promoted.dir\src\pc\core\sub_list_master_notification_005fdf90_005fe06f.cpp.obj
[4/6] Linking CXX static library aoe2_pc_promoted.lib
[5/6] Linking CXX executable aoe2_pc_sub_list_master_notification_test.exe
PASS: SubList master notification at 0x005FDF90 through 0x005FE06F
```

The fixture covers both fallback paths, a failed lookup, all four matching
candidate positions, a retained non-zero fourth candidate with no player-type
match, a zero fourth candidate with no player-type match, zero and negative
counts, call ordering, and replacement of `+0x30`.

## Limits

- `UpdateMaster_005FDF90`, `PCSubListMasterObjects`, and `PCSubListMasterRecord` are observational names.
- No synthetic null guard is added for `+0x34`.
- No synthetic range or validity guard is added for the signed count, table pointer, current master, or record pointers.
- The historical generic PlayStation 2 reconstruction is not treated as evidence for the retained-final-candidate detail. This PC slice is governed by its verified raw x86 listing.
- Final linked-image placement and byte equivalence remain pending.