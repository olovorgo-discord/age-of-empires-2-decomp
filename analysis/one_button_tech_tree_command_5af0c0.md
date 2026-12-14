# One-button technology-tree command 0x005AF0C0

This slice reconstructs the 96-byte one-button technology-tree command
dispatcher at `0x005AF0C0` and its three-byte zero-return fallback at
`0x0051DCB0`. The names are provisional because the readable image has no RTTI
or exported symbol table.

| Callable | Grouping | Bytes | Instructions | SHA-256 |
|---|---|---:|---:|---|
| `0x005AF0C0` through `0x005AF11D` | through `0x005AF120` | 96 | 34 | `CCA04DF47A1C8B57BBD866D2C7219A951CC9158FA084BFC546E3E8B9A500AB5E` |
| `0x0051DCB0` through `0x0051DCB2` | through `0x0051DCC0` | 16 including eleven trailing NOP bytes | 13 | `DA8BA144E75A66D0069C294448C6DE9ED6A0AD3E5D2DBEA20B96B413D6CB6F97` |

Both callables are reconstructed. Their reference disassemblies are in
`one_button_tech_tree_command_5af0c0_disassembly.txt` and
`one_button_tech_tree_fallback_51dcb0_disassembly.txt`.

## Dispatcher ABI and state changes

`0x005AF0C0` is a 32-bit thiscall method. It receives command and argument
values as its two stack arguments and returns with `RET 8`.

The owner stores a screen object pointer at `+0x80C`. The reconstructed owner
structure packs that field while leaving the rest of the object packed.

For command `0x17D3`, the method:

1. Reads the screen object pointer at `+0x80C`.
2. Obtains the screen object's shared-base name through `0x00438F30`.
3. Calls `SharedBaseRegistry::SelectObjectByName` at `0x00560320` on the
   global registry at `0x007861B8`, passing a null transition value.
4. Calls `SharedBaseRegistry::DeleteObjectByName` at `0x00560510` with the
   string at `0x0066F310`, `"One Button Tech Tree Screen"`.

Because the transition value is null, `0x00560320` selects and activates the
screen object but does not invoke the secondary-selection refresh at
`0x00560490`.

For every command, including `0x17D3`, the dispatcher then:

1. Reads the screen object pointer at `+0x80C`.
2. If it is non-null, calls vtable slot `+0x64` with the command and argument
   values through the original member calling convention.
3. Returns immediately when the callback returns non-zero.
4. Otherwise calls the fallback at `0x0051DCB0`.
5. Returns the fallback result.

The fallback at `0x0051DCB0` executes `xor eax,eax` followed by `ret 8`, so
it always returns zero and removes both stack arguments.

The raw vtable slot is represented as a pointer to
`OneButtonTechTreeScreenObject::CommandCallback`, a member function taking two
32-bit values and returning a 32-bit integer. Callback storage is sized to the
full pointer-to-member representation and copies the raw vtable word into its
first pointer word. This supports a four-byte MSVC member pointer without
assuming that every 32-bit C++ ABI uses the same representation. It preserves
the member calling convention without adding a compiler-generated vtable pointer
to the reconstructed `0xF8`-byte `SharedBaseObject` layout.

## Native regression evidence

The red command was `powershell -ExecutionPolicy Bypass -File
tools/build_windows.ps1 -Configuration RelWithDebInfo -SkipRetailData`.

Before method definitions existed, MSVC compiled the native test and failed at
link time with unresolved 32-bit thiscall symbols for:

- `aoe2::pc::OneButtonTechTreeScreen::DispatchCommand(unsigned int, unsigned int)`
- `aoe2::pc::OneButtonTechTreeScreen::DispatchCommandFallback(unsigned int, unsigned int)`

The link ended with `LNK1120` and two unresolved externals.

After adding only those two definitions, the same command compiled 39 promoted
PC-native translation units and 26 recovered and PC-native test translation
units. CTest ran all eleven registered PC-native executables and passed all
eleven.

The first native executions exposed two test-fixture mistakes:

- The registry node initially referenced a separate `SharedBaseObject` copy
  while the raw vtable belonged to the derived screen object. `0x005606B0`
  therefore dereferenced a null vtable. The node now references the actual
  screen object.
- The old selected object at registry `+0x10` initially lacked a callback in
  vtable slot `+0xD0`. `0x005606B0` deactivates that object before activating
  the technology-tree screen, so the fixture now fills slot `+0xD0`.

The subsequent clean retail-data run
`tools/build_windows.ps1 -Configuration RelWithDebInfo -CleanConfigure`
completed with exit code zero using MSVC 14.50 for x86. It executed 1,303
Ninja build edges, verified all three pinned 1.0c reference images, passed all
eleven CTest executables, passed the retail render-data loader with 411
allocations, and passed the retail edge loader at `0x00418BD0`.

The final native test verifies:

- Command `0x17D3` releases captured input exactly once.
- The old selected object receives activation state `0`.
- The technology-tree screen receives activation state `1`.
- The screen receives notification argument `2`.
- `UpdateWindow` receives the global window handle at `0x007911D8`.
- The `"One Button Tech Tree Screen"` registry object is deleting-destroyed with
  flags value `1`, its node is unlinked and released, and the node count
  decreases from two to one.
- The screen's vtable slot `+0x64` receives command `0x17D3` and its second
  argument.
- A zero vtable result reaches the zero-return fallback.
- A null screen object reaches the zero-return fallback without vtable dispatch.
- The direct fallback call returns zero.

Machine-code equivalence is still pending. The reconstruction preserves the
observed state transitions, raw vtable slot, call order, registry behavior,
and return values, but final linked-image placement remains unpinned.
