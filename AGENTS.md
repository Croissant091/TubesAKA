# Konteks Proyek — Tubes AKA (Permutasi Paket Wisata)

## 1. Identitas & Ketentuan Tugas Besar
- **Mata Kuliah:** Analisis Kompleksitas Algoritma (Semester Ganjil 2026/2027), Telkom University.
- **Topik:** Generate Permutasi/Kombinasi — kelas kompleksitas `O(n!)` — domain Pariwisata.
- **Deskripsi Topik:** Menyusun kemungkinan kombinasi paket wisata dari sejumlah kecil destinasi berdasarkan *Indonesia Tourism Destination Dataset* (Kaggle: https://www.kaggle.com/datasets/aprabowo/indonesia-tourism-destination).
- **Penegasan Istilah:** Meskipun deskripsi menyebut "kombinasi", implementasi wajib menggunakan **permutasi penuh** karena urutan kunjungan memengaruhi total jarak tempuh rute (`O(n!)`, bukan kombinasi subset `O(2^n)`).
- **Repositori:** https://github.com/Croissant091/TubesAKA
- **Anggota (3 orang):**
  1. Anas Abdurrahim (103012500258)
  2. Zayid (NIM belum lengkap di Docs, tercatat `103012500`)
  3. Yurep (NIM belum lengkap di Docs, tercatat `103012500`)
- **Nama Kelompok di Docs:** `Itunyalah` (sementara, belum difinalisasi).

### 5 Fitur Wajib Aplikasi
1. Antarmuka utama.
2. Pilihan algoritma: iteratif, rekursif.
3. Pengaturan ukuran input (`n`).
4. Tabel perbandingan running time iteratif vs rekursif.
5. Visualisasi grafik running time.

### 7 Bagian Wajib Laporan
1. Judul laporan (memuat masalah dan algoritma yang dipilih).
2. Nama anggota.
3. Deskripsi studi kasus permasalahan.
4. Deskripsi algoritma iteratif dan rekursif.
5. Grafik perbandingan running time.
6. Analisis perbandingan kedua algoritma.
7. Referensi.

### Bobot Penilaian
- Implementasi algoritma iteratif: **25%**
- Implementasi algoritma rekursif: **25%**
- Penggunaan berbagai ukuran input (mencakup *best case* & *worst case*): **15%**
- Grafik running time: **10%**
- Analisis perbandingan: **15%**
- Kualitas presentasi dan laporan: **10%**

## 2. Keputusan Teknis & Arsitektur
- **Lingkungan:** Windows PowerShell (`D:\AKA TUBES\TubesAka`), MinGW `g++`, C++17 (`-std=c++17 -O2 -Wall -Wextra`).
- **Stack:** Backend C++ (`cpp-httplib`, link `-lws2_32` di Windows) + Frontend Web ringan HTML, CSS, JavaScript, dan Chart.js (opsi skala linear vs logaritmik serta ekspor PNG/CSV).
- **Pasangan Algoritma:** **Heap's Algorithm Iteratif vs Rekursif** (manual, dilarang memakai `std::next_permutation()`).
  - Jumlah swap identik: `n! - 1`.
  - Urutan permutasi identik.
  - Fokus analisis: membandingkan overhead loop dan array state `c[n]` terhadap *call stack* rekursi.
- **Batas Ukuran Input:** `n = 1` hingga `10` atau `11` destinasi (contoh `10.000` di panduan tidak mungkin dicapai untuk `O(n!)`). Jangan menyimpan seluruh `n!` permutasi ke RAM; lakukan evaluasi *on-the-fly*.
- **Fungsi Evaluasi Rute:**
  - Total jarak menggunakan rumus **Haversine** (`Lat`, `Long`), dengan opsi `kembali_ke_awal`.
  - Total harga tiket (`Price`) konstan untuk seluruh urutan; estimasi biaya total dihitung sebagai `total_price_tiket + round(total_jarak_km * tarif_per_km)`.
  - Kolom `Rating` sudah dimuat dan dapat ditampilkan sebagai rata-rata rating rute di UI.
- **Mode Pengujian:**
  - `exhaustive`: memeriksa seluruh `n!` permutasi (`Theta(n!)`, atau `Theta(n * n!)` termasuk evaluasi jarak).
  - `filter_budget`: *early stop* saat rute pertama yang memenuhi batas jarak/biaya ditemukan (`O(n)` *best case* saat langsung cocok di awal, `O(n!)` *worst case* saat tidak ada atau ditemukan di akhir).
- **Pengukuran Waktu:** `std::chrono::steady_clock` tepat sebelum dan sesudah pemanggilan algoritma; matriks jarak `n x n` dihitung sebelum timer dimulai; `batas_sampel = 0` saat benchmark; ulangi 20–50 kali untuk `n` kecil; pastikan hasil akhir tetap dipakai agar tidak dihapus optimasi `-O2`.

## 3. Aturan Kode C++ (Wajib)
- Gunakan `std::array` dengan konstanta `constexpr` di modul inti (hindari `std::vector` di mesin algoritma):
  - `MAX_DESTINASI = 500`, `MAX_N = 15`, `MAX_SAMPEL = 120`, `MAX_KOTA = 15` (dataset berisi 437 baris dan 5 kota).
- **Dilarang** menaruh `using namespace std;` di file header (`.h`); hanya diperbolehkan di file `.cpp`.
- **Dilarang** menggunakan variabel global; kirim seluruh state lewat parameter atau referensi.
- **Dilarang** menggunakan `break` maupun `continue` di dalam loop; gunakan flag boolean dan kondisi majemuk.
- Gunakan parameter jumlah elemen aktif (`n`, `jumlah_data`, `jumlah_sampel`) dan inisialisasi `{}` pada array agar perbandingan `==` dan `std::set` tidak terganggu nilai sisa.

## 4. Dataset
- Sumber mentah: `data/tourism_with_id.csv` (365.796 byte). File `tourism_rating.csv` dan `user.csv` tidak dipakai; `package_tourism.csv` opsional untuk preset demo.
- Dataset bersih: `data/destinations_clean.csv` (33.522 byte, **437 baris bersih, 0 dilewati**), dihasilkan oleh `script/clean_dataset.py` (folder bernama `script`, tanpa huruf `s`).
- Header `destinations_clean.csv`: `Place_Id,Place_Name,Category,City,Price,Rating,Lat,Long` (koma dalam teks telah dibersihkan, `Description` dan `Time_Minutes` dibuang).
- Kota unik (5 kota): Jakarta, Bandung, Semarang, Yogyakarta, Surabaya.

## 5. Rencana Kontrak API JSON
- `GET /api/destinations?city=Bandung` — daftar destinasi per kota.
- `POST /api/run` — input `{ "ids": [...], "algo": "iteratif|rekursif|keduanya", "mode": "exhaustive|filter_budget", "max_budget": 0, "max_jarak_km": 0, "tarif_per_km": 0, "kembali_ke_awal": true }` → output `{ elapsed_ms, total_checked, total_feasible, ditemukan, best_route, sample_routes }`.
- `POST /api/benchmark` — input `{ "ids": [...], "max_n": 10, "mode": "exhaustive|filter_budget", "repeats": 10 }` → output array `{ n, iter_ms, rec_ms, total_perms }`.

## 6. Struktur & Status Repositori Saat Ini
- **Branch aktif:** `enginecpp` (dipisahkan dari `main`; UI/web dikerjakan anggota lain di branch `web`).
- **File yang sudah ada di `enginecpp`:**
  - `.gitignore` (mengabaikan `*.exe`, `*.o`, `*.obj`, `build/`)
  - `README.md` (sudah terisi: deskripsi, cara build/run engine, cakupan uji, format benchmark & CSV)
  - `data/tourism_with_id.csv` dan `data/destinations_clean.csv`
  - `script/clean_dataset.py`
  - `include/dataset.h` dan `include/permutasi.h` (konstanta `constexpr`, struct, alias array, deklarasi fungsi)
  - `src/dataset.cpp` (loader CSV + filter kota + pilihById; helper internal via anonymous namespace)
  - `src/permutasi.cpp` (Haversine, `createMatriksJarak`, evaluasi rute, Heap iteratif & rekursif; timer `steady_clock`)
  - `src/test_sanity.cpp` (115 pengujian: n=1..5, fokus n=3/4/5; exhaustive, best case, worst case)
  - `src/benchmark.cpp` (n=1..11; mode `exhaustive`, `filter_best_case`, `filter_worst_case`; output rata-rata + min–max; ekspor CSV)
  - `results/benchmark_results.csv` (hasil run n=1..11, kolom `*_avg_ms`, `*_min_ms`, `*_max_ms`, `checked_*`, `feasible_*`, `*_us_per_route`, `rec_over_iter`)
- **Hasil verifikasi engine terakhir:**
  - Kompilasi `g++ -std=c++17 -O2 -Wall -Wextra` bersih tanpa warning untuk semua file engine + tes + benchmark.
  - `build/test_sanity.exe`: 115 lulus, 0 gagal.
  - `build/benchmark.exe 11 results/benchmark_results.csv`: hasil iteratif vs rekursif identik, validasi jumlah pemeriksaan sesuai, durasi total ±5 detik.
  - Audit aturan lolos: tidak ada `std::next_permutation()`, `break`/`continue`, `using namespace std;` di header, variabel global, maupun `high_resolution_clock`.
- **Belum tersedia di `enginecpp`:** `include/httplib.h`, `src/server.cpp`, folder `web/` (`index.html`, `style.css`, `app.js`). (Catatan: setelah `git fetch`, `origin/web` masih berisi engine hasil merge PR #1 dan belum memuat file web/server.)
- **Dokumen Laporan:** Google Docs `Laporan AKA` masih memuat kerangka bekas Tubes Struktur Data (MLL/BST bengkel, BAB 7 hilang pada isi, referensi Struktur Data) dan harus dirombak total menjadi 8 BAB AKA setelah angka benchmark final tersedia.

## 7. Roadmap 6 Fase & Tugas Terdekat
- **Fase 1 — Kunci Keputusan:** Selesai.
- **Fase 2 — Repo & Dataset:** Selesai untuk engine (`README.md` terisi, `results/` tersedia). `web/` menunggu branch `web`.
- **Fase 3 — Engine C++:** Selesai. Audit & perbaikan blocker (`total_checked`, `createMatriksJarak`, `steady_clock`, inisialisasi `{}`), `src/test_sanity.cpp` lulus 115/115, `src/benchmark.cpp` + `results/benchmark_results.csv` (n=1..11) sudah dibuat dan divalidasi.
- **Fase 4 — HTTP Backend & Web UI:** Belum. Tambahkan `include/httplib.h`, bangun `src/server.cpp` (link `-lws2_32`) yang memanggil `dataset.cpp` + `permutasi.cpp`, dan integrasikan dengan `web/` (`index.html`, `style.css`, `app.js` + Chart.js) di branch `web` sesuai kontrak API di bagian 5.
  - Catatan: format CSV benchmark memakai kolom `iter_avg_ms`/`iter_min_ms`/`iter_max_ms` dan `rec_avg_ms`/`rec_min_ms`/`rec_max_ms`; respons `POST /api/benchmark` tetap mengikuti kontrak `{ n, iter_ms, rec_ms, total_perms }` (bisa memakai nilai rata-rata).
- **Fase 5 — Rombak Laporan Docs:** Lengkapi cover (judul, kelas, kelompok, NIM) dan ganti seluruh BAB menjadi format AKA berdasarkan hasil eksperimen asli, termasuk penjelasan matematis mengapa `n` tidak dapat mencapai `10.000`.
- **Fase 6 — Finalisasi:** Jalankan ulang benchmark final di satu laptop yang sama, masukkan data/grafik/screenshot ke laporan dan slide, perbarui Daftar Isi, lalu verifikasi terhadap rubrik penilaian.