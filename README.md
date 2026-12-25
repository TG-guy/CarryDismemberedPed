# Carry Dismembered Ped

A simple standalone ViceHook ASI mod that lets you pick up and carry dismembered NPC corpses using the game's vanilla Pick Up (`F`) prompt and carry animations.

No menus, no Kerosene dependency, and no association with any other mod.

## Requirements

- Xobox Game build
- ViceHook ASI loader

## Installation

1. Download `CarryDismemberedPed.asi` from the Releases page (or build it from source).
2. Copy `CarryDismemberedPed.asi` into your ViceHook ASI / plugins folder.
3. Launch the game.

When loaded, ViceHook logs:
`[CarryDismemberedPed] Native carry unlocked for dismembered peds (RVA 0x00D0DA6E).`

## What It Does

In the engine's pickup eligibility check (`RVA 0x00D0DA54`), the game checks whether a corpse has severed limbs via `FindGibEntry` (`0x00456DE0`) and rejects the pickup prompt with reason code `0x4C` if it does.

This mod checks the game version (`0x6AF783D4`) and original bytes at runtime, then applies a single 6-byte in-memory patch at `RVA 0x00D0DA6E`:

- Original: `0F 84 13 FF FF FF` (`je 0x00D0D987`)
- Patched: `E9 14 FF FF FF 90` (`jmp 0x00D0D987; nop`)

Nothing is modified on disk, and the original bytes are restored on unload. If the game version or bytes do not match, the patch is skipped safely.

## Building from Source

No external SDK files are needed. `sdk/ViceHook.def` contains the minimal ViceHook exports used.

Windows (MSVC Developer Command Prompt or MinGW-w64):

    build.bat

Linux / MSYS2 (MinGW-w64):

    make

The compiled file is written to `release/CarryDismemberedPed.asi`.

## License

MIT