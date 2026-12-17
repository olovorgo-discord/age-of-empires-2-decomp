# SubList Move-or-Wait selector at 0x005FE280 through 0x005FE2CF

## Reference image

This slice is derived from the readable local The Conquerors 1.0c image.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Range and callable boundary

| Property | Value |
|---|---:|
| Address range | `0x005FE280` through `0x005FE2CF` |
| Size | 80 bytes |
| Capstone instruction count | 35 |
| Functional instructions before trailing NOPs | 25 |
| Trailing one-byte NOP instructions | 10 |
| Raw-code SHA-256 | `F304F9B05C30F81609ACB57C3E987A61AE9C5F99AC93BE3AECF6DDDB925989E6` |
| Raw-code SHA-1 | `095A8E9C601984EE5E5A07E38E30C7844274B6F4` |

The complete raw listing is
[`sub_list_move_wait_selector_005fe280_disassembly.txt`](sub_list_move_wait_selector_005fe280_disassembly.txt).

The only callable in this range has three `RET 4` exits at `0x005FE2AF`,
`0x005FE2B9`, and `0x005FE2C3`. Ten NOP bytes occupy `0x005FE2C6` through
`0x005FE2CF`.

## V-table position

The derived `SubList` vtable begins at `0x006499EC`.

| V-table entry | Address in vtable | Target |
|---|---:|---:|
| `+0x1C` | `0x006499A08` | `0x005FE280` |
| `+0x5C` | `0x006499A48` | `0x005FE2D0` |

No retail symbol name survives for either slot. `0x005FE280` is therefore an
observational override at slot `+0x1C`, and `0x005FE2D0` is its dependent action
setter at slot `+0x5C`.

The method is a 32-bit x86 thiscall. Its first stack argument is read as one
low byte by `MOV AL, BYTE PTR [ESP + 4]`. It removes four stack bytes on every
exit. The reconstruction models this argument as one `std::uint8_t`.

## Comparison and action selection

A zero argument jumps directly to the common Wait path at `0x005FE2BC`. A
nonzero argument compares the fields at `+0x20` and `+0x24` against read-only
image data at `0x006355C8`. That dword is `0.0f`.

The comparison sequence is:

```text
FLD DWORD PTR [ECX + field]
FCOMP DWORD PTR [0x006355C8]
FNSTSW AX
TEST AH, 1
JNE 0x005FE2B2
```

`TEST AH, 1` tests the x87 status word's `C0` bit. `C0` is set when the source
operand is greater than the register or when the comparison is unordered. Since
the memory operand is zero, the taken cases are a field less than zero or an
unordered field. Equal and greater values, including negative zero, fall
through. A NaN must select the common Wait path.

If both fields compare nonnegative, the method pushes `0x0B` and calls virtual
slot `+0x5C`. Otherwise it pushes `2` and enters the same call. The recovered
action-name table at `0x005FE070` maps action `2` to `"Wait"` and action `11`
to `"Move"`. These names justify the observational selector name but are not
proof of a retail method name.

The next callable at `0x005FE2D0` confirms that it is an action setter. Its
prologue stores the low byte of its stack argument at `+0x0C` and removes four
stack bytes. It is not reconstructed in this slice.

## Reconstruction and regression evidence

The production source is
[`sub_list_move_wait_selector_005fe280.cpp`](../src/pc/core/sub_list_move_wait_selector_005fe280.cpp).
The native test is
[`pc_sub_list_move_wait_selector_005fe280_test.cpp`](../src/pc/core/pc_sub_list_move_wait_selector_005fe280_test.cpp).
CMake registers the executable as `aoe2_pc_sub_list_move_wait_selector_test`
and the test as `aoe2_pc_sub_list_move_wait_selector_tests`.

The fixture was written before the production implementation. Two fixture and
build-graph defects were corrected before treating the red state as meaningful:

1. The first build-script list omitted the new executable, so CTest reported a
   hole between tests 14 and 16 instead of linking the new target.
2. The new fixture initially omitted `pc_sub_list_test_virtuals.h`, which
   supplied the placeholder virtual methods used by the other `SubList` tests.
   That first link mixed hundreds of placeholder virtuals with the missing
   method and was not valid red evidence.

After adding the placeholder header, the focused link produced the clean red
state.

```text
pc_sub_list_move_wait_selector_005fe280_test.cpp.obj :
error LNK2019: unresolved external symbol
"public: void __thiscall SubList::SelectMoveOrWait_005FE280(unsigned char)"
aoe2_pc_sub_list_move_wait_selector_test.exe :
fatal error LNK1120: 1 unresolved externals
```

The production method was then implemented with ordered C++ predicates.

```text
const bool canMove =
    argument != 0 && std::isgreaterequal(m_field20_float, 0.0f) &&
    std::isgreaterequal(m_field24_float, 0.0f);
CallSubListSetAction_005FE2D0(this, canMove ? 11 : 2);
```

The focused executable passed after implementation. The complete modern PC
CTest gate then passed all 28 tests.

```text
15/28 Test #15: aoe2_pc_sub_list_move_wait_selector_tests ...... Passed
100% tests passed, 0 tests failed out of 28
```

The fixture checks:

- The disabled-argument path always sends `Wait`.
- Positive and negative-zero fields send `Move`.
- A negative field at either `+0x20` or `+0x24` sends `Wait`.
- NaN at either or both compared fields sends `Wait`.
- Every case calls the action seam exactly once.
- Every call carries the same object pointer.
- Every call carries the exact expected action value.

## Limits

- `SelectMoveOrWait_005FE280` and `CallSubListSetAction_005FE2D0` are
  observational names.
- The original performs a virtual call through vtable slot `+0x5C`; the current
  reconstruction uses a typed native seam for `0x005FE2D0`.
- The original does not explicitly set a return value. The reconstruction models
  the method as returning void.
- Action values `2` and `11` are grounded in the recovered action-name table,
  but no retail method name is known.
- `0x005FE2D0` remains unpromoted and is not recovered here.
- Final linked-image placement and byte equivalence remain pending.
