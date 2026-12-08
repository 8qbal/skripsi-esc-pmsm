# PERINTAH TEKNIS: Pengisian Field Komponen BESC 72V

Proyek: Driver inverter BLDC (turunan BESC G2). Netlist acuan: revisi 2026-11-18 09:19, 327 komponen.

Status: semua field Bagian 3 sudah diisi otomatis ke file .kicad_sch. Operator tinggal mengerjakan Bagian 2 dan verifikasi Bagian 5. Backup file asli ada di `_backup_sebelum_isian/`.

## 0. Aturan umum

1. Isi **semua** field berikut untuk setiap komponen: `Reference`, `Value`, `Footprint`, `Datasheet`, `Description`, `MPN`, `Manufacturer`.
2. Jangan mengubah `Reference`. Semua designator di dokumen ini sudah sesuai netlist terakhir.
3. Jangan mengubah wiring. Pekerjaan ini hanya mengisi field dan mengganti symbol di Bagian 2.
4. Isi `Datasheet` dengan `~` jika tabel menulis `~`.
5. Kolom `MPN` kosong berarti komponen generic. Isi `MPN` dengan `-` dan `Manufacturer` dengan `Generic`.
6. Kolom **Catatan** hanya untuk operator dan desainer PCB. Jangan dimasukkan ke field symbol.
7. Jika part tidak tersedia, **jangan mengganti sendiri.** Catat Reference dan alasannya, lalu laporkan untuk direview.

## 1. Persiapan field di KiCad 10

```
Schematic Editor
 └─ Tools ▸ Edit Symbol Fields…   (Symbol Fields Table)
     ├─ tombol "+" (Add Field) ▸ nama: MPN
     ├─ tombol "+" (Add Field) ▸ nama: Manufacturer
     ├─ centang kolom: Reference, Value, Footprint, Datasheet, Description, MPN, Manufacturer
     └─ matikan "Group symbols" agar setiap Reference tampil satu baris
```

Cara mengisi cepat: urutkan berdasarkan Reference, isi satu sel, lalu copy-paste ke Reference lain di grup yang sama. Klik **Apply, Save Schematic & Continue** setiap selesai satu bagian.

## 2. Langkah wajib sebelum mengisi field

### 2.1 Ganti symbol MOSFET power (Q1-Q8, Q11-Q26): SUDAH DIKERJAKAN

Q1-Q8 dan Q11-Q26 sekarang memakai `BESC:Q_NMOS_GDS` (pin 1=G, 2=D, 3=S) dari library project `Lib/BESC.kicad_sym`. Uraian di bawah hanya sebagai catatan.

**Masalah:** symbol `Device:Q_NMOS` saat ini memakai nomor pin `G`, `D`, `S`. Footprint TO-220 memakai pad `1`, `2`, `3`. Jika dibiarkan, **24 MOSFET tidak akan tersambung di PCB.**

```
Pilih Q1-Q8, Q11-Q26 (24 buah)
 └─ klik kanan ▸ Change Symbol…
     ├─ New library symbol: Device:Q_NMOS_GDS
     ├─ JANGAN centang "Reset … fields"
     └─ Change
```

Verifikasi pinout AOT2500L (TO-220, tampak depan, kaki ke bawah):

```
   pin 1 = G     pin 2 = D (tab)     pin 3 = S
   Q_NMOS_GDS : 1=G, 2=D, 3=S   → harus cocok
```

Jika `Q_NMOS_GDS` tidak ditemukan, cari `Q_NMOS` lalu pilih varian yang pin 1=G, 2=D, 3=S. Cek dengan klik pin dan lihat nomor pin.

### 2.2 Q9, Q10: tidak perlu ganti symbol

Footprint `besc_g2:TDSON-8-MOS` memakai pad 1 = S, 2 = G, 3 = D. Pinout ini sudah cocok dengan symbol `Device:Q_NMOS_SGD` yang sekarang.

### 2.3 Simpan symbol UCC21520 ke library project: SUDAH DIKERJAKAN

U3, U5, U14 sekarang memakai `BESC:UCC21520DW_HS` (VSSA passive). Uraian di bawah hanya sebagai catatan.

```
Preferences ▸ Manage Symbol Libraries ▸ Project Specific Libraries
 └─ "+" ▸ buat library baru: BESC  (file BESC.kicad_sym di folder project)
Klik U3 ▸ Ctrl+E ▸ File ▸ Save As… ▸ Library: BESC ▸ Name: UCC21520DW_HS
Pilih U3, U5, U14 ▸ Change Symbol… ▸ BESC:UCC21520DW_HS (jangan reset fields)
```

### 2.4 Footprint shunt 3920 (R18, R63, R80): SUDAH DIKERJAKAN dan DIVERIFIKASI

`Lib/besc_g2.pretty/R_3920_Shunt.kicad_mod` sudah ada. Diverifikasi terhadap datasheet Bourns CSS2H-3920 (Recommended Pad Layout, hal. 2): 2 pad 2.70 x 6.20 mm, jarak luar 11.00 mm (pusat pad di ±4.15 mm), body 10.00 x 5.20 mm di layer Fab, courtyard 11.5 x 6.7 mm. Pad 1 = sisi FET, pad 2 = sisi GND (sesuai netlist). Footprint tidak menggambar terminal sense terpisah: Kelvin diambil dari tepi dalam pad lewat NT1-NT3. Belum ada model 3D. Uraian di bawah hanya sebagai catatan:

```
Footprint Editor ▸ pilih library besc_g2 ▸ File ▸ New Footprint ▸ nama: R_3920_Shunt
 ├─ 2 pad SMD, ukuran dan jarak SESUAI land pattern datasheet Bourns CSS2H-3920
 ├─ Pad 1 = sisi FET, Pad 2 = sisi GND
 └─ Courtyard dan silkscreen sesuai body 10.0 x 5.2 mm
```

### 2.5 Footprint dari library besc_g2 (sudah ada, tidak perlu dibuat)

| Footprint | Dipakai oleh |
|---|---|
| `besc_g2:TO-220-3_hor_tabup` | Q1-Q8, Q11-Q26 (pad 1=G, 2=D, 3=S) |
| `besc_g2:TDSON-8-MOS` | Q9, Q10 |
| `besc_g2:WE-HCF-2013` | L1 |
| `besc_g2:8awg_wirepad` | J7, J9, J10, J11, J12, J13, J14 |
| `besc_g2:AMASS_XT30U-M_1x02_P5.0mm_Vertical` | J2 |
| `besc_g2:C_Radial_D18.0mm_H25mm_P7.50mm` | C95-C105 |

### 2.7 Footprint LTC7801 (U2): SUDAH DICEK

Package UFD ADI (4 x 5 mm, EP 2.65 x 3.65 mm) cocok dengan footprint KiCad yang sudah diisi.

Ganti footprint EasyEDA `WQFN-24_L5.0-W4.0…` dengan footprint KiCad `Package_DFN_QFN:QFN-24-1EP_4x5mm_P0.5mm_EP2.65x3.65mm` (sama dengan referensi BESC G2). Cocokkan ukuran EP dengan package drawing UFD di datasheet ADI.

## 3. Tabel isian field

Format Value: `10k`, `4k7`, `60R4`, `2R2`, `100n`, `2.2u`. Gunakan titik desimal, bukan koma.

### 1. POWER STAGE

| Reference | Value | Footprint | MPN | Manufacturer | Datasheet | Description | Catatan |
|---|---|---|---|---|---|---|---|
| Q1-Q8, Q11-Q26 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` | AOT2500L | Alpha & Omega | https://www.aosmd.com/products/mosfets/medium-voltage-mosfets-40v-400v/aot2500l | MOSFET N-CH 150V 152A 6.5mOhm TO-220 | WAJIB ganti symbol ke Device:Q_NMOS_GDS dulu (Langkah 2.1) |
| R18, R63, R80 | 0.2mR | `besc_g2:R_3920_Shunt` | CSS2H-3920R-L200F | Bourns | https://www.digikey.com/en/products/detail/bourns-inc/CSS2H-3920R-L200F/6023755 | Shunt 0.2mOhm 1% 12W 3920 | Firmware CURRENT_SHUNT_RES 0.0002 |
| R10-R17, R61, R62, R64-R69, R78, R79, R81-R86 | 10R | `Resistor_SMD:R_0805_2012Metric` | - | Generic | ~ | Resistor 10R 1% 0805 | Gate resistor, letakkan di pin G MOSFET |
| R95-R118 | 10k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 10k 1% 0603 | Gate-source, letakkan di pin G-S MOSFET |
| U3, U5, U14 | UCC21520DW | `Package_SO:SOIC-16W_7.5x10.3mm_P1.27mm` | UCC21520DWR | Texas Instruments | https://www.ti.com/product/UCC21520 | Isolated dual gate driver 4A/6A SOIC-16W | Symbol versi VSSA Passive, simpan di library project |
| R72, R73, R75 | 10k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 10k 1% 0603 | Dead time = 10 x 10k = 100 ns |
| C72, C73, C79 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | Bypass pin DT |
| R122, R123, R124 | 2R2 | `Resistor_SMD:R_1206_3216Metric` | - | Generic | ~ | Resistor 2.2R 1% 1206 | Seri bootstrap |
| D1, D8, D9 | SS1150 | `Diode_SMD:D_SMA` | SS1150 | MDD (atau Schottky 1A >=150V SMA setara) | ~ | Schottky 1A 150V SMA | Dioda bootstrap |
| C6, C65, C75 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` | - | Generic | ~ | Capacitor 4.7uF 25V X7R 1206 | Bootstrap bulk, nempel pin 16-14 |
| C7, C67, C77 | 10n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 10nF 50V X7R 0603 | Bootstrap HF, nempel pin 16-14 |
| C85, C89, C93 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` | - | Generic | ~ | Capacitor 4.7uF 25V X7R 1206 | VDDB, nempel pin 11-9 |
| C86, C90, C94 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 50V X7R 0603 | VDDB HF, nempel pin 11-9 |
| C10, C71, C82 | 2.2u | `Capacitor_SMD:C_0805_2012Metric` | - | Generic | ~ | Capacitor 2.2uF 25V X7R 0805 | VCCI driver (U3: C10, U5: C71, U14: C82) |
| C83, C84, C87, C88, C91, C92 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | VCCI pin 3 dan pin 8 (U3: C83/C84, U5: C87/C88, U14: C91/C92) |
| R125-R130 | 60R4 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 60.4R 1% 0603 | Seri PWM, letakkan dekat pin driver |
| R131, R132, R133 | 60R4 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 60.4R 1% 0603 | Seri DIS, letakkan dekat pin driver |
| C4, C5, C64, C66, C74, C76 | 270p | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 270pF 50V C0G 0603 | Filter input PWM |
| C3, C68, C78 | 270p | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 270pF 50V C0G 0603 | Filter input DIS |
| R8, R9, R58, R59, R74, R76 | 2k2 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 2.2k 1% 0603 | Pull-down input PWM |
| R7, R60, R77 | 10k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 10k 1% 0603 | Pull-up DIS (default OFF) |
| U6, U13, U15 | INA240A1D | `Package_SO:SOIC-8_3.9x4.9mm_P1.27mm` | INA240A1DR | Texas Instruments | https://www.ti.com/product/INA240 | Current sense amp gain 20 SOIC-8 |  |
| NT1, NT2, NT3 | NetTie_2 | `NetTie:NetTie-2_SMD_Pad0.5mm` | - | - | ~ | Net tie Kelvin shunt | Letakkan menempel pad GND shunt |
| FB1, FB4, FB5 | BLM18AG102SN1D | `Inductor_SMD:L_0603_1608Metric` | BLM18AG102SN1D | Murata | ~ | Ferrite bead 1k@100MHz 0603 | Supply INA240 |
| C8, C69, C80 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | Supply INA240, nempel pin 6 |
| C9, C70, C81 | 2.2u | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 2.2uF 10V X7R 0603 | Supply INA240 |
| R19, R70, R87, R22 | 150k | `Resistor_SMD:R_0805_2012Metric` | - | Generic | ~ | Resistor 150k 1% 0805 | Divider HV. Firmware VIN_R1 150000 |
| R20, R71, R88, R23 | 3k24 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 3.24k 1% 0603 | Divider HV. Firmware VIN_R2 3240 |
| TH1 | 10k NTC | `Resistor_SMD:R_0603_1608Metric` | NCP18XH103F03RB | Murata | ~ | NTC 10k 1% B3380 0603 | Suhu MOSFET, letakkan di tengah baris MOSFET |
| R21 | 10k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 10k 1% 0603 | Pasangan NTC, sesuai formula firmware |
| C11 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | Filter TEMP |
| C95-C105 | 330u 100V | `besc_g2:C_Radial_D18.0mm_H25mm_P7.50mm` | B41858D9337M000 | TDK/EPCOS | ~ | Elco DC link 18mm P7.5mm | Cek datasheet: rating >=100V, ripple current |
| C106-C111 | 6.8u 100V | `Capacitor_THT:C_Rect_L18.0mm_W11.0mm_P15.00mm_FKS3_FKP3` | F611BY685K100A | KEMET | ~ | Film capacitor DC link P15mm | Cek datasheet: rating >=100V |
| C112-C115 | 1u | `Capacitor_SMD:C_1206_3216Metric` | C1206C105K1RACTU | KEMET | ~ | Capacitor 1uF 100V X7R 1206 | Snubber DC bus |
| R89-R92 | 1R | `Resistor_SMD:R_1206_3216Metric` | - | Generic | ~ | Resistor 1R 1% 1206 | Snubber DC bus |

### 2. POWER MANAGEMENT (12V / 5V / 3V3)

| Reference | Value | Footprint | MPN | Manufacturer | Datasheet | Description | Catatan |
|---|---|---|---|---|---|---|---|
| U2 | LTC7801EUFD#PBF | `Package_DFN_QFN:QFN-24-1EP_4x5mm_P0.5mm_EP2.65x3.65mm` | LTC7801EUFD#PBF | Analog Devices | https://www.analog.com/en/products/ltc7801.html | 150V sync buck controller QFN-24 4x5 | Ganti footprint EasyEDA ke footprint KiCad ini |
| Q9 | FDMS86252L | `besc_g2:TDSON-8-MOS` | FDMS86252L | onsemi | ~ | MOSFET N-CH 150V Power56 (top) | Symbol Q_NMOS_SGD tetap, pad 1=S 2=G 3=D sudah cocok |
| Q10 | BSC110N15NS5 | `besc_g2:TDSON-8-MOS` | BSC110N15NS5 | Infineon | ~ | MOSFET N-CH 150V TDSON-8 (bottom) | Symbol Q_NMOS_SGD tetap, pad 1=S 2=G 3=D sudah cocok |
| L1 | 33u | `besc_g2:WE-HCF-2013` | 7443633300 | Wurth Elektronik | ~ | Inductor 33uH WE-HCF 2013 |  |
| R35 | 10R | `Resistor_SMD:R_0805_2012Metric` | - | Generic | ~ | Resistor 10R 1% 0805 | Filter VIN |
| C41 | 470n 200V | `Capacitor_SMD:C_1210_3225Metric` | - | Generic | ~ | Capacitor 0.47uF 200V X7R 1210 | Filter VIN |
| C38, C39, C40 | 470n 200V | `Capacitor_SMD:C_1210_3225Metric` | - | Generic | ~ | Capacitor 0.47uF 200V X7R 1210 | Input buck, nempel Q9 drain |
| R36 | 10k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 10k 1% 0603 | RUN pull-down |
| R37 | 1M | `Resistor_SMD:R_0805_2012Metric` | - | Generic | ~ | Resistor 1M 1% 0805 | OVLO atas (HV) |
| R38 | 9k1 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 9.1k 1% 0603 | OVLO bawah. Trip sekitar 133V |
| R31 | 80k6 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 80.6k 1% 0603 | DRVSET |
| R32 | 30k1 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 30.1k 1% 0603 | FREQ |
| C42 | 2.2u | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 2.2uF 10V X7R 0603 | Soft start |
| R39 | 71k5 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 71.5k 1% 0603 | Kompensasi ITH |
| C44 | 130p | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 130pF 50V C0G 0603 | Kompensasi ITH (seri R39) |
| C43 | 270p | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 270pF 50V C0G 0603 | Kompensasi ITH (paralel) |
| R41 | 80k6 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 80.6k 1% 0603 | DCR sense SW ke SENSE+ |
| R40 | 255k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 255k 1% 0603 | DCR sense SENSE+ ke +12V |
| C52 | 47n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 47nF 25V X7R 0603 | DCR sense |
| R42 | 60k4 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 60.4k 1% 0603 | VFB atas. Vout 12.0V |
| R43 | 4k32 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 4.32k 1% 0603 | VFB bawah |
| C53 | 10p | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 10pF 50V C0G 0603 | Feed-forward VFB |
| C36 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | INTVCC |
| C54, C55 | 2.2u | `Capacitor_SMD:C_0805_2012Metric` | - | Generic | ~ | Capacitor 2.2uF 25V X7R 0805 | DRVCC |
| C37 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | BOOST |
| C45, C46, C47 | 150u | `Capacitor_Tantalum_SMD:CP_EIA-7343-31_Kemet-D` | T520D157M016ATE015 | KEMET | ~ | Polymer tantalum 150uF 16V D-case | Output 12V. Wajib polymer, bukan MnO2 |
| C48-C51 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` | - | Generic | ~ | Capacitor 4.7uF 25V X7R 1206 | Output 12V |
| D6 | SMAJ12A | `Diode_SMD:D_SMA` | SMAJ12A | Littelfuse (atau setara) | ~ | TVS 12V unidirectional SMA | Katoda ke +12V |
| R34 | 80k6 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 80.6k 1% 0603 | Pull-up PGOOD |
| R33 | 330R | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 330R 1% 0603 | LED PGOOD |
| D5 | GREEN | `LED_SMD:LED_0603_1608Metric` | - | Generic | ~ | LED green 0603 | PGOOD |
| FB3 | BLM18AG102SN1D | `Inductor_SMD:L_0603_1608Metric` | BLM18AG102SN1D | Murata | ~ | Ferrite bead 1k@100MHz 0603 | Input R-78E |
| U9 | R-78E5.0-0.5 | `Converter_DCDC:Converter_DCDC_RECOM_R-78E-0.5_THT` | R-78E5.0-0.5 | RECOM | ~ | DC-DC 5V 0.5A SIP3 |  |
| C31 | 10u | `Capacitor_SMD:C_1210_3225Metric` | - | Generic | ~ | Capacitor 10uF 25V X7R 1210 | Input R-78E (symbol C, ganti value) |
| C32 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` | - | Generic | ~ | Capacitor 4.7uF 25V X7R 1206 | Input R-78E |
| C33 | 10u | `Capacitor_SMD:C_0805_2012Metric` | - | Generic | ~ | Capacitor 10uF 10V X5R 0805 | Output 5V / input LP5907 |
| U10 | LP5907MFX-3.3 | `Package_TO_SOT_SMD:SOT-23-5` | LP5907MFX-3.3/NOPB | Texas Instruments | https://www.ti.com/product/LP5907 | LDO 3.3V 250mA SOT-23-5 |  |
| C34 | 1u | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 1uF 10V X7R 0603 | Output LP5907, nempel pin 5 |
| C35 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | Output 3V3 |

### 3. MCU

| Reference | Value | Footprint | MPN | Manufacturer | Datasheet | Description | Catatan |
|---|---|---|---|---|---|---|---|
| U1 | STM32F405RGT6 | `Package_QFP:LQFP-64_10x10mm_P0.5mm` | STM32F405RGT6 | STMicroelectronics | https://www.st.com/en/microcontrollers-microprocessors/stm32f405rg.html | MCU ARM Cortex-M4 1MB LQFP-64 |  |
| Y3 | 8MHz | `Oscillator:Oscillator_SMD_Abracon_ASE-4Pin_3.2x2.5mm` | ASE-8.000MHZ-LC-T | Abracon | ~ | Oscillator CMOS 8MHz 3.3V 3.2x2.5 | HSE bypass. Cek stok, PN setara 3.2x2.5 4-pin boleh |
| Y2 | 32.768kHz | `Oscillator:Oscillator_SMD_Abracon_ASE-4Pin_3.2x2.5mm` | ECS-327MVATX-3-CN-TR | ECS Inc. | https://ecsxtal.com/products/oscillators/surface-mount-oscillators/ECS-327MVATX | Oscillator CMOS 32.768kHz 3.2x2.5 | Cek land pattern vs datasheet ECS. LSE bypass |
| R1, R3 | 33R | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 33R 1% 0603 | Seri output oscillator |
| R2, R4 | 10k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 10k 1% 0603 | Pull-down PH1 / PC15 |
| R5, R6 | 10k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 10k 1% 0603 | Pull-up EN oscillator |
| C1, C2 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | Decoupling Y2 dan Y3 |
| FB2 | BLM18AG102SN1D | `Inductor_SMD:L_0603_1608Metric` | BLM18AG102SN1D | Murata | ~ | Ferrite bead 1k@100MHz 0603 | Filter VDDA |
| C13 | 10n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 10nF 50V X7R 0603 | VDDA |
| C14 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | VDDA |
| C15 | 2.2u | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 2.2uF 10V X7R 0603 | VDDA |
| C16, C17 | 2.2u | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 2.2uF 10V X7R 0603 low ESR | VCAP1 / VCAP2, nempel pin |
| C21-C29 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | Decoupling VDD, satu per pin VDD |
| C30 | 4.7u | `Capacitor_SMD:C_0805_2012Metric` | - | Generic | ~ | Capacitor 4.7uF 10V X5R 0805 | Bulk 3V3 MCU |
| C12 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | NRST |
| R24 | 10k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 10k 1% 0603 | Pull-up NRST |
| R28, R29, R30 | 2k2 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 2.2k 1% 0603 | Filter ADC arus |
| C18, C19, C20 | 270p | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 270pF 50V C0G 0603 | Filter ADC arus, nempel pin MCU |
| R25 | 1k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 1k 1% 0603 | LED merah (PB1) |
| R26 | 1k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 1k 1% 0603 | LED hijau (PB0) |
| R27 | 1k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 1k 1% 0603 | LED power |
| D2 | RED | `LED_SMD:LED_0603_1608Metric` | - | Generic | ~ | LED red 0603 | LED_RED firmware (PB1) |
| D3 | GREEN | `LED_SMD:LED_0603_1608Metric` | - | Generic | ~ | LED green 0603 | LED_GREEN firmware (PB0) |
| D4 | BLUE | `LED_SMD:LED_0603_1608Metric` | - | Generic | ~ | LED blue 0603 | Power 3V3 |
| R94 | 10k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 10k 1% 0603 | Pull-up FAULT |
| U4 | TCAN332G | `Package_SO:SOIC-8_3.9x4.9mm_P1.27mm` | TCAN332GDR | Texas Instruments | https://www.ti.com/product/TCAN332G | CAN FD transceiver 3.3V SOIC-8 |  |
| C61 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | VCC TCAN332G |
| C62 | 1u | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 1uF 10V X7R 0603 | VCC TCAN332G |
| R53, R54 | 60R4 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 60.4R 1% 0603 | CAN split termination |
| C60 | 10n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 10nF 50V X7R 0603 | CAN split termination |
| C116, C117, C118 | 1n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 1nF 50V X7R 0603 | Filter Hall |

### 4. KONEKTOR DAN INTERFACE

| Reference | Value | Footprint | MPN | Manufacturer | Datasheet | Description | Catatan |
|---|---|---|---|---|---|---|---|
| J9, J10, J7 | PHASE_U / PHASE_V / PHASE_W | `besc_g2:8awg_wirepad` | - | - | ~ | Solder pad kabel fasa 8AWG | J9=U, J10=V, J7=W |
| J11, J13 | +72V | `besc_g2:8awg_wirepad` | - | - | ~ | Solder pad kabel baterai + 8AWG |  |
| J12, J14 | GND | `besc_g2:8awg_wirepad` | - | - | ~ | Solder pad kabel baterai - 8AWG |  |
| J1 | USB_A | `Connector_USB:USB_A_CNCTech_1001-011-01101_Horizontal` | 1001-011-01101 | CNC Tech | ~ | USB-A receptacle horizontal | VBUS jangan disambung ke +5V |
| U12 | USBLC6-2SC6 | `Package_TO_SOT_SMD:SOT-23-6` | USBLC6-2SC6 | STMicroelectronics | https://www.st.com/en/protections-and-emi-filters/usblc6-2.html | ESD protection USB SOT-23-6 | Dekat J1 |
| R56, R57 | 24R | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 24R 1% 0603 | Seri USB D+/D- |
| R55 | 1M | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 1M 1% 0603 | Shield USB |
| C63 | 4.7n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 4.7nF 50V X7R 0603 | Shield USB |
| J2 | 12V OUT | `besc_g2:AMASS_XT30U-M_1x02_P5.0mm_Vertical` | XT30U-M | AMASS | ~ | Konektor XT30 male 12V out | Pin 1 GND, pin 2 +12V. Cek polaritas cetakan |
| J3 | RC_PWM | `Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical` | - | Generic | ~ | Header 1x03 2.54mm |  |
| J4 | THROTTLE | `Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical` | - | Generic | ~ | Header 1x03 2.54mm | ADC_EXT (PA5) |
| J5 | THROTTLE2_BRAKE | `Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical` | - | Generic | ~ | Header 1x03 2.54mm | ADC_EXT2 (PA6) |
| J6 | UART | `Connector_PinHeader_2.54mm:PinHeader_1x05_P2.54mm_Vertical` | - | Generic | ~ | Header 1x05 2.54mm |  |
| J8 | IGNITION | `Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical` | - | Generic | ~ | Header 1x02 2.54mm | Pin 1 membawa +72V lewat R51 |
| J16 | MOTOR_SENSOR | `Connector_PinHeader_2.54mm:PinHeader_1x06_P2.54mm_Vertical` | - | Generic | ~ | Header 1x06 2.54mm | GND, HALL U/V/W, TEMP, 5V |
| J17 | SWD | `Connector_PinHeader_2.54mm:PinHeader_1x05_P2.54mm_Vertical` | - | Generic | ~ | Header 1x05 2.54mm | 3V3, SWCLK, GND, SWDIO, NRST |
| J18 | CAN | `Connector_Hirose:Hirose_DF63M-4P-3.96DSA_1x04_P3.96mm_Vertical` | DF63M-4P-3.96DSA | Hirose | ~ | Konektor CAN 4 pin 3.96mm | Sudah ada footprint, isi field lain saja |
| R44 | 2k2 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 2.2k 1% 0603 | Seri RC_PWM |
| C56 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | Filter RC_PWM |
| R45, R46 | 2k2 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 2.2k 1% 0603 | Seri throttle |
| C57, C58 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | Filter throttle |
| R119, R120, R121 | 1k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 1k 1% 0603 | Seri Hall |
| R47, R48, R49 | 4k7 | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 4.7k 1% 0603 | Pull-up Hall. JANGAN 2k2 |
| R50 | 0R | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 0R jumper 0603 | Seri TEMP_MOTOR. HARUS 0R |
| R93 | 10k | `Resistor_SMD:R_0603_1608Metric` | - | Generic | ~ | Resistor 10k 1% 0603 | Pull-up TEMP_MOTOR. Sesuai formula firmware |
| C59 | 100n | `Capacitor_SMD:C_0603_1608Metric` | - | Generic | ~ | Capacitor 100nF 25V X7R 0603 | Filter TEMP_MOTOR |
| R51, R52 | 30k1 | `Resistor_SMD:R_0805_2012Metric` | - | Generic | ~ | Resistor 30.1k 1% 0805 | Ignition (HV) |
| D7 | MMSZ5231B | `Diode_SMD:D_SOD-123` | MMSZ5231BT1G | onsemi | ~ | Zener 5.1V 500mW SOD-123 | Clamp RUN |

## 4. Catatan kritis (wajib dibaca)

| Reference | Aturan | Alasan |
|---|---|---|
| R50 | **Harus 0R** | Resistor ini berada seri dengan NTC motor. Nilai selain 0R ikut terbaca sebagai resistansi NTC, sehingga suhu motor terbaca salah |
| R93 | **Harus 10k** | Formula firmware `NTC_RES_MOTOR` mengasumsikan pull-up 10k |
| R21, TH1 | 10k dan NTC 10k B3380 | Formula firmware `NTC_RES` |
| R47, R48, R49 | **4k7, jangan 2k2** | Dengan seri 1k, nilai 2k2 membuat tegangan LOW Hall sekitar 1,03V (di batas) |
| R19, R70, R87, R22 / R20, R71, R88, R23 | 150k / 3k24 | Harus sama dengan `VIN_R1` dan `VIN_R2` di firmware |
| R18, R63, R80 | 0,2 mΩ | Harus sama dengan `CURRENT_SHUNT_RES` di firmware |
| C45, C46, C47 | Polymer tantalum | Tantalum MnO2 16V di rail 12V tidak punya margin derating |
| C95-C111, C112-C115, C38-C41 | Rating ≥ 100V | Bus baterai 24S LFP maksimum 87,6V |
| Q1-Q8, Q11-Q26 | 150V, jangan pakai IRF135B203 | IRF135B203 sudah EOL dan hanya 135V |
| J1 VBUS | Jangan disambung ke +5V | Mencegah arus balik dari PC |

## 5. Verifikasi setelah selesai

```
1. Inspect ▸ Electrical Rules Checker ▸ Run   → target 0 error, 0 warning
2. Tools ▸ Assign Footprints…                   → tidak ada baris tanpa footprint
3. File ▸ Export ▸ Netlist (KiCad)              → kirim BESC.net untuk review
4. File ▸ Export ▸ BOM (CSV) dengan field:
      Reference, Value, Footprint, MPN, Manufacturer, Datasheet, Description
                                                → kirim BOM.csv untuk review
```

Checklist operator:

- [x] Bagian 2.1: Q1-Q8, Q11-Q26 sudah `BESC:Q_NMOS_GDS`
- [x] Bagian 2.4: footprint besc_g2:R_3920_Shunt sudah dibuat dan dicek terhadap datasheet Bourns
- [x] Bagian 2.3: U3, U5, U14 memakai `BESC:UCC21520DW_HS`
- [x] Bagian 2.7: footprint U2 dicek terhadap datasheet
- [x] Bagian 3: 327 komponen terisi semua field (sudah diisi otomatis)
- [ ] Bagian 4: semua catatan kritis dicek ulang
- [ ] Bagian 5: netlist dan BOM dikirim

## Lampiran A. Daftar per Reference (urut)

Gunakan lampiran ini untuk cek silang satu per satu.

| Reference | Value | Footprint |
|---|---|---|
| C1 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C2 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C3 | 270p | `Capacitor_SMD:C_0603_1608Metric` |
| C4 | 270p | `Capacitor_SMD:C_0603_1608Metric` |
| C5 | 270p | `Capacitor_SMD:C_0603_1608Metric` |
| C6 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` |
| C7 | 10n | `Capacitor_SMD:C_0603_1608Metric` |
| C8 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C9 | 2.2u | `Capacitor_SMD:C_0603_1608Metric` |
| C10 | 2.2u | `Capacitor_SMD:C_0805_2012Metric` |
| C11 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C12 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C13 | 10n | `Capacitor_SMD:C_0603_1608Metric` |
| C14 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C15 | 2.2u | `Capacitor_SMD:C_0603_1608Metric` |
| C16 | 2.2u | `Capacitor_SMD:C_0603_1608Metric` |
| C17 | 2.2u | `Capacitor_SMD:C_0603_1608Metric` |
| C18 | 270p | `Capacitor_SMD:C_0603_1608Metric` |
| C19 | 270p | `Capacitor_SMD:C_0603_1608Metric` |
| C20 | 270p | `Capacitor_SMD:C_0603_1608Metric` |
| C21 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C22 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C23 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C24 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C25 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C26 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C27 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C28 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C29 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C30 | 4.7u | `Capacitor_SMD:C_0805_2012Metric` |
| C31 | 10u | `Capacitor_SMD:C_1210_3225Metric` |
| C32 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` |
| C33 | 10u | `Capacitor_SMD:C_0805_2012Metric` |
| C34 | 1u | `Capacitor_SMD:C_0603_1608Metric` |
| C35 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C36 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C37 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C38 | 470n 200V | `Capacitor_SMD:C_1210_3225Metric` |
| C39 | 470n 200V | `Capacitor_SMD:C_1210_3225Metric` |
| C40 | 470n 200V | `Capacitor_SMD:C_1210_3225Metric` |
| C41 | 470n 200V | `Capacitor_SMD:C_1210_3225Metric` |
| C42 | 2.2u | `Capacitor_SMD:C_0603_1608Metric` |
| C43 | 270p | `Capacitor_SMD:C_0603_1608Metric` |
| C44 | 130p | `Capacitor_SMD:C_0603_1608Metric` |
| C45 | 150u | `Capacitor_Tantalum_SMD:CP_EIA-7343-31_Kemet-D` |
| C46 | 150u | `Capacitor_Tantalum_SMD:CP_EIA-7343-31_Kemet-D` |
| C47 | 150u | `Capacitor_Tantalum_SMD:CP_EIA-7343-31_Kemet-D` |
| C48 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` |
| C49 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` |
| C50 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` |
| C51 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` |
| C52 | 47n | `Capacitor_SMD:C_0603_1608Metric` |
| C53 | 10p | `Capacitor_SMD:C_0603_1608Metric` |
| C54 | 2.2u | `Capacitor_SMD:C_0805_2012Metric` |
| C55 | 2.2u | `Capacitor_SMD:C_0805_2012Metric` |
| C56 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C57 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C58 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C59 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C60 | 10n | `Capacitor_SMD:C_0603_1608Metric` |
| C61 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C62 | 1u | `Capacitor_SMD:C_0603_1608Metric` |
| C63 | 4.7n | `Capacitor_SMD:C_0603_1608Metric` |
| C64 | 270p | `Capacitor_SMD:C_0603_1608Metric` |
| C65 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` |
| C66 | 270p | `Capacitor_SMD:C_0603_1608Metric` |
| C67 | 10n | `Capacitor_SMD:C_0603_1608Metric` |
| C68 | 270p | `Capacitor_SMD:C_0603_1608Metric` |
| C69 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C70 | 2.2u | `Capacitor_SMD:C_0603_1608Metric` |
| C71 | 2.2u | `Capacitor_SMD:C_0805_2012Metric` |
| C72 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C73 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C74 | 270p | `Capacitor_SMD:C_0603_1608Metric` |
| C75 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` |
| C76 | 270p | `Capacitor_SMD:C_0603_1608Metric` |
| C77 | 10n | `Capacitor_SMD:C_0603_1608Metric` |
| C78 | 270p | `Capacitor_SMD:C_0603_1608Metric` |
| C79 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C80 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C81 | 2.2u | `Capacitor_SMD:C_0603_1608Metric` |
| C82 | 2.2u | `Capacitor_SMD:C_0805_2012Metric` |
| C83 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C84 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C85 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` |
| C86 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C87 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C88 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C89 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` |
| C90 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C91 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C92 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C93 | 4.7u | `Capacitor_SMD:C_1206_3216Metric` |
| C94 | 100n | `Capacitor_SMD:C_0603_1608Metric` |
| C95 | 330u 100V | `besc_g2:C_Radial_D18.0mm_H25mm_P7.50mm` |
| C96 | 330u 100V | `besc_g2:C_Radial_D18.0mm_H25mm_P7.50mm` |
| C97 | 330u 100V | `besc_g2:C_Radial_D18.0mm_H25mm_P7.50mm` |
| C98 | 330u 100V | `besc_g2:C_Radial_D18.0mm_H25mm_P7.50mm` |
| C99 | 330u 100V | `besc_g2:C_Radial_D18.0mm_H25mm_P7.50mm` |
| C100 | 330u 100V | `besc_g2:C_Radial_D18.0mm_H25mm_P7.50mm` |
| C101 | 330u 100V | `besc_g2:C_Radial_D18.0mm_H25mm_P7.50mm` |
| C102 | 330u 100V | `besc_g2:C_Radial_D18.0mm_H25mm_P7.50mm` |
| C103 | 330u 100V | `besc_g2:C_Radial_D18.0mm_H25mm_P7.50mm` |
| C104 | 330u 100V | `besc_g2:C_Radial_D18.0mm_H25mm_P7.50mm` |
| C105 | 330u 100V | `besc_g2:C_Radial_D18.0mm_H25mm_P7.50mm` |
| C106 | 6.8u 100V | `Capacitor_THT:C_Rect_L18.0mm_W11.0mm_P15.00mm_FKS3_FKP3` |
| C107 | 6.8u 100V | `Capacitor_THT:C_Rect_L18.0mm_W11.0mm_P15.00mm_FKS3_FKP3` |
| C108 | 6.8u 100V | `Capacitor_THT:C_Rect_L18.0mm_W11.0mm_P15.00mm_FKS3_FKP3` |
| C109 | 6.8u 100V | `Capacitor_THT:C_Rect_L18.0mm_W11.0mm_P15.00mm_FKS3_FKP3` |
| C110 | 6.8u 100V | `Capacitor_THT:C_Rect_L18.0mm_W11.0mm_P15.00mm_FKS3_FKP3` |
| C111 | 6.8u 100V | `Capacitor_THT:C_Rect_L18.0mm_W11.0mm_P15.00mm_FKS3_FKP3` |
| C112 | 1u | `Capacitor_SMD:C_1206_3216Metric` |
| C113 | 1u | `Capacitor_SMD:C_1206_3216Metric` |
| C114 | 1u | `Capacitor_SMD:C_1206_3216Metric` |
| C115 | 1u | `Capacitor_SMD:C_1206_3216Metric` |
| C116 | 1n | `Capacitor_SMD:C_0603_1608Metric` |
| C117 | 1n | `Capacitor_SMD:C_0603_1608Metric` |
| C118 | 1n | `Capacitor_SMD:C_0603_1608Metric` |
| D1 | SS1150 | `Diode_SMD:D_SMA` |
| D2 | RED | `LED_SMD:LED_0603_1608Metric` |
| D3 | GREEN | `LED_SMD:LED_0603_1608Metric` |
| D4 | BLUE | `LED_SMD:LED_0603_1608Metric` |
| D5 | GREEN | `LED_SMD:LED_0603_1608Metric` |
| D6 | SMAJ12A | `Diode_SMD:D_SMA` |
| D7 | MMSZ5231B | `Diode_SMD:D_SOD-123` |
| D8 | SS1150 | `Diode_SMD:D_SMA` |
| D9 | SS1150 | `Diode_SMD:D_SMA` |
| FB1 | BLM18AG102SN1D | `Inductor_SMD:L_0603_1608Metric` |
| FB2 | BLM18AG102SN1D | `Inductor_SMD:L_0603_1608Metric` |
| FB3 | BLM18AG102SN1D | `Inductor_SMD:L_0603_1608Metric` |
| FB4 | BLM18AG102SN1D | `Inductor_SMD:L_0603_1608Metric` |
| FB5 | BLM18AG102SN1D | `Inductor_SMD:L_0603_1608Metric` |
| J1 | USB_A | `Connector_USB:USB_A_CNCTech_1001-011-01101_Horizontal` |
| J2 | 12V OUT | `besc_g2:AMASS_XT30U-M_1x02_P5.0mm_Vertical` |
| J3 | RC_PWM | `Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical` |
| J4 | THROTTLE | `Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical` |
| J5 | THROTTLE2_BRAKE | `Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical` |
| J6 | UART | `Connector_PinHeader_2.54mm:PinHeader_1x05_P2.54mm_Vertical` |
| J7 | PHASE_W | `besc_g2:8awg_wirepad` |
| J8 | IGNITION | `Connector_PinHeader_2.54mm:PinHeader_1x02_P2.54mm_Vertical` |
| J9 | PHASE_U | `besc_g2:8awg_wirepad` |
| J10 | PHASE_V | `besc_g2:8awg_wirepad` |
| J11 | +72V | `besc_g2:8awg_wirepad` |
| J12 | GND | `besc_g2:8awg_wirepad` |
| J13 | +72V | `besc_g2:8awg_wirepad` |
| J14 | GND | `besc_g2:8awg_wirepad` |
| J16 | MOTOR_SENSOR | `Connector_PinHeader_2.54mm:PinHeader_1x06_P2.54mm_Vertical` |
| J17 | SWD | `Connector_PinHeader_2.54mm:PinHeader_1x05_P2.54mm_Vertical` |
| J18 | CAN | `Connector_Hirose:Hirose_DF63M-4P-3.96DSA_1x04_P3.96mm_Vertical` |
| L1 | 33u | `besc_g2:WE-HCF-2013` |
| NT1 | NetTie_2 | `NetTie:NetTie-2_SMD_Pad0.5mm` |
| NT2 | NetTie_2 | `NetTie:NetTie-2_SMD_Pad0.5mm` |
| NT3 | NetTie_2 | `NetTie:NetTie-2_SMD_Pad0.5mm` |
| Q1 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q2 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q3 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q4 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q5 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q6 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q7 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q8 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q9 | FDMS86252L | `besc_g2:TDSON-8-MOS` |
| Q10 | BSC110N15NS5 | `besc_g2:TDSON-8-MOS` |
| Q11 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q12 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q13 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q14 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q15 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q16 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q17 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q18 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q19 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q20 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q21 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q22 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q23 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q24 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q25 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| Q26 | AOT2500L | `besc_g2:TO-220-3_hor_tabup` |
| R1 | 33R | `Resistor_SMD:R_0603_1608Metric` |
| R2 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R3 | 33R | `Resistor_SMD:R_0603_1608Metric` |
| R4 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R5 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R6 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R7 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R8 | 2k2 | `Resistor_SMD:R_0603_1608Metric` |
| R9 | 2k2 | `Resistor_SMD:R_0603_1608Metric` |
| R10 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R11 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R12 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R13 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R14 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R15 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R16 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R17 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R18 | 0.2mR | `besc_g2:R_3920_Shunt` |
| R19 | 150k | `Resistor_SMD:R_0805_2012Metric` |
| R20 | 3k24 | `Resistor_SMD:R_0603_1608Metric` |
| R21 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R22 | 150k | `Resistor_SMD:R_0805_2012Metric` |
| R23 | 3k24 | `Resistor_SMD:R_0603_1608Metric` |
| R24 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R25 | 1k | `Resistor_SMD:R_0603_1608Metric` |
| R26 | 1k | `Resistor_SMD:R_0603_1608Metric` |
| R27 | 1k | `Resistor_SMD:R_0603_1608Metric` |
| R28 | 2k2 | `Resistor_SMD:R_0603_1608Metric` |
| R29 | 2k2 | `Resistor_SMD:R_0603_1608Metric` |
| R30 | 2k2 | `Resistor_SMD:R_0603_1608Metric` |
| R31 | 80k6 | `Resistor_SMD:R_0603_1608Metric` |
| R32 | 30k1 | `Resistor_SMD:R_0603_1608Metric` |
| R33 | 330R | `Resistor_SMD:R_0603_1608Metric` |
| R34 | 80k6 | `Resistor_SMD:R_0603_1608Metric` |
| R35 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R36 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R37 | 1M | `Resistor_SMD:R_0805_2012Metric` |
| R38 | 9k1 | `Resistor_SMD:R_0603_1608Metric` |
| R39 | 71k5 | `Resistor_SMD:R_0603_1608Metric` |
| R40 | 255k | `Resistor_SMD:R_0603_1608Metric` |
| R41 | 80k6 | `Resistor_SMD:R_0603_1608Metric` |
| R42 | 60k4 | `Resistor_SMD:R_0603_1608Metric` |
| R43 | 4k32 | `Resistor_SMD:R_0603_1608Metric` |
| R44 | 2k2 | `Resistor_SMD:R_0603_1608Metric` |
| R45 | 2k2 | `Resistor_SMD:R_0603_1608Metric` |
| R46 | 2k2 | `Resistor_SMD:R_0603_1608Metric` |
| R47 | 4k7 | `Resistor_SMD:R_0603_1608Metric` |
| R48 | 4k7 | `Resistor_SMD:R_0603_1608Metric` |
| R49 | 4k7 | `Resistor_SMD:R_0603_1608Metric` |
| R50 | 0R | `Resistor_SMD:R_0603_1608Metric` |
| R51 | 30k1 | `Resistor_SMD:R_0805_2012Metric` |
| R52 | 30k1 | `Resistor_SMD:R_0805_2012Metric` |
| R53 | 60R4 | `Resistor_SMD:R_0603_1608Metric` |
| R54 | 60R4 | `Resistor_SMD:R_0603_1608Metric` |
| R55 | 1M | `Resistor_SMD:R_0603_1608Metric` |
| R56 | 24R | `Resistor_SMD:R_0603_1608Metric` |
| R57 | 24R | `Resistor_SMD:R_0603_1608Metric` |
| R58 | 2k2 | `Resistor_SMD:R_0603_1608Metric` |
| R59 | 2k2 | `Resistor_SMD:R_0603_1608Metric` |
| R60 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R61 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R62 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R63 | 0.2mR | `besc_g2:R_3920_Shunt` |
| R64 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R65 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R66 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R67 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R68 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R69 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R70 | 150k | `Resistor_SMD:R_0805_2012Metric` |
| R71 | 3k24 | `Resistor_SMD:R_0603_1608Metric` |
| R72 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R73 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R74 | 2k2 | `Resistor_SMD:R_0603_1608Metric` |
| R75 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R76 | 2k2 | `Resistor_SMD:R_0603_1608Metric` |
| R77 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R78 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R79 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R80 | 0.2mR | `besc_g2:R_3920_Shunt` |
| R81 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R82 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R83 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R84 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R85 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R86 | 10R | `Resistor_SMD:R_0805_2012Metric` |
| R87 | 150k | `Resistor_SMD:R_0805_2012Metric` |
| R88 | 3k24 | `Resistor_SMD:R_0603_1608Metric` |
| R89 | 1R | `Resistor_SMD:R_1206_3216Metric` |
| R90 | 1R | `Resistor_SMD:R_1206_3216Metric` |
| R91 | 1R | `Resistor_SMD:R_1206_3216Metric` |
| R92 | 1R | `Resistor_SMD:R_1206_3216Metric` |
| R93 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R94 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R95 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R96 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R97 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R98 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R99 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R100 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R101 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R102 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R103 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R104 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R105 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R106 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R107 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R108 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R109 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R110 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R111 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R112 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R113 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R114 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R115 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R116 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R117 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R118 | 10k | `Resistor_SMD:R_0603_1608Metric` |
| R119 | 1k | `Resistor_SMD:R_0603_1608Metric` |
| R120 | 1k | `Resistor_SMD:R_0603_1608Metric` |
| R121 | 1k | `Resistor_SMD:R_0603_1608Metric` |
| R122 | 2R2 | `Resistor_SMD:R_1206_3216Metric` |
| R123 | 2R2 | `Resistor_SMD:R_1206_3216Metric` |
| R124 | 2R2 | `Resistor_SMD:R_1206_3216Metric` |
| R125 | 60R4 | `Resistor_SMD:R_0603_1608Metric` |
| R126 | 60R4 | `Resistor_SMD:R_0603_1608Metric` |
| R127 | 60R4 | `Resistor_SMD:R_0603_1608Metric` |
| R128 | 60R4 | `Resistor_SMD:R_0603_1608Metric` |
| R129 | 60R4 | `Resistor_SMD:R_0603_1608Metric` |
| R130 | 60R4 | `Resistor_SMD:R_0603_1608Metric` |
| R131 | 60R4 | `Resistor_SMD:R_0603_1608Metric` |
| R132 | 60R4 | `Resistor_SMD:R_0603_1608Metric` |
| R133 | 60R4 | `Resistor_SMD:R_0603_1608Metric` |
| TH1 | 10k NTC | `Resistor_SMD:R_0603_1608Metric` |
| U1 | STM32F405RGT6 | `Package_QFP:LQFP-64_10x10mm_P0.5mm` |
| U2 | LTC7801EUFD#PBF | `Package_DFN_QFN:QFN-24-1EP_4x5mm_P0.5mm_EP2.65x3.65mm` |
| U3 | UCC21520DW | `Package_SO:SOIC-16W_7.5x10.3mm_P1.27mm` |
| U4 | TCAN332G | `Package_SO:SOIC-8_3.9x4.9mm_P1.27mm` |
| U5 | UCC21520DW | `Package_SO:SOIC-16W_7.5x10.3mm_P1.27mm` |
| U6 | INA240A1D | `Package_SO:SOIC-8_3.9x4.9mm_P1.27mm` |
| U9 | R-78E5.0-0.5 | `Converter_DCDC:Converter_DCDC_RECOM_R-78E-0.5_THT` |
| U10 | LP5907MFX-3.3 | `Package_TO_SOT_SMD:SOT-23-5` |
| U12 | USBLC6-2SC6 | `Package_TO_SOT_SMD:SOT-23-6` |
| U13 | INA240A1D | `Package_SO:SOIC-8_3.9x4.9mm_P1.27mm` |
| U14 | UCC21520DW | `Package_SO:SOIC-16W_7.5x10.3mm_P1.27mm` |
| U15 | INA240A1D | `Package_SO:SOIC-8_3.9x4.9mm_P1.27mm` |
| Y2 | 32.768kHz | `Oscillator:Oscillator_SMD_Abracon_ASE-4Pin_3.2x2.5mm` |
| Y3 | 8MHz | `Oscillator:Oscillator_SMD_Abracon_ASE-4Pin_3.2x2.5mm` |

Total: 327 komponen.
