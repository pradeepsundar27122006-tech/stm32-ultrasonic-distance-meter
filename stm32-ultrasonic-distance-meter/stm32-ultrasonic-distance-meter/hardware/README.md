# Hardware

This folder is for the electrical design files.

Planned content:

- `kicad/` KiCad project (schematic, PCB). **Not added yet.** The screenshots in [`../docs/images`](../docs/images) show a draft.
- `bom.csv` bill of materials.
- `gerbers/` manufacturing output, only after the review items below are closed.

Before manufacturing, close the open items in [`../docs/hardware.md`](../docs/hardware.md#schematic-review):
LCD pin assignment vs firmware, 3.3 V supply for the MCU, Echo level protection.

![KiCad 3D view of the draft board](../docs/images/kicad-3d-view.png)
