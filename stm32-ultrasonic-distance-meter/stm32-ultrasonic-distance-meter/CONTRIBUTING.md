# Contributing

Thanks for your interest. Bug reports, fixes and improvements are welcome.

## Ground rules

- Keep the **HAL** and **register-level** firmware separate. Do not mix HAL calls into `firmware/register-level`.
- Target is the **STM32F103C8T6**. Do not use STM32F4 registers or names.
- Never connect the 5 V Echo line directly to an STM32 pin in any documentation or schematic.
- Do not invent hardware or simulator capabilities. If you did not test it, say so.

## Before opening a pull request

1. Register-level code must pass the compile check with no warnings:
   ```
   make -C firmware/register-level check
   ```
2. Keep generated CubeMX code out of the pull request unless the `.ioc` configuration changed.
3. Update `docs/` and `CHANGELOG.md` when behaviour, pins or settings change.
4. Describe how you tested the change (simulator, real hardware, measurements).

## Code style

- C11, 4 spaces, no tabs (see `.editorconfig`).
- Comment *why*, not only *what*, especially for register values and bit positions.
- Variables shared with an interrupt must be `volatile`.
