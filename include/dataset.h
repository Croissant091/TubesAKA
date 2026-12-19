#ifndef DATASET_H
#define DATASET_H

#include "permutasi.h"
#include <string>
#include <array>
#include <cstddef>

constexpr int MAX_KOTA = 15; // ada 5 kota di dataset

// batas kolom CSV yang dibaca loader
constexpr std::size_t MAX_KOLOM_CSV = 25;

// using alias arrays
using CityList = std::array<std::string, MAX_KOTA>;
using IdArray = std::array<int, MAX_N>;

// Load dataset csv to array fixed size
bool loadDatasetCSV(const std::string& path_csv,
                DestList& out_data,
                int& out_jumlah,
                std::string& out_error
            );

// get nama kota
void daftarKotaUnik(const DestList& data,
                int jumlah_data,
                CityList& out_kota,
                int& out_jumlah_kota
            );

// filter by nama kota
void filterByKota(const DestList& data,
                int jumlah_data,
                const std::string& kota,
                DestList& out_hasil,
                int& out_jumlah_hasil
            );

// pilih destinasi by place_id
void pilihById(const DestList& data,
                int jumlah_data,
                const IdArray& ids,
                int jumlah_id,
                ActiveDest& out_hasil,
                int& out_n
            );
#endif