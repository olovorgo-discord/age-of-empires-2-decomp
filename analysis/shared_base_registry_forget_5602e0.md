# Shared-base registry reference clearing

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

### Method at 0x005602E0

- Inventory grouping `0x005602E0` through `0x00560320`
- Callable code occupies `0x005602E0` through `0x00560316`
- The final `RET 4` instruction begins at `0x00560314` and spans three bytes
- Nine NOP bytes occupy `0x00560317` through `0x0056031F`
- Following method begins at `0x00560320`
- Grouping size 64 bytes
- Callable-code size 55 bytes (`0x37`)
- Grouping instruction count 31
- Callable-code instruction count 22
- Grouping SHA-256 `97DF6D82067AD7F679EB6C742E9E1469589D09E28D154B5F68D0E8D572C843F8`

The exact grouping listing is preserved in
[`shared_base_registry_forget_5602e0_disassembly.txt`](shared_base_registry_forget_5602e0_disassembly.txt).
The promoted source slice is
[`src/pc/render/shared_base_registry_forget_5602e0.cpp`](../src/pc/render/shared_base_registry_forget_5602e0.cpp).

## Calling convention

`0x005602E0` is a 32-bit x86 `thiscall` method with one stack argument. `ECX`
holds the registry/owner object. The argument at `ESP + 0x04` is a
`SharedBaseObject *`. The method returns with `RET 4`, so the callee removes its
four-byte stack argument.

## Recovered registry prefix

The neighboring registry methods establish the following 32-byte prefix.

| Field | Offset |
|---|---:|
| Vtable or other first pointer | `+0x00` |
| Referenced object | `+0x04` |
| Referenced object | `+0x08` |
| Referenced object | `+0x0C` |
| Referenced object | `+0x10` |
| Circular-list sentinel | `+0x14` |
| Signed node count | `+0x18` |
| Referenced object | `+0x1C` |

`0x00560600` reads a `SharedBaseObject *` from node `+0x00` and traverses
nodes through `+0x04` and `+0x08`. `0x00560290` decrements the count at
`+0x18`. Those methods justify the circular-node and count interpretations.
`0x005602E0` itself reads all fields except the vtable slot at `+0x00`.

## Behavior

The method loads the incoming object pointer into `EAX`, zeroes `EDX`, and tests
the five reference fields in this exact order.

1. Reference at `+0x10`
2. Reference at `+0x04`
3. Reference at `+0x08`
4. Reference at `+0x0C`
5. Reference at `+0x1C`

For each field, it compares the stored pointer with the incoming object
pointer. A match stores zero. Any other pointer is retained. The sentinel at
`+0x14` and count at `+0x18` are not read or modified.

There is no null check on the incoming object pointer. Consequently, passing
`nullptr` does not mean the method returns immediately. It still compares each
stored reference with `nullptr`, and every stored null reference is cleared.
The reconstruction preserves this behavior.

## Regression evidence

The focused Python red failed because
`src/pc/render/shared_base_registry_forget_5602e0.cpp` was missing. Its 64-byte
reference grouping and SHA-256 were already pinned before implementation.

Adding the layout and native test first exposed a compile error in the tentative
registry declaration: a zero-sized padding array is not portable C++. Removing
that ineffective array lets normal alignment place `reference01C` at `+0x1C`,
and the `0x20`-byte size remains statically verified.

The next MSVC link red reported the intended unresolved symbol:

```text
?ClearReferencesToObject@SharedBaseRegistry@pc@aoe2@@QAEXPAUSharedBaseObject@23@@Z
```

After implementing the five comparisons and clears, the native test supplied:

- `forgottenObject` at `+0x04`, `+0x0C`, and `+0x10`
- `retainedObject` at `+0x08` and `+0x1C`
- A sentinel node at `+0x14`
- A non-zero count `7` at `+0x18`

Calling `ClearReferencesToObject(&forgottenObject)` cleared all three forgotten
references, retained both references to `retainedObject`, and preserved both the
sentinel and count.

A second direct call passes `nullptr`. The two null references remain null and
the three non-null references are retained. This confirms that a null argument
does not cause non-null fields to be cleared.

The focused Python gate passed after correcting two expected test-message
literals to match the actual individual-field assertions.

```powershell
python -m flake8 tests\test_pc_target.py
python -m pytest -q tests\test_pc_target.py
```

Result:

```text
10 passed
```

## Object evidence and limits

The final MSVC object exports the public `void __thiscall` symbol shown in the
red link message above. Its COFF `.text$mn` section is `0x43` bytes, has no
relocations, and returns with `RET 4`.

The original callable is `0x37` bytes. The reconstructed object is 12 bytes
larger because each comparison is emitted as a direct comparison, a conditional
jump, and a seven-byte immediate zero store. The original uses tighter
three-byte conditional stores and keeps `ESI` as a temporary. The reconstructed
method does not need a callee-saved temporary.

The object preserves the five field offsets, comparison order, null-pointer
comparison behavior, conditional-clear behavior, untouched sentinel and count,
32-bit `thiscall` ABI, and `RET 4` stack cleanup. Byte-for-byte equivalence is
still pending. The original registry type name and the meanings of the five
reference slots remain future reconstruction targets.

The final clean MSVC x86 build completed with exit code 0. It reported 25
promoted PC-native source units, 1,195 production reconstruction translation
units, and 23 recovered and PC-native test translation units. The graph
executed 1,266 Ninja edges, passed all eight PC-native CTest executables,
verified all three pinned reference binaries, and passed both retail-data
checks.
