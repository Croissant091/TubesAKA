# Tubes AKA — Optimasi Rute Paket Wisata (Heap's Algorithm)

Tugas Besar mata kuliah **Analisis Kompleksitas Algoritma** (Semester Ganjil 2026/2027), Telkom University.

Proyek ini mencari rute kunjungan wisata terbaik dari sejumlah kecil destinasi pada *Indonesia Tourism Destination Dataset* dengan mengevaluasi seluruh permutasi (`O(n!)`) memakai **Heap's Algorithm** dalam dua varian:

- **Iteratif** (`runHeapsIteratif`) — memakai array state `c[n]` dan loop.
- **Rekursif** (`runHeapsRekursif` / `heapsRekursif`) — memakai *call stack*.

Kedua varian menghasilkan urutan permutasi dan jumlah swap yang identik (`n! - 1` swap), sehingga perbandingan berfokus pada overhead loop + state array vs overhead rekursi.

## Struktur Folder

```
data/        dataset mentah dan bersih (437 destinasi, 5 kota)
script/      script pembersih dataset (Python)
include/     header C++ (dataset.h, permutasi.h, httplib.h)
src/         implementasi engine C++ (dataset.cpp, permutasi.cpp)
             + test_sanity.cpp, benchmark.cpp, server.cpp
web/         antarmuka web (index.html)
results/     hasil benchmark (benchmark_results.csv)
```

Antarmuka web ada di `web/` dan disajikan oleh `src/server.cpp` (HTTP backend berbasis `cpp-httplib`).

## Prasyarat

- Windows (PowerShell) atau lingkungan lain dengan `g++` C++17 (MinGW-w64 disarankan).
- Jalankan semua perintah dari root repositori (agar path `data/destinations_clean.csv` dan `results/` ditemukan).

## Build & Menjalankan Engine

```powershell
# Uji kebenaran (n = 1..5, fokus n = 3, 4, 5)
g++ -std=c++17 -O2 -Wall -Wextra -I include src/permutasi.cpp src/dataset.cpp src/test_sanity.cpp -o build/test_sanity.exe
.\build\test_sanity.exe

# Benchmark (default max_n = 10; bisa 1..11)
g++ -std=c++17 -O2 -Wall -Wextra -I include src/permutasi.cpp src/dataset.cpp src/benchmark.cpp -o build/benchmark.exe
.\build\benchmark.exe 11 results/benchmark_results.csv
```

## HTTP Backend & Web UI

```powershell
# Build server (Windows/MinGW, butuh -lws2_32)
g++ -std=c++17 -O2 -Wall -Wextra -I include src/server.cpp src/dataset.cpp src/permutasi.cpp -o build/server.exe -lws2_32

# Jalankan (port opsional, default 8080; hanya bind ke 127.0.0.1)
.\build\server.exe 8080
# lalu buka http://127.0.0.1:8080
```

Server menyajikan `web/index.html` sekaligus API JSON berikut:

| Endpoint | Body / Parameter | Keluaran |
|---|---|---|
| `GET /api/destinations` | `?city=Bandung` (opsional; kosong = semua) | `{ city, total, destinations: [...] }` |
| `POST /api/run` | `{ ids: [...], algo: "iteratif\|rekursif\|keduanya", mode: "exhaustive\|filter_budget", max_budget, max_jarak_km, tarif_per_km, kembali_ke_awal }` | `{ n, algo, mode, elapsed_ms, total_checked, total_feasible, ditemukan, iteratif, rekursif, best_route, sample_routes }` |
| `POST /api/benchmark` | `{ ids?: [...], max_n: 10, mode: "exhaustive\|filter_budget", repeats: 10, max_budget?, max_jarak_km? }` | `[ { n, mode, repeats, total_perms, iter_ms, rec_ms, iter_min_ms, iter_max_ms, rec_min_ms, rec_max_ms, checked_iter, checked_rec, konsisten } ]` |

Catatan:
- `/api/run` membatasi jumlah destinasi maksimal 11 (12! terlalu berat).
- Pada `/api/benchmark`, `filter_budget` memakai `max_budget`/`max_jarak_km` dari request; bila keduanya tidak dikirim, dipakai `max_budget = 1` (skenario terburuk). Untuk n ≥ 10 pengulangan dipaksa 1 kali.
- Contoh: `curl.exe "http://127.0.0.1:8080/api/destinations?city=Bandung"` atau
  `curl.exe -X POST -H "Content-Type: application/json" -d '{\"ids\":[1,2,3],\"algo\":\"keduanya\",\"mode\":\"exhaustive\"}' http://127.0.0.1:8080/api/run`.
- `web/index.html` sudah terhubung ke API di atas: simulasi rute memanggil `/api/run`, tabel dan grafik benchmark memanggil `/api/benchmark`, dan daftar destinasi per kota diambil dari `/api/destinations`. Chart.js disimpan lokal di `web/chart.umd.min.js` sehingga halaman tetap jalan tanpa internet.

## Cakupan Pengujian (`test_sanity.cpp`)

- `loadDatasetCSV` memuat 437 destinasi, `daftarKotaUnik` = 5 kota, `filterByKota` sesuai.
- Untuk `n = 1..5`:
  - jumlah permutasi yang dievaluasi tepat `n!`;
  - seluruh permutasi unik dan valid;
  - urutan dan hasil iteratif identik dengan rekursif (termasuk rute terbaik & sampel);
  - `filter_budget` *best case* = 1 pemeriksaan (langsung cocok);
  - `filter_budget` *worst case* = `n!` pemeriksaan (tidak ada rute lolos);
  - rumus estimasi biaya dan opsi `kembali_ke_awal`.

## Benchmark (`benchmark.cpp`)

Mode yang diukur untuk setiap `n`:

| Mode | Deskripsi | Jumlah permutasi diperiksa |
|---|---|---|
| `exhaustive` | Evaluasi seluruh permutasi | `n!` |
| `filter_best_case` | Batas jarak sangat longgar, rute pertama langsung lolos | 1 |
| `filter_worst_case` | Batas budget mustahil, tidak ada rute lolos | `n!` |

Catatan pengukuran:

- `std::chrono::steady_clock` membungkus penelusuran permutasi saja; matriks jarak dihitung di luar timer.
- `batas_sampel = 0` saat benchmark.
- Jumlah pengulangan: 30× untuk `n <= 6`, 20× (`n = 7`), 10× (`n = 8`), 3× (`n = 9`), 1× untuk `n >= 10`.
- Hasil diakumulasi (checksum) agar tidak dihapus optimasi `-O2`.

### Output Benchmark

Di layar, setiap sel menampilkan **rata-rata (min - max)** waktu satu eksekusi, dengan satuan otomatis (`us` untuk mikrodetik jika rata-rata < 1 ms, `ms` untuk milidetik), misalnya:

```
n   mode               rep  checked    iteratif (avg, min-max)         rekursif (avg, min-max)         rek/iter
10  exhaustive         1    3628800    32.871 (32.871 - 32.871) ms     48.694 (48.694 - 48.694) ms     1.481
```

Untuk `n <= 9` dengan beberapa pengulangan, rentang `min - max` memperlihatkan sebaran waktu antar-eksekusi.

### Kolom CSV (`results/benchmark_results.csv`)

`n, mode, total_perms, repeats, iter_avg_ms, iter_min_ms, iter_max_ms, rec_avg_ms, rec_min_ms, rec_max_ms, checked_iter, checked_rec, feasible_iter, feasible_rec, iter_us_per_route, rec_us_per_route, rec_over_iter`

- `iter_avg_ms`, `iter_min_ms`, `iter_max_ms`: rata-rata, minimum, dan maksimum waktu iteratif per eksekusi (ms).
- `rec_avg_ms`, `rec_min_ms`, `rec_max_ms`: rata-rata, minimum, dan maksimum waktu rekursif per eksekusi (ms).
- `checked_*`: jumlah permutasi yang benar-benar diperiksa.
- `*_us_per_route`: waktu rata-rata per permutasi yang diperiksa (mikrodetik).
- `rec_over_iter`: rasio `rec_avg_ms / iter_avg_ms` (> 1 berarti rekursif lebih lambat).

> Angka absolut bergantung pada perangkat; jalankan ulang benchmark final di satu laptop yang sama untuk laporan.
