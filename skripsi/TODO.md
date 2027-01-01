# Todo yang dihapus sementara dari Bab 1-3

Nomor baris mengacu ke file sebelum dihapus.

- src/01-body/bab1.tex:74 Tegaskan batasan implementasi firmware: tahap yang sudah selesai pada saat laporan ini ditulis dan tahap yang menyusul (mis.\ pengujian penuh \gls{foc} menyusul setelah firmware selesai).
- src/01-body/bab2.tex:59 Tambahkan referensi ilmiah tentang interpolasi posisi dari sensor Hall untuk \gls{foc}
- src/01-body/bab2.tex:263 Tambahkan 3--5 penelitian ilmiah terkait pengendali \gls{bldc} dengan sensor Hall, atau interpolasi posisi Hall
- src/01-body/bab3.tex:7 (kalimat penjelas) Angka yang diberi tanda catatan (\f{todo}) menunggu data dari motor, \f{datasheet}, atau hasil pengukuran.
- src/01-body/bab3.tex:86 [todo] Faktor daya motor, $\cos\varphi$ & 0,95 (asumsi) & Ganti dengan data motor \f{[todo]} \\
- src/01-body/bab3.tex:90 [todo] Frekuensi \gls{pwm}, $f_{sw}$ & 20 kHz (usulan) & Final setelah rugi \f{switching} dan suhu diverifikasi \f{[todo]} \\
- src/01-body/bab3.tex:201 ukur $t_r$ dan $t_f$ pada prototipe
- src/01-body/bab3.tex:223 tambahkan suku $I_q\,t_{on}$ setelah $t_{on,\max}$ ditetapkan
- src/01-body/bab3.tex:232 Verifikasi di skematik bahwa pin REF INA240 dirancang mengarah ke 1,65 V dan ukur nilainya.
- src/01-body/bab3.tex:270 pastikan tipe sensor pada unit motor: resistansi pin suhu ke \f{ground} pada suhu ruang harus sekitar 1~k$\Omega$
- src/01-body/bab3.tex:280 ambil dari \f{datasheet} kapasitor, dan perhitungkan bahwa kapasitor film menanggung sebagian komponen frekuensi tinggi
- src/01-body/bab3.tex:294 Tentukan bahan dan sumber \f{busbar} (tembaga murni atau kawat), dan konfirmasi pemetaan referensi J11--J14 antara skematik dan \gls{pcb}.
- src/01-body/bab3.tex:352 ukur induktansi antarterminal pada beberapa posisi rotor untuk memastikan $L_d \neq L_q$
- src/01-body/bab3.tex:397 tetapkan nilai ambang lewat pengujian
- src/01-body/bab3.tex:556 sesuaikan dengan akurasi alat ukur
- src/01-body/bab3.tex:628 Isi kolom ketersediaan alat di laboratorium (ada atau pinjam atau beli), lalu catat akurasi tiap alat untuk perhitungan ketidakpastian.

## Todo bawaan template (dihapus sementara)

- thesis.tex:64 Silakan ganti pesan ini dengan pendahuluan kata pengantar Anda.
- src/01-body/bab4.tex:8 Sejatinya bab ini digunakan untuk membahas inti penelitian. Sesuaikan dengan kebutuhan, misalnya bab empat digunakan untuk penjelasan implementasi sistem.
- src/01-body/bab5.tex:6 Sejatinya bab ini digunakan untuk membahas inti penelitian Anda. Bab lima pada tugas akhir S1 umumnya merupakan pembahasan analisis dari penelitian. Namun, sekali lagi, sesuaikan dengan kebutuhan Anda. Tesis atau disertasi tentunya berbeda dengan skripsi.
- src/99-backMatter/lampiran.tex:5 Silakan hapus lampiran ini ketika Anda mulai menggunakan \textit{template}.
- src/99-backMatter/lampiran.tex:149 Isi subbab ini sesuai keperluan Anda. Anda bisa membuat lebih dari satu judul lampiran, dan tentunya lebih dari satu subbab.

## Sumber gambar Bab 2

- Cantumkan sitasi Gambar 2.1 (assets/pics/vektor_sixstep_hall.png), lalu cocokkan keterangan di 2.3.1 dengan sumbernya.
- Cantumkan sitasi Gambar 2.2 (assets/pics/kerangka_abc_alphabeta_dq.png).

## Field weakening

Masuk ruang lingkup sejak 2027-01-01 (sebelumnya dikecualikan di Bab 1). Rancangan di Subbab 3.4 "Field Weakening", pengujian di Subbab 3.5. Firmware ada di `software/firmware`, lolos uji di PC, belum diuji di papan.

- [ ] Ukur $\lambda_m$ dan $p$ (uji back-EMF), lalu hitung base speed dan batas kecepatan dalam rpm.
- [ ] Tetapkan $V_{aman}$ (di bawah rating kapasitor DC-link 100 V).
- [ ] Cari referensi untuk metode field weakening dengan umpan balik tegangan (Subbab 3.4.3 belum bersitasi).
- [ ] Tetapkan rasio ambang $k_v$, lalu tala $K_{p,fw}$ dan $K_{i,fw}$.
- [ ] Tetapkan $I_{d,max}$; tanyakan batas demagnetisasi ke penjual motor.
- [ ] Kalibrasi posisi transisi Hall sebelum field weakening diaktifkan.
- [x] Firmware: batas kecepatan, clamp $i_d^*$, pembatas $i_q^*$, dan proteksi overvoltage bus.
- [ ] Samakan naskah dengan firmware: dead time 400 ns (naskah 100 ns) dan batas tegangan 0,95 Vdc/sqrt(3) (naskah Vdc/sqrt(3)).
- [ ] Samakan deck sempro dengan ruang lingkup baru.
