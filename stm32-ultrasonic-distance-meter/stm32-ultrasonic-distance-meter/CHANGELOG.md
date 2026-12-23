# Changelog

All notable changes to this project are documented here.
Format based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), versioning follows [SemVer](https://semver.org/).

## [1.0.0] - 2026-12-23

### Added
- HAL firmware: TIM2 input capture on PA0, 10 us trigger on PA1, 4-bit HD44780 LCD driver.
- Register-level firmware (no HAL) implementing the same behaviour.
- Timeout (60 ms), range check (2 to 400 cm) and `No echo` / `Out of range` messages.
- Documentation: theory, hardware, CubeMX configuration, architecture, HAL vs register comparison, simulation notes, test plan, troubleshooting.
- Line-by-line explanation PDFs for both firmware variants.
- CI compile check for the register-level firmware.
