# Pond Oxygen Sensor

A small solar box that you can print and build yourself. It measures **the oxygen in a fish or shrimp pond** with a bought optical probe, and the water's temperature, and warns when the oxygen gets low. It sends by LoRa to a [receiver](https://github.com/boodskap/lora-receiver) or to a LoRaWAN gateway, and the receiver can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).

**Who it is for:** fish and shrimp farms, hatcheries, fish markets with holding ponds, farms with reservoirs, parks and lakes, and wastewater ponds that need air.

> [!WARNING]
> **What it must not be used for**
> - **The only guard over your stock.** Reports take minutes and can get lost, and a probe can drift without noticing it. Keep your rounds before dawn, a handheld meter, and an aerator that you can start by hand.
> - **Protecting people.** It says nothing about the air in a tank, a well or a pit. Never enter one because of its readings.
> - **Drinking water checks, laboratory or legal measurements.**
> - **Explosive areas,** such as covered sewage tanks and biogas plants.

## What it does

- **Tells the oxygen in mg/litre and in percent,** corrected for temperature, for salt in the water and for the height of the place above the sea.
- **Warns when the oxygen is low.** It looks every half hour, and every 15 minutes when the oxygen is near your limit or falling towards it.
- **Does not let a failing probe look like good water.** With no answer, damaged numbers or numbers that contradict each other, it reports a fault and sends no value. See [When the probe fails](#when-the-probe-fails).
- **Runs on sunlight.** A small panel on top charges a 500 mAh battery inside.
- **Two ways to send.** The [LoRa Receiver](https://github.com/boodskap/lora-receiver) or a LoRaWAN gateway. You can switch later without opening the case.

```mermaid
flowchart LR
  P[Oxygen probe in the pond] -- 5 m cable --> A[Solar case on a pole]
  A -- LoRa --> R[Receiver]
  A -. or LoRaWAN .-> G[Gateway and network server]
  R --> D[Display and web page]
  R -- Wi-Fi --> B[Boodskap]
  G --> B
```

## Contents

[How it fits together](#how-it-fits-together) · [How it works](#how-it-works) · [Choosing the probe](#choosing-the-probe) · [Parts and cost](#parts-and-cost) · [Printing](#printing) · [Wiring](#wiring) · [Circuit board](#circuit-board) · [Loading the firmware](#loading-the-firmware) · [Assembly](#assembly) · [Setting it up](#setting-it-up) · [Calibrating the probe](#calibrating-the-probe) · [Fitting it](#fitting-it) · [Care](#care) · [LoRaWAN](#using-a-lorawan-gateway) · [Battery](#battery-life) · [Limits](#limits-and-cautions) · [Packaging](#packaging) · [To make this a product](#to-make-this-a-product)

## How it fits together

![Cutaway of the sensor on a pole in a pond: the solar case above the water, and the probe in its printed guard hanging on a cord below the surface](docs/images/cutaway.png)

![Exploded view of the pond oxygen sensor with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model, with the pole and the cable shown short. The case has to be well above the highest water. They show the [circuit board](#circuit-board); a hand-wired unit has the two radio boards stacked and loose parts instead. Small details on the bought parts are simplified, and your probe may look different.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

## How it works

Water plants make oxygen in daylight, and everything in the pond uses it up at night. So the oxygen is lowest around dawn, and that is when fish die. Warm and salty water also holds less of it: 14.6 mg/litre at 0 °C, but only 7.5 at 30 °C in fresh water.

The probe shines light on a film that glows, and oxygen makes the glow weaker. It uses up no oxygen, so the water need not move. It works out mg/litre and percent itself, and tells them over two wires (RS485).

Every look goes like this:

1. The program switches on a step-up board that makes 15 V for the probe, and waits at least 20 seconds.
2. It gives the probe the salt content and the air pressure from your settings, if they have changed.
3. It asks every 2 seconds, until the answers of the last 10 seconds agree. If they still wander after 90 seconds, the look has failed.
4. It checks that the numbers can be true, and switches the probe off.
5. A low or failed look is repeated after 2 minutes. **Two low looks in a row give the warning.** It ends after two looks at least 0.5 mg/litre above the limit.

### When the probe fails

| What happens | What you get |
|---|---|
| The cable is cut, the probe is dead, or answers arrive damaged | No value at once, and `sensor_fault` after two looks |
| Percent, mg/litre and temperature do not fit together. The program works out itself how much oxygen water can hold, and compares | The same |
| The reading never holds still | The same |
| The probe sends only zeros | A low oxygen warning, because that could also be true |
| The probe hangs in the air, or is stuck | It shows a steady 100 %, or another steady number. Pond water changes every day, so after 24 hours with less than 3 points of change you get `sensor_fault` and no value. **For up to a day it can look like good water** |
| Slime or mud on the film | Usually readings that are too low and slow, so an early warning |
| **The film ages, or the calibration has drifted** | **Nothing. The sensor cannot notice this.** Only a check with a second meter can: see [Care](#care) |

A fault never ends a warning. If the receiver hears nothing at all, it tells you that too.

A tank with an aerator that runs day and night can really be this steady. There, set `FLAT_PERCENT_10` in [`config.h`](firmware/pond_oxygen/config.h) to 0, and make sure in another way that the probe stays in the water.

## Choosing the probe

The part that costs the most is the probe, and we compared two kinds:

| | Optical probe (chosen) | Membrane probe, such as DFRobot SEN0237 |
|---|---|---|
| Upkeep | Wipe it every 30 days, check it every 3 months, new film after about a year, by the manual | New membrane cap every 1 to 2 months in muddy water, or 4 to 5 in clean water, and new electrolyte |
| Works in still water | Yes | It uses up oxygen itself, so the water has to move past it |
| After it is switched on | We wait 20 seconds or more | Usually needs longer |
| Output | Digital, with its own temperature sensor | A small voltage, and a separate thermometer |
| Price seen, December 2026 | About ₹15,700 to ₹22,500 | About ₹26,600 at one Indian shop, plus caps |

We found the membrane probe marked as discontinued at one shop. So here the optical one is better and cheaper.

| Probe | Water | Price seen, December 2026 |
|---|---|---|
| Renke **RS-LDO-N01-2-20**, one piece with a 5 m cable, 0 to 20 mg/litre ([Robu](https://robu.in/)) | See its sheet | About ₹15,700, few left |
| DFRobot **SEN0680** ([Evelta](https://evelta.com/)) | Fresh | ₹22,467 |
| DFRobot **SEN0681** | Sea water | No Indian price found |

By what the makers publish, these use the same numbers for the same readings. **We read the manual of a sister model with a separate transmitter, and only shop pages for the others. Compare your probe's sheet** with this list before you buy, and ask the seller if in doubt:

- supply of 10 to 30 V DC that includes 15 V, and about 0.2 W
- RS485, Modbus RTU, address 1, 4800 baud, 8 data bits, no parity, 1 stop bit
- registers 0x0000 saturation, 0x0002 mg/litre, 0x0004 temperature, each a 32-bit floating point number with the high half first
- 0x1010 calibration, 0x1020 salt, 0x1022 air pressure
- a round body of about 30 mm for our printed guard, and a cable of 4 to 8 mm for the gland

Other oxygen probes with RS485 speak differently. They need changes in [`oxygen_probe.h`](firmware/pond_oxygen/oxygen_probe.h).

## Parts and cost

Without the probe it costs about **₹2,750**. Prices are before delivery, seen in December 2026, so check them before you order. Those marked "est." are our estimates. The [receiver](https://github.com/boodskap/lora-receiver#parts-and-cost) costs about ₹3,100 and serves many sensors.

| Part | Qty | About ₹ |
|---|---|---|
| **Electronics** | | **2,150** |
| Seeed XIAO nRF52840 with Wio-SX1262 kit, antenna included ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1 | 1,519 |
| LiPo cell 503035, 3.7 V 500 mAh, with protection board (price of a similar cell) | 1 | 299 |
| JST plug and socket with wires, 2-pin ([Probots](https://probots.co.in/jst-sm-2-pin-connector-pair-15cm-wire.html)) | 1 | 39 |
| Solar panel, 5 V 60 mA, 68 × 37 mm ([iFuture](https://ifuturetech.org/product/0-3w-5v-60ma-solar-panel-with-wire/)) | 1 | 75 |
| KSD9700 heat switch, 40 °C, normally closed ([iFuture](https://ifuturetech.org/product/ksd9700-250v-5a-plastic-thermostatic-temperature-switch-nc-40-c/)) | 1 | 25 |
| 1N5819 Schottky diode ([Quartz Components](https://quartzcomponents.com/products/1n5819-shottky-barrier-diode)) | 1 | 3 |
| 1N4733A zener diode, 5.1 V 1 W ([pack of 5](https://www.electroncomponents.com/5V1-Zener-Diode-1W-IN4733)) | 1 | 15 |
| MT3608 step-up board, adjustable ([Robocraze](https://robocraze.com/products/mt3608-dc-dc-boost-module-2v-24v)) | 1 | 35 |
| SS8550 transistor, the 25 V 1.5 A kind ([Quartz Components](https://quartzcomponents.com/collections/newest-products/products/ss8550-pnp-transistor-1-5a)) | 1 | 3 |
| BC547 and 2N3906 transistors | 1 each | 4 (est.) |
| TTL to RS485 board **for 3.3 V** that changes its direction by itself | 1 | 60 (est.) |
| Resettable fuse, 50 mA, 60 V, such as RXEF005 | 1 | 30 (est.) |
| P6KE18A surge diode, one-way | 1 | 5 |
| Resistors 470 Ω, 3.3 kΩ, 10 kΩ (2), 100 kΩ | | 10 (est.) |
| Screw terminal, 4 ways, 3.5 mm apart, such as Phoenix PT 1,5/4-3,5-H (1984633). We saw no Indian price | 1 | 25 (est.) |
| **Fixing** | | **100** |
| PG9 nylon cable gland with its nut, for 4 to 8 mm ([Flyrobo](https://www.flyrobo.in/pg9-waterproof-ip68-nylon-plastic-cable-gland-connector)) | 1 | 14 |
| Outdoor cable ties: two up to 7.5 mm wide for the pole, two up to 5 mm wide for the guard, some for the cable | | 46 (est.) |
| Polyester or polypropylene cord, 3 to 5 mm thick | 10 m | 40 (est.) |
| **Printing and assembly** | | **500 (est.)** |
| ASA filament, about 160 g, and PETG, about 80 g; small screws as below; neutral-cure silicone, foam tape and soft foam that do not conduct, insulating tape, thin wire, heat-shrink | | 500 |
| **The probe** | 1 | **15,700 to 22,500** |

You also need an upright pole of 15 to 34 mm that stands firmly in the pond or on its edge, and a **handheld oxygen meter**, bought or borrowed, for the checks.

**Screws**, all stainless steel:

| Screw | Qty | For |
|---|---|---|
| **M2.5 × 14 mm** pan head | 3 | Tray to base. Do not use 10 mm here: they barely grip, and the boards could shift onto the battery |
| M2.5 × 10 mm pan head | 4 | Hood |
| M2.5 × 12 mm countersunk, with plain nuts | 4 | Sunshade to hood |
| M2.5 × 14 mm pan head | 4 | Shelf to base, from below. Longer ones can come through beside the battery |

## Printing

The STL files in [`hardware/stl`](hardware/stl) are already turned the right way up, and by our check none needs supports. [`printed_plate_1_asa.3mf`](hardware/printed_plate_1_asa.3mf) and [`printed_plate_2_petg.3mf`](hardware/printed_plate_2_petg.3mf) hold everything, with the settings below. [The STEP file](hardware/pond_oxygen_sensor.step) is there for changes in CAD, and [`hardware/source`](hardware/source) has the design in text form.

| File | Copies | Walls, infill | |
|---|---|---|---|
| `probe_guard` | 1 | **5, 60%**, PETG | Holds the probe and keeps its film off mud and stones. For a probe of 30 mm: **measure yours first**, and change `probe_d` in `guard.part.txt` if it differs |
| `shelf_mount` | 1 | **6, 50%** | Carries the case and holds the cable's gland. For an upright pole of 15 to 34 mm, or a wall. Prints upside down. The same as the loop reader's |
| `base`, `sunshade` | 1 each | 4, 30% | The solar case, shared with other sensors. This base has an 8.5 mm cable hole, so do not take one from another sensor |
| `hood` | 1 | 4, 20% | |
| `tray` | 1 | 3, 40% | |
| `spacer_print_4` | 4 | solid | |
| `wire_sleeve` | 1 | solid | |

Use a 0.4 mm nozzle and 0.2 mm layers. Print the case in ASA, which stands the sun. Do not print the shelf or the guard with fewer walls or less infill, and do not use one whose layers come apart.

## Wiring

There are two ways to build it: wire it by hand as shown here, or use the [circuit board](#circuit-board). The diagram is also in [a PDF](docs/wiring_diagram.pdf) for printing.

![Wiring diagram with every part named](docs/images/wiring.png)

### First cut the D0 pin

Do this **before you join the XIAO and the radio board**. By Seeed's board files, the radio board has a 10 kΩ resistor from D0 to 3V3 and a button from D0 to GND. They would disturb the probe's answers.

1. Hold the XIAO with its USB socket at the top. D0 is the first pin on the left. Cut that one pin flush with its black strip, so that it cannot enter the radio board. If the strip is not soldered yet, pull that pin out of it instead.
2. Solder the battery socket's lead to the BAT pads under the XIAO, because the radio board will cover them. Solder a wire to D0 on the XIAO itself.
3. Join the two boards. With no battery, no USB and nothing else on the D0 wire, measure between D0 and 3V3. **The meter must not show about 10 kΩ.** If it does, the pin still touches.

If the pin is not cut, the answers may still arrive, because the converter drives D0 harder than that resistor, but a press on the radio board's button could then short its output. So cut it.

### Connections

| From | To |
|---|---|
| Panel + | Heat switch, first leg |
| Heat switch, second leg | 1N5819, plain end |
| Heat switch, second leg | 1N4733A zener, striped end |
| 1N5819, striped end | XIAO 5V |
| 1N4733A zener, plain end | GND |
| Panel − | GND |
| Battery +, through the plug | XIAO BAT+ pad, and SS8550 emitter (E) |
| Battery −, through the plug | XIAO BAT− pad |
| 10 kΩ | Between SS8550 base (B) and emitter |
| SS8550 base | 470 Ω, then BC547 collector (C) |
| SS8550 collector (C) | Step-up board VIN+ |
| D6 | 10 kΩ, then BC547 base (B) |
| 100 kΩ | Between BC547 base and GND |
| BC547 emitter (E) | GND |
| Step-up board VIN− and VOUT− | GND |
| Step-up board VOUT+ | Resettable fuse, then terminal **15V** |
| P6KE18A, striped end | Terminal **15V**, after the fuse |
| P6KE18A, plain end | GND |
| XIAO 3V3 | 2N3906 emitter |
| BC547 collector | 3.3 kΩ, then 2N3906 base |
| 2N3906 collector | RS485 board VCC |
| D7 | RS485 board, the input that takes data to send (often RX or DI) |
| Wire on D0 | RS485 board, the output with received data (often TX or RO) |
| RS485 board GND | GND |
| RS485 board A and B | Terminals **A** and **B** |
| Terminal **G** | GND |

The probe's wires, by the manual we read: **brown to 15V, black to G, yellow or green to A, blue to B.** Go by your probe's own sheet.

> [!CAUTION]
> **Take the switched supply from the battery's + and never from 3V3.** And **never let the 15 V touch A, B, D0, D7, 3V3 or the battery**: it can destroy the XIAO and set a lithium cell on fire. Cover every joint with heat-shrink. Transistor legs differ between makers, so go by your parts' own sheets.

**Take the probe out of the pond before you plug in USB.** The unit floats: it has its own battery in a plastic case and is joined to nothing else. A computer joins our ground to the mains earth, and through the probe perhaps to the water.

The radio board uses D1 to D5 and D8 to D10, so leave those free.

## Circuit board

The pictures of the board are [further up, beside the other pictures of the product](#how-it-fits-together).

The board replaces the wiring above. The radio boards are the same bought ones, and the program does not change. The pictures of the radio boards are simplified.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it. This is version 0.1.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/pond_oxygen_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

**What is different from the hand wiring**

- The step-up converter is on the board, and two resistors set it to 15 V. There is no screw to turn.
- The RS485 chip (SP3485) is on the board. D7 sends and turns it round, and D0 receives.
- The D0 pin does not have to be cut, because D0 is not joined to the LoRa board here.
- A transistor (AO3401A) is meant to keep a reversed battery away from the XIAO. Still check the polarity with a meter.
- Surge diodes on the 15 V (SMAJ16A) and on A and B (SM712) are meant for static and distant lightning, not for a direct or near strike.
- The battery, panel and heat switch have plugs of their own size or number of pins.

**Files**, all in [`hardware/pcb`](hardware/pcb):

| File | For |
|---|---|
| `pond_oxygen.kicad_pro`, `.kicad_sch`, `.kicad_pcb` | Editing in KiCad 9 |
| [`fabrication/pond_oxygen_gerbers.zip`](hardware/pcb/fabrication/pond_oxygen_gerbers.zip) | The board maker |
| [`pond_oxygen_parts_list.csv`](hardware/pcb/fabrication/pond_oxygen_parts_list.csv), [`pond_oxygen_placement.csv`](hardware/pcb/fabrication/pond_oxygen_placement.csv) | Assembly. Whoever orders fills in the shop's part numbers and looks at each part's direction in the maker's preview |
| [`pond_oxygen_schematic.pdf`](hardware/pcb/fabrication/pond_oxygen_schematic.pdf), [`pond_oxygen_assembly_drawing.pdf`](hardware/pcb/fabrication/pond_oxygen_assembly_drawing.pdf) | Reviewing and building |
| `pond_oxygen.step` | The board in 3D |
| `board.py`, `fit.json` | How the board was made and checked against the case |

**To order:** 2 layers, 1.6 mm thick, lead-free finish. The maker can fit the small parts. The plugs and the two radio boards are soldered by hand.

**Plugs:**

| Plug | Type | For |
|---|---|---|
| J1 BATTERY | JST PH, 2 pins | The battery. Its + and − are printed beside it |
| J2 SOLAR | JST XH, 2 pins | The panel |
| J3 HEAT SW | JST XH, 3 pins | The heat switch, on the two outer pins |
| J4 PROBE | Screw terminal, 4 ways | From left to right as printed: **G, B, A, 15V** |

**Putting it together**

1. Solder the small parts, or have the board maker do it, then the four sockets.
2. **Measure the 15 V before the radio boards go on.** Feed the battery socket from a bench supply at 3.7 V, limited to 0.3 A, plus to +. Join the hole of the XIAO's D6 pin to the supply's + for a moment. Between J4's **15V** and **G** there should be 14.4 to 15.6 V. Take the wire away, and it should fall towards 0 V. If it does not, stop and look for the fault. Then take the supply off.
3. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on with the wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them to 2 mm or less.
4. Solder two 1 × 7 pin rows for the LoRa board, and plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
5. Check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
6. Power it by USB first, without the battery, and load the program. Then unplug the USB, check the battery's polarity with a meter, and plug the battery in.

**In the case:** use no screws for the board, because the battery is right below. The tray's cable tie slots cannot hold it either: use tape and a foam pad.

1. **Cut every pin under the board to 2 mm or less, and the four of the screw terminal too.** Uncut, its pins reach 2.9 mm and press on the tray. Put insulating tape over the heads of the tray's three steel screws. Two of them lie right under the board, and a long pin that touches one could cause a short.
2. Lay the board on the tray on 2.5 mm thick foam tape that does not conduct. The wires come up through the opening in the corner that the board leaves free.
3. Stick a pad of soft foam that does not conduct, about 10 × 12 mm and 7 mm thick, on the flat top of the LoRa board. It goes between the two rows of pin tips, at the end away from the button. In our 3D model the gap from there to the hood's roof is 5.7 mm. Measure yours, and take foam that is 1 to 1.5 mm thicker than your gap.
4. Close the hood. It should touch the pad lightly and so keep the board down. If you have to press the hood to close it, the pad is too thick.

In [Assembly](#assembly), leave out steps 1 to 3.

**Not confirmed from a maker's drawing:** the height of the LoRa board's sockets (we took 8.5 mm), the thickness of both radio boards (1.2 mm), the pins of the fuse (5.1 mm apart), the size of the screw terminal if yours is another make, and the order of the SS8550's legs (1 B, 2 E, 3 C). Compare them with your parts before you order.

## Loading the firmware

**Take the probe out of the water, or off the terminal, first.** The program loads from the Arduino IDE over USB-C. **On a hand-wired unit, cut the [D0 pin](#first-cut-the-d0-pin) before you join the boards. Always fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/pond_oxygen`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly. Do that too when the solar panel is plugged in: to save power the sensor turns its USB part off in the sun, and looks for a computer only every ten minutes. Or unplug the panel first.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

A green light on the XIAO blinks once when it starts. Five red blinks mean that the radio was not found.

## Assembly

On a hand-wired unit, first [cut the D0 pin](#first-cut-the-d0-pin). Load the firmware. **Do all of this on a dry table.** Finish all soldering before the battery goes into the case. If the battery's plug is the wrong way round for yours, change it **one wire at a time**, so that the two bare ends can never touch.

**The step-up board (hand wiring only)**

1. Solder the transistors, resistors, fuse and diodes, and cover each joint with heat-shrink. **Do not join any of it to the XIAO, the RS485 board, the probe or the battery's wires yet.**
2. **Set it to 15 V. It is not sold set to that.** Feed the switched side from a bench supply at 3.7 V, limited to 0.3 A: + to the SS8550's emitter, − to GND. Touch the loose end of the 10 kΩ resistor for D6 to the supply's +. Measure between VOUT+ and VOUT−, and turn the small screw until it shows **15.0 V**. It can take many turns. When you take the resistor away, the output should fall towards 0 V.
3. Put a drop of nail varnish on the screw. Then join the circuit to the XIAO, the RS485 board and the battery socket's wires, and the resistor to D6.

**The cable, shelf and case**

4. Put the gland through the shelf from below, with its nut in the pocket on top, and tighten it. Screw the shelf to the base from below with four **M2.5 × 14 mm** screws, snug and no further.
5. Take the outer jacket off the last 120 mm of the probe's cable. Push it up through the gland until the jacket ends just above the nut, and lead **only the thin wires** through the base and up through the tray's corner opening. Tighten the gland's cap, and pull on the cable by hand: it must not slip. Do not shorten the cable: roll up what is left over.
6. Tape the battery to the base with the heat switch touching it. Screw the tray over them with **three M2.5 × 14 mm** screws. No wire may be pinched, or lie across the battery.
7. Join the probe's wires to the terminal by the names **15V, A, B, G**. Put a ferrule on each wire, or twist it tight, so that no loose strand can touch the next one. **Check twice: 15 V on A or B can destroy the probe and the XIAO.**
8. Lay the circuit board on the tray [as described above](#circuit-board). For a hand-wired unit, lay the radio stack and the other boards side by side on 2.5 mm foam tape that does not conduct, and stick a pad of soft foam on each, 1 to 1.5 mm thicker than the gap to the hood's roof and clear of the sunshade's nuts. Do not put cable ties round the tray. We drew only the circuit board in the case, so try first whether your loose boards fit.
9. Stick the LoRa antenna flat inside the hood's long wall.
10. Screw the sunshade to the hood through the four spacers with the M2.5 × 12 mm screws and nuts. Bond in the panel, and seal its edge, the wire sleeve, the screws and the cable's hole in the base with neutral-cure silicone. Let it dry for a day. Keep silicone away from the probe.
11. Check the battery's + and − with a meter, plug it in, and close the hood with four M2.5 × 10 mm screws.

**The guard**

12. Take the probe's rubber cap off. Push the probe into the guard from above until its film is **25 mm above the guard's bottom ring**. Never touch the film.
13. Put two cable ties into the two grooves and tighten them, until the probe does not move when you pull it by hand. They pull on the plastic sleeve, not on the probe's film end.
14. Tie the cord through **both** lugs with knots that cannot slip, so that the guard hangs upright. **The cord carries the weight, never the probe's cable.** Tie the cable to the cord every half metre, with some slack.
15. [Set it up](#setting-it-up) and [calibrate it](#calibrating-the-probe) now, before it goes into the pond.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) with its **current firmware**: versions from before 26 December 2026 do not know this product. The sensor gets its own card on the receiver's web page.
2. Open the card's settings, give it a name, and set these:

| Setting | At first | What it does |
|---|---|---|
| `low_water_oxygen` | 40 | Warn below this, in **tenths** of a mg/litre: 40 is 4.0 mg/litre |
| `salinity_ppt` | 0 | Salt in the water, in grams per litre, 0 to 45. Fresh water is 0, sea water about 35. In a shrimp pond, measure it and set it again when it changes |
| `height_m` | 0 | Height of the pond above the sea in metres. At 900 m water holds a tenth less oxygen |
| `calibrate` | 0 | See [Calibrating the probe](#calibrating-the-probe) |
| `period_s` | 1800 | Seconds between reports. Warnings come sooner |

**Which limit?** Ask your fisheries officer or feed supplier, because it depends on the animals and how many there are. As a start: many farmers switch on aerators between 2 and 4 mg/litre. The fisheries department of New South Wales names stress for fish below 3, and the Global Aquaculture Alliance for shrimp below 3 to 4. Leave yourself time to act.

It reports:

| Name | Meaning |
|---|---|
| `dissolved_oxygen_mg_l` | Oxygen in mg/litre |
| `oxygen_saturation_percent` | The same as a share of what the water can hold. Above 100 % is normal in green water in the afternoon |
| `temperature_c` | Of the water, at the probe |
| `alarm` | The oxygen is below your limit |
| `sensor_fault` | The probe cannot be trusted, did not take a setting, or a calibration was refused. See [When the probe fails](#when-the-probe-fails) |
| `battery_mv`, `charging`, `battery_low` | Its battery |

### Settings over USB

**First take the probe out of the water.** Then connect the sensor by USB and open the Arduino IDE's Serial Monitor at any speed, with line ending "New Line". Type `help` for the commands and `show` for the settings, for example `set low_water_oxygen 35`. Close the Serial Monitor and the sensor starts again with them. After 15 minutes it starts again by itself. Settings that were answered with OK are kept. **`calibrate` works only by radio**, because the sensor ignores it after a restart.

## Calibrating the probe

Do it before the first use, every 3 months, and after a new film. The probe keeps the result itself. A probe that has been dry for long first stands in clean water for 48 hours, as its manual asks.

**The 100 % point**

1. Set `salinity_ppt` and `height_m` first, with 0 for the salt if you use fresh water here.
2. Fill a bucket with clean water in the shade, and blow air through it with an aquarium pump and stone for an hour. Switch the pump off and wait 30 minutes. Hang the probe in it, with no bubbles on the film, for at least 10 minutes.
3. Set `calibrate` to **10000**. The sensor takes this with its next report, up to 30 minutes later, waits a minute with the probe on, checks that it holds still between 70 and 130 %, and only then tells the probe.
4. The next report should show 97 to 103 % and no fault. If it reports `sensor_fault`, nothing sensible came out: clean the film, wait longer, and try again.
5. **Set `calibrate` back to 0.** Otherwise the next calibration of the same kind would not start.

**The zero point** (once a year, or when low readings look wrong)

1. Dissolve 5 g of **sodium sulfite** in 95 g of water. Wear gloves and glasses, do not breathe the dust, keep it away from acids and children, and stay away from it if sulfites give you asthma. Never mix it in or beside the pond.
2. Put the probe in for an hour. Set `calibrate` to **1**. The sensor accepts it only below 15 %, and the result has to be below 2 %. Set it back to 0.
3. Rinse the probe very well with clean water, then do the 100 % point again. **Do not pour the solution into a pond, because it takes the oxygen out of the water.** Pour it down a drain with plenty of water, if your local rules allow it.

A calibration that fails after the probe has taken it can leave the probe worse than before. So do not put it into the pond until a report shows sensible numbers.

## Fitting it

> [!CAUTION]
> **Water and mud drown people.** Work with two people, by daylight, not in a thunderstorm, and wear a life jacket where the water is deep or the bank is steep. **Switch off and unplug aerators, pumps and electric lights in the pond before you touch the water**: a faulty one can kill. Let an electrician fit earth leakage protection (30 mA) to them if there is none.

1. Choose a place that stands for the pond: away from the aerator's stream and the water inlet, where the sun reaches the panel. In a large pond, the deep end is usually the first to run out of oxygen.
2. Set the pole firmly, so that it does not tip when somebody leans on it. Strap the shelf to it with two outdoor cable ties, **with the case at least half a metre above the highest water and waves**, and where cattle cannot reach it.
3. Hang the guard on its cord from the pole, below the shelf, with a knot that you can open from the bank. The film should be **about 30 cm above the mud, and at least 20 cm below the lowest water**. Fish near the bottom suffer first, so rather deep than shallow. In a shallow pond, stay at least 10 cm above the mud.
4. Shake the guard under water, so that no bubble stays on the film. In a current, tie a stone or a stainless weight of up to 1 kg to the bottom ring through its windows, clear of the film.
5. Let the cable hang in a loop below the gland, so that rain drips off. Tie up what is left over. It must not lie where nets, boats, crabs or rats get at it.
6. Wait an hour, and compare the next report with the handheld meter at the same depth. They should agree within about 1 mg/litre. If not, clean the film, check the salt setting, and calibrate.

**On a float instead:** screw or strap the shelf to a short upright pole on a bought float or raft that is made to carry it, and tie the cord to the float. Anchor it on two sides. The case sheds rain but is **not sealed: it must never go under water or tip over**. We have not designed or tested a float.

**Do not pull hard on a guard that is stuck in mud or a net.** Free it first.

## Care

**The sensor cannot notice an aged film or a drifted calibration, so these checks matter more than anything else here.**

| When | What |
|---|---|
| Every week in muddy or green water, at least every 30 days | Pull the probe up by its **cord**. Rinse it, and wipe the film gently with a soft wet cloth. No brush, no alcohol, no solvent. Look for snails and slime in the guard |
| Every month | Compare it with a handheld meter in the pond, best at dawn |
| Every 3 months | Calibrate the 100 % point. Look at the cord, the lugs, the ties, the shelf and the cable |
| About once a year | New film, by the maker's sheet, then calibrate both points |
| Before the probe is stored | Clean it and put its rubber cap on, as its manual asks. If it dries out for long, soak it for 48 hours before you use it again |

A pull-up shows as a dip or a steady 100 % for a while, and can give a short warning.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The home receiver is not a LoRaWAN gateway. The firmware is set to India's IN865 band. For another country, change `LORAWAN_REGION` in `config.h`, and check that your antenna and the home receiver's frequency are allowed there.

1. Connect the sensor by USB as [above](#settings-over-usb) and type `show` to see its DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks. It gives the same names as the table above.
3. To pass readings on to Boodskap, follow the LoRaWAN steps in your Boodskap Space.

A sensor that has its keys can also be moved from the receiver's web page. If it cannot join in six tries, it comes back to the receiver by itself.

Settings can be changed with a downlink on port 1. The sensor takes it after its next reading.

| JSON, with the formatter | Bytes | What it does |
|---|---|---|
| `{"period_minutes": 20}` | `00 01 E0 12` | Minutes between reports, 1 to 720 |
| `{"low_water_oxygen": 35}` | `00 5E 46` | Warn below 3.5 mg/litre |
| `{"salinity_ppt": 15}` | `00 5F 1E` | 15 grams of salt per litre |
| `{"height_m": 900}` | `00 1E 88 0E` | 900 m above the sea |
| `{"calibrate": 10000}` | `00 6E A0 9C 01` | The probe is in 100 % water now |
| `{"calibrate": 0}` | `00 6E 00` | Calibration done |
| `{"link": "receiver"}` | `02` | Go back to the receiver |

The sensor keeps within 30 seconds of sending a day, which is The Things Network's fair use limit. On a slow link it therefore reports less often than you asked.

## Battery life

**These are estimates. Nothing has been measured.** They are for a 500 mAh cell **without any sun**, with a probe that takes 0.2 W, reporting every 30 minutes to the receiver, and assume that the [D0 pin is cut](#first-cut-the-d0-pin).

| Looks | Uses a day, about | Lasts, about |
|---|---|---|
| Every 30 minutes, good water | 25 to 30 mAh | 2 weeks |
| Every 15 minutes, oxygen near the limit | 45 to 55 mAh | 8 to 9 days |
| Every 15 minutes, and the probe needs 60 seconds to settle | 100 mAh | 4 to 5 days |

In direct sun the panel should refill a normal day's use within one to two hours. Under trees or in long monsoon weather it may not keep up, so look at `battery_mv` in the first weeks. LoRaWAN over a long distance uses more.

Below 3.55 V the sensor looks and reports only once an hour, but still sends warnings. Below 3.3 V it no longer asks the probe, **sends nothing and gives no warnings** until the sun has charged it. So look into it when the receiver has not heard from it for a while. To charge by USB, take the probe out of the water and the hood off in a dry place. The heat switch stops charging by the sun above 40 °C, but not charging by USB.

If the program hangs, a watchdog in the chip restarts it within 15 minutes, which also switches the 15 V off.

## Limits and cautions

- **Not the only guard over your stock:** see [the top of this page](#pond-oxygen-sensor).
- **One point of the pond.** Oxygen differs from place to place and from top to bottom.
- **Accuracy.** The manual gives ±3 % of the range, which is about 0.6 mg/litre, and ±0.5 °C. Dirt, salt set wrongly and an old film come on top.
- **Slow.** Two low looks can be up to 32 minutes after the oxygen fell. A sudden crash, such as after a storm or an algae die-off, can be faster than that.
- **Up to 24 hours of false good news** if the probe hangs in the air from the start of a steady spell, for example when the water has sunk. Look at the water level.
- **Not tested with a real probe.** The 20 seconds before we believe a reading are our estimate. If your probe creeps for longer after it is switched on, raise `WARM_UP_MS`. To see that, compare it with the same probe left on for ten minutes.
- **Switching the probe off between looks** is our choice, to save the battery. The manual does not mention it.
- **Hydrogen sulfide, chlorine and some solvents** can disturb or age optical films. Ask the maker before you use it in sewage or treated water.
- **Lightning.** The surge diodes are meant for static and distant lightning only. A pole in open water can be struck. Stay away from it in a thunderstorm.
- **Rain.** The case sheds rain but is not sealed. No test for its rating was made.
- **Salt air** eats screws, plugs and boards. Near the sea, use A4 stainless steel and coat the finished board, but not its plugs and the terminal.
- **Fish safety.** PETG, polyester and cable jackets are common in ponds, but we have not tested our parts with fish or shrimp. Use no metal weight with zinc, lead or copper. Pick up anything that breaks off.
- **Strength is only simulated.** The shelf was calculated in ASA at 60 °C and the guard in PETG at 40 °C, with the settings above. Our goal was an estimated margin of 2. A push or pull of 100 N (about 10 kg) at the top of the case gave 3.2 to 5.7 on a wall and 4.1 to 4.8 strapped to a pole. A sudden tug of 200 N on the cable gave **2.0, just the goal**. The guard with its ring stuck, pulled by the cord with 200 N, gave 2.4, and its lugs with 10 N for 10 years 14. No print was tested. **One with badly bonded layers could break at 60 to 80 % of these loads**, without a margin. Screws, ties, cord, the gland's grip and the case were left out. Do not lean on it or use it as a handle.
- **If the guard or a lug breaks, the probe hangs on its cable.** Its maker warns against pulling on that. So also tie the cable to the pole with a loose loop.
- **Battery.** Do not use a swollen, dented or unprotected cell.
- **Privacy.** Readings to the receiver are signed, so they cannot be forged without your key, but anybody in range can read them.
- **Radio rules.** The link to the receiver uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the pond oxygen sensor and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 360 x 290 x 125 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This design is free to take and improve. What we would do next:

**Test what is untested**

- The program with a real probe of each kind: its answers, its warm-up time, and whether it minds being switched off between looks.
- The readings against a good meter and the Winkler method, from 0 to 15 mg/litre, 15 to 38 °C, in fresh, brackish and sea water.
- A month in a muddy pond: how fast the film fouls, and what the readings do then.
- Every way to fail: cut cable, probe in the air, in mud, in a plastic bag, with a scratched film.
- The 15 V on a low battery, the guard's hold on the probe, the shelf and the guard loaded until they break, and after a year in sun and water.
- Rain, radio range over water, and battery life in the monsoon.

**Improve**

- Wipe the film by itself, with a small motor brush or a puff of air.
- Notice fouling, for example by comparing the daily curve with the days before.
- Switch the aerator on by itself, through a proper starter with its own timer, so that a lost message never leaves it off.
- Measure at two depths.
- Design a float that cannot tip, and a sealed case (IP67) with an M12 plug for the probe.
- Measure the water level, or a second temperature in the air, so that a probe out of the water is noticed at once.
- Make one board with its own certified radio module, in place of the carrier board and the two bought ones. Give every unit its own radio key at the factory.

**Standards and approvals to look at** (a starting point: we have not checked the design against them)

| Subject | Where to look |
|---|---|
| Measuring oxygen in water | ISO 17289 for optical probes, ISO 5813 for the Winkler method, IS 3025 in India |
| Safety of measuring equipment | IEC 61010-1 |
| EMC and surges | IEC 61326-1, IEC 61000-4-5, EN 301 489 |
| Water and dust | IEC 60529 (IP rating) |
| Aquaculture | Rules of the Coastal Aquaculture Authority and MPEDA in India, and the buyer's farm certification |
| Radio | Equipment type approval from the WPC wing in India, EN 300 220 in Europe, FCC Part 15 in the USA, which uses another band |
| Battery | IS 16046 / IEC 62133-2 and India's BIS registration, UN 38.3 for transport |
| Materials and waste | RoHS, India's e-waste and battery waste rules |
| Connected products | ETSI EN 303 645, LoRaWAN certification by the LoRa Alliance |

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/pond_oxygen`](firmware/pond_oxygen) | The program. `pond_oxygen.ino`, `oxygen_probe.h` and `pond_math.h` are about the probe. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model, and the [circuit board](hardware/pcb) |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
