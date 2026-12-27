# BATDECK V3 – slim frame and rigid rear stand

[← Back to BATDECK](../../README.md)

This is the reference two-piece enclosure for the Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3, SKU 33874. The original V3 OpenSCAD file and print meshes are preserved as generated. Do not mix the earlier clip design with these parts.

## Geometry

- Outer frame: 124.4 × 76.8 mm at the widest point.
- Front window: 112 × 64.4 mm.
- Stand angle: 40° above the desk.
- Four M2 × 10 mm Phillips countersunk machine screws attach the stand to blind plastic bosses in the frame.
- Both right-side USB-C regions are relieved; the rear remains open for ventilation.

## Test before a full print

1. Print the shallow [fit-check frame](BATDECK-V3-Fit-Check-Frame.stl), face down, without support. With the device unplugged, insert the glass from the rear. Make sure it seats freely and the active screen remains visible. The nominal side clearance is 0.5 mm per edge.
2. Print the [screw test](BATDECK-V3-M2-CSK-Test.stl). Its holes test 1.6 / 1.7 / 1.8 mm pilots. Start in the middle using a hand screwdriver only. The real V3 pilots are 1.68 mm. Stop if the plastic splits or the screw is too tight; adjust the CAD pilot or print tolerance rather than forcing the screw.
3. Print the full matching frame and stand only after the tests pass.

The reference V3 assembled successfully, but the screw insertion was tight. That is why the coupon matters; a successful CAD model alone does not guarantee printer-specific clearance.

## Print

- PLA with 0.4 mm nozzle / 0.20 mm layers / 4 walls / 15–20% infill are starting settings.
- [Front frame](BATDECK-V3-Front-Frame.stl): face-down orientation; no support expected.
- [Rear stand](BATDECK-V3-Rear-Stand.stl): wide base down; add suitable support beneath the inclined rails, retaining pads and angled screw holes. Inspect the slicer layer preview and clear all support around ports and fasteners.
- [3MF plate](BATDECK-V3-A1-Plate.3mf): geometry only, not sliced printer instructions. Select the actual printer and material in the slicer, and review the supports.
- [OpenSCAD source](BATDECK-V3.scad): edit dimensions in CAD if your board or printer requires a tolerance adjustment; choose the part parameter for export.

## Assembly

![Exploded V3 CAD render](../../docs/assets/v3-exploded.jpg)

1. Power off and unplug the device. Set the frame face down on a clean soft surface.
2. Insert the panel from the rear, USB ports on the right when viewed from the front. Confirm the glass fits freely.
3. Position the rigid stand. Its four small pads should meet the original metal standoff faces, not PCB components.
4. Start all four M2 × 10 mm screws **by hand** through the countersunk stand holes into the outer blind plastic bosses. Never drive them into the display's metal standoffs.
5. Tighten gently in a cross pattern until both printed parts meet. Do not squeeze the glass or use screws to pull a tight frame into place.
6. Check that both USB-C plugs can seat without pressure, that there is no rattling and that ventilation remains open. Add rubber feet if desired.

The 3D illustrations are rendered from the exact frame and stand print meshes. The LCD/PCB and visible socket bodies are simplified envelopes for illustrating the assembly, not a vendor PCB model or a fit guarantee.
