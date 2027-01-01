# Skripsi – Kendali Motor BLDC

- `hardware/`  – desain PCB / skematik (KiCad)
  - `reference/` – referensi desain pihak ketiga (VESC 4.12 dari vedderb/bldc-hardware; BESC-G2 dari galpavlin/BESC-G2)
  - `design/`    – desain final: BESC-Revised R1.1 (KiCad 10)
- `software/`  – firmware & tooling
  - `reference/` – referensi firmware pihak ketiga (skadimoe9/Skripsi-BLDC-Motor-Control, FOC STM32F405)
  - `firmware/`  – kode kendali BLDC (FOC sensor Hall + field weakening; lolos uji di PC, belum diuji di papan)
  - `tools/`     – script bantu (logging, plotting, dll.)
  - `docs/`      – catatan software
- `skripsi/`   – naskah skripsi LaTeX (template uithesis UI); kompilasi: `cd skripsi && latexmk -pdf thesis.tex`
- `docs/`      – laporan, presentasi, gambar
