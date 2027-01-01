# Firmware FOC sensor Hall + field weakening

Untuk PCB hasil revisi BESC-G2 (STM32F405). C murni dengan register CMSIS, tanpa HAL.

**Status: lolos kompilasi dan uji di PC. Belum pernah dijalankan di papan.**

## Susunan

| Folder | Isi |
|---|---|
| `core/` | Logika kendali tanpa hardware: `foc_math`, `svpwm`, `current_sense`, `current_ctrl`, `field_weakening`, `hall`, `protection`, `drive` (mesin status) |
| `drivers/` | `board` (clock, gate, watchdog), `pwm_tim1`, `adc`, `hall_tim3`, `uart3` |
| `app/` | `main` (ISR), `cli` (perintah dan telemetri), `temperature` |
| `config/` | `board_besc.h` (papan), `control_config.h` (konstanta), `motor_params.h` (motor dan batas) |
| `tests/` | Uji unit di PC. Model motornya memakai parameter karangan, bukan data QS165 |

Alur satu periode PWM (20 kHz), semuanya di `ADC_IRQHandler`:
TIM1 memicu ADC di tengah waktu hidup low-side, lalu `adc_read` → `hall_tim_read` → `drive_step` → `pwm_apply`.
Loop kecepatan dan field weakening berjalan tiap 20 periode (1 kHz).

## Build

```sh
cmake --preset host && cmake --build --preset host && ctest --preset host   # uji di PC
cmake --preset arm  && cmake --build --preset arm                           # build/arm/besc_foc.{elf,bin}
st-flash write build/arm/besc_foc.bin 0x8000000                             # lewat SWD (J17)
```

`st-flash` ada di paket `stlink`. BOOT0 terhubung ke ground, jadi hanya bisa lewat SWD.

## UART

J6, 500000 baud 8N1, level 3,3 V. Ketik `help`. `software/tools/log_uart.py` merekam telemetri ke CSV.
Kolom `status`: 0 offset_cal, 1 idle, 2 pwm_test, 3 id_hold, 4 open_loop, 5 hall_cal, 6 speed, 7 stopping, 8 fault.

## Urutan pengujian pertama

Jangan lanjut jika satu langkah belum benar. Siapkan tombol emergency stop.

1. **Daya bertahap, motor dilepas.** Pasang jumper J8 (IGNITION), karena tanpa itu konverter buck tidak hidup. Beri daya lewat input bus dengan power supply terbatas arus, naikkan perlahan sampai sekitar 24 V, lalu cek rail 12 V, 5 V, dan 3,3 V. Jangan memberi daya dari J2 atau pin 5 V J6, karena arusnya mengalir balik ke konverter. Gate tetap mati selama firmware idle. Flash lewat SWD, lalu cek `status`: offset ADC sekitar 2048 dan Vdc sesuai multimeter. Sambungkan konektor Hall saja, putar rotor dengan tangan. Jumlah `transisi` dalam satu putaran mekanik dibagi 6 adalah `pole_pairs`.
2. **Bentuk PWM, 24-30 V, motor dilepas.** Jalankan `pwm`. Ukur gate high-side dan low-side tiap fasa: 20 kHz, duty 50%, dan dead time. Pastikan kedua switch tidak pernah hidup bersamaan. Ukur Vgs high-side dengan probe diferensial. Jangan menjepit ground osiloskop ke fasa.
3. **Isi `r`, `ld`, `lq`, `pole_pairs`** dengan `set`. Nilai per fasa, satuan ohm dan henry (`set ld 50e-6`).
4. **Turunkan batas tegangan sebelum motor digerakkan dengan power supply.** Power supply tidak menyerap arus balik, jadi pengereman dapat menaikkan bus jauh di atas setelannya. Untuk supply 30 V, urutannya harus seperti ini:

   ```
   set v_regen_start 33
   set v_regen_end 36
   set v_safe 36
   set v_ov 40
   ```

   Supply harus tahan sekitar 40 V di keluarannya atau diberi dioda seri. Nilai ini hilang setelah reset, jadi ulangi setiap kali papan dinyalakan di meja uji. Untuk baterai, pakai nilai bawaan (reset papan).
5. **Sambungkan motor, `idhold`.** Bandingkan `id` dengan clamp meter pada fasa U. Tandanya harus sama.
6. **`ol 100`**, lalu **`cal`**. Salin keluaran `hall` ke `motor_params.h`.
7. **`run 300`**, naik bertahap. Lihat `isr_maks_us` di `status`, harus di bawah 25.
8. **Uji back-EMF**: `run`, lalu `coast`, ukur dengan osiloskop. Isi `lambda`.
9. **Naikkan tegangan bus** bertahap dan sesuaikan batas di langkah 4, baru jalankan skenario kecepatan.
10. **Field weakening paling akhir**: `run` mendekati base speed, `fw on`, lalu naikkan `speed` dan `fw_id_max` sedikit demi sedikit. Di dekat batas tegangan, low-side hanya hidup singkat (sekitar 2 us sebelum sampling), sehingga arus dapat terbaca terlalu kecil. Periksa sinyal `ISENSE_x_FILT` dengan osiloskop, dan turunkan `fw_kv` jika belum stabil saat sampling.

Jangan memasang breakpoint atau menghentikan CPU lewat debugger saat bus bertegangan.

## Yang perlu diketahui

- **Overcurrent hanya dideteksi software**, satu kali per 50 us. Papan tidak punya jalur trip ke MCU (PB12/BKIN kosong, PB7 hanya pull-up). Hubung singkat tidak tertangani, jadi sekring dan power supply terbatas arus wajib.
- **Kabel UART lepas tidak menghentikan motor.** Gunakan emergency stop.
- Batas bawaan sengaja rendah (10 A, trip 40 A). Ubah dengan `set` saat idle.
- `fault` terkunci sampai `clear`. Semua fault mematikan gate, termasuk saat field weakening, sehingga kecepatan acuan dibatasi dari `v_safe` dan `lambda`.
- Dead time 400 ns (`DEADTIME_NS`), bukan 100 ns dari resistor DT. Firmware VESC harus memakai nilai yang sama pada uji perbandingan.
- Tegangan dibatasi 0,95 Vdc/sqrt(3) (`MOD_MAX`) agar arus masih dapat diukur dengan shunt low-side.
- Sensor suhu motor nonaktif (`BOARD_TMOT_TYPE`) sampai tipenya dipastikan.
- CAN belum dibuat.
