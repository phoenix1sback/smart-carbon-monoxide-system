# MQ-7 Hardware Integration Analysis

**Revision:** 6.2 — Technical Review Update  
**Status:** Experimental design — not construction-ready  
**Controller:** ESP32 DevKit V1  
**Sensor:** Bare 6-pin MQ-series CO sensor

> [!CAUTION]
> **Educational Prototype Only:** This experimental MQ-7 + ESP32 assembly is not certified for life-safety use, including UL 2034 or EN 50291. It must never replace a certified carbon monoxide alarm. Do not expose yourself or others to CO for testing.

---

## 1. Sensor Identification and Verified Specifications

The exact sensor manufacturer and model must be identified before finalizing the heater circuit. Specifications from different MQ-7 variants must not be combined into one assumed specification.

### 1.1 Winsen MQ-7B

| Parameter | Manufacturer specification |
|---|---|
| Sensor element | SnO₂ semiconductor |
| Pin configuration | 6-pin bare sensor |
| Circuit voltage (VC) | 5.0 V ±0.1 V |
| High heater voltage | 5.0 V ±0.1 V |
| High heater duration | 60 s ±1 s |
| Low heater voltage | 1.5 V ±0.1 V |
| Low heater duration | 90 s ±1 s |
| Heater resistance | 29 Ω ±3 Ω at room temperature |
| Load resistance (RL) | Adjustable |
| Preheat time | At least 48 hours |
| Detection range | 10–500 ppm CO |

**Important:** The Winsen MQ-7B uses a 1.5 V low-temperature phase. Do not use the Hanwei 1.4 V setting for this model.

### 1.2 Hanwei MQ-7

The previously documented Hanwei variant is described as having:

| Parameter | Previously identified specification |
|---|---|
| Heater high phase | 5.0 V ±0.1 V for 60 s ±1 s |
| Heater low phase | 1.4 V ±0.1 V for 90 s ±1 s |
| Heater resistance | 33 Ω ±5% at room temperature |
| Preheat time | At least 48 hours |

**Verification requirement:** Confirm these specifications against the original datasheet supplied with the exact Hanwei sensor purchased. Do not assume every sensor sold as MQ-7 has identical construction or specifications.

### 1.3 Heater Current Estimates

For the Winsen MQ-7B, using its nominal room-temperature resistance:

- High phase: 5.0 V / 29 Ω ≈ 172 mA.
- Low phase: 1.5 V / 29 Ω ≈ 52 mA.

For the previously identified 33 Ω Hanwei variant:

- High phase: 5.0 V / 33 Ω ≈ 152 mA.
- Low phase: 1.4 V / 33 Ω ≈ 42 mA.

These are nominal estimates using room-temperature resistance, not guaranteed operating currents.

### 1.4 Four-Pin Module Limitation

Many common four-pin MQ-7 breakout boards use VCC, GND, AO and DO connections and supply the heater continuously from the board's 5 V rail.

Such a board cannot perform the required 5 V / low-voltage heater cycle unless its heater circuit is modified appropriately.

The actual module schematic must be inspected before declaring it unsuitable. Board layouts vary, and some may expose or permit modification of the heater connection.

**Preferred approach:** Use a bare six-pin sensor when implementing the manufacturer's heater cycle.

---

## 2. Heater Driver Design

### 2.1 Required Operating Sequence

The heater must follow the cycle specified for the exact sensor model:

| Phase | Winsen MQ-7B | Previously identified Hanwei variant |
|---|---:|---:|
| High-temperature phase | 5.0 V for 60 s | 5.0 V for 60 s |
| Low-temperature phase | 1.5 V for 90 s | 1.4 V for 90 s |
| Total cycle | 150 s | 150 s |

The measurement should be taken near the end of the low-temperature phase, according to the manufacturer's recommended test procedure.

### 2.2 PWM Option

A 5 V PWM waveform with a duty cycle calculated using:

D = (Vlow / 5.0)²

can theoretically produce the same average resistive power as the corresponding low-voltage DC supply, assuming constant resistance.

For example, for 1.4 V:

D ≈ (1.4 / 5.0)² ≈ 7.84%.

For 1.5 V:

D ≈ (1.5 / 5.0)² ≈ 9%.

**These values are theoretical power comparisons only.** They do not establish equivalent heater temperature, sensor sensitivity or manufacturer-compliant operation.

PWM must remain an experimental option until heater temperature and sensor response are compared against the correct regulated DC baseline.

### 2.3 Regulated Low-Voltage Supply

A dedicated adjustable regulator can be investigated for generating the low-temperature heater supply.

For an LM317-style adjustable regulator:

Vout = Vref × (1 + R2/R1) + Iadj × R2

Using R1 = 100 Ω and R2 = 12 Ω:

Vout ≈ 1.25 × (1 + 12/100) ≈ 1.40 V, before adjustment-current effects.

This example is relevant to the previously identified 1.4 V variant. It is not the correct target for a Winsen MQ-7B, which requires 1.5 V.

For a Winsen MQ-7B, the regulator network must be recalculated for the 1.5 V target.

**Regulator selection requirements:**

- Verify the exact regulator's minimum load current.
- Verify its dropout/headroom requirements.
- Check output tolerance under the actual heater load.
- Check capacitor requirements and stability.
- Measure the voltage directly across the heater under load.
- Confirm that regulator dissipation and temperature remain acceptable.

Do not assume LM317 and AMS1117-ADJ devices have identical electrical characteristics.

### 2.4 MOSFET Switching — Design Not Yet Approved

The earlier proposal uses AO3401 P-channel MOSFETs with 2N3904 NPN gate drivers.

The low-voltage branch has a significant design concern:

- The proposed Q2 source is approximately 1.7 V.
- Its gate is pulled down towards ground by the NPN transistor.
- This provides approximately -1.7 V gate-to-source voltage.
- The AO3401A manufacturer's guaranteed on-resistance specifications include a test condition at VGS = -2.5 V, not -1.7 V.

Consequently, the proposed circuit cannot rely on the AO3401A being fully enhanced at the available gate voltage.

**Required correction before assembly:**

1. Select a P-channel MOSFET whose datasheet guarantees suitable on-resistance at the actual gate-source voltage.
2. Alternatively, redesign the switching topology with a properly driven MOSFET arrangement.
3. Verify gate-source voltage limits.
4. Verify the body-diode direction and prevent unintended current paths between the two heater supplies.
5. Ensure both voltage branches can never energize simultaneously.
6. Verify the heater is OFF during ESP32 boot, reset and firmware failure.

The proposed 1N5819 diode must not be treated as proof that cross-rail back-feeding is prevented. Its direction, voltage drop and interaction with both MOSFET body diodes must be checked against the final schematic.

**Status:** The heater driver is a proposed design, not an electrically validated circuit. Do not purchase components based solely on the previous schematic.

---

## 3. Sensing Divider and ESP32 GPIO34 Protection

### 3.1 Proposed Sensing Divider

The sensing element requires a circuit voltage (VC) and a load resistor (RL).

The proposed arrangement is:

- Sensor A connected to the regulated 5 V sensing supply.
- Sensor B connected to the upper divider resistor.
- Two 4.7 kΩ resistors connected in series between sensor B and GND.
- GPIO34 connected to the midpoint.
- A 100 nF capacitor connected from the ADC input to GND.

The two resistors provide:

RL = 4.7 kΩ + 4.7 kΩ = 9.4 kΩ

The ADC voltage is:

VADC = VRL / 2

The maximum theoretical ADC voltage with a 5 V sensing supply is approximately:

VADC(max) = 5.0 / 2 = 2.5 V

The divider's Thevenin resistance is:

RTH = 4.7 kΩ || 4.7 kΩ = 2.35 kΩ

These calculations assume the exact resistor connections described above.

### 3.2 ESP32 ADC Range

GPIO34 is an ADC1 input on the classic ESP32 and can be used alongside Wi-Fi.

The Arduino-ESP32 documentation gives an approximate measurable input range of 150 mV to 3100 mV at 11 dB attenuation for the classic ESP32.

The proposed 2.5 V maximum is within that documented range.

However:

- ADC readings are not perfectly linear.
- ADC calibration and attenuation settings matter.
- The exact ESP32 chip and development board must be identified.
- The ADC reading must be compared against a multimeter measurement.
- The input must remain within the ESP32 electrical input limits.

The 2.5 V divider output should not be described as a guaranteed precision measurement.

### 3.3 Input Protection

The `BAT54S` is a **dual-series Schottky diode** (two diodes connected in series inside one package) and **can** be arranged as a two-diode rail clamp for `GPIO34`.

Intended clamp connections (conceptual only — not yet electrically validated):

`GND → first diode → GPIO34 (clamp node) → second diode → 3.3 V`

- **Pinout verification required:** Verify the exact `BAT54S` pin numbers and diode polarity against the specific manufacturer's datasheet before assigning pin numbers in a schematic.
- **3.3 V rail current-injection risk:** During an overvoltage fault, the upper diode diverts clamp current into the ESP32 `3.3 V` rail. Because most linear regulators (such as the onboard `3.3 V` LDO) cannot sink current, sustained fault current can raise the `3.3 V` rail voltage if the circuit load does not absorb it.
- **Series resistor and filter capacitor:** A `100 Ω` series resistor (between the divider midpoint and the clamp/`GPIO34` node) and a `100 nF` filter capacitor (`GPIO34` to `GND`) are retained as proposed design elements, but their fault-current limiting and transient behavior must be evaluated together with the final protection circuit.

Alternative protection approaches (such as two discrete Schottky diodes or a dedicated overvoltage protection circuit) remain options if rail-injection limits cannot be met. The protection circuit is **not electrically validated**.

---

## 4. Power Distribution

The proposed power architecture uses:

- Regulated 5 V DC supply.
- ESP32 DevKit V1 powered through its appropriate 5 V input.
- Separate 5 V supply for the MQ-7 sensing circuit.
- Dedicated heater switching and low-voltage regulator stages.
- Common ground between the ESP32, sensor circuit and heater driver.
- OLED and logic components powered from the appropriate ESP32 3.3 V rail.

A 5 V supply rated at 1 A is a preliminary selection, not a final guarantee. Verify the ESP32 Wi-Fi current peaks, sensor heater load, regulator losses and other peripherals before choosing the supply.

### Grounding requirements

- Use a common ground reference.
- Keep high-current heater return paths away from sensitive ADC ground paths where practical.
- Use a sensible star-ground or low-impedance grounding layout.
- Place decoupling capacitors close to the relevant circuits.
- Measure the ADC noise while the heater switches between phases.

---

## 5. GPIO Mapping

The existing Wokwi simulation mapping is retained.

| ESP32 GPIO | Direction | Function |
|---|---|---|
| GPIO34 | ADC input | Simulated MQ-7 / future scaled sensor voltage |
| GPIO32 | Output | Heater high-phase enable — planned |
| GPIO33 | Output | Heater low-phase enable — planned |
| GPIO21 | I2C SDA | SSD1306 OLED |
| GPIO22 | I2C SCL | SSD1306 OLED |
| GPIO25 | Output | Buzzer |
| GPIO26 | Output | Red LED |
| GPIO27 | Output | Green LED |

**Firmware status:** GPIO32 and GPIO33 heater control are planned hardware functionality. They are not part of the currently working Wokwi simulation.

The current Wokwi potentiometer is an analogue input stand-in. It does not simulate the MQ-7 sensing chemistry, heater cycle, CO concentration or calibrated ppm.

---

## 6. Calibration Requirements

### 6.1 Preheating

Run the correct heater cycle continuously for at least 48 hours before calibration, following the exact manufacturer's documentation.

### 6.2 Resistance Calculation

For the proposed equal-resistor divider:

VRL = 2 × VADC

For the standard sensing-divider relationship:

RS = RL × (VC / VRL - 1)

Where:

- RS is the sensor resistance.
- RL is the actual total load resistance.
- VC is the sensing circuit voltage.
- VRL is the voltage across the load resistor.

The measurement must be taken during the appropriate low-temperature sensing phase.

### 6.3 Clean-Air and Span Calibration

- Establish the baseline resistance in verified clean air.
- Record ambient temperature and relative humidity.
- Use certified CO calibration gas and appropriate test equipment for span calibration.
- Do not generate CO using vehicle exhaust, combustion appliances, incense or other uncontrolled methods.
- Do not report ppm until the sensor has been calibrated and the measurement method validated.

The manufacturer's standard temperature and humidity conditions must be followed for the exact sensor variant.

---

## 7. Component List — Preliminary Only

| Qty | Component | Proposed specification | Status |
|---|---|---|---|
| 1 | ESP32 DevKit V1 | Classic ESP32 development board | Existing |
| 1 | MQ-7 | Bare 6-pin sensor | Exact manufacturer/model to confirm |
| 1 | Power supply | Regulated 5 V, preliminary 1 A rating | Preliminary — verify load budget |
| 1 | Low-voltage regulator | LM317 or suitable adjustable regulator | Preliminary — select after sensor confirmation |
| TBD | Regulator feedback resistors | Values per selected regulator datasheet | Not finalized |
| TBD | Power/regulator decoupling capacitors | Input/output decoupling per regulator & 5 V rail needs | Preliminary — not finalized |
| TBD | Heater MOSFETs | P-channel or alternative suitable MOSFET topology | Not finalized — not electrically validated |
| TBD | Gate driver | Suitable transistor or driver stage | Not finalized — not electrically validated |
| TBD | Heater blocking/isolation components | Based on final switching topology | Not finalized — not electrically validated |
| 2 | Sensing resistors | 4.7 kΩ, 1% | Proposed |
| 1 | ADC series resistor | 100 Ω | Proposed |
| 1 (or TBD) | ADC protection | BAT54S dual-series Schottky clamp or dedicated protection | Not finalized — not electrically validated |
| 1 | ADC filter capacitor | 100 nF ceramic | Proposed |
| 1 | OLED | SSD1306, 128 × 64, I2C | Existing simulation |
| 1 | Buzzer | 3.3 V-compatible buzzer; transistor driver may be required if current exceeds safe ESP32 GPIO drive capability (do not assume current without datasheet) | Existing simulation (hardware driver TBD) |
| 2 | LEDs | 1 × Red, 1 × Green | Existing simulation |
| 2 | LED current-limiting resistors | 220 Ω | Existing simulation |

Do not order the unfinished heater-driver or ADC-protection components until their exact circuits are finalized and reviewed.

---

## 8. Safety Limitations and Measurement Errors

- This is an educational prototype, not a certified CO alarm.
- MQ-series sensors have cross-sensitivity to other gases.
- Temperature and humidity affect sensor resistance.
- Heater voltage and timing errors affect sensor response.
- ADC non-linearity and reference-voltage variation affect measurements.
- A sensor resistance-to-ppm conversion requires calibration.
- A hobby sensor cannot be assumed to provide reliable life-safety warnings.

The device must never replace a certified CO alarm.

---

## 9. Manufacturer and Technical References

1. **Winsen MQ-7B product documentation:** https://www.winsentech.com/product/mq7b-semiconductor-carbon-monoxide-gas-sensor.html
2. **Winsen MQ-7B technical documentation:** https://www.winsentech.com/Semiconductor_CO_Sensor_MQ-7B.html
3. **AO3401A manufacturer datasheet:** https://www.aosmd.com/sites/default/files/res/datasheets/AO3401A.pdf
4. **Diodes Incorporated BAT54S datasheet:** https://www.diodes.com/datasheet/download/BAT54S.pdf
5. **Espressif Arduino-ESP32 ADC documentation:** https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html

Use the original datasheet supplied by the actual sensor manufacturer as the authority for the purchased component.

---

## 10. Revision 6.2 Review Status

| Area | Status |
|---|---|
| Sensor variant separation | Updated |
| Heater timing | Retained, variant-specific |
| Low-voltage regulator calculation | Requires exact variant selection |
| AO3401A gate-drive assumption | Flagged for redesign |
| Heater cross-rail isolation | Requires schematic validation |
| Sensing-divider calculation | Reviewed |
| ESP32 ADC range | Updated |
| BAT54S clamp assumption | Corrected |
| Power distribution | Preliminary |
| Wokwi simulation | Unchanged |
| Firmware GPIO mapping | Unchanged |
| Real hardware calibration | Not performed |

**Final status:** Rev 6.2 is a corrected engineering review document. It is not a validated construction schematic. The heater driver and ADC protection must be finalized and checked before physical assembly.