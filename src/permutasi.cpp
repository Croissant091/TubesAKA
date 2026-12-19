#include "permutasi.h"

#include <chrono>
#include <cmath>

void tukar(int& a, int& b) {
    int temp = a;
    a = b;
    b = temp;
}

void resetHasil(HasilEksekusi& hasil) {
    hasil.total_checked = 0;
    hasil.total_feasible = 0;
    hasil.elapsed_ms = 0.0;
    hasil.found = false;
    hasil.ada_rute_terbaik = false;
    hasil.rute_terbaik = RuteRingkas();
    hasil.rute_pertama_cocok = RuteRingkas();
    hasil.jumlah_sampel = 0;
}

double hitungJarakHaversine(const Destinasi& a, const Destinasi& b) {
    const double PI = 3.14159265358979323846;
    const double R = 6371.0;

    double lat1 = a.lat * PI / 180.0;
    double lat2 = b.lat * PI / 180.0;
    double dlat = (b.lat - a.lat) * PI / 180.0;
    double dlon = (b.lon - a.lon) * PI / 180.0;

    double s1 = std::sin(dlat / 2.0);
    double s2 = std::sin(dlon / 2.0);
    double h = s1 * s1 + std::cos(lat1) * std::cos(lat2) * s2 * s2;

    if (h < 0.0) {
        h = 0.0;
    }
    if (h > 1.0) {
        h = 1.0;
    }

    double c = 2.0 * std::atan2(std::sqrt(h), std::sqrt(1.0 - h));
    return R * c;
}

// Disesuaikan persis dengan signature di permutasi.h tanpa mengubah header.
// Karena dist_matrix bertipe const dan tidak menerima ActiveDest, fungsi ini
// tidak bisa mengisi matriks jarak. Di main.cpp, isi DistMatrix langsung
// dengan loop dan hitungJarakHaversine().
void createMatriksJarak(const PermArray& perm,
                        int n,
                        const DistMatrix& dist_matrix,
                        long long total_harga_tiket,
                        const EvaluasiConfig& config,
                        HasilEksekusi& hasil) {
    (void)perm;
    (void)n;
    (void)dist_matrix;
    (void)total_harga_tiket;
    (void)config;
    (void)hasil;
}

long long hitungTotalHargaTiket(const ActiveDest& data, int n) {
    if (n > MAX_N) {
        n = MAX_N;
    }

    long long total = 0;
    for (int i = 0; i < n; i++) {
        total = total + data[i].price;
    }
    return total;
}

bool evaluasiRute(const PermArray& perm,
                  int n,
                  const DistMatrix& dist_matrix,
                  long long total_harga_tiket,
                  const EvaluasiConfig& config,
                  HasilEksekusi& hasil) {
    if (n <= 0 || n > MAX_N) {
        return false;
    }

    // Hitung total jarak rute
    double total_jarak = 0.0;
    for (int i = 0; i < n - 1; i++) {
        total_jarak = total_jarak + dist_matrix[perm[i]][perm[i + 1]];
    }
    if (config.back && n > 1) {
        total_jarak = total_jarak + dist_matrix[perm[n - 1]][perm[0]];
    }

    // Hitung estimasi biaya (tiket + transport)
    long long biaya_transport = 0;
    if (config.tarif_per_km > 0.0) {
        biaya_transport = (long long)(total_jarak * config.tarif_per_km + 0.5);
    }
    long long total_biaya = total_harga_tiket + biaya_transport;

    hasil.totak_checked++;

    // Cek syarat budget dan jarak
    bool budget_ok = (config.max_budget <= 0) || (total_biaya <= config.max_budget);
    bool jarak_ok = (config.max_jarak <= 0.0) || (total_jarak <= config.max_jarak);

    if (!(budget_ok && jarak_ok)) {
        return false;
    }

    hasil.total_feasible++;

    std::size_t max_sampel = config.batas_sampel;
    if (max_sampel > (std::size_t)MAX_SAMPEL) {
        max_sampel = (std::size_t)MAX_SAMPEL;
    }

    bool lebih_baik = false;
    if (!hasil.ada_rute_terbaik) {
        lebih_baik = true;
    } else if (total_biaya < hasil.rute_terbaik.total_estimasi_biaya) {
        lebih_baik = true;
    } else if (total_biaya == hasil.rute_terbaik.total_estimasi_biaya &&
               total_jarak < hasil.rute_terbaik.total_jarak_km) {
        lebih_baik = true;
    }

    bool simpan_sampel = ((std::size_t)hasil.jumlah_sampel < max_sampel);

    if (!hasil.found || lebih_baik || simpan_sampel) {
        RuteRingkas rute;
        rute.urutan_idx = perm;
        rute.total_jarak_km = total_jarak;
        rute.total_price_tiket = total_harga_tiket;
        rute.total_estimasi_biaya = total_biaya;

        if (!hasil.found) {
            hasil.found = true;
            hasil.rute_pertama_cocok = rute;
        }
        if (lebih_baik) {
            hasil.ada_rute_terbaik = true;
            hasil.rute_terbaik = rute;
        }
        if (simpan_sampel) {
            hasil.sampel_rute[hasil.jumlah_sampel] = rute;
            hasil.jumlah_sampel++;
        }
    }

    return (config.mode == ModeUji::FILTER_BUDGET);
}

void runHeapsIteratif(const ActiveDest& data,
                      int n,
                      const DistMatrix& dist_matrix,
                      const EvaluasiConfig& config,
                      HasilEksekusi& hasil) {
    resetHasil(hasil);
    if (n <= 0 || n > MAX_N) {
        return;
    }

    long long total_harga_tiket = hitungTotalHargaTiket(data, n);
    PermArray perm;
    PermArray c;
    for (int i = 0; i < n; i++) {
        perm[i] = i;
        c[i] = 0;
    }

    auto mulai = std::chrono::high_resolution_clock::now();

    bool stop = evaluasiRute(perm, n, dist_matrix, total_harga_tiket, config, hasil);

    int i = 1;
    while (i < n && !stop) {
        if (c[i] < i) {
            if (i % 2 == 0) {
                tukar(perm[0], perm[i]);
            } else {
                tukar(perm[c[i]], perm[i]);
            }
            stop = evaluasiRute(perm, n, dist_matrix, total_harga_tiket, config, hasil);
            c[i]++;
            i = 1;
        } else {
            c[i] = 0;
            i++;
        }
    }

    auto selesai = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> durasi = selesai - mulai;
    hasil.elapsed_ms = durasi.count();
}

void heapsRekursif(int k,
                   PermArray& perm,
                   int n,
                   const DistMatrix& dist_matrix,
                   long long total_harga_tiket,
                   const EvaluasiConfig& config,
                   HasilEksekusi& hasil,
                   bool& stop) {
    if (stop) {
        return;
    }

    if (k == 1) {
        stop = evaluasiRute(perm, n, dist_matrix, total_harga_tiket, config, hasil);
        return;
    }

    heapsRekursif(k - 1, perm, n, dist_matrix, total_harga_tiket, config, hasil, stop);

    int i = 0;
    while (i < k - 1 && !stop) {
        if (k % 2 == 0) {
            tukar(perm[i], perm[k - 1]);
        } else {
            tukar(perm[0], perm[k - 1]);
        }
        heapsRekursif(k - 1, perm, n, dist_matrix, total_harga_tiket, config, hasil, stop);
        i++;
    }
}

void runHeapsRekursif(const ActiveDest& data,
                      int n,
                      const DistMatrix& dist_matrix,
                      const EvaluasiConfig& config,
                      HasilEksekusi& hasil) {
    resetHasil(hasil);
    if (n <= 0 || n > MAX_N) {
        return;
    }

    long long total_harga_tiket = hitungTotalHargaTiket(data, n);
    PermArray perm;
    for (int i = 0; i < n; i++) {
        perm[i] = i;
    }

    auto mulai = std::chrono::high_resolution_clock::now();

    bool stop = false;
    heapsRekursif(n, perm, n, dist_matrix, total_harga_tiket, config, hasil, stop);

    auto selesai = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> durasi = selesai - mulai;
    hasil.elapsed_ms = durasi.count();
}