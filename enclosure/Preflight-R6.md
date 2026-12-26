# YandexLightHub • R6 print check

**Digital checks passed. Physical fit is unconfirmed.** All dimensions here are in mm. The models and print archive were left unchanged.

## Which file to use

- For a new front only, select [Front-R6.3mf](Front-R6.3mf). The supplied face is flat, exterior down, posts up. With the sensor row at the top of the bed view, the two round openings go on the left. The DHT11 and wider LCD lamp recess go on the right. Use 100% scale and no mirroring.
- For an untested LCD, first use [the fit frame](checks/LCD-test-R6.3mf) with your final settings. The small notch marks the bottom. Page 2 of [the guide](Guide.pdf) is a paper template with a 50 mm scale check.
- [Hub-220.3mf](Hub-220.3mf) includes the entire set. It will duplicate previously printed parts. All four tabs, all three bridges and the base match revisions 1–5. The hood matches revisions 2–5. An R1 hood is too short.
- See [the orientation drawing](Orientation-R6.png) before slicing. Use the GLB files only for viewing.

## Dimensional checks

| Feature | R6 geometry and fit |
|---|---|
| Body | 102 wide × 80 deep × 122 high. Overall width 121.8 including the holder. Excludes protruding electronics and fasteners. |
| Front | 102 × 117, 3.2 face thickness, 15 maximum depth including mounts. Four Ø3.5 holes on 93.4 × 95 spacing. |
| LCD | 61.2 × 45.2 through-opening for 60 × 44 glass. Nominal 0.6 on each side. The PCB seat is 6.6 behind the outside surface. |
| LCD board | Both 70 × 54 and 73 × 54 checked with the lamp margin at 8 and vertical margins at 5. The other horizontal margin is 2 or 5 respectively. Centre the glass. The 70 board sits 1.5 left of centre when viewed from the front. |
| Lamp | The wide relief is blind, with 5.2 depth available from the PCB at its centre. The modeled lamp envelope has only 0.4 clearance. Check the real projection. |
| HC-SR04 | Two Ø18 openings, 26 centres, for Ø16 cans. Allow about 1 radial clearance. The 45.2 × 20.4 PCB and 12 can projection are assumptions. |
| DHT11 | 13.6 × 17 vertical opening for a nominal 12 × 15.5 body. Carrier assumed 17 × 22. Both sensor connectors point down. |
| Leads | Each sensor has a 2.5 header allowance and a 10 plug. With 1.6 wires and assumed bends of radius 5 for DHT11 and 6 for sonar, the vertical margins above the display PCB are 3.2 and 1.0. The full wiring bundle and solder joints were not modeled. |
| Blue locator | Ø5.35 hole. A nominal Ø5 LED leaves just 0.175 per side before print variation. Try the gauge and keep the flange inside. |
| Board stack | ESP32 model 51.8 × 28.2, underside at 12. Two 2.5 × 6.5 slots on 24 centres. Perfboard 60 × 40 with estimated underside at 24.2. The front edge is 2.8 behind the end of the modeled LCD headers along the depth axis. |
| USB and pen | Left notch 22 wide × 15.5 high, rounded at the top, centred 48 back. Tested a 16 × 9 plug envelope centred 15 above the desk. Right cup Ø13.2 bore, 63 deep. |
| Retainers | Bridge 37 × 7 × 3, Ø2.9 holes 30 apart. Tab 13 × 6.4 × 3 with Ø2.9 hole. Rear pad gaps are 1.6 at LCD tabs, 4.4 at sonar bridges and 3.3 at DHT bridge. Check the actual gaps before tightening. |
| Hardware | Ø2.05 and Ø2.50 plastic screw pilots. Head and shank envelopes and pilot alignment checked against the geometry. Pilot fit and thread strength depend on screws, printer and material. Test [gauge.stl](checks/gauge.stl). |

## Verification

- ZIP integrity passed. All archived files matched their working copies. A separate strict Sculta rebuild reproduced all ten STL files byte for byte, including the five test pieces. All three 3MF model XML files also matched the rebuild.
- The STL solids are closed, consistently wound and single-body. All 3MF objects match their source meshes after placement. Both GLB previews matched the assembly geometry and scale. The assembly script passed 1,133 checks. Additional checks covered fastener envelopes and sampled installation paths in 0.25 increments.
- PrusaSlicer 2.7.2 sliced the actual R6 files using a generic 220 × 220 bed, 0.4 nozzle, 0.20 first and subsequent layers, four perimeters, five top and bottom layers, 20% infill, no supports, skirt or brim. All layers had extrusion. No isolated starts were found in section checks. The base has short spans at the recessed screw seats. Inspect those and the hood vent tops in your slicer.
- The full plate has 10 parts with at least 7.2 between bounding boxes. Nominal occupied area is 207 × 205.8. Check your machine's usable bed, purge line, brim and excluded zones. No printer job was sent.

| File | Layers | Filament volume in this trial |
|---|---:|---:|
| Front-R6.3mf | 75 | 25.69 cm³ |
| LCD-test-R6.3mf | 49 | 7.83 cm³ |
| Hub-220.3mf | 585 | 163.70 cm³ |

The trial does not establish your actual printer's hole accuracy, shrinkage, adhesion or the fit of the soldered hardware. Use your printer profile for the print job.
