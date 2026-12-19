#include "dataset.h"

#include <array>
#include <cstddef>
#include <exception>
#include <fstream>
#include <string>

namespace {

// Hapus spasi/tab di awal dan akhir teks
std::string rapikanSpasi(std::string teks) {
    while (!teks.empty() &&
           (teks[0] == ' ' || teks[0] == '\t' || teks[0] == '\r' || teks[0] == '\n')) {
        teks.erase(0, 1);
    }

    while (!teks.empty() &&
           (teks[teks.length() - 1] == ' ' || teks[teks.length() - 1] == '\t' ||
            teks[teks.length() - 1] == '\r' || teks[teks.length() - 1] == '\n')) {
        teks.erase(teks.length() - 1, 1);
    }

    return teks;
}

// Ubah huruf besar ke huruf kecil
std::string keHurufKecil(std::string teks) {
    for (std::size_t i = 0; i < teks.length(); i++) {
        if (teks[i] >= 'A' && teks[i] <= 'Z') {
            teks[i] = teks[i] + 32;
        }
    }
    return teks;
}

// Cek apakah teks hanya berisi angka bulat positif
bool apakahAngkaBulat(const std::string& teks) {
    if (teks == "") {
        return false;
    }

    bool valid = true;
    for (std::size_t i = 0; i < teks.length(); i++) {
        if (teks[i] < '0' || teks[i] > '9') {
            valid = false;
        }
    }
    return valid;
}

// Cek apakah teks berupa angka (boleh desimal dan negatif di depan)
bool apakahAngka(const std::string& teks) {
    bool ada_digit = false;
    bool valid = true;
    int jumlah_titik = 0;

    for (std::size_t i = 0; i < teks.length(); i++) {
        char c = teks[i];
        if (c >= '0' && c <= '9') {
            ada_digit = true;
        } else if (c == '.') {
            jumlah_titik++;
            if (jumlah_titik > 1) {
                valid = false;
            }
        } else if (c == '-') {
            if (i != 0) {
                valid = false;
            }
        } else {
            valid = false;
        }
    }

    return valid && ada_digit;
}

// Baca satu baris CSV (tetap menyambung jika ada enter di dalam tanda kutip)
bool bacaSatuBarisCSV(std::ifstream& file, std::string& baris) {
    baris = "";
    std::string temp;
    bool dalam_kutip = false;
    bool ada_data = false;
    bool selesai = false;

    while (!selesai) {
        if (!std::getline(file, temp)) {
            selesai = true;
        } else {
            if (!temp.empty() && temp[temp.length() - 1] == '\r') {
                temp.erase(temp.length() - 1);
            }

            if (ada_data) {
                baris = baris + " ";
            }
            baris = baris + temp;
            ada_data = true;

            for (std::size_t i = 0; i < temp.length(); i++) {
                if (temp[i] == '"') {
                    dalam_kutip = !dalam_kutip;
                }
            }

            if (!dalam_kutip) {
                selesai = true;
            }
        }
    }

    return ada_data;
}

// Pecah satu baris CSV berdasarkan koma (aman jika ada koma di dalam "...")
int pecahKolomCSV(const std::string& baris,
                  std::array<std::string, MAX_KOLOM_CSV>& kolom) {
    int jumlah = 0;
    std::string isi = "";
    bool dalam_kutip = false;

    for (std::size_t i = 0; i < baris.length(); i++) {
        char ch = baris[i];

        if (ch == '"') {
            if (dalam_kutip && i + 1 < baris.length() && baris[i + 1] == '"') {
                isi = isi + '"';
                i++;
            } else {
                dalam_kutip = !dalam_kutip;
            }
        } else if (ch == ',' && !dalam_kutip) {
            if (jumlah < static_cast<int>(MAX_KOLOM_CSV)) {
                kolom[jumlah] = isi;
                jumlah++;
            }
            isi = "";
        } else {
            isi = isi + ch;
        }
    }

    if (jumlah < static_cast<int>(MAX_KOLOM_CSV)) {
        kolom[jumlah] = isi;
        jumlah++;
    }

    return jumlah;
}

std::string ambilKolom(const std::array<std::string, MAX_KOLOM_CSV>& kolom,
                       int jml_kolom,
                       int idx) {
    if (idx >= 0 && idx < jml_kolom) {
        return rapikanSpasi(kolom[idx]);
    }
    return "";
}

} // namespace

bool loadDatasetCSV(const std::string& path_csv,
                    DestList& out_data,
                    int& out_jumlah,
                    std::string& out_error) {
    out_jumlah = 0;
    out_error = "";

    std::ifstream file(path_csv);
    if (!file.is_open()) {
        out_error = "Gagal membuka file CSV: " + path_csv;
        return false;
    }

    std::string baris_header;
    if (!bacaSatuBarisCSV(file, baris_header)) {
        file.close();
        out_error = "File CSV kosong.";
        return false;
    }

    std::array<std::string, MAX_KOLOM_CSV> header{};
    int jml_header = pecahKolomCSV(baris_header, header);

    int idx_id = -1;
    int idx_name = -1;
    int idx_category = -1;
    int idx_city = -1;
    int idx_price = -1;
    int idx_rating = -1;
    int idx_lat = -1;
    int idx_lon = -1;

    for (int i = 0; i < jml_header; i++) {
        std::string h = keHurufKecil(rapikanSpasi(header[i]));
        if (h == "place_id" || h.find("place_id") != std::string::npos) {
            idx_id = i;
        } else if (h == "place_name") {
            idx_name = i;
        } else if (h == "category") {
            idx_category = i;
        } else if (h == "city") {
            idx_city = i;
        } else if (h == "price") {
            idx_price = i;
        } else if (h == "rating") {
            idx_rating = i;
        } else if (h == "lat" || h == "latitude") {
            idx_lat = i;
        } else if (h == "long" || h == "lon" || h == "longitude") {
            idx_lon = i;
        }
    }

    if (idx_id == -1 || idx_name == -1 || idx_city == -1 || idx_lat == -1 || idx_lon == -1) {
        file.close();
        out_error = "Kolom wajib CSV tidak lengkap (Place_Id, Place_Name, City, Lat, Long).";
        return false;
    }

    std::string baris;
    std::array<std::string, MAX_KOLOM_CSV> kolom{};

    while (out_jumlah < MAX_DESTINASI && bacaSatuBarisCSV(file, baris)) {
        if (rapikanSpasi(baris) != "") {
            int jml_kolom = pecahKolomCSV(baris, kolom);
            std::string str_id = ambilKolom(kolom, jml_kolom, idx_id);

            if (apakahAngkaBulat(str_id)) {
                bool baris_valid = true;
                Destinasi d{};
                d.place_id = 0;
                d.price = 0;
                d.rating = 0.0;
                d.lat = 0.0;
                d.lon = 0.0;

                std::string str_price = ambilKolom(kolom, jml_kolom, idx_price);
                std::string str_rating = ambilKolom(kolom, jml_kolom, idx_rating);
                std::string str_lat = ambilKolom(kolom, jml_kolom, idx_lat);
                std::string str_lon = ambilKolom(kolom, jml_kolom, idx_lon);

                try {
                    d.place_id = std::stoi(str_id);
                    d.place_name = ambilKolom(kolom, jml_kolom, idx_name);
                    d.category = ambilKolom(kolom, jml_kolom, idx_category);
                    d.city = ambilKolom(kolom, jml_kolom, idx_city);

                    if (apakahAngka(str_price)) {
                        d.price = static_cast<long long>(std::stod(str_price));
                    }
                    if (apakahAngka(str_rating)) {
                        d.rating = std::stod(str_rating);
                    }
                    if (apakahAngka(str_lat)) {
                        d.lat = std::stod(str_lat);
                    }
                    if (apakahAngka(str_lon)) {
                        d.lon = std::stod(str_lon);
                    }
                } catch (const std::exception&) {
                    baris_valid = false;
                }

                if (baris_valid) {
                    out_data[out_jumlah] = d;
                    out_jumlah++;
                }
            }
        }
    }

    file.close();

    if (out_jumlah == 0) {
        out_error = "Tidak ada data destinasi yang terbaca dari CSV.";
        return false;
    }

    return true;
}

void daftarKotaUnik(const DestList& data,
                    int jumlah_data,
                    CityList& out_kota,
                    int& out_jumlah_kota) {
    out_jumlah_kota = 0;

    int batas = jumlah_data;
    if (batas > MAX_DESTINASI) {
        batas = MAX_DESTINASI;
    }

    for (int i = 0; i < batas; i++) {
        std::string kota = rapikanSpasi(data[i].city);
        if (kota != "") {
            std::string kota_kecil = keHurufKecil(kota);
            bool sudah_ada = false;
            int j = 0;

            while (j < out_jumlah_kota && !sudah_ada) {
                if (keHurufKecil(out_kota[j]) == kota_kecil) {
                    sudah_ada = true;
                }
                j++;
            }

            if (!sudah_ada && out_jumlah_kota < MAX_KOTA) {
                out_kota[out_jumlah_kota] = kota;
                out_jumlah_kota++;
            }
        }
    }
}

void filterByKota(const DestList& data,
                  int jumlah_data,
                  const std::string& kota,
                  DestList& out_hasil,
                  int& out_jumlah_hasil) {
    out_jumlah_hasil = 0;

    int batas = jumlah_data;
    if (batas > MAX_DESTINASI) {
        batas = MAX_DESTINASI;
    }

    std::string target = keHurufKecil(rapikanSpasi(kota));
    bool ambil_semua = (target == "" || target == "semua" || target == "all");

    for (int i = 0; i < batas && out_jumlah_hasil < MAX_DESTINASI; i++) {
        std::string kota_data = keHurufKecil(rapikanSpasi(data[i].city));
        if (ambil_semua || kota_data == target) {
            out_hasil[out_jumlah_hasil] = data[i];
            out_jumlah_hasil++;
        }
    }
}

void pilihById(const DestList& data,
               int jumlah_data,
               const IdArray& ids,
               int jumlah_id,
               ActiveDest& out_hasil,
               int& out_n) {
    out_n = 0;

    int batas_data = jumlah_data;
    if (batas_data > MAX_DESTINASI) {
        batas_data = MAX_DESTINASI;
    }

    int batas_id = jumlah_id;
    if (batas_id > MAX_N) {
        batas_id = MAX_N;
    }

    for (int k = 0; k < batas_id; k++) {
        int id_cari = ids[k];

        // Cek supaya place_id yang sama tidak masuk dua kali
        bool sudah_ada = false;
        int c = 0;
        while (c < out_n && !sudah_ada) {
            if (out_hasil[c].place_id == id_cari) {
                sudah_ada = true;
            }
            c++;
        }

        if (!sudah_ada) {
            bool ketemu = false;
            int i = 0;
            while (i < batas_data && !ketemu) {
                if (data[i].place_id == id_cari) {
                    out_hasil[out_n] = data[i];
                    out_n++;
                    ketemu = true;
                }
                i++;
            }
        }
    }
}
