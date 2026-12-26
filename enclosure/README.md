# YandexLightHub desktop enclosure · revision 8

The body is 102 wide × 80 deep × 122 high. The pen socket brings total width to 121.8. The face remains 102 × 117. Only the face changes from revision 6. Relative to revision 6 the sonar pillars are 4 mm shorter (11 mm from the bed) and the DHT11 pillars are 3 mm shorter (8.5 mm from the bed). A small relief on the outside rim of the inner sonar collar clears the end of the DHT11 bridge. The bore is unchanged. For exact layer boundaries, use a 0.20 first layer and 0.10 layers after that. With the sensor row at the top in the print-bed view, the HC-SR04 is on the left, the vertical DHT11 on the right and the LCD lamp recess on the right. Viewed from outside, the DHT11 and LCD lamp are on the left and the HC-SR04 on the right. Keep the supplied orientation without extra mirroring. See Guide.pdf page 5. Reuse the hood, base, bridges and tabs.

## LCD correction

1. Print **checks/LCD-test-R8.3mf** first at 100%. This 87 × 59 frame reproduces the opening, supports, guides and screw bosses. The shallow notch at the centre of the bottom edge is the top of the separate indicator opening. Keep that edge down when holding the frame upright. The broader lamp recess is on the left viewed from outside, on your right when working from behind.
2. Place the 60 × 44 display centrally in its 61.2 × 45.2 through-window. Aim for a uniform 0.6 gap on every edge. Keep the TFT board lamp on the 8 mm left strip as viewed from the front. The independent blue locator LED remains below the display.
3. The measured board is 70 × 54. A left margin of 8 leaves 2 at the right. If the right margin is 5, the board width is 73. Both widths have been checked with 5 above and below. Position the board by the raised display rather than centring the PCB between the posts. With a 70 board, the PCB centre lies 1.5 left of the panel centre. For 73 it is centred. There is 74.1 between the bosses and 55.2 between the top and bottom stops.
4. Check the board rests flat, with no contact on the glass, lamp, ribbon or switch. Allow 5.2 for component projection in the 24-high central relief and 3.4 elsewhere away from the lands. The screen thickness, component positions and PCB thickness remain estimates. Use small insulating pads under the retaining tabs at clear board edges. Centre the glass before tightening. Check that touch works around all four edges.
5. Print **Front-R8.3mf** for just the new face. The test frame is a disposable sample, not an extra part of the finished case.

## Sensor cable routing

Fit the DHT11 vertically with the grille facing out and the three pins pointing down toward the display. Rotate the module 90° clockwise as viewed from the front relative to revision 2. The DHT11 bridge runs horizontally across the back of the board. Keep both sonar bridges vertical. Both sensor plugs enter from below. See sensors.png for the view from inside. Keep the pin assignments unchanged and route both bundles toward the rear before bringing them down to the perfboard. Fit the connectors before tightening the bars.

The design reserves a 2.5 shoulder plus 10 straight housing length on each sensor. A shallow recess below the DHT11 opening clears the connector. The DHT11 and HC-SR04 lead centrelines turn toward the back with radii of 5 and 6 respectively. Nominal gaps from the leads to the LCD PCB are approximately 3.20 and 1.00 respectively, assuming flexible 1.6 diameter leads. Dry-fit the actual plugs and wires with the display installed and check for pinching when closing the face.

Open **Guide.pdf** first. Page 2 is an A4 fit template. Use Actual Size (100%) and check the scale bar. All dimensions are in mm. See the [assembled hub](../README.md) and [wiring](../docs/wiring.pdf). Board sizes and header positions vary, so check your parts against the template before printing the full set.

## Files

- **Hub-220.3mf** contains ten printable objects arranged for a 220 × 220 square plate. Choose your own printer and process in the slicer. Check skirt, brim and exclusion zones. Split into separate jobs if needed.
- **print/** contains the same geometry as individual STLs. Print one each of face, hood and base, three identical bridges and four identical tabs. Use millimetres at 100%. Print the face and hood with their exterior surfaces on the bed. The supplied orientation does this.
- **checks/** holds optional samples. Try these before the full build. Use your final filament, nozzle, layer height and hole compensation.
- **assembled.glb** and **exploded.glb** are for viewing. They include simplified, estimated electronics and an example pen. Only the first section of the sensor wires is shown. Pads, internal hardware, solder joints and many electronic details are omitted. The preview images illustrate one colour scheme.
- **source/** contains Sculta-Pipe source in print orientation, generated from build.py. See below to change dimensions.

## Fit checks

1. Place the board stack with the connector pointing left over the base template. Only the two holes next to the USB socket are used. Try the two USB coupons together. Set the U-shaped wall cutout with its open edge down on the top of the base coupon, matching the outer edge and both ends. Test the actual plug while supporting the loose end of the ESP32. The case allows a 22 wide notch from 5 to 20.5 above the desk with radiused upper corners. A 16 × 9 plug centred 15 above the desk was checked digitally. The board underside is at 12. Keep protruding pins and solder clear of both pads. The posts have 2.5 × 6.5 slots on 24 centres, accommodating about 20 to 28 hole spacing with nominal centring. The distance from hole line to the inside of the left wall is 3.4.
2. The measured perfboard is 60 × 40, underside at height 24.2 and front edge 28 behind the face. The model allows the pictured stacked arrangement. Check your solder and wire bundle in place. The lower TFT header mockup reaches 25.2 behind the face, so there is only 2.8 to the front of that estimated board. Route wires up or back through the cavity. Keep the corners clear for the long hood rails. Check the two M2 screws remain accessible before closing.
3. Use sensor_fit and the actual bridges. Centre the cans in the collars. The DHT11 blue part is vertical with the pins down. Fill the gap under the DHT PCB margins with thin insulating pads, nominally 3.4 on the clear left and right edges, so the grille stays open. Nominal gaps behind the bare sonar and DHT boards are only 0.4 and 0.3 respectively. Test the bridges without the old thick pads. Check for protruding solder or components under the bridges. If a bridge rocks, shim both pillar tops equally with thin insulating washers until the bridge is clear. Do not force the bridge down. Add thin soft pads only where needed on bare PCB. The screws act on the retaining bars, bypassing the tiny PCB holes. Do not block the acoustic faces, grille or roof vents.
4. The 44 × 21 gauge tests the pen, LED and screw pilot holes. From largest to smallest the diameters are 13.2, 5.35, 2.50 and 2.05. Use only the first few threads on this thin sample. The 63 deep socket suits one slim pen or stylus with a barrel up to about 12. A pen is not included. The LED is assumed to be a 5 mm flanged part. Insulate its leads.
5. See LCD correction above. Check the actual board against page 2 of Guide.pdf at 100% print size.

Do a dry assembly with power disconnected. Check screw lengths against the actual plastic and PCB thickness. A typical M2 × 14 with 0.8 to 1.0 washer stack under the head reaches the recessed nut without touching the desk on the nominal 1.6 PCB. Use shorter screws if needed. Check that neither button is held down and no metal contacts the pads. After assembly, compare temperature against room air to check for bias from the ESP32.

## Reference dimensions

- The LCD mounting geometry uses your physical measurements. The nominal 48.96 × 36.72 active area from the [LCDWiki manual](https://www.lcdwiki.com/res/MAR2406/2.4inch-TFT-UserManual-CN.pdf) is used only to illustrate lit pixels.
- [HC-SR04 drawing, page 7](https://manuals.plus/m/869e9bf746fb8eab7404ca05a88183d0b6a7583ba5418c661a43da018929a7af.pdf#page=7) gives 45.2 × 20.4 and 26 centres. Your Ø16 cans have 1 radial clearance in Ø18 holes when centred. Projection is estimated at 12.
- [Aosong DHT11 drawing, page 2](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/854/DHT11_ProdManual.pdf#page=2) gives 15.5 × 12 × 5.5 for the sensing body. The 22 × 17 carrier is an estimate from the photos.
- [DOIT DevKit V1 sample](https://www.theengineeringprojects.com/uc-board/esp32-devkit-v1/reference-tables) measures 51.8 × 28.2. The exact board revision, mounting hole offsets and soldered assembly dimensions are unconfirmed.

## Rebuild

With Node 18+ and Python 3.12, run these commands in this directory. The first script regenerates the Sculta sources, printable parts and samples. The last two check the nominal assembly and plate. Parameters near the top of build.py control key fits. Edit those before regenerating. Keep the diameter of the pen bore below the outside diameter with enough wall for your nozzle. Changing overall dimensions or layout requires reviewing the other coordinates and the reference electronics. The PDF and PNGs describe this revision and are static.

```sh
python3 -m venv .venv
.venv/bin/python -m pip install numpy trimesh manifold3d scipy lxml
.venv/bin/python build.py
.venv/bin/python assembly.py
.venv/bin/python plate.py
.venv/bin/python plate.py face
.venv/bin/python plate.py lcd_fit
```

To build a single part directly, run `npx -y sculta-3d@0.4.7 eval --strict --out face.stl source/face.sculta`. Sculta checks watertightness. The Python checks also verify each STL is one closed solid, test interference against the printed parts, plug path and pilot axes, and re-open the packed plate. These checks cover nominal geometry only.
