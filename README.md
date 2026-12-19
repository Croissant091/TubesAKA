# Tubes AKA — Optimasi Rute Paket Wisata (Heap's Algorithm)

Tugas Besar mata kuliah **Analisis Kompleksitas Algoritma** (Semester Ganjil 2026/2027), Telkom University.

Proyek ini mencari rute kunjungan wisata terbaik dari sejumlah kecil destinasi pada *Indonesia Tourism Destination Dataset* dengan mengevaluasi seluruh permutasi (`O(n!)`) memakai **Heap's Algorithm** dalam dua varian:

- **Iteratif** (`runHeapsIteratif`) — memakai array state `c[n]` dan loop.
- **Rekursif** (`runHeapsRekursif` / `heapsRekursif`) — memakai *call stack*.

Kedua varian menghasilkan urutan permutasi dan jumlah swap yang identik (`n! - 1` swap), sehingga perbandingan berfokus pada overhead loop + state array vs overhead rekursi.

> **Status branch `main`:** branch ini berisi ringkasan proyek dan dataset mentah. Implementasi engine C++ ada di branch `enginecpp`, sedangkan antarmuka web ada di branch `web`. Setelah seluruh branch digabung, petunjuk build di bawah ini berlaku langsung dari `main`.

## Struktur Folder

```
data/        dataset mentah dan bersih (437 destinasi, 5 kota)
script/      script pembersih dataset (Python)
include/     header C++ (dataset.h, permutasi.h)
src/         implementasi engine C++ (dataset.cpp, permutasi.cpp)
             + test_sanity.cpp, benchmark.cpp
results/     hasil benchmark (benchmark_results.csv)
```

Folder `web/` dan backend HTTP dikerjakan di branch terpisah (`web`).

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
