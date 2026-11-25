# BATDECK 3D Printed Enclosure Design

This directory contains the 3D model designs, mechanical dimensions, and print specifications for the **BATDECK** stream deck enclosure, built for the **Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3**.

---

## 1. Board & Hardware Dimensions

| Measurement | Dimension | Notes |
|---|---|---|
| **Overall Glass Panel** | **114.4 mm × 66.8 mm** | Front glass with black border |
| **Active Screen Area** | **94.4 mm × 57.0 mm** | 4.3" 800 × 480 IPS display |
| **PCB Dimensions** | **114.4 mm × 66.8 mm** | Matches front glass perimeter |
| **Board Depth (PCB + Display)** | **~12.0 mm – 13.5 mm** | Including components, headers, and connectors |
| **Mounting Holes** | **4 × M2.5 threaded posts** | Located on back frame |
| **Primary USB Port** | **USB-C (CH343 UART/Power)** | Main connection to PC |
| **Secondary USB Port** | **USB-C (ESP32-P4 High-Speed OTG)** | Optional peripheral/host use |
| **Card Slot** | **MicroSD Slot** | Spring-loaded card slot |
| **Controls** | **Power Button / Reset** | Tactile switches |

---

## 2. Enclosure Architecture

### Form Factor Concept: Ergonomic Desktop Console (Wedge)
- **Viewing Angle**: 35° or 45° tilt for optimal desk viewing angle and natural touch tap ergonomics.
- **2-Piece Construction**:
  1. **Front Bezel / Main Shell**: Holds the board firmly with a snug bezel opening protecting the glass edges.
  2. **Rear Base / Cover**: Screws into the front shell (using M2.5 or M3 screws/brass heat-set inserts) or snap-fits into place.
- **Port Cutouts**:
  - Rear/Side USB-C port cutout sized generously (12 mm × 7 mm) to accommodate wide-body USB-C cables.
  - Recessed opening for power button.
  - Slot opening for MicroSD card removal.
  - Heat exhaust & ventilation slots for ESP32-P4 thermal dissipation.
  - 4 bottom recesses for 8mm–10mm anti-slip silicone/rubber bumper feet.

---

## 3. Printing Recommendations

- **Material**: PLA, PETG, or ABS/ASA (PETG or PLA+ recommended for clean desk aesthetics and dimensional rigidity).
- **Infill**: 20%–25% Gyroid or Grid.
- **Perimeters/Walls**: 3–4 walls for screw/insert strength.
- **Layer Height**: 0.20 mm standard (or 0.16 mm for fine layer lines).
- **Supports**: Designed with printable overhang angles (<45°) so minimal or no supports are needed.
