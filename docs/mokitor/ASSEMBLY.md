# MokiTor V4 — Assembly Guide

*Your 3D Printing Monitor · Works with LilaBot software*

![MokiTor V4 assembled — CAD-based product visualization with illustrative LilaBot display](images/mokitor-v4-front.png)

> **V4 revised — 2026-12-22.** The earlier enclosure has been printed with a working screen and rear USB-C connection. The updated bottom-mounted ESP32 support tongue has not yet been physically fit-tested. CAD renders illustrate the geometry and software appearance, not a photographed finished unit.

## 1. Parts and tools

See the [complete BOM and shopping links](BOM.md) for the current component checklist, filament and supplies.

| Part | Quantity | Specification |
|---|---:|---|
| Upper enclosure | 1 | [White upper STL](../../hardware/mokitor/v4/MokiTor_v4_upper_white.stl) |
| Lower enclosure | 1 | [Green lower STL](../../hardware/mokitor/v4/MokiTor_v4_lower_green.stl) |
| Display bezel | 1 | [White bezel STL](../../hardware/mokitor/v4/MokiTor_v4_bezel_white.stl) |
| ESP32-C3 Super Mini | 1 | Board with onboard USB-C |
| GC9A01(A) round SPI TFT | 1 | 1.28 in, 240 × 240 pixels, 3.3 V logic |
| Disc magnets | 8 | Axially magnetized, Ø6 × 3 mm (four pairs) |
| Mechanical tilt/vibration switch | 1 | Two-terminal, optional for navigation |
| USB-C data/power cable | 1 | Data-capable for flashing; verify plug housing clearance |
| Hookup wires | As needed | Seven TFT conductors; two more for the optional switch |
| Adhesive | As needed | Suitable for PLA and plated magnets; follow cure instructions |
| Insulation | As needed | Heat-shrink or insulating tape for exposed solder joints |

Tools: soldering iron, solder, wire cutters/strippers, tweezers, caliper, small deburring tool, marker and a multimeter.

## 2. Print and inspect the shell

Download the individual STL files above or the [three-plate 3MF slicer project](../../hardware/mokitor/v4/MokiTorv4.3mf). The [combined STL](../../hardware/mokitor/v4/MokiTorv4.stl) uses assembled coordinates; split into individual parts before slicing. Editable CAD is also available as [Fusion 360 F3D](../../hardware/mokitor/v4/MokiTorv4.f3d) and [STEP](../../hardware/mokitor/v4/MokiTorv4.step). Check the 3MF printer and filament profile before printing.

![Three printed enclosure components, shown separated](images/mokitor-v4-exploded.png)

- Overall enclosure: 60 × 60 × 60 mm, nominal 3 mm wall thickness.
- Bezel: Ø42 mm outer diameter, Ø33.5 mm screen opening.
- Magnet sockets: Ø6.2 × 3.15 mm; four per half.
- Rear USB-C opening: 10.2 × 4.2 mm; outer plug recess: 13 × 7 mm.
- ESP32-C3 mounting: one support tongue extending from the lower shell replaces the two side guide rails. Center the PCB on this tongue and secure it with suitable nonconductive adhesive after dry-fitting USB-C. Verify the actual board variant and connector clearance.
- GC9A01 header relief: nominal 40 × 8.5 × 23 mm.

Suggested starting settings (verify for the revised tongue geometry and your printer):

- Material: PLA / PLA+
- Nozzle: 0.4 mm
- Layer height: 0.20 mm
- Wall loops: 3
- Infill: 15%
Supports: inspect the preview; use only where required by the shell features.

Orient the upper and lower shells with their equator mating face on the build plate as a starting point. Inspect the slicer preview especially around the internal support tongue and display cutout. Place the bezel on its flat flange. Remove supports, loose strings and elephant-foot material carefully. Dry-fit the bare shells before installing electronics. Check that the seam closes without force and that the bezel seats evenly.

## 3. Install the magnets

![Revised V4 lower shell CAD showing the magnet sockets and single support tongue](images/MokiTor_v4_lower_magnets.png)

![Actual V4 upper shell CAD showing the matching sockets](images/MokiTor_v4_upper_magnets.png)

1. Identify the four corresponding pockets on each shell. Test every magnet for fit without adhesive; do not hammer or force a tight magnet into its pocket.
2. Arrange four matched pairs, letting each pair attract. Mark the outward mating faces so each upper magnet attracts its matching lower magnet.
3. Dry-fit both halves with magnets temporarily retained; confirm all four pairs attract and the equator closes.
4. Remove the magnets and install one at a time with a small amount of compatible adhesive in the pocket. Keep the mating face flush with or slightly below the seam. Avoid adhesive on the mating surfaces.
5. Let the adhesive fully cure before bringing the halves together. Confirm the magnets cannot come loose.

Keep loose small magnets away from children and pets. Never place loose magnets or metal debris near the powered PCB. Do not allow magnets to snap together uncontrolled.

## 4. Wire and test LilaBot outside the enclosure

Use the current Community firmware pinout, not an earlier prototype wiring arrangement. Disconnect USB before soldering or changing wires.

| GC9A01 signal | ESP32-C3 Super Mini |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCL / SCK / CLK | GPIO4 |
| SDA / MOSI / DIN | GPIO6 |
| CS | GPIO7 |
| DC | GPIO0 |
| RST / RES | GPIO1 |

Optional mechanical tilt switch: connect one terminal to GPIO5 and the other to GND. The firmware enables the internal pull-up. Separate backlight pins vary by module; use the module's own documentation. The full [hardware and wiring guide](../HARDWARE.md) includes the logical schematic.

1. Check joints, insulation, 3.3 V power and continuity before plugging in USB.
2. Flash **LilaBot 2.4.9-community** using the [firmware user guide](../USER_GUIDE.md).
3. Verify the TFT image, Wi-Fi connection, printer data and optional tilt navigation on the bench. Disconnect the cable before enclosure assembly.

## 5. Dry-fit the display and white bezel

![Actual V4 CAD front showing the round bezel at the equator](images/MokiTor_v4_front.png)

1. Protect the TFT glass from scratches. Orient the display so the image is upright and the PCB pin header points downward into the internal wiring relief.
2. Bring the PCB behind the round front opening; align the visible TFT area to the bezel. Check that the bezel clears the active display and does not press directly on the glass or fragile PCB components.
3. Temporarily assemble the parts to verify that the equator closes and the wiring can bend without pinching. Keep adequate slack for opening the magnetic enclosure.
4. Determine how the bezel and PCB seat on your specific module. Do not glue the display yet. The final retention method and tolerance will be confirmed after the physical V4 fit test; if needed, use removable, nonconductive retention on the PCB edge, not the glass or components.

## 6. Install the ESP32-C3

![CAD-derived view of centered rear USB-C access](images/mokitor-v4-rear.png)

![Revised lower shell — centered ESP32-C3 mounting tongue](images/mokitor-v4-board-support.png)

1. Place the ESP32-C3 Super Mini on the single support tongue rising from the lower shell, with its onboard USB-C connector facing the rear opening.
2. Center the board left-to-right on the tongue. Dry-fit the upper half and gently insert the unplugged USB-C cable to confirm connector and plug-body alignment. Check that underside solder joints and components do not contact the support or get stressed.
3. Disconnect the cable. Use a small amount of nonconductive adhesive suitable for the printed material and PCB, or thin nonconductive double-sided mounting tape, on the tongue contact area. Keep adhesive away from the USB port, solder pads, antenna, components, and moving seams. Do not use conductive adhesive. Add suitable insulation if needed without obstructing alignment.
4. Allow the adhesive to cure fully per its instructions. Confirm the board cannot slide, rock or shift when inserting or removing USB-C. Do not power a loose or insufficiently insulated board.
5. Route TFT and optional tilt-switch wires through the lower relief, clear of the magnet bosses, shell seam, connector and sharp bends. The revised mount still needs physical fit and retention verification.

## 7. Close and test

1. With power disconnected, bring the upper shell toward the lower shell slowly. Keep fingers and wires clear of the mating surfaces.
2. Ensure all four magnet pairs pull the shells together, the white bezel is centered, and the equator seam is even.
3. Plug in USB-C without applying side load. Confirm the cable housing does not collide with the rear enclosure.
4. Verify the screen, Wi-Fi provisioning, Moonraker connection and display orientation. Check that the optional tilt switch changes screens as expected.
5. Unplug USB and reopen the enclosure carefully. Inspect for pinched or loose wiring, displaced display/PCB, or loose magnets.

## 8. Physical validation checklist (V4)

- [ ] Upper and lower prints close without gaps or excessive force.
- [ ] Eight magnets fit and remain seated; all four pairs attract.
- [ ] GC9A01 display seats without pressure on the glass or PCB.
- [ ] Lower header and all soldered wires clear the shell and seam.
- [ ] ESP32-C3 PCB is centered and securely adhered to the single support tongue; underside joints are insulated and USB-C remains aligned.
- [ ] USB-C cable mates completely and can be unplugged without shifting the board.
- [ ] Bezel stays centered and retains the display without excessive force.
- [ ] Community firmware boots and displays printer information on actual hardware.
- [ ] Optional tilt switch responds correctly.
- [ ] Repeated opening and closing does not damage wiring or loosen retention.

For firmware configuration, see [LilaBot Community Edition](../../README.md). MokiTor is an independent maker project and is not an official Creality product.

MokiTor enclosure and assembly materials: [CC BY-NC-SA 4.0](LICENSE.md). To sell printed or assembled MokiTor units made from the licensed design, [request a paid commercial license](../../COMMERCIAL-LICENSING.md). LilaBot software remains MIT licensed.
