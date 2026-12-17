# SubList action-name and field accessors at 0x005FE070 through 0x005FE1CF

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and callable boundaries

| Property | Value |
|---|---:|
| Address range | `0x005FE070` through `0x005FE1CF` |
| Size | 352 bytes |
| Capstone instruction count | 150 |
| Raw-code SHA-256 | `DA5D64AF42B4E554FF8066359CBA04375EDB3BEC4AD982C7742623DBFE9F17B3` |
| Raw-code SHA-1 | `D50B12E726A09AD94C1915CB16FC4B854C97F791` |

The complete raw listing is
[`sub_list_action_name_accessors_005fe070_005fe1cf_disassembly.txt`](sub_list_action_name_accessors_005fe070_005fe1cf_disassembly.txt).

| Callable | Bytes | Linear instructions | Terminator |
|---|---:|---:|---|
| `0x005FE070` through `0x005FE18F` | 288 | 99 | `RET 4` at `0x005FE145`, with the embedded jump table and eight trailing NOP bytes |
| `0x005FE190` through `0x005FE19F` | 16 | 14 | `RET` at `0x005FE193`, followed by twelve NOP bytes |
| `0x005FE1A0` through `0x005FE1AF` | 16 | 14 | `RET` at `0x005FE1A3`, followed by twelve NOP bytes |
| `0x005FE1B0` through `0x005FE1BF` | 16 | 14 | `RET` at `0x005FE1B3`, followed by twelve NOP bytes |
| `0x005FE1C0` through `0x005FE1CF` | 16 | 9 | `RET 4` at `0x005FE1C7`, followed by six NOP bytes |

`0x005FE070` is the PC counterpart of PlayStation 2
`SubList::func_0013C260`. The three getters correspond to
`func_0013C430`, `func_0013C440`, and `func_0013C450`. The setter corresponds
to `func_0013C460`. The PC image has no usable RTTI or exported C++ symbol for
these methods, so their names remain observational.

## Action-name dispatch at 0x005FE070

`0x005FE070` is a 32-bit x86 thiscall method with one four-byte destination
argument. It loads the unsigned action byte at `SubList +0x0C` into `EAX`.
Actions zero through fifteen are dispatched through the sixteen-entry jump
table at `0x005FE148`. Every larger unsigned action selects the default path
at `0x005FE11F`.

The retail jump table and selected strings are:

| Action | Case address | String |
|---:|---|---|
| 0 | `0x005FE087` | `"None"` |
| 1 | `0x005FE091` | `"Done"` |
| 2 | `0x005FE098` | `"Wait"` |
| 3 | `0x005FE0A2` | `"Search"` |
| 4 | `0x005FE0A9` | `"Goto"` |
| 5 | `0x005FE0B0` | `"Goto2"` |
| 6 | `0x005FE0B7` | `"Work"` |
| 7 | `0x005FE0BE` | `"Work2"` |
| 8 | `0x005FE0C5` | `"Return"` |
| 9 | `0x005FE0CC` | `"Turn"` |
| 10 | `0x005FE0D3` | `"Delay"` |
| 11 | `0x005FE0DA` | `"Move"` |
| 12 | `0x005FE0E1` | `"Attack"` |
| 13 | `0x005FE0E8` | `"Failed"` |
| 14 | `0x005FE0EF` | `"Invalidated"` |
| 15 | `0x005FE0F6` | `"MoveNoSearch"` |
| Above 15 | `0x005FE11F` | `"Unknown"` |

Each case loads its source-string address in `EDI`. Alternating cases enter one
of two equivalent copy sequences. Even actions and the default path enter
`0x005FE124`. Odd actions enter `0x005FE0FB`. The duplicated sequences are
compiler control flow, while their observable behavior is identical.

Both copy sequences initialize `ECX` to `-1`, clear `EAX`, and execute
`REPNE SCASB` until the source terminator is found. Applying `NOT ECX` produces
the string length including that terminator. The routine subtracts that count
from `EDI` to return to the source beginning, loads the destination argument
from `[ESP + 0x0C]`, copies whole dwords with `REP MOVSD`, and then copies the
remaining zero-through-three bytes with `REP MOVSB`. The destination bytes
after the terminator are left unchanged.

The routine does not test the destination for null and does not bound the
copied length. It relies on a valid destination and a null-terminated source.
All paths remove four stack bytes.

## Field accessors

`0x005FE190` executes `FLD DWORD PTR [ECX + 0x20]` and returns. It returns the
float at `SubList +0x20`.

`0x005FE1A0` executes the same load from `ECX + 0x24` and returns the float at
`SubList +0x24`.

`0x005FE1B0` executes the same load from `ECX + 0x28` and returns the value at
`SubList +0x28`. The historical generic source calls this field a float. The
PC instruction loads a dword and returns it through the x87 stack, so the
reconstruction preserves the four-byte value through the float-typed field.

`0x005FE1C0` loads its low byte argument from `[ESP + 4]`, stores that byte at
`ECX + 0x3C`, and removes four stack bytes. It changes only the one byte at
`+0x3C`.

## Reconstruction

The promoted production source is
[`sub_list_action_name_accessors_005fe070_005fe1cf.cpp`](../src/pc/core/sub_list_action_name_accessors_005fe070_005fe1cf.cpp).
The native behavior test is
[`pc_sub_list_action_name_accessors_test.cpp`](../src/pc/core/pc_sub_list_action_name_accessors_test.cpp).
CMake registers it as `aoe2_pc_sub_list_action_name_accessors_tests`.

The reconstruction represents the retail inline string scan and copy with
`std::strlen` and `std::memcpy`, copying exactly the selected string plus its
terminator. It does not add a destination bound or null check absent from the
retail routine. The action table records the exact PC string order.

## Regression evidence

The fixture was written before any of the five production methods existed.
The focused MSVC build produced this red state.

```text
error LNK2019: unresolved external symbol "public: void __thiscall SubList::GetActionName_005FE070(void *)"
error LNK2019: unresolved external symbol "public: float __thiscall SubList::GetField20Float_005FE190(void)"
error LNK2019: unresolved external symbol "public: float __thiscall SubList::GetField24Float_005FE1A0(void)"
error LNK2019: unresolved external symbol "public: float __thiscall SubList::GetField28Float_005FE1B0(void)"
error LNK2019: unresolved external symbol "public: void __thiscall SubList::SetField3C_005FE1C0(unsigned char)"
fatal error LNK1120: 5 unresolved externals
```

After implementing the five methods, the focused target built and executed
successfully.

```text
[1/7] Building CXX object CMakeFiles/aoe2_pc_promoted.dir\src\pc\core\sub_list_action_name_accessors_005fe070_005fe1cf.cpp.obj
[2/7] Linking CXX static library aoe2_pc_promoted.lib
[3/7] Building CXX object CMakeFiles/aoe2_pc_sub_list_action_name_accessors_test.dir\src\pc\core\pc_sub_list_action_name_accessors_test.cpp.obj
[4/7] Linking CXX executable aoe2_pc_sub_list_action_name_accessors_test.exe
PASS: SubList action-name and field accessors at 0x005FE070 through 0x005FE1CF
```

The fixture checks all sixteen action strings, both tested default values,
the exact copied terminator, every destination byte after that terminator,
all three float fields, the setter's byte value, and the unchanged neighbor
bytes around `+0x3C`.

## Limits

- `GetActionName_005FE070`, `GetField20Float_005FE190`, `GetField24Float_005FE1A0`, `GetField28Float_005FE1B0`, and `SetField3C_005FE1C0` are observational names.
- No synthetic destination bound or null guard is added.
- The source strings are valid null-terminated read-only image data, but no runtime validation is added.
- Final linked-image placement and byte equivalence remain pending.