# Vendor-Verified Mechanical & Mounting Dimensions

Compiled from official vendor datasheets and mechanical drawings (2026-12-27) to guide `Mounting concept/` CAD updates without guessing dimensions. Verify any batch/revision tolerances with calipers before final CNC/printing.

| Component | Overall body (L × W × H) | Mass | Mounting pattern / holes | Key notes & source |
|---|---|---:|---|---|
| **Redox BL 2000/900 (`RDX-BM2009`)** | Ø **37 mm × 33 mm** (excl. shaft); shaft **Ø 4 mm** | 108 g | Standard outrunner X-mount (**typically 16 / 19 mm** cross-slot pitch — confirm included aluminum X-mount) | Shaft reversible for pusher mount; ~425 W max @ 4S. [Modele.sklep.pl](https://modele.sklep.pl/silnik-redox-brushless-bl-2000900-kartapdf-46207.html) |
| **T-Motor `AT30A` ESC** | **42 × 25 × 8 mm** | ~19 g bare / **37 g** w/ leads | Strap / zip-tie / thermal-air duct mount (no mounting holes) | 30 A cont / 40 A burst (10 s); **linear BEC 5 V / 2 A (10 W)**; 2–3S LiPo. [AviFly / T-Motor](https://avifly.pl) |
| **Hitec `HS-311` servo** (×2) | **40.0 × 20.0 × 36.5 mm** body (**52.8 mm** incl. tabs) | 43.0 g ea | **4× tab holes:** longitudinal **47.8–49.5 mm** (47.8 mm nominal + grommet allowance), transverse **10.0 mm** | 4.8–6.0 V, 3.0 / 3.7 kg·cm stall torque, 24T spline Ø 5.76 mm, ~0.8 A stall ea. [Multiplex/Hitec](https://www.hiteccs.com/actuators/product-details/HS-311) |
| **Seeed Studio `XIAO RP2350`** | **21.0 × 17.8 mm** | ~2–3 g | **No mechanical mounting holes** — mounts via 2.54 mm edge castellations / pin headers | 3.3 V logic only! Dual Cortex-M33 150 MHz, 19 GPIOs (11 edge + 8 back pads). [Seeed Wiki](https://wiki.seeedstudio.com/xiao_rp2350_arduino/) |
| **Raspberry Pi Zero 2 W** | **65.0 × 30.0 mm** | ~11–15 g | **4× M2.5** (Ø 2.75 ± 0.05 mm), centers **58.0 × 23.0 mm** | Dedicated 5 V supply (NOT ESC BEC); CSI camera + micro-USB OTG (USB 2.0). [Raspberry Pi](https://www.raspberrypi.com/products/raspberry-pi-zero-2-w/) |
| **`modGY-87` (10DOF IMU/Mag/Baro)** | **~22 × 17 mm** (variants 20×16 to 22×17 mm) | ~2–4 g | **1× Ø 3.0 mm hole** (some revisions) + 2.54 mm header pins | MPU6050 + QMC5883L + BMP180 (verify mag chip on received rev!), I²C 3.3 V. Mount rigidly near CG. [Kamami](https://kamami.pl/czujniki-6dof-9dof-10dof/565671-modgy-87-modul-10dof-z-akcelerometrem-zyroskopem-magnetometrem-oraz-barometrem-5906623456154.html) |
| **`GY-GPSV3-NEO-M8N` + patch antenna** | PCB **~36.0 × 25.8 × 4.0 mm**; antenna **25.5 × 25.5 × 8.5–8.8 mm** | ~15–20 g | **4× Ø ~3.0 mm** corner holes on PCB; double-sided tape/bezel for ceramic patch | UART 9600 default, 3.3–6 V input / 3.6 V logic max; clear sky view away from AV RF & ESC. |
| **Pololu `D24V50F5`** (5 V / 5 A AV buck) | **17.8 × 20.3 × 8.8 mm** (0.7″ × 0.8″ × 0.35″) | **3.0 g** | **2× Ø 2.18 mm** (#2 / M2) opposite corners, separated **13.5 × 13.5 mm** (0.53″) | High-current 5 V rail for RPi Zero 2 W + `RTL8812AU`. [Pololu #2851](https://www.pololu.com/product/2851) |
| **Pololu `D24V10F5`** (5 V / 1 A logic buck) | **17.8 × 12.7 × 3.5 mm** (0.7″ × 0.5″ × 0.14″) | **1.0 g** | **No mounting holes** — header pins / solder directly to carrier PCB | 5 V logic rail (do NOT parallel with ESC BEC). [Pololu #2831](https://www.pololu.com/product/2831) |
| **Ebyte `E22-900M22S`** (SX1262 868 MHz) | **14.0 × 20.0 mm** SMD | ~2 g | Stamp/castellated pads (use breakout adapter → 2.54 mm header + U.FL/IPEX1) | 3.3 V logic & supply (1.8–3.7 V), SPI + `BUSY`/`DIO1`/`RST`, ~4.5–5 mA RX, +22 dBm max. |

## Physical checks still needed before final print/CNC
- Confirm exact **aluminum X-mount** hole pattern shipped with your `RDX-BM2009` motor (16 mm vs 19 mm vs asymmetric cross).
- Confirm actual **3S 3300 mAh LiPo** brick dimensions (typically ~135 × 43 × 24 mm, 242–275 g) and **XT60 Y-splitter** bend radius inside the pod bay.
- Confirm exact **purchased ESC** model, dimensions, and BEC rating (per `START.md`, current ESC has 10 W / 5 V / 2 A BEC).
