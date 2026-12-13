# PC memory helpers

## Scope

The readable local 1.0c image has the following identity.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

### Virtual-memory decommit at 0x00543950

- Inventory grouping `0x005438D0` through `0x00543A00`
- Callable code `0x00543950` through `0x00543970`
- Preceding routine `0x005438D0` through `0x0054394F`
- Sixteen one-byte padding instructions `0x00543971` through `0x0054397F`
- Following routine `0x00543980` through `0x005439F9`
- Grouping size 304 bytes
- Callable-code size 33 bytes
- Grouping instruction count 132
- Callable-code instruction count 13
- Grouping SHA-256 `78A9408C8C98685B04A4D1A286235F5ADD540EC633890E9BEE6EDA428CB5A6D5`

The exact grouping listing is preserved in
[`virtual_memory_decommit_543950_disassembly.txt`](virtual_memory_decommit_543950_disassembly.txt).
The promoted source slice is
[`src/pc/memory/virtual_memory_decommit_543950.cpp`](../src/pc/memory/virtual_memory_decommit_543950.cpp).

### Release memory at 0x006139B4

- Inventory grouping `0x006139B4` through `0x006139E4`
- Callable code `0x006139B4` through `0x006139E2`
- Separator `INT3` at `0x006139E3`
- Following routine starts at `0x006139E4`
- Grouping size 48 bytes
- Callable-code size 47 bytes
- Grouping instruction count 22
- Callable-code instruction count 21
- Grouping SHA-256 `4EFAC943CAE7433729D123990DAF05531F7621EA88C79A02ED8735A4B16B1078`

The exact grouping listing is preserved in
[`release_memory_6139b4_disassembly.txt`](release_memory_6139b4_disassembly.txt).
The promoted source slice is
[`src/pc/memory/release_memory_6139b4.cpp`](../src/pc/memory/release_memory_6139b4.cpp).

## Calling conventions

`0x00543950` is a 32-bit x86 caller-cleaned function with two arguments. It
loads the address from `ESP + 0x04` and the signed size from `ESP + 0x08`, and
returns an `int`. Callers such as `0x004DB110` remove the eight argument bytes
after the call.

`0x006139B4` is a 32-bit x86 caller-cleaned function with one pointer
argument. It uses `ESI` as the pointer, returns without modifying the argument
stack, and callers remove the four argument bytes.

## Virtual-memory decommit behavior

| Condition | Result |
|---|---|
| Address is null | Return zero without calling the import |
| Signed size is zero or negative | Return zero without calling the import |
| Address is non-null and size is positive | Call `VirtualFree` with `MEM_DECOMMIT` and return its Boolean result |

For the valid case, the original pushes `0x4000`, the size, and the address, then calls the `KERNEL32.VirtualFree` import slot at `0x006350E8`. `0x4000` is `MEM_DECOMMIT`. The import is a Windows `stdcall` target and removes its three arguments. The wrapper returns the imported Boolean value.

The MSVC x86 object symbols confirm the public and import-facing calling
conventions. The public symbols are
`_DecommitVirtualMemory_00543950` and `_ReleaseMemory_006139B4`. The
import-facing symbols are `_Import_VirtualFree_006350E8@12` and
`_Import_HeapFree_00635250@12`. Each `@12` decoration confirms a twelve-byte
`stdcall` argument stack.

## Release behavior

`0x006139B4` ignores a null pointer and performs no observable dependency call.

For a non-null pointer, it calls `0x006178C8` with the pointer and removes that one argument after the call.

If `0x006178C8` returns a non-null header, `0x006139B4` calls `0x006178F3` with the returned header first and the original pointer second, then removes both arguments.

If the returned header is null, `0x006139B4` reads the process-heap handle from `0x0079314C`, pushes the pointer, flags zero, and the heap, then calls the `KERNEL32.HeapFree` import slot at `0x00635250`. The import is a Windows `stdcall` target and removes its three arguments.

## Small-block heap evidence

The code around `0x00617850` creates the CRT process heap with `HeapCreate`,
allocates a `0x140`-byte array of twenty-byte small-block headers, and tracks
the initialized header count at `0x00793144`. `0x006178C8` walks those headers,
subtracts the header-region base at `+0x0C` from the pointer, and accepts a
result below `0x100000`. That establishes it as the small-block-header search
used before falling back to `HeapFree`.

`0x006178F3` receives the matching header and allocation pointer and owns the
actual managed-block release. It remains a target-specific helper in this
slice. A later reconstruction should promote that helper and `0x006178C8`
instead of retaining their current external symbols.

## Verification and limits

`src/pc/memory/pc_memory_helper_test.cpp` records every target-specific
dependency call. It verifies that null addresses and non-positive sizes skip
`VirtualFree`, that a valid call receives the exact address, size, and
`MEM_DECOMMIT` flags, and that the imported Boolean result is returned.

The same test verifies that a null pointer skips the small-block search and
`HeapFree`, that a missing header falls back to `HeapFree` with the CRT process
heap and zero flags, and that a managed header dispatches to
`0x006178F3` in header-first, pointer-second order without calling `HeapFree`.

A subsequent clean MSVC x86 build completed with exit code 0. It executed 1,243
Ninja build edges, passed all seven PC-native CTest cases, and passed both
retail-data checks.

The first incremental MSVC compile found two test-seam mistakes. The helper
test lacked forward declarations for the public functions, and the existing
decommit test doubles still ended without the recovered return value. The
production helper objects compiled successfully. The test seams were corrected,
and a second incremental MSVC run passed all seven CTest executables and both
retail-data checks.

Machine-code equivalence is still pending. `0x006178C8` and `0x006178F3` are
not yet reconstructed, and the promoted helper sources intentionally model the
import slots with address-named `stdcall` dependencies for testability.
