# Render-owned object teardown

## Reference identity

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

## Pointer-list release at 0x004D6E30

- Inventory grouping `0x004D6E30` through `0x004D6E80`
- Callable code `0x004D6E30` through `0x004D6E79`
- Seven NOP bytes `0x004D6E79` through `0x004D6E7F`
- Following method begins at `0x004D6E80`
- Grouping size 80 bytes
- Callable-code size 73 bytes
- Grouping instruction count 40
- Callable-code instruction count 33
- Grouping SHA-256 `A7E5A7B141383772A2CBC17DAA0992D769795FC52278D8312C5192A822B728C0`

The exact grouping listing is preserved in
[`render_owned_object_pointer_release_4d6e30_disassembly.txt`](render_owned_object_pointer_release_4d6e30_disassembly.txt).
The promoted source slice is
[`src/pc/render/render_owned_object_pointer_release_4d6e30.cpp`](../src/pc/render/render_owned_object_pointer_release_4d6e30.cpp).

## Destructor at 0x004D70F0

- Inventory grouping `0x004D70F0` through `0x004D7150`
- Callable code `0x004D70F0` through `0x004D714B`
- Four NOP bytes `0x004D714C` through `0x004D714F`
- Following method begins at `0x004D7150`
- Grouping size 96 bytes
- Callable-code size 92 bytes
- Grouping instruction count 40
- Callable-code instruction count 36
- Grouping SHA-256 `05D3A1EBDA80E90EEE937024833E5E95C02D2516EA5B6864278AD17DF49074B9`

The exact grouping listing is preserved in
[`render_owned_object_destructor_4d70f0_disassembly.txt`](render_owned_object_destructor_4d70f0_disassembly.txt).
The promoted source slice is
[`src/pc/render/render_owned_object_destructor_4d70f0.cpp`](../src/pc/render/render_owned_object_destructor_4d70f0.cpp).

## Recovered object layout

The source type is named `RenderOwnedObject` as a provisional reconstruction
name. No original type descriptor was recovered, so the address names and
ownership evidence remain authoritative.

The allocation path at `0x0041A2B0` destroys any previous objects through
`0x004D70F0`, allocates three `0x68`-byte objects through `0x006137B0`,
constructs each through `0x004D7010`, and stores them at `RenderManager +0x18C`,
`+0x190`, and `+0x194`. The constructor at `0x004D7010` and teardown methods
establish the following fields.

| Field | Offset |
|---|---:|
| Primary pointer array | `+0x00` |
| Secondary pointer array | `+0x04` |
| Signed element count | `+0x08` |
| Element capacity | `+0x0C` |
| Array allocation | `+0x3C` |
| Array allocation | `+0x40` |
| Array allocation | `+0x44` |
| Array allocation | `+0x48` |
| Array allocation | `+0x4C` |
| Total allocation size | `0x68` |

The packed middle regions remain positional until the constructor and its
remaining methods are reconstructed.

## Recovered behavior

`0x004D6E30` is a 32-bit x86 `thiscall` method with no stack arguments. `ECX`
holds the object. It saves `ESI` and `EDI`, uses `ESI` as the object pointer,
and uses `EDI` as the element index.

1. Read the signed count at `+0x08`.
2. If the count is positive, dereference the primary array at `+0x00` without a
   preliminary null check and visit every element in index order.
3. Release every non-null element through `0x006139B4`.
4. Reload the primary array and release it only when non-null.
5. Reload the secondary array at `+0x04` and release it only when non-null.
6. Clear no object field or array element.

`0x004D70F0` is also a 32-bit x86 `thiscall` method with no stack arguments.
`ECX` holds the object and `ESI` is saved. It releases the five array pointers
at `+0x3C` through `+0x4C`, each only when non-null. It then calls
`0x004D6E30` with the same object in `ECX`. It clears no field and does not
release the enclosing `0x68`-byte object. Both `0x0041A2B0` and `0x00418810`
invoke this method first and then release the enclosing object through
`0x006137BE`.

## Regression evidence

The red Python run failed before implementation because
`render_owned_object_pointer_release_4d6e30.cpp` did not exist. After the
native harness was prepared, the red MSVC link reported these two unresolved
symbols.

- `?ReleasePointerList@RenderOwnedObject@pc@aoe2@@QAEXXZ`
- `?Destroy@RenderOwnedObject@pc@aoe2@@QAEXXZ`

Two expected-event corrections were then made from the native run without
changing recovered behavior. The direct pointer-list probe events belong before
the manager destruction events. The five allocations at `+0x3C` through `+0x4C`
belong before the pointer-list release inside `0x004D70F0`. Both corrections
agree with the original listings.

The final native harness exercises a positive count with a null element, a
negative count, a zero count with a null primary array, and null entries among
the five outer allocations. It checks every release and outer free in order and
confirms that no field is cleared.

## Verification

The final focused Python gate passed.

```powershell
python -m flake8 tests\test_pc_target.py
python -m pytest -q tests\test_pc_target.py
```

Result.

```text
10 passed
```

The final clean MSVC x86 build completed with exit code 0. It reported 23
promoted PC-native source units, 1,193 production reconstruction translation
units, and 23 recovered and PC-native test translation units. The graph
executed 1,262 Ninja edges, passed all eight PC-native CTest executables,
verified all three pinned reference binaries, and passed both retail-data
checks.

The `ReleasePointerList` object exports the public `void __thiscall` symbol
shown above and has a COFF `.text$mn` section of `0x48` bytes. The original
callable is `0x49` bytes. The one-byte size difference comes from code shape.
The reconstructed method uses `EDI` for the object and `ESI` for the index,
loads the count before entering the loop and again as the loop bound, and emits
alignment padding. Its release conditions, release order, field offsets, and
ABI match the recovered behavior.

The `Destroy` object exports the public `void __thiscall` symbol shown above
and has a COFF `.text$mn` section of `0x30` bytes. The original callable is
`0x5C` bytes. The reconstructed object visits `+0x3C` through `+0x4C` as a
compiled loop, while the original explicitly unfolds the five checks and
releases. It then transfers control to `ReleasePointerList` with a tail jump.
Observable releases, field preservation, and the eventual return behavior are
preserved. The original nests a call to `0x004D6E30`, so the call-stack shape
is still different.

## Limits

Machine-code equivalence is still pending. The constructor at `0x004D7010`,
its append and remove methods in the `0x004D6E80` through `0x004D7010` range,
and the remaining `0x68`-byte layout are future reconstruction targets. The
`RenderOwnedObject` name is provisional and is supported by ownership evidence,
not by a recovered original type name.
