#include "dataset.h"
#include "httplib.h"
#include "permutasi.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr int BATAS_N_AMAN = 11; // 12! = 479.001.600 permutasi, terlalu berat untuk demo

// ---------- JSON minimal (parser & penulis) ----------

struct JsonValue {
    enum class Type { Null, Bool, Number, String, Array, Object };

    Type type = Type::Null;
    bool bool_value = false;
    double number_value = 0.0;
    std::string string_value;
    std::vector<JsonValue> array_value;
    std::vector<std::pair<std::string, JsonValue>> object_value;

    const JsonValue* cari(const std::string& kunci) const {
        const JsonValue* hasil = nullptr;
        for (std::size_t i = 0; i < object_value.size(); i++) {
            if (object_value[i].first == kunci && hasil == nullptr) {
                hasil = &object_value[i].second;
            }
        }
        return hasil;
    }
};

class JsonParser {
public:
    explicit JsonParser(const std::string& sumber) : src_(sumber), pos_(0) {}

    bool parse(JsonValue& out) {
        skipSpasi();
        bool ok = parseValue(out);
        skipSpasi();
        return ok && pos_ == src_.size();
    }

private:
    const std::string& src_;
    std::size_t pos_;

    void skipSpasi() {
        bool lanjut = true;
        while (lanjut && pos_ < src_.size()) {
            char c = src_[pos_];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                pos_++;
            } else {
                lanjut = false;
            }
        }
    }

    char peek() const { return pos_ < src_.size() ? src_[pos_] : '\0'; }

    bool consume(char c) {
        bool ok = (peek() == c);
        if (ok) {
            pos_++;
        }
        return ok;
    }

    bool matchLiteral(const std::string& lit) {
        bool ok = (src_.compare(pos_, lit.size(), lit) == 0);
        if (ok) {
            pos_ += lit.size();
        }
        return ok;
    }

    bool parseValue(JsonValue& out) {
        skipSpasi();
        bool ok = false;
        char c = peek();
        if (c == '{') {
            ok = parseObject(out);
        } else if (c == '[') {
            ok = parseArray(out);
        } else if (c == '"') {
            out.type = JsonValue::Type::String;
            ok = parseString(out.string_value);
        } else if (c == 't') {
            ok = matchLiteral("true");
            if (ok) {
                out.type = JsonValue::Type::Bool;
                out.bool_value = true;
            }
        } else if (c == 'f') {
            ok = matchLiteral("false");
            if (ok) {
                out.type = JsonValue::Type::Bool;
                out.bool_value = false;
            }
        } else if (c == 'n') {
            ok = matchLiteral("null");
            if (ok) {
                out.type = JsonValue::Type::Null;
            }
        } else {
            ok = parseNumber(out);
        }
        return ok;
    }

    bool parseNumber(JsonValue& out) {
        const char* mulai = src_.c_str() + pos_;
        char* akhir = nullptr;
        double v = std::strtod(mulai, &akhir);
        bool ok = (akhir != mulai);
        if (ok) {
            pos_ += static_cast<std::size_t>(akhir - mulai);
            out.type = JsonValue::Type::Number;
            out.number_value = v;
        }
        return ok;
    }

    bool parseUnicodeEscape(std::string& out) {
        bool ok = (pos_ + 4 <= src_.size());
        unsigned int kode = 0;
        for (std::size_t i = 0; ok && i < 4; i++) {
            char h = src_[pos_ + i];
            unsigned int nilai = 0;
            if (h >= '0' && h <= '9') {
                nilai = static_cast<unsigned int>(h - '0');
            } else if (h >= 'a' && h <= 'f') {
                nilai = static_cast<unsigned int>(h - 'a' + 10);
            } else if (h >= 'A' && h <= 'F') {
                nilai = static_cast<unsigned int>(h - 'A' + 10);
            } else {
                ok = false;
            }
            kode = kode * 16 + nilai;
        }
        if (ok) {
            pos_ += 4;
            if (kode < 0x80) {
                out.push_back(static_cast<char>(kode));
            } else if (kode < 0x800) {
                out.push_back(static_cast<char>(0xC0 | (kode >> 6)));
                out.push_back(static_cast<char>(0x80 | (kode & 0x3F)));
            } else {
                out.push_back(static_cast<char>(0xE0 | (kode >> 12)));
                out.push_back(static_cast<char>(0x80 | ((kode >> 6) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | (kode & 0x3F)));
            }
        }
        return ok;
    }

    bool parseString(std::string& out) {
        out.clear();
        bool ok = consume('"');
        bool selesai = false;
        while (ok && !selesai && pos_ < src_.size()) {
            char c = src_[pos_++];
            if (c == '"') {
                selesai = true;
            } else if (c == '\\') {
                if (pos_ < src_.size()) {
                    char e = src_[pos_++];
                    if (e == '"' || e == '\\' || e == '/') {
                        out.push_back(e);
                    } else if (e == 'b') {
                        out.push_back('\b');
                    } else if (e == 'f') {
                        out.push_back('\f');
                    } else if (e == 'n') {
                        out.push_back('\n');
                    } else if (e == 'r') {
                        out.push_back('\r');
                    } else if (e == 't') {
                        out.push_back('\t');
                    } else if (e == 'u') {
                        ok = parseUnicodeEscape(out);
                    } else {
                        ok = false;
                    }
                } else {
                    ok = false;
                }
            } else {
                out.push_back(c);
            }
        }
        return ok && selesai;
    }

    bool parseArray(JsonValue& out) {
        out.type = JsonValue::Type::Array;
        bool ok = consume('[');
        skipSpasi();
        bool selesai = false;
        if (ok && consume(']')) {
            selesai = true;
        }
        while (ok && !selesai) {
            JsonValue v;
            ok = parseValue(v);
            if (ok) {
                out.array_value.push_back(v);
                skipSpasi();
                if (consume(',')) {
                    skipSpasi();
                } else if (consume(']')) {
                    selesai = true;
                } else {
                    ok = false;
                }
            }
        }
        return ok && selesai;
    }

    bool parseObject(JsonValue& out) {
        out.type = JsonValue::Type::Object;
        bool ok = consume('{');
        skipSpasi();
        bool selesai = false;
        if (ok && consume('}')) {
            selesai = true;
        }
        while (ok && !selesai) {
            std::string kunci;
            ok = parseString(kunci);
            skipSpasi();
            if (ok) {
                ok = consume(':');
            }
            JsonValue v;
            if (ok) {
                ok = parseValue(v);
            }
            if (ok) {
                out.object_value.push_back(std::make_pair(kunci, v));
                skipSpasi();
                if (consume(',')) {
                    skipSpasi();
                } else if (consume('}')) {
                    selesai = true;
                } else {
                    ok = false;
                }
            }
        }
        return ok && selesai;
    }
};

std::string kutipJson(const std::string& teks) {
    std::ostringstream oss;
    oss << '"';
    for (std::size_t i = 0; i < teks.size(); i++) {
        unsigned char c = static_cast<unsigned char>(teks[i]);
        if (c == '"') {
            oss << "\\\"";
        } else if (c == '\\') {
            oss << "\\\\";
        } else if (c == '\n') {
            oss << "\\n";
        } else if (c == '\r') {
            oss << "\\r";
        } else if (c == '\t') {
            oss << "\\t";
        } else if (c < 0x20) {
            oss << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c)
                << std::dec << std::setfill(' ');
        } else {
            oss << static_cast<char>(c);
        }
    }
    oss << '"';
    return oss.str();
}

std::string angkaJson(double v, int presisi = 6) {
    std::ostringstream oss;
    if (!std::isfinite(v)) {
        oss << "0";
    } else {
        oss << std::fixed << std::setprecision(presisi) << v;
    }
    return oss.str();
}

// ---------- pembaca field request ----------

long long ambilBulat(const JsonValue& obj, const std::string& kunci, long long nilai_default) {
    const JsonValue* v = obj.cari(kunci);
    long long hasil = nilai_default;
    if (v != nullptr && v->type == JsonValue::Type::Number) {
        hasil = static_cast<long long>(v->number_value);
    }
    return hasil;
}

double ambilAngka(const JsonValue& obj, const std::string& kunci, double nilai_default) {
    const JsonValue* v = obj.cari(kunci);
    double hasil = nilai_default;
    if (v != nullptr && v->type == JsonValue::Type::Number) {
        hasil = v->number_value;
    }
    return hasil;
}

std::string ambilTeks(const JsonValue& obj, const std::string& kunci, const std::string& nilai_default) {
    const JsonValue* v = obj.cari(kunci);
    std::string hasil = nilai_default;
    if (v != nullptr && v->type == JsonValue::Type::String) {
        hasil = v->string_value;
    }
    return hasil;
}

bool ambilBool(const JsonValue& obj, const std::string& kunci, bool nilai_default) {
    const JsonValue* v = obj.cari(kunci);
    bool hasil = nilai_default;
    if (v != nullptr && v->type == JsonValue::Type::Bool) {
        hasil = v->bool_value;
    }
    return hasil;
}

bool punyaField(const JsonValue& obj, const std::string& kunci) {
    return obj.cari(kunci) != nullptr;
}

void kirimError(httplib::Response& res, int status, const std::string& pesan) {
    res.status = status;
    res.set_content("{\"error\": " + kutipJson(pesan) + "}", "application/json");
}

// ---------- penulis respons ----------

std::string ruteJson(const RuteRingkas& rute, const ActiveDest& aktif, int n) {
    std::ostringstream oss;
    oss << "{\"urutan_idx\": [";
    for (int i = 0; i < n; i++) {
        if (i > 0) {
            oss << ", ";
        }
        oss << rute.urutan_idx[i];
    }
    oss << "], \"urutan_place_id\": [";
    for (int i = 0; i < n; i++) {
        if (i > 0) {
            oss << ", ";
        }
        oss << aktif[rute.urutan_idx[i]].place_id;
    }
    oss << "], \"urutan_nama\": [";
    for (int i = 0; i < n; i++) {
        if (i > 0) {
            oss << ", ";
        }
        oss << kutipJson(aktif[rute.urutan_idx[i]].place_name);
    }
    oss << "], \"total_jarak_km\": " << angkaJson(rute.total_jarak_km)
        << ", \"total_price_tiket\": " << rute.total_price_tiket
        << ", \"total_estimasi_biaya\": " << rute.total_estimasi_biaya << "}";
    return oss.str();
}

std::string hasilJson(const HasilEksekusi& hasil, const ActiveDest& aktif, int n, bool sertakanSampel) {
    std::ostringstream oss;
    oss << "{\"elapsed_ms\": " << angkaJson(hasil.elapsed_ms)
        << ", \"total_checked\": " << hasil.total_checked
        << ", \"total_feasible\": " << hasil.total_feasible
        << ", \"ditemukan\": " << (hasil.found ? "true" : "false")
        << ", \"best_route\": ";
    if (hasil.ada_rute_terbaik && hasil.found) {
        oss << ruteJson(hasil.rute_terbaik, aktif, n);
    } else {
        oss << "null";
    }
    oss << ", \"jumlah_sampel\": " << hasil.jumlah_sampel;
    if (sertakanSampel) {
        oss << ", \"sample_routes\": [";
        for (int k = 0; k < hasil.jumlah_sampel; k++) {
            if (k > 0) {
                oss << ", ";
            }
            oss << ruteJson(hasil.sampel_rute[k], aktif, n);
        }
        oss << "]";
    }
    oss << "}";
    return oss.str();
}

EvaluasiConfig buatConfig(const std::string& mode,
                          long long max_budget,
                          double max_jarak_km,
                          double tarif_per_km,
                          std::size_t batas_sampel,
                          bool kembali_ke_awal) {
    EvaluasiConfig config{};
    config.mode = (mode == "filter_budget") ? ModeUji::FILTER_BUDGET : ModeUji::EXHAUSTIVE;
    config.max_budget = max_budget;
    config.max_jarak = max_jarak_km;
    config.tarif_per_km = tarif_per_km;
    config.batas_sampel = batas_sampel;
    config.back = kembali_ke_awal;
    return config;
}

int bacaIds(const JsonValue& body, IdArray& ids) {
    int jumlah_id = 0;
    const JsonValue* arr = body.cari("ids");
    if (arr != nullptr && arr->type == JsonValue::Type::Array) {
        for (std::size_t k = 0; k < arr->array_value.size() && jumlah_id < MAX_N; k++) {
            if (arr->array_value[k].type == JsonValue::Type::Number) {
                ids[jumlah_id] = static_cast<int>(arr->array_value[k].number_value);
                jumlah_id++;
            }
        }
    }
    return jumlah_id;
}

} // namespace

int main(int argc, char* argv[]) {
    int port = 8080;
    if (argc >= 2) {
        port = std::atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            port = 8080;
        }
    }

    DestList data{};
    int jumlah_data = 0;
    std::string error = "";
    if (!loadDatasetCSV("data/destinations_clean.csv", data, jumlah_data, error)) {
        std::cout << "Gagal memuat dataset: " << error << "\n";
        return 1;
    }

    httplib::Server svr;

    // GET /api/destinations?city=Bandung  (tanpa city = semua destinasi)
    svr.Get("/api/destinations", [&data, jumlah_data](const httplib::Request& req, httplib::Response& res) {
        std::string kota = req.has_param("city") ? req.get_param_value("city") : "";
        DestList hasil{};
        int jumlah_hasil = 0;
        filterByKota(data, jumlah_data, kota, hasil, jumlah_hasil);

        std::ostringstream oss;
        oss << "{\"city\": " << kutipJson(kota) << ", \"total\": " << jumlah_hasil
            << ", \"destinations\": [";
        for (int i = 0; i < jumlah_hasil; i++) {
            if (i > 0) {
                oss << ", ";
            }
            oss << "{\"place_id\": " << hasil[i].place_id
                << ", \"place_name\": " << kutipJson(hasil[i].place_name)
                << ", \"category\": " << kutipJson(hasil[i].category)
                << ", \"city\": " << kutipJson(hasil[i].city)
                << ", \"price\": " << hasil[i].price
                << ", \"rating\": " << angkaJson(hasil[i].rating, 2)
                << ", \"lat\": " << angkaJson(hasil[i].lat, 7)
                << ", \"long\": " << angkaJson(hasil[i].lon, 7) << "}";
        }
        oss << "]}";
        res.set_content(oss.str(), "application/json");
    });

    // POST /api/run
    svr.Post("/api/run", [&data, jumlah_data](const httplib::Request& req, httplib::Response& res) {
        JsonValue body;
        JsonParser parser(req.body);
        bool json_ok = parser.parse(body) && body.type == JsonValue::Type::Object;
        if (!json_ok) {
            kirimError(res, 400, "Body JSON tidak valid.");
        } else {
            IdArray ids{};
            int jumlah_id = bacaIds(body, ids);
            if (jumlah_id < 1) {
                kirimError(res, 400, "Field \"ids\" wajib berisi minimal satu place_id.");
            } else {
                ActiveDest aktif{};
                int n = 0;
                pilihById(data, jumlah_data, ids, jumlah_id, aktif, n);

                if (n < 1) {
                    kirimError(res, 400, "Tidak ada place_id yang cocok di dataset.");
                } else if (n > BATAS_N_AMAN) {
                    kirimError(res, 400, "Jumlah destinasi maksimal " + std::to_string(BATAS_N_AMAN) + ".");
                } else {
                    DistMatrix matriks{};
                    createMatriksJarak(aktif, n, matriks);

                    std::string algo = ambilTeks(body, "algo", "keduanya");
                    std::string mode = ambilTeks(body, "mode", "exhaustive");
                    EvaluasiConfig config = buatConfig(mode,
                                                       ambilBulat(body, "max_budget", 0),
                                                       ambilAngka(body, "max_jarak_km", 0.0),
                                                       ambilAngka(body, "tarif_per_km", 0.0),
                                                       static_cast<std::size_t>(MAX_SAMPEL),
                                                       ambilBool(body, "kembali_ke_awal", true));

                    bool jalankan_iter = (algo == "iteratif" || algo == "keduanya");
                    bool jalankan_rek = (algo == "rekursif" || algo == "keduanya");

                    HasilEksekusi hasil_iter{};
                    HasilEksekusi hasil_rek{};
                    if (jalankan_iter) {
                        runHeapsIteratif(aktif, n, matriks, config, hasil_iter);
                    }
                    if (jalankan_rek) {
                        runHeapsRekursif(aktif, n, matriks, config, hasil_rek);
                    }

                    const HasilEksekusi& utama = jalankan_iter ? hasil_iter : hasil_rek;
                    std::ostringstream oss;
                    oss << "{\"n\": " << n
                        << ", \"algo\": " << kutipJson(algo)
                        << ", \"mode\": " << kutipJson(mode)
                        << ", \"elapsed_ms\": " << angkaJson(utama.elapsed_ms)
                        << ", \"total_checked\": " << utama.total_checked
                        << ", \"total_feasible\": " << utama.total_feasible
                        << ", \"ditemukan\": " << (utama.found ? "true" : "false")
                        << ", \"iteratif\": ";
                    oss << (jalankan_iter ? hasilJson(hasil_iter, aktif, n, true) : "null");
                    oss << ", \"rekursif\": ";
                    oss << (jalankan_rek ? hasilJson(hasil_rek, aktif, n, true) : "null");
                    oss << ", \"best_route\": ";
                    if (utama.found && utama.ada_rute_terbaik) {
                        oss << ruteJson(utama.rute_terbaik, aktif, n);
                    } else {
                        oss << "null";
                    }
                    oss << ", \"sample_routes\": [";
                    for (int k = 0; k < utama.jumlah_sampel; k++) {
                        if (k > 0) {
                            oss << ", ";
                        }
                        oss << ruteJson(utama.sampel_rute[k], aktif, n);
                    }
                    oss << "]}";
                    res.set_content(oss.str(), "application/json");
                }
            }
        }
    });

    // POST /api/benchmark
    svr.Post("/api/benchmark", [&data, jumlah_data](const httplib::Request& req, httplib::Response& res) {
        JsonValue body;
        JsonParser parser(req.body);
        bool json_ok = parser.parse(body) && body.type == JsonValue::Type::Object;
        if (!json_ok) {
            kirimError(res, 400, "Body JSON tidak valid.");
        } else {
            int max_n = static_cast<int>(ambilBulat(body, "max_n", 10));
            if (max_n < 1) {
                max_n = 1;
            }
            if (max_n > BATAS_N_AMAN) {
                max_n = BATAS_N_AMAN;
            }
            int repeats = static_cast<int>(ambilBulat(body, "repeats", 1));
            if (repeats < 1) {
                repeats = 1;
            }
            if (repeats > 50) {
                repeats = 50;
            }

            std::string mode = ambilTeks(body, "mode", "exhaustive");
            bool filter_mode = (mode == "filter_budget");
            long long max_budget = ambilBulat(body, "max_budget", 0);
            double max_jarak_km = ambilAngka(body, "max_jarak_km", 0.0);
            if (filter_mode && !punyaField(body, "max_budget") && !punyaField(body, "max_jarak_km")) {
                max_budget = 1; // default skenario terburuk: tidak ada rute lolos
            }
            double tarif_per_km = ambilAngka(body, "tarif_per_km", 0.0);
            bool kembali_ke_awal = ambilBool(body, "kembali_ke_awal", true);

            EvaluasiConfig config = buatConfig(mode, max_budget, max_jarak_km, tarif_per_km, 0, kembali_ke_awal);

            IdArray ids{};
            int jumlah_id = bacaIds(body, ids);
            if (jumlah_id < max_n) {
                jumlah_id = 0;
                for (int k = 0; k < max_n; k++) {
                    int idx = static_cast<int>((static_cast<long long>(k) * jumlah_data) / max_n);
                    ids[jumlah_id] = data[idx].place_id;
                    jumlah_id++;
                }
            }

            std::ostringstream oss;
            oss << "[";
            bool pertama = true;
            bool konsisten_semua = true;

            for (int n = 1; n <= max_n; n++) {
                ActiveDest aktif{};
                int n_aktif = 0;
                pilihById(data, jumlah_data, ids, n, aktif, n_aktif);
                if (n_aktif == n) {
                    DistMatrix matriks{};
                    createMatriksJarak(aktif, n, matriks);

                    int ulang = repeats;
                    if (n >= 10) {
                        ulang = 1;
                    }

                    double total_iter = 0.0;
                    double total_rek = 0.0;
                    double iter_min = 0.0;
                    double iter_max = 0.0;
                    double rek_min = 0.0;
                    double rek_max = 0.0;
                    long long checked_iter = 0;
                    long long checked_rek = 0;
                    bool konsisten = true;

                    for (int r = 0; r < ulang; r++) {
                        HasilEksekusi hi{};
                        HasilEksekusi hr{};
                        runHeapsIteratif(aktif, n, matriks, config, hi);
                        runHeapsRekursif(aktif, n, matriks, config, hr);

                        total_iter = total_iter + hi.elapsed_ms;
                        total_rek = total_rek + hr.elapsed_ms;
                        if (r == 0 || hi.elapsed_ms < iter_min) {
                            iter_min = hi.elapsed_ms;
                        }
                        if (r == 0 || hi.elapsed_ms > iter_max) {
                            iter_max = hi.elapsed_ms;
                        }
                        if (r == 0 || hr.elapsed_ms < rek_min) {
                            rek_min = hr.elapsed_ms;
                        }
                        if (r == 0 || hr.elapsed_ms > rek_max) {
                            rek_max = hr.elapsed_ms;
                        }
                        checked_iter = hi.total_checked;
                        checked_rek = hr.total_checked;
                        if (hi.total_checked != hr.total_checked || hi.found != hr.found ||
                            hi.rute_terbaik.urutan_idx != hr.rute_terbaik.urutan_idx) {
                            konsisten = false;
                        }
                    }

                    if (!konsisten) {
                        konsisten_semua = false;
                    }

                    long long total_perms = 1;
                    for (int f = 2; f <= n; f++) {
                        total_perms = total_perms * f;
                    }

                    if (!pertama) {
                        oss << ", ";
                    }
                    pertama = false;
                    oss << "{\"n\": " << n
                        << ", \"mode\": " << kutipJson(mode)
                        << ", \"repeats\": " << ulang
                        << ", \"total_perms\": " << total_perms
                        << ", \"iter_ms\": " << angkaJson(total_iter / ulang)
                        << ", \"rec_ms\": " << angkaJson(total_rek / ulang)
                        << ", \"iter_min_ms\": " << angkaJson(iter_min)
                        << ", \"iter_max_ms\": " << angkaJson(iter_max)
                        << ", \"rec_min_ms\": " << angkaJson(rek_min)
                        << ", \"rec_max_ms\": " << angkaJson(rek_max)
                        << ", \"checked_iter\": " << checked_iter
                        << ", \"checked_rec\": " << checked_rek
                        << ", \"konsisten\": " << (konsisten ? "true" : "false") << "}";
                }
            }
            oss << "]";
            res.set_content(oss.str(), "application/json");
            if (!konsisten_semua) {
                res.status = 500;
            }
        }
    });

    // Sajikan antarmuka web dari folder web/ (index.html sebagai halaman utama)
    svr.set_mount_point("/", "web");

    std::cout << "Server berjalan di http://127.0.0.1:" << port << "\n";
    std::cout << "API: GET /api/destinations, POST /api/run, POST /api/benchmark\n";
    std::cout << "Tekan Ctrl+C untuk berhenti.\n";

    bool listen_ok = svr.listen("127.0.0.1", port);
    if (!listen_ok) {
        std::cout << "Gagal membuka port " << port << ".\n";
        return 1;
    }
    return 0;
}
