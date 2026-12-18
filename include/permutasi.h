#ifndef PERMUTASI_H
#define PERMUTASI_H

#include <cstddef>
#include <string>
#include <array>

const int MAX_DESTINASI = 500;  // dataset 437 row
const int MAX_N = 15;           // n > 12 laptop mati
const int MAX_SAMPEL = 120;     // 5! = 120 rute

struct Destinasi{
    int place_id;
    std::string place_name;
    std::string category;
    std::string city;
    long long price;
    double rating;
    double lat;
    double lon;
};

enum class JenisAlgoritma{
    ITERATIF,
    REKURSIF
};

enum class ModeUji{
    EXHAUSTIVE,     // n! perm
    FILTER_BUDGET   // stop saat rute pertama yang cocok ketemu
};

// using alias, biar garibet buat array
using PermArray = std::array<int, MAX_N>;
using DistMatrix = std::array<std::array<double, MAX_N>,MAX_N>;
using DestList = std::array<Destinasi, MAX_DESTINASI>;
using ActiveDest = std::array<Destinasi, MAX_N>;

struct EvaluasiConfig{
    ModeUji mode;
    long long max_budget;       // Batas total estimasi biaya (Rp), 0 = unlimited
    double max_jarak;           // Batas total jarak rute (km), <= 0 = unlimited
    double tarif_per_km;        // Biaya transport per km (Rp), 0 = murni tiket
    std::size_t batas_sampel;   // Init 0 saat benchmark murni
    bool back;                  // true = rute putar balik ke awal
};

struct RuteRingkas {
    PermArray urutan_idx;
    double total_jarak_km;
    long long total_price_tiket;
    long long total_estimasi_biaya;
};
// using alias array ruteringkas
using SampleArray = std::array<RuteRingkas, MAX_SAMPEL>;

struct HasilEksekusi{
    long long totak_checked;
    long long total_feasible;
    double elapsed_ms;
    bool found;
    bool ada_rute_terbaik;
    RuteRingkas rute_terbaik;
    RuteRingkas rute_pertama_cocok;
    SampleArray sampel_rute;
    int jumlah_sampel;
};

// hitung Jarak Haversine antar dua koordinat
double hitungJarakHaversine(const Destinasi& a, const Destinasi& b);

// matriks jarak n x n 
void createMatriksJarak(const PermArray& perm,
                    int n,
                    const DistMatrix& dist_matrix,
                    long long total_harga_tiket,
                    const EvaluasiConfig& config,
                    HasilEksekusi& hasil
                );

// hitung jumlah harga tiket dasar
long long hitungTotalHargaTiket(const ActiveDest& data, int n);

//Evaluasi permutasi
// true = early stop mode FILTER_BUDGET 
bool evaluasiRute(const PermArray& perm,
                int n,
                const DistMatrix& dist_matrix,
                long long total_harga_tiket,
                const EvaluasiConfig& config,
                HasilEksekusi& hasil
            );
// heaps iteratif
void runHeapsIteratif(const ActiveDest& data,
                    int n,
                    const DistMatrix& dist_matrix,
                    const EvaluasiConfig& config,
                    HasilEksekusi&hasil
                );
// heaps arekursif
void runHeapsRekursif(const ActiveDest& data,
                    int n,
                    const DistMatrix& dist_matrix,
                    const EvaluasiConfig& config,
                    HasilEksekusi&hasil
                );

#endif