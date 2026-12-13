# Dynamic SLP destructor and frame cleanup

## Scope

The readable local 1.0c image has the following identity and extent.

- File `orig/AGE2_X1_1_0C_EN/age2_x1.unwrapped.exe`
- SHA-256 `DC237D160E4F556B2202C483CA88ED598A212159984E8FA8AB59A624B674C05E`

### Destructor at 0x004DB110

- Inventory grouping `0x004DB110` through `0x004DB380`
- Callable code `0x004DB110` through `0x004DB16C`
- Following routines `0x004DB170` through `0x004DB37F`
- Grouping size 624 bytes
- Callable-code size 93 bytes
- Grouping SHA-256 `F2E109397790C1B2B94311CCFB27DC9C89358214CFCC9D51F2FCB16D2297D1F6`
- Grouping instruction count 241

The exact grouping listing is preserved in
[`dynamic_slp_destructor_4db110_disassembly.txt`](dynamic_slp_destructor_4db110_disassembly.txt).
The promoted source slice is
[`src/pc/render/dynamic_slp_destructor_4db110.cpp`](../src/pc/render/dynamic_slp_destructor_4db110.cpp).

### Frame cleanup at 0x004DC160

- Inventory grouping `0x004DC160` through `0x004DC660`
- Callable code `0x004DC160` through `0x004DC1B2`
- Alignment and following routines `0x004DC1B3` through `0x004DC65F`
- Grouping size 1,280 bytes
- Callable-code size 83 bytes
- Grouping SHA-256 `8F805697ECE03FD4ADF6181110F6E98ADB17502F7348D63EE754CE7796DFE0C5`
- Grouping instruction count 424

The exact grouping listing is preserved in
[`dynamic_slp_frame_cleanup_4dc160_disassembly.txt`](dynamic_slp_frame_cleanup_4dc160_disassembly.txt).
The promoted source slice is
[`src/pc/render/dynamic_slp_frame_cleanup_4dc160.cpp`](../src/pc/render/dynamic_slp_frame_cleanup_4dc160.cpp).

## Calling conventions

`0x004DB110` is a 32-bit x86 `thiscall` destructor with no stack arguments.
`ECX` holds a `DynamicSlp` object. It saves `ESI`, uses `ESI` as the object
pointer, and returns without clearing any object fields.

`0x004DC160` is a 32-bit x86 `thiscall` method with one stack argument and a
Boolean return value. `ECX` holds the `DynamicSlp` object and the stack
argument is the frame-array index. It saves `ESI` and `EDI`, removes four
argument bytes with `ret 4`, and returns `AL`.

The frame cleanup method does not check the frame-array pointer at `+0x08`.
The destructor therefore checks that pointer before entering the frame loop.
Calling `0x004DC160` directly with a null frame array would reproduce the
original null-pointer access.

## DynamicSlpFrame layout

The frame layout verified from `0x004DC160` is `0x14` bytes.

| Field | Offset |
|---|---:|
| Padding | `+0x00` |
| First resource | `+0x0C` |
| Second resource | `+0x10` |
| Total size | `0x14` |

`0x004DC160` reads the frame-array entry, returns false when the entry is
null, and otherwise releases the non-null first resource, the non-null second
resource, and then the frame object itself. All three releases use
`0x006137BE`. It returns true after those releases and does not clear the
frame-array entry or either resource pointer.

## Destructor behavior

The destructor first examines the internal allocation at `DynamicSlp +0x0C`.

| Condition | Result |
|---|---|
| Allocation is null | Skip both internal-allocation release paths |
| Format equals one | Release the allocation through `0x006139B4` |
| Format equals zero | Call `0x00543950` with the allocation and size |
| Any other format | Retain the internal allocation |

`0x00543950` wraps `VirtualFree(address, size, MEM_DECOMMIT)`, where the size
comes from `DynamicSlp +0x04`. It ignores the Boolean return value.

If the frame-array pointer at `+0x08` is null, the destructor skips all frame
processing. Otherwise it reads the signed frame count at `+0x18`.

For a positive count, the original calls `0x004DC160` once for each count with
indices `0`, `1`, and so on. The loop register starts at zero, is pushed as
the stack argument, and is incremented after each call. The first draft of
this slice incorrectly treated this as repeated index zero. The strengthened
native test now supplies two real frames and verifies that both are released in
index order.

After the loop, the destructor releases the frame-array pointer through
`0x006137BE`. A zero or negative signed frame count skips the frame calls but
still releases a non-null frame-array pointer. No object fields are cleared.

The retail dynamically generated SLP created by `0x004DB010` has format one,
a non-null internal allocation, and a null frame array. The retail cleanup
therefore releases the internal allocation once through `0x006139B4`. The
outer cleanup routine then releases the `DynamicSlp` object itself.

## Verification and limits

The red build was created before production implementation. It rejected the
missing `DynamicSlpFrame`, `DestroyFrameAt`, and `Destroy` members. After
implementation, review found two evidence errors. The frame is `0x14` bytes
because both resource pointers at `+0x0C` and `+0x10` are used. The
destructor passes the incrementing loop counter rather than repeating index
zero. Both the production source and its assertions were corrected before the
full clean build.

The native CTest `aoe2_pc_dynamic_slp_destructor_tests` verifies the
`0x14`-byte frame layout, format-one release, format-zero decommit, retained
allocation for any other format, null-allocation handling, indexed cleanup of
two real frames, release of both frame resources and each frame object,
preservation of frame-array entries and resource pointers, a null frame-array
entry, and zero and negative signed frame counts.

The synthetic render-data cleanup test records the real format-one release.
The retail render-data test verifies that the reconstructed cleanup releases
the 3,380-byte internal allocation exactly once while still freeing all 411
objects allocated through `0x006137B0`. An early retail-test draft manually
freed that internal allocation after cleanup, producing a heap-corruption
exit. The obsolete manual free was removed, and the real retail test now
passes.

A subsequent clean MSVC x86 build completed with exit code 0 using MSVC 14.50
for x86. It executed 1,236 Ninja build edges, registered all six PC-native
CTest executables, and passed all six CTest cases. The two retail-data checks
also passed, including the retail render-data report of 411 allocations and one
dynamic SLP verified.

Machine-code equivalence is still pending. The promoted sources are behavioral
and ABI reconstructions. Helpers `0x006139B4`, `0x00543950`, and
`0x006137BE` remain target-specific helpers rather than fully reconstructed
routines.
