# Game-session performance 0x005DBBB0 through 0x005E9020

This slice reconstructs five 32-bit callables that format performance timings,
publish the resulting text to a window, and submit a fixed `0xB0`-byte options
block to a bounded options sink. The object names are provisional because the
readable image has no usable MSVC RTTI or exported symbol table.

| Callable | Grouping | Bytes | Instructions | SHA-256 |
|---|---|---:|---:|---|
| `0x005DBBB0` through `0x005DBC39` | through `0x005DBC40` | 144 | 60 | `29087171CC9488C57DB8F9848871327C11D9CDEE6978B49799895D81509454A9` |
| `0x005DBC60` through `0x005DBC85` | through `0x005DBC90` | 48 | 22 | `A55D7FF14AF95B61A8D443A214CEA9DEEB30B4025A80777BD0836E5FA4F03715` |
| `0x005E8F70` through `0x005E8FFE` | through `0x005E9000` | 144 | 50 | `C21FBDB856C6A1D61C5C842FE7A4C5F01788F8042CB7B4661650E64FD9BE0D12` |
| `0x005E9000` through `0x005E9011` | through `0x005E9020` | 32 | 20 | `845CD9824F0625E21E52431356026D020D4FC620482A9949D315C497D97A7E7E` |
| `0x005E9020` through `0x005E903C` | through `0x005E9040` | 32 | 12 | `EF4E371CA4862117BE8B6CCF19D598BE992104AA3775118C2A8BDADE8AF1E456` |

The reference disassemblies are stored in these files.

| Range | Listing |
|---|---|
| `0x005DBBB0` through `0x005DBC40` | `host_options_set_options_5dbbb0_disassembly.txt` |
| `0x005DBC60` through `0x005DBC90` | `host_options_clear_5dbc60_disassembly.txt` |
| `0x005E8F70` through `0x005E9000` | `game_session_performance_counters_5e8f70_disassembly.txt` |
| `0x005E9000` through `0x005E9020` | `game_session_set_window_text_5e9000_disassembly.txt` |
| `0x005E9020` through `0x005E9040` | `game_session_submit_options_5e9020_disassembly.txt` |

## 0x005DBBB0 HostOptions::SetOptions

This `thiscall` method receives a source pointer and unsigned size and returns
with `RET 8`.

Observed behavior:

1. Reject sizes greater than `0x7D0` and return zero without allocating or
   clearing.
2. Call the clear method at `0x005DBC60`.
3. Return one after clearing when the source pointer is null or the size is
   zero.
4. Allocate `size + 1` bytes through `0x006137B0`.
5. Return zero if allocation fails.
6. Copy exactly `size` bytes into the allocation.
7. Store the allocation pointer at `+0x04`.
8. Store the size at `+0x2014`.
9. Set the byte at `+0x1E34` to one when the pointer at `+0x1C` is non-null.
10. Return one.

The original also calls the logging helper at `0x005246A0` with the
`0x0067F9F8` text `"Host Set Options to size %d."`. In this readable image that
helper consists only of `RET`, so the reconstruction omits the no-op call.

The method does not append a terminating zero to the destination. It copies
exactly `size` bytes. The native test places a distinct byte at allocation
offset `+0xB0` before calling with size `0xB0` and verifies that the byte is
unchanged afterward.

## 0x005DBC60 HostOptions::Clear

This `thiscall` method takes no stack argument and returns with plain `RET`.

If the allocation pointer at `+0x04` is non-null, it stores zero at
`+0x2014`, passes the allocation pointer to `0x006137BE`, and stores null at
`+0x04`. When the allocation pointer is null, the size at `+0x2014` remains
unchanged.

## 0x005E8F70 GameSessionObject::FormatPerformanceText

This `thiscall` method takes no stack argument and returns with plain `RET`.

It reads the sample count at `+0x538` and substitutes one when the count is
zero. It divides ten unsigned 32-bit accumulator fields by that count and passes
them to the formatting helper at `0x0061442B`. The format text at `0x00680EA8`
is:

```text
fps=%lu, rend=%lu, view=%lu, map=%lu, scr=%lu, upd=%lu, snd=%lu, misc=%lu, oth=%lu, tot=%lu
```

The accumulator offsets and output order are:

| Output label | Accumulator offset |
|---|---:|
| `fps` | `+0x550` |
| `rend` | `+0x5A0` |
| `view` | `+0x620` |
| `map` | `+0x640` |
| `scr` | `+0x5C0` |
| `upd` | `+0x580` |
| `snd` | `+0x6A0` |
| `misc` | `+0x700` |
| `oth` | `+0x5E0` |
| `tot` | `+0x560` |

The result is written to the `0x100`-byte text buffer at `+0x438`. The original
returns the formatting helper's 32-bit result.

The reconstruction uses `std::snprintf`. Every input is an unsigned 32-bit
division result, every printed value has at most ten decimal digits, and the
longest possible text is exactly 161 bytes plus one terminating byte. The result
therefore always fits the `0x100`-byte destination. The native test drives all
ten accumulators to `0xFFFFFFFF` with sample count one and verifies the exact
161-byte result.

The reconstruction does not manually terminate after copying because
`std::snprintf` writes the terminating zero when the complete formatted result
fits.

## 0x005E9000 GameSessionObject::SetWindowText

This `thiscall` method takes no stack argument and returns with plain `RET`. It
passes the pointer at `+0x2C` and the text buffer at `+0x438` to
`USER32!SetWindowTextA` through the import slot at `0x006352C8`, and returns
the import result.

## 0x005E9020 GameSessionObject::SubmitHostOptions

This `thiscall` method takes no stack argument.

If the options pointer at `+0x1B8` is null, the original branches to the return
without changing `EAX`. Because `EAX` contains the object pointer at entry, the
32-bit original returns the object pointer on that path. The reconstruction
models this with `reinterpret_cast<std::int32_t>(this)` and the header asserts
that the target uses four-byte pointers.

When `+0x1B8` is non-null, the method passes the `0xB0`-byte buffer at
`+0x92C` and size `0xB0` to `0x005DBBB0`, and returns that method's result.

## Regression evidence

A red link was captured by withdrawing only the new production translation unit
while leaving the native test and its ABI header in place. The same
`tools/build_windows.ps1 -Configuration RelWithDebInfo -SkipRetailData` command
then failed while linking `aoe2_pc_game_session_performance_test.exe` with
exactly five unresolved 32-bit `thiscall` symbols:

- `HostOptions::SetOptions(void const *, unsigned int)`
- `HostOptions::Clear()`
- `GameSessionObject::FormatPerformanceText()`
- `GameSessionObject::SetWindowText()`
- `GameSessionObject::SubmitHostOptions()`

The link ended with `LNK1120` and five unresolved externals. The withdrawn
source was restored before the green run.

After restoring the source, the same command compiled 41 promoted PC-native
translation units and 28 recovered and PC-native test translation units. CTest
ran all thirteen registered PC-native executables and passed all thirteen.

The subsequent clean retail-data run
`tools/build_windows.ps1 -Configuration RelWithDebInfo -CleanConfigure`
completed with exit code zero using MSVC 14.50 for x86. It executed 1,313
Ninja build edges, verified all three pinned 1.0c reference images, passed all
thirteen CTest executables, passed the retail render-data loader with 411
allocations, and passed the retail edge loader at `0x00418BD0`.

Two native-test assumptions were corrected during the green iteration:

1. The first allocation-failure fixture omitted the pointer identity produced by
   the allocation stub. It now verifies that a failed allocation stores null at
   `+0x04`, clears the old allocation first, clears `+0x2014`, and leaves the
   broadcast byte unchanged.
2. The first oversized-size fixture cleared the broadcast byte and then expected
   it to be one. The corrected fixture preserves zero before the call and proves
   that a rejected size does not modify the broadcast byte. The subsequent
   allocation-failure path also preserves zero.

The final native test covers:

- Exact allocation of `size + 1` bytes.
- Exact copying of `size` bytes without appending a zero.
- Release of the previous allocation before replacement.
- The `0x7D0` size boundary.
- Allocation failure and the resulting null pointer.
- The null and zero-size early return.
- Preservation of the broadcast byte when `+0x1C` is null.
- Setting of the broadcast byte when `+0x1C` is non-null.
- All ten averaged counter values and their output order.
- The exact 161-byte maximum output.
- Substitution of one for a zero sample count.
- The `USER32!SetWindowTextA` receiver, text pointer, and return propagation.
- Submission of the entire `0xB0`-byte options buffer.
- Transfer of size and contents to the options sink.
- The null options-sink path and its object-pointer return.
- Absence of dependency calls on the null options-sink path.

Machine-code equivalence is still pending. The reconstruction preserves the
observed ABI, field offsets, division order, formatting order, allocation
behavior, call order, and return values, but final linked-image placement
remains unpinned.
