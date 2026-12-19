#include "dataset.h"
#include "permutasi.h"

#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

struct BarisBenchmark {
    int n;
    std::string mode;
    long long total_perms;
    int repeats;
    double iter_ms;
    double rec_ms;
    long long checked_iter;
    long long checked_rec;
    long long feasible_iter;
    long long feasible_rec;
};

long long faktorial(int n) {
    long long hasil = 1;
    for (int i = 2; i <= n; i++) {
        hasil = hasil * i;
    }
    return hasil;
}

int tentukanRepeats(int n) {
    int repeats = 1;
    if (n <= 6) {
        repeats = 30;
    } else if (n == 7) {
        repeats = 20;
    } else if (n == 8) {
        repeats = 10;
    } else if (n == 9) {
        repeats = 3;
    }
    return repeats;
}

EvaluasiConfig buatConfigBenchmark(const std::string& mode) {
    EvaluasiConfig config{};
    config.max_budget = 0;
    config.max_jarak = 0.0;
    config.tarif_per_km = 0.0;
    config.batas_sampel = 0;
    config.back = true;

    if (mode == "exhaustive") {
        config.mode = ModeUji::EXHAUSTIVE;
    } else if (mode == "filter_best_case") {
        // Batas sangat longgar: permutasi pertama langsung lolos.
        config.mode = ModeUji::FILTER_BUDGET;
        config.max_jarak = 1000000000.0;
    } else {
        // Batas mustahil: tidak ada rute yang lolos -> periksa n! permutasi.
        config.mode = ModeUji::FILTER_BUDGET;
        config.max_budget = 1;
    }

    return config;
}

void ukurSatuMode(const ActiveDest& aktif,
                  int n,
                  const DistMatrix& matriks,
                  const std::string& mode,
                  int repeats,
                  double& checksum,
                  bool& konsisten,
                  BarisBenchmark& out) {
    EvaluasiConfig config = buatConfigBenchmark(mode);

    double total_iter = 0.0;
    double total_rec = 0.0;
    long long checked_iter = 0;
    long long checked_rec = 0;
    long long feasible_iter = 0;
    long long feasible_rec = 0;
    bool hasil_sama = true;

    for (int r = 0; r < repeats; r++) {
        HasilEksekusi hi{};
        HasilEksekusi hr{};
        runHeapsIteratif(aktif, n, matriks, config, hi);
        runHeapsRekursif(aktif, n, matriks, config, hr);

        total_iter = total_iter + hi.elapsed_ms;
        total_rec = total_rec + hr.elapsed_ms;
        checked_iter = hi.total_checked;
        checked_rec = hr.total_checked;
        feasible_iter = hi.total_feasible;
        feasible_rec = hr.total_feasible;

        if (hi.total_checked != hr.total_checked ||
            hi.total_feasible != hr.total_feasible ||
            hi.found != hr.found ||
            hi.rute_terbaik.urutan_idx != hr.rute_terbaik.urutan_idx) {
            hasil_sama = false;
        }

        // Akumulasi hasil agar tidak dihapus oleh optimasi -O2.
        checksum = checksum + static_cast<double>(hi.total_checked) +
                   static_cast<double>(hr.total_checked) +
                   static_cast<double>(hi.total_feasible) +
                   static_cast<double>(hr.total_feasible) +
                   hi.rute_terbaik.total_jarak_km + hr.rute_terbaik.total_jarak_km +
                   static_cast<double>(hi.rute_terbaik.total_estimasi_biaya) +
                   static_cast<double>(hr.rute_terbaik.total_estimasi_biaya);
    }

    if (!hasil_sama) {
        konsisten = false;
    }

    out.n = n;
    out.mode = mode;
    out.total_perms = faktorial(n);
    out.repeats = repeats;
    out.iter_ms = total_iter / static_cast<double>(repeats);
    out.rec_ms = total_rec / static_cast<double>(repeats);
    out.checked_iter = checked_iter;
    out.checked_rec = checked_rec;
    out.feasible_iter = feasible_iter;
    out.feasible_rec = feasible_rec;
}

std::string formatTitik(const std::string& mode) {
    std::string hasil = mode;
    for (std::size_t i = 0; i < hasil.length(); i++) {
        if (hasil[i] == '_') {
            hasil[i] = ' ';
        }
    }
    return hasil;
}

} // namespace

int main(int argc, char* argv[]) {
    int max_n = 10;
    bool arg_valid = true;

    if (argc >= 2) {
        try {
            max_n = std::stoi(argv[1]);
        } catch (const std::exception&) {
            arg_valid = false;
        }
    }
    if (!arg_valid || max_n < 1) {
        std::cout << "Penggunaan: benchmark.exe [max_n 1..11] [path_csv]\n";
        return 1;
    }
    if (max_n > 11) {
        std::cout << "max_n dibatasi 11 (11! = 39.916.800 permutasi).\n";
        max_n = 11;
    }

    std::string path_output = "results/benchmark_results.csv";
    if (argc >= 3) {
        path_output = argv[2];
    }

    DestList data{};
    int jumlah_data = 0;
    std::string error = "";
    bool load_ok = loadDatasetCSV("data/destinations_clean.csv", data, jumlah_data, error);
    if (!load_ok) {
        std::cout << "Gagal memuat dataset: " << error << "\n";
        return 1;
    }

    // Pilih destinasi yang tersebar merata sepanjang dataset agar koordinat bervariasi.
    IdArray semua_ids{};
    for (int k = 0; k < max_n; k++) {
        int idx = static_cast<int>((static_cast<long long>(k) * jumlah_data) / max_n);
        semua_ids[k] = data[idx].place_id;
    }

    std::ofstream csv(path_output);
    if (!csv.is_open()) {
        std::cout << "Gagal membuka file output: " << path_output << "\n";
        return 1;
    }

    csv << "n,mode,total_perms,repeats,iter_ms,rec_ms,checked_iter,checked_rec,"
            "feasible_iter,feasible_rec,iter_us_per_route,rec_us_per_route,rec_over_iter\n";

    const int jumlah_mode = 3;
    const std::string daftar_mode[jumlah_mode] = {
        "exhaustive", "filter_best_case", "filter_worst_case"
    };

    std::cout << "Benchmark Heap Iteratif vs Rekursif (batas_sampel = 0)\n";
    std::cout << "Dataset: " << jumlah_data << " destinasi, max_n = " << max_n << "\n\n";
    std::cout << std::left << std::setw(3) << "n"
              << std::setw(20) << "mode"
              << std::setw(12) << "repeats"
              << std::setw(14) << "iter_ms"
              << std::setw(14) << "rec_ms"
              << std::setw(16) << "checked"
              << "rec/iter\n";

    double checksum = 0.0;
    bool konsisten = true;
    bool validasi_lengkap = true;

    for (int n = 1; n <= max_n; n++) {
        ActiveDest aktif{};
        int n_aktif = 0;
        pilihById(data, jumlah_data, semua_ids, n, aktif, n_aktif);
        if (n_aktif != n) {
            std::cout << "PERINGATAN: n diminta " << n << " tetapi aktif " << n_aktif << "\n";
            validasi_lengkap = false;
        }

        DistMatrix matriks{};
        createMatriksJarak(aktif, n, matriks);

        int repeats = tentukanRepeats(n);
        long long total_permutasi = faktorial(n);

        for (int m = 0; m < jumlah_mode; m++) {
            const std::string& mode = daftar_mode[m];
            BarisBenchmark baris{};
            ukurSatuMode(aktif, n, matriks, mode, repeats, checksum, konsisten, baris);

            long long checked_harapan = total_permutasi;
            if (mode == "filter_best_case") {
                checked_harapan = 1;
            }
            if (baris.checked_iter != checked_harapan || baris.checked_rec != checked_harapan) {
                validasi_lengkap = false;
                std::cout << "VALIDASI GAGAL: n=" << n << " mode=" << mode
                          << " checked_iter=" << baris.checked_iter
                          << " checked_rec=" << baris.checked_rec
                          << " harapan=" << checked_harapan << "\n";
            }
            if (mode == "exhaustive" && baris.feasible_iter != total_permutasi) {
                validasi_lengkap = false;
            }
            if (mode == "filter_best_case" && baris.feasible_iter != 1) {
                validasi_lengkap = false;
            }
            if (mode == "filter_worst_case" && baris.feasible_iter != 0) {
                validasi_lengkap = false;
            }

            double iter_us_per_route = 0.0;
            double rec_us_per_route = 0.0;
            double rasio = 0.0;
            if (baris.checked_iter > 0) {
                iter_us_per_route = baris.iter_ms * 1000.0 / static_cast<double>(baris.checked_iter);
            }
            if (baris.checked_rec > 0) {
                rec_us_per_route = baris.rec_ms * 1000.0 / static_cast<double>(baris.checked_rec);
            }
            if (baris.iter_ms > 0.0) {
                rasio = baris.rec_ms / baris.iter_ms;
            }

            csv << std::fixed << std::setprecision(4)
                << baris.n << "," << baris.mode << "," << baris.total_perms << ","
                << baris.repeats << "," << baris.iter_ms << "," << baris.rec_ms << ","
                << baris.checked_iter << "," << baris.checked_rec << ","
                << baris.feasible_iter << "," << baris.feasible_rec << ","
                << std::setprecision(6) << iter_us_per_route << "," << rec_us_per_route << ","
                << std::setprecision(4) << rasio << "\n";

            std::cout << std::left << std::setw(3) << baris.n
                      << std::setw(20) << formatTitik(baris.mode)
                      << std::setw(12) << baris.repeats
                      << std::fixed << std::setprecision(4)
                      << std::setw(14) << baris.iter_ms
                      << std::setw(14) << baris.rec_ms
                      << std::setw(16) << baris.checked_iter
                      << std::setprecision(3) << rasio << "\n";
        }
    }

    csv.close();

    std::cout << "\nHasil disimpan ke: " << path_output << "\n";
    std::cout << "Konsistensi hasil iteratif vs rekursif: " << (konsisten ? "IDENTIK" : "BERBEDA") << "\n";
    std::cout << "Validasi jumlah pemeriksaan per mode: " << (validasi_lengkap ? "SESUAI" : "TIDAK SESUAI") << "\n";
    std::cout << "Checksum hasil (anti-optimasi): " << std::setprecision(6) << checksum << "\n";

    if (!konsisten || !validasi_lengkap) {
        return 1;
    }
    return 0;
}
