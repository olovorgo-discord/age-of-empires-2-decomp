# Technology-tree state 0x00447950 through 0x005B1960

This slice reconstructs eight 32-bit PC callables in the one-button
technology-tree state family. Names remain provisional because the readable
image has no usable RTTI or exported function map.

| Callable | Grouping | Bytes | Instructions | SHA-256 |
|---|---|---:|---:|---|
| `0x00447950` through `0x00447956` | through `0x00447960` | 16 including six trailing NOP bytes | 11 | `43EA52D207C5EC97A756C1402649F9EB450B9B39C6F1A908CAB2477FED9F35F3` |
| `0x0058F550` through `0x0058F5A3` | through `0x0058F5B0` | 96 including the following callable and trailing NOP bytes | 46 | `402ABB24673DE5D643E2BE250A44FA2050E4ED1D652C9643338201441AE4616B` |
| `0x005D92E0` through `0x005D92EE` | through `0x005D92F0` | 16 including seven trailing NOP bytes | 6 | `9D2E29F7816A49B27176BCB6FCA075ECC4346B4E53399694D1A06A6BCBD288BB` |
| `0x005EAE80` through `0x005EAE88` | through `0x005EAE90` | 16 including eight trailing NOP bytes | 10 | `3489A3047998895153F73E5305649EFC0F4B83DE819C7890A856F4F9B01A723C` |
| `0x005EAE90` through `0x005EAE98` | through `0x005EAEA0` | 16 including eight trailing NOP bytes | 10 | `8B86C4450E9590BDBB71B60BDA08D9983AB0A58CCCC622AE16FB29633F26544E` |
| `0x005E7380` through `0x005E73B5` | through `0x005E73C0` | 64 including five trailing NOP bytes | 28 | `74F73D23EDDADEBBBFEDFDFE23D99BBE05DCF296202595D73864294C5230BAD3` |
| `0x005E7450` through `0x005E7493` | through `0x005E74A0` | 80 including seven trailing NOP bytes | 33 | `EF2DCD10EB57DA45C59CC2879A4411CA482E2821ED5FB67EB948E824C06A76C2` |
| `0x005B1960` through `0x005B1A43` | through `0x005B1A50` | 240 including six trailing NOP bytes | 79 | `35A1788DA1391F0431F7E539E08049DA9A299105B6A9B3288E1338F972A0064C` |

The reference disassemblies are stored in these files.

| Range | Listing |
|---|---|
| `0x00447950` through `0x00447960` | `technology_tree_catalog_getter_447950_disassembly.txt` |
| `0x0058F550` through `0x0058F5B0` | `technology_tree_catalog_find_58f550_disassembly.txt` |
| `0x005D92E0` through `0x005D92F0` | `technology_tree_query_state4_5d92e0_disassembly.txt` |
| `0x005EAE80` through `0x005EAE90` | `technology_tree_state_get_field9b1_5eae80_disassembly.txt` |
| `0x005EAE90` through `0x005EAEA0` | `technology_tree_state_get_field9b2_5eae90_disassembly.txt` |
| `0x005E7380` through `0x005E73C0` | `technology_tree_state_refresh_gate_5e7380_disassembly.txt` |
| `0x005E7450` through `0x005E74A0` | `technology_tree_state_update_5e7450_disassembly.txt` |
| `0x005B1960` through `0x005B1A50` | `one_button_tech_tree_state_command_5b1960_disassembly.txt` |

## 0x00447950: Catalog pointer getter

This 32-bit thiscall method takes no stack argument and returns with plain
`RET`. It loads the dword at state object `+0x12AC` and returns it.

## 0x0058F550: Catalog entry search

This const thiscall method takes five stack arguments and returns with
`RET 0x14`. Its observed parameters are:

1. Signed group index
2. DWORD match value
3. First byte match value
4. Second byte match value
5. Third byte match value

Behavior:

1. Return `-1` if the group is negative or greater than or equal to the dword
   at `+0x08`.
2. Read the signed count at `+0x10[group]`. Return `-1` if it is less than or
   equal to zero.
3. Read the group entry pointer at `+0x0C[group]`.
4. Scan entries in `0x0C`-byte records.
5. For each record compare the DWORD at `+0x00` and the bytes at `+0x08`,
   `+0x09`, and `+0x0A`.
6. Return the zero-based record index on a match.
7. Return `-1` after scanning the complete group.

The native test covers negative and upper-bound indexes, an empty group, a
matching second record, and all three individual byte mismatches.

## 0x005D92E0 and the two state getters

`0x005D92E0` is a const thiscall method on the object loaded from state
`+0x1B8`. It returns `1` when the dword at `+0x1E3C` equals four, and `0`
otherwise.

`0x005EAE80` returns the byte at state `+0x9B1`.
`0x005EAE90` returns the byte at state `+0x9B2`.

## 0x005E7380: Refresh gate

This const thiscall method takes one stack argument and returns with `RET 4`.
The byte argument acts as a force flag.

Observed behavior:

1. Return `0` when state `+0x1E0` equals `7`.
2. If the force argument is zero and state `+0x9B2` is zero, return `0`.
3. Otherwise call `0x005D92E0` on the object at state `+0x1B8` and return that
   result.

The native test covers mode `7`, zero force with a zero state byte, zero force
with a non-zero state byte, and query states five and four.

## 0x005E7450: State update

This thiscall method takes two stack arguments and returns with `RET 8`.

Observed behavior:

1. Call `0x005E7380` with force value `1`.
2. Store the returned result at state `+0xB44`.
3. If the first incoming stack argument equals the stored result, return.
4. If the previous value is non-zero, store the second incoming stack argument
   at state `+0xB48`.
5. If the previous value is zero, store zero at state `+0xB48`.
6. Call vtable slot `+0x18`.
7. Return.

The raw vtable slot is represented as a pointer to
`TechnologyTreeStateObject::StateCallback`, a member function taking no
arguments. The callback uses the original member calling convention. Callback
storage is sized to the full pointer-to-member representation and copies the
raw vtable word into its first pointer word.

## 0x005B1960: State command handler

This thiscall method takes five stack arguments and returns with `RET 0x14`.
The second stack argument is unused by the machine code.

Observed stack-argument usage:

- Argument `+0x04` is the command value.
- Argument `+0x08` is unused.
- Arguments `+0x0C`, `+0x10`, and `+0x14` participate in the catalog byte
  comparisons.
- The catalog is searched with fixed group `1`.
- The command value at `+0x04` becomes the catalog DWORD match.
- Argument `+0x10` becomes the first catalog byte match.
- Argument `+0x0C` becomes the second catalog byte match.
- Argument `+0x14` becomes the third catalog byte match.

The command value and byte-match order are deliberately reproduced exactly:
the fourth stack argument is passed ahead of the third stack argument to the
catalog search.

Branch behavior:

1. If the catalog result equals `0x2B`, select the current path.
2. On that path, if state `+0x9B1` equals `1` and state `+0xB44` equals `0`,
   call `0x005E7450` with previous value `0` and second argument `0`.
3. If the catalog result is not `0x2B` but the command value equals `0x1B`,
   select the same path.
4. On either selected path, obtain the owner screen object name through
   `0x00438F30`, select that screen through `0x00560320` with a null transition
   value, and delete the `"One Button Tech Tree Screen"` registry entry through
   `0x00560510`.
5. Always return zero.

Because the transition argument passed to `0x00560320` is null, the command
does not call the secondary-selection refresh at `0x00560490`.

## Regression evidence

The red command was `powershell -ExecutionPolicy Bypass -File
tools/build_windows.ps1 -Configuration RelWithDebInfo -SkipRetailData`.

Before the method definitions existed, MSVC compiled the new native test and
failed at link time with `LNK1120` and exactly seven unresolved 32-bit
thiscall symbols:

- `TechnologyTreeCatalog::FindEntry(...)`
- `TechnologyTreeQueryObject::IsState4()`
- `TechnologyTreeStateObject::GetField9B1()`
- `TechnologyTreeStateObject::GetField9B2()`
- `TechnologyTreeStateObject::RefreshIfAllowed(...)`
- `TechnologyTreeStateObject::UpdateFieldB44(...)`
- `OneButtonTechTreeScreen::HandleCommand(...)`

Adding only those seven definitions made the same command compile 40 promoted
PC-native translation units and 27 recovered and PC-native test translation
units. CTest ran all twelve registered PC-native executables and passed all
twelve.

Three native-test fixture corrections were made during the green iteration:

1. The first catalog entries were initialized without braces around the
   interior `+0x04` through `+0x07` padding array. C++ aggregate initialization
   therefore assigned the match bytes to the padding array and left the real
   `+0x08` through `+0x0A` fields zero. Explicit braces now initialize the
   padding and match fields correctly.
2. The state vtable callback was initially supplied as a free function pointer
   while `0x005E7450` calls a member function pointer through vtable slot
   `+0x18`. That mismatched the original member calling convention and broke
   the callback receiver. The test now uses a real
   `TechnologyTreeStateObject::StateCallback` member function.
3. The state-update probe initially left state `+0x1B8` null. `0x005E7450`
   always calls `0x005E7380`, which dereferences that object. The test now
   supplies a valid query object with state `4`. The refresh transitions were
   also corrected so the first update is unchanged, the second changes from
   zero, and the third changes from a non-zero previous value.

These three issues were test-fixture defects. The production reconstruction
did not change after they were corrected.

The subsequent clean retail-data run
`tools/build_windows.ps1 -Configuration RelWithDebInfo -CleanConfigure`
completed with exit code zero using MSVC 14.50 for x86. It executed 1,308
Ninja build edges, verified all three pinned 1.0c reference images, passed all
twelve CTest executables, passed the retail render-data loader with 411
allocations, and passed the retail edge loader at `0x00418BD0`.

The final native state test verifies:

- Catalog bounds, empty groups, exact matches, and each byte mismatch.
- Query states four and five.
- State bytes `+0x9B1` and `+0x9B2`.
- Mode `7`, force zero with state byte zero, force zero with state byte one,
  and query states five and four.
- Unchanged, zero-to-one, and non-zero-to-one state updates.
- `+0xB44`, `+0xB48`, and slot `+0x18` behavior.
- Command `0x001C` producing catalog result `0x2B`.
- Command `0x001B` producing a non-`0x2B` result.
- Command `0x9999` producing a no-op path.
- One `ReleaseCapture`, state callback, old object deactivation, screen
  activation, screen notification, `UpdateWindow`, technology-tree deleting
  destruction, and node release in that order.
- Preserved `+0xB44` and `+0xB48` on the no-op path.
- Zero return values for all command paths.

Machine-code equivalence is still pending. The reconstructed callables preserve
the observed ABI, field offsets, call order, byte-match order, branch behavior,
and return values, but final linked-image placement remains unpinned.
