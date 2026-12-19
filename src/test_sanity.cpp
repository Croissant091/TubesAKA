#include "dataset.h"
#include "permutasi.h"

#include <cmath>
#include <iostream>
#include <set>
#include <string>

namespace {

struct StatistikUji {
    int lulus;
    int gagal;
};

void catat(StatistikUji& stat, bool kondisi, const std::string& nama) {
    if (kondisi) {
        stat.lulus++;
        std::cout << "[PASS] " << nama << "\n";
    } else {
        stat.gagal++;
        std::cout << "[FAIL] " << nama << "\n";
    }
}

long long faktorial(int n) {
    long long hasil = 1;
    for (int i = 2; i <= n; i++) {
        hasil = hasil * i;
    }
    return hasil;
}

bool adalahPermutasiValid(const PermArray& perm, int n) {
    bool sudah_ada[MAX_N] = {};
    bool valid = true;

    for (int i = 0; i < n; i++) {
        int nilai = perm[i];
        if (nilai < 0 || nilai >= n || sudah_ada[nilai]) {
            valid = false;
        } else {
            sudah_ada[nilai] = true;
        }
    }

    return valid;
}

bool hampirSama(double a, double b) {
    double selisih = std::fabs(a - b);
    double skala = std::fmax(1.0, std::fmax(std::fabs(a), std::fabs(b)));
    return selisih <= 1e-9 * skala;
}

EvaluasiConfig buatConfig(ModeUji mode,
                          long long max_budget,
                          double max_jarak,
                          double tarif_per_km,
                          std::size_t batas_sampel,
                          bool back) {
    EvaluasiConfig config{};
    config.mode = mode;
    config.max_budget = max_budget;
    config.max_jarak = max_jarak;
    config.tarif_per_km = tarif_per_km;
    config.batas_sampel = batas_sampel;
    config.back = back;
    return config;
}

bool hasilKonsisten(const HasilEksekusi& a, const HasilEksekusi& b, int n) {
    bool sama = true;

    if (a.total_checked != b.total_checked) {
        sama = false;
    }
    if (a.total_feasible != b.total_feasible) {
        sama = false;
    }
    if (a.found != b.found) {
        sama = false;
    }
    if (a.ada_rute_terbaik != b.ada_rute_terbaik) {
        sama = false;
    }
    if (a.jumlah_sampel != b.jumlah_sampel) {
        sama = false;
    }
    if (a.rute_terbaik.urutan_idx != b.rute_terbaik.urutan_idx) {
        sama = false;
    }
    if (a.rute_pertama_cocok.urutan_idx != b.rute_pertama_cocok.urutan_idx) {
        sama = false;
    }
    if (a.rute_terbaik.total_estimasi_biaya != b.rute_terbaik.total_estimasi_biaya) {
        sama = false;
    }
    if (!hampirSama(a.rute_terbaik.total_jarak_km, b.rute_terbaik.total_jarak_km)) {
        sama = false;
    }

    for (int k = 0; k < n && sama; k++) {
        if (a.rute_terbaik.urutan_idx[k] != b.rute_terbaik.urutan_idx[k]) {
            sama = false;
        }
    }

    int batas_sampel = a.jumlah_sampel;
    if (b.jumlah_sampel < batas_sampel) {
        batas_sampel = b.jumlah_sampel;
    }

    int k = 0;
    while (k < batas_sampel && sama) {
        if (a.sampel_rute[k].urutan_idx != b.sampel_rute[k].urutan_idx) {
            sama = false;
        }
        if (a.sampel_rute[k].total_estimasi_biaya != b.sampel_rute[k].total_estimasi_biaya) {
            sama = false;
        }
        if (!hampirSama(a.sampel_rute[k].total_jarak_km, b.sampel_rute[k].total_jarak_km)) {
            sama = false;
        }
        k++;
    }

    return sama;
}

} // namespace

int main() {
    StatistikUji stat{0, 0};

    // 1. Dataset
    DestList data{};
    int jumlah_data = 0;
    std::string error = "";
    bool load_ok = loadDatasetCSV("data/destinations_clean.csv", data, jumlah_data, error);
    catat(stat, load_ok, "loadDatasetCSV berhasil (" + error + ")");

    if (!load_ok) {
        std::cout << "\nGagal memuat dataset, pengujian dihentikan.\n";
        return 1;
    }

    catat(stat, jumlah_data == 437, "jumlah destinasi bersih = 437 (aktual " + std::to_string(jumlah_data) + ")");

    CityList kota{};
    int jumlah_kota = 0;
    daftarKotaUnik(data, jumlah_data, kota, jumlah_kota);
    catat(stat, jumlah_kota == 5, "daftarKotaUnik menghasilkan 5 kota (aktual " + std::to_string(jumlah_kota) + ")");

    DestList hasil_filter{};
    int jumlah_bandung = 0;
    filterByKota(data, jumlah_data, "Bandung", hasil_filter, jumlah_bandung);
    bool semua_bandung = (jumlah_bandung > 0);
    for (int i = 0; i < jumlah_bandung; i++) {
        if (hasil_filter[i].city != "Bandung") {
            semua_bandung = false;
        }
    }
    catat(stat, semua_bandung, "filterByKota(Bandung) hanya mengembalikan kota Bandung (" + std::to_string(jumlah_bandung) + " data)");

    int jumlah_semua = 0;
    filterByKota(data, jumlah_data, "", hasil_filter, jumlah_semua);
    catat(stat, jumlah_semua == 437, "filterByKota(kosong) mengembalikan semua 437 destinasi");

    IdArray ids{};
    for (int i = 0; i < 5; i++) {
        ids[i] = i + 1;
    }

    ActiveDest aktif_duplikat{};
    int n_duplikat = 0;
    IdArray ids_duplikat{};
    ids_duplikat[0] = 1;
    ids_duplikat[1] = 1;
    ids_duplikat[2] = 2;
    pilihById(data, jumlah_data, ids_duplikat, 3, aktif_duplikat, n_duplikat);
    catat(stat, n_duplikat == 2, "pilihById membuang place_id duplikat (n = " + std::to_string(n_duplikat) + ")");

    // 2. Pengujian per ukuran n (1..5, fokus n = 3, 4, 5)
    for (int n = 1; n <= 5; n++) {
        std::string label_n = "n=" + std::to_string(n);
        long long jumlah_permutasi = faktorial(n);

        ActiveDest aktif{};
        int n_aktif = 0;
        pilihById(data, jumlah_data, ids, n, aktif, n_aktif);
        catat(stat, n_aktif == n, label_n + ": pilihById menghasilkan n sesuai");

        DistMatrix matriks{};
        createMatriksJarak(aktif, n, matriks);
        bool matriks_ok = true;
        for (int i = 0; i < n; i++) {
            if (!hampirSama(matriks[i][i], 0.0)) {
                matriks_ok = false;
            }
            for (int j = 0; j < n; j++) {
                if (!hampirSama(matriks[i][j], matriks[j][i])) {
                    matriks_ok = false;
                }
                if (i != j && matriks[i][j] <= 0.0) {
                    matriks_ok = false;
                }
            }
        }
        catat(stat, matriks_ok, label_n + ": matriks jarak simetris, diagonal 0, jarak antar destinasi > 0");

        long long total_tiket = hitungTotalHargaTiket(aktif, n);
        long long tiket_manual = 0;
        for (int i = 0; i < n; i++) {
            tiket_manual = tiket_manual + aktif[i].price;
        }
        catat(stat, total_tiket == tiket_manual, label_n + ": hitungTotalHargaTiket sesuai jumlah harga");

        // 2a. Exhaustive: iteratif vs rekursif
        EvaluasiConfig cfg_exhaustive = buatConfig(ModeUji::EXHAUSTIVE, 0, 0.0, 0.0, MAX_SAMPEL, true);

        HasilEksekusi hasil_iter{};
        HasilEksekusi hasil_rek{};
        runHeapsIteratif(aktif, n, matriks, cfg_exhaustive, hasil_iter);
        runHeapsRekursif(aktif, n, matriks, cfg_exhaustive, hasil_rek);

        catat(stat, hasil_iter.total_checked == jumlah_permutasi,
              label_n + " exhaustive iteratif: total_checked = " + std::to_string(jumlah_permutasi) +
                  " (aktual " + std::to_string(hasil_iter.total_checked) + ")");
        catat(stat, hasil_rek.total_checked == jumlah_permutasi,
              label_n + " exhaustive rekursif: total_checked = " + std::to_string(jumlah_permutasi) +
                  " (aktual " + std::to_string(hasil_rek.total_checked) + ")");
        catat(stat, hasil_iter.total_feasible == jumlah_permutasi && hasil_rek.total_feasible == jumlah_permutasi,
              label_n + " exhaustive: semua permutasi feasible");
        catat(stat, hasil_iter.found && hasil_iter.ada_rute_terbaik && hasil_rek.found && hasil_rek.ada_rute_terbaik,
              label_n + " exhaustive: rute terbaik ditemukan");

        catat(stat, hasil_iter.jumlah_sampel == static_cast<int>(jumlah_permutasi) &&
                        hasil_rek.jumlah_sampel == static_cast<int>(hasil_iter.jumlah_sampel),
              label_n + " exhaustive: jumlah sampel = n! (" + std::to_string(hasil_iter.jumlah_sampel) + ")");

        std::set<PermArray> unik;
        bool semua_valid = true;
        for (int k = 0; k < hasil_iter.jumlah_sampel; k++) {
            unik.insert(hasil_iter.sampel_rute[k].urutan_idx);
            if (!adalahPermutasiValid(hasil_iter.sampel_rute[k].urutan_idx, n)) {
                semua_valid = false;
            }
        }
        catat(stat, semua_valid, label_n + " exhaustive: seluruh sampel adalah permutasi valid");
        catat(stat, static_cast<int>(unik.size()) == hasil_iter.jumlah_sampel,
              label_n + " exhaustive: seluruh permutasi unik (" + std::to_string(unik.size()) + ")");

        catat(stat, hasilKonsisten(hasil_iter, hasil_rek, n),
              label_n + " exhaustive: urutan & hasil iteratif identik dengan rekursif");
        catat(stat, adalahPermutasiValid(hasil_iter.rute_terbaik.urutan_idx, n),
              label_n + " exhaustive: rute terbaik adalah permutasi valid");
        catat(stat, hasil_iter.elapsed_ms >= 0.0 && hasil_rek.elapsed_ms >= 0.0,
              label_n + " exhaustive: elapsed_ms terisi");

        // Cek kembali jarak open vs closed dan biaya
        EvaluasiConfig cfg_tarif = buatConfig(ModeUji::EXHAUSTIVE, 0, 0.0, 150.0, 0, true);
        HasilEksekusi hasil_tarif{};
        runHeapsIteratif(aktif, n, matriks, cfg_tarif, hasil_tarif);
        long long biaya_manual = hasil_tarif.rute_terbaik.total_price_tiket +
                                 static_cast<long long>(hasil_tarif.rute_terbaik.total_jarak_km * 150.0 + 0.5);
        catat(stat, hasil_tarif.rute_terbaik.total_estimasi_biaya == biaya_manual &&
                        hasil_tarif.rute_terbaik.total_price_tiket == total_tiket,
              label_n + ": rumus estimasi biaya = tiket + round(jarak * tarif)");

        EvaluasiConfig cfg_buka = buatConfig(ModeUji::EXHAUSTIVE, 0, 0.0, 0.0, 0, false);
        HasilEksekusi hasil_buka{};
        runHeapsIteratif(aktif, n, matriks, cfg_buka, hasil_buka);
        double jarak_buka_manual = 0.0;
        for (int i = 0; i < n - 1; i++) {
            jarak_buka_manual = jarak_buka_manual +
                                matriks[hasil_buka.rute_terbaik.urutan_idx[i]][hasil_buka.rute_terbaik.urutan_idx[i + 1]];
        }
        catat(stat, hampirSama(hasil_buka.rute_terbaik.total_jarak_km, jarak_buka_manual),
              label_n + ": rute tanpa kembali ke awal tidak menambahkan jarak kembali");
        if (n >= 2) {
            catat(stat, hasil_iter.rute_terbaik.total_jarak_km + 1e-9 >= hasil_buka.rute_terbaik.total_jarak_km,
                  label_n + ": jarak rute tertutup >= jarak rute terbuka terbaik");
        }

        // 2b. FILTER_BUDGET best case: langsung cocok di permutasi pertama
        EvaluasiConfig cfg_best = buatConfig(ModeUji::FILTER_BUDGET, 0, 1000000000.0, 0.0, 0, true);
        HasilEksekusi best_iter{};
        HasilEksekusi best_rek{};
        runHeapsIteratif(aktif, n, matriks, cfg_best, best_iter);
        runHeapsRekursif(aktif, n, matriks, cfg_best, best_rek);
        catat(stat, best_iter.total_checked == 1 && best_rek.total_checked == 1,
              label_n + " filter_budget best case: total_checked = 1 (iter " +
                  std::to_string(best_iter.total_checked) + ", rek " +
                  std::to_string(best_rek.total_checked) + ")");
        catat(stat, best_iter.found && best_rek.found && best_iter.total_feasible == 1 && best_rek.total_feasible == 1,
              label_n + " filter_budget best case: rute pertama cocok, found = true");
        catat(stat, hasilKonsisten(best_iter, best_rek, n),
              label_n + " filter_budget best case: iteratif identik dengan rekursif");

        // 2c. FILTER_BUDGET worst case: tidak ada rute yang lolos jarak -> periksa n! permutasi
        EvaluasiConfig cfg_worst_jarak = buatConfig(ModeUji::FILTER_BUDGET, 0, 1e-9, 0.0, 0, true);
        HasilEksekusi worst_iter{};
        HasilEksekusi worst_rek{};
        runHeapsIteratif(aktif, n, matriks, cfg_worst_jarak, worst_iter);
        runHeapsRekursif(aktif, n, matriks, cfg_worst_jarak, worst_rek);
        catat(stat, worst_iter.total_checked == jumlah_permutasi && worst_rek.total_checked == jumlah_permutasi,
              label_n + " filter_budget worst case (jarak mustahil): total_checked = " +
                  std::to_string(jumlah_permutasi) + " (iter " + std::to_string(worst_iter.total_checked) +
                  ", rek " + std::to_string(worst_rek.total_checked) + ")");
        bool found_wajar = (n == 1) ? (worst_iter.found && worst_rek.found)
                                    : (!worst_iter.found && !worst_rek.found);
        int feasible_wajar = (n == 1) ? 1 : 0;
        catat(stat, found_wajar && worst_iter.total_feasible == feasible_wajar &&
                        worst_rek.total_feasible == feasible_wajar,
              label_n + " filter_budget worst case (jarak mustahil): found & feasible sesuai");

        // 2d. FILTER_BUDGET worst case: budget mustahil -> periksa n! permutasi
        EvaluasiConfig cfg_worst_budget = buatConfig(ModeUji::FILTER_BUDGET, 1, 0.0, 0.0, 0, true);
        HasilEksekusi worst_budget_iter{};
        HasilEksekusi worst_budget_rek{};
        runHeapsIteratif(aktif, n, matriks, cfg_worst_budget, worst_budget_iter);
        runHeapsRekursif(aktif, n, matriks, cfg_worst_budget, worst_budget_rek);
        catat(stat, worst_budget_iter.total_checked == jumlah_permutasi &&
                        worst_budget_rek.total_checked == jumlah_permutasi &&
                        !worst_budget_iter.found && !worst_budget_rek.found,
              label_n + " filter_budget worst case (budget mustahil): total_checked = " +
                  std::to_string(jumlah_permutasi) + ", found = false");
    }

    std::cout << "\nRingkasan: " << stat.lulus << " lulus, " << stat.gagal << " gagal.\n";
    if (stat.gagal == 0) {
        std::cout << "SEMUA PENGUJIAN SANITY LULUS.\n";
        return 0;
    }
    std::cout << "ADA PENGUJIAN YANG GAGAL.\n";
    return 1;
}
