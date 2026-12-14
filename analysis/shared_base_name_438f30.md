# Shared-base name getter

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

### Getter at 0x00438F30

- Inventory grouping `0x00438F30` through `0x00438F40`
- Callable code `0x00438F30` through `0x00438F33`
- Twelve NOP bytes `0x00438F34` through `0x00438F3F`
- Following method begins at `0x00438F40`
- Grouping size 16 bytes
- Callable-code size 4 bytes
- Grouping instruction count 14
- Callable-code instruction count 2
- Grouping SHA-256 `73A9D9F6200E41975C4A518EDED1B1A7B3B3E14046665B5C8C32FC13E2A14A6B`

The exact grouping listing is preserved in
[`shared_base_name_438f30_disassembly.txt`](shared_base_name_438f30_disassembly.txt).
The promoted source slice is
[`src/pc/render/shared_base_name_438f30.cpp`](../src/pc/render/shared_base_name_438f30.cpp).

## Recovered behavior

`0x00438F30` is a 32-bit x86 const `thiscall` getter with no stack arguments.
`ECX` holds a shared-base object. The two callable instructions load `EAX`
from `[ECX + 0x1C]` and return. The getter performs no null check and clears
nothing.

The field at `+0x1C` is a pointer to a null-terminated lookup key. The
registry search at `0x00560600` passes each candidate object to this getter
and compares the returned key bytewise until it reaches a null terminator.
This establishes the pointer type more strongly than the three getter bytes
alone.

## Relationship to 0x00560F60

The complete shared-base cleanup method at `0x00560F60` has grouping
`0x00560F60` through `0x00561010`. Its callable code runs through
`0x00561004`, followed by eleven NOP bytes through `0x0056100F`. Earlier
inspection stopped at `0x00560FA0` and therefore missed the registry removal,
node release, GDI-object deletion, virtual notification, and key release after
the first three calls.

The complete grouping has 176 bytes and 69 instructions. Its callable code has
165 bytes and 58 instructions. A later promotion should preserve these full
boundaries and reconstruct the supporting methods before replacing the current
`0x00560F60` test seam.

## Verification

The first Python red run exposed an incorrect grouping expectation of 16
instructions. The 16-byte grouping contains 14 instructions, with two callable
instructions and twelve NOP bytes. After that correction, the focused Python
gate failed because `src/pc/render/shared_base_name_438f30.cpp` was missing.

The native harness then declared the getter and failed to link with this
unresolved symbol.

- `?GetSharedBaseName@RenderManager@pc@aoe2@@QBEPBDXZ`

The implementation returns `sharedBaseName`. The native test checks that the
returned C string equals `shared-base-name`, and after `RenderManager::Destroy`
it checks that the pointer at `+0x1C` is retained.

The final clean MSVC build produced a four-byte COFF `.text$mn` callable with
exactly these bytes.

```text
8B 41 1C C3
```

Its public symbol is
`?GetSharedBaseName@RenderManager@pc@aoe2@@QBEPBDXZ`, confirming a const
32-bit x86 `thiscall` method with no stack arguments.

## Limits

Final linked-image placement and target-linker verification remain pending.
`0x00560F60` and its registry, linked-node, capture, and notification helpers
remain future reconstruction targets. The `RenderManager::GetSharedBaseName`
name is a reconstruction-level method name supported by the shared-base call
path, while the original image has no recovered RTTI type name.
