/* rsdev — RaidenScript'i kendi geliştirme döngüsünün host'u yapar.
 *
 * Dilin CLI'si kasten kapalı bir kutu: tek kütüphane modülü std.math, dosya ve
 * süreç yok. Bu doğru bir karar (gömülen bir dil host'un iznini aşmamalı), ama
 * o yüzden saf bir .rai betiği kendi başına derleyip test edip commit atamaz.
 * Bu host tam da SPEC 6'daki 'sys.*' bağlayıcısını açar ve döngünün beynini
 * betiğe bırakır: karar veren taraf RaidenScript, eli olan taraf burası.
 *
 * Derleme:  make rsdev      ->  build/rsdev.exe
 * Kullanım: build/rsdev.exe tools/selfdev.rai
 */
#include "capi.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>

namespace {

std::string dosyaOku(const std::string& yol) {
    std::ifstream f(yol, std::ios::binary);
    if (!f) {
        return std::string{};
    }
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

bool dosyaYaz(const std::string& yol, const std::string& metin, bool ekle) {
    std::ofstream f(yol, ekle ? (std::ios::binary | std::ios::app) : std::ios::binary);
    if (!f) {
        return false;
    }
    f << metin;
    return f.good();
}

std::string kirp(const std::string& s) {
    const auto bas = s.find_first_not_of(" \t\r\n");
    if (bas == std::string::npos) {
        return std::string{};
    }
    const auto son = s.find_last_not_of(" \t\r\n");
    return s.substr(bas, son - bas + 1);
}

std::string kucuk(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

std::string zamanDamgasi() {
    const std::time_t t = std::time(nullptr);
    std::tm yerel{};
#ifdef _WIN32
    localtime_s(&yerel, &t);
#else
    localtime_r(&t, &yerel);
#endif
    char tampon[32];
    std::strftime(tampon, sizeof tampon, "%Y-%m-%d %H:%M:%S", &yerel);
    return std::string{tampon};
}

/* Betikten gelen dize argümanı; yoksa boş. */
std::string argMetin(rs_vm* vm, int i) {
    const char* s = rs_arg_str(vm, i);
    return s != nullptr ? std::string{s} : std::string{};
}

double hostKopru(const char* modul, const char* fn, const double* args, int argc, void* user) {
    (void)modul;
    auto* vm = static_cast<rs_vm*>(user);

    if (std::strcmp(fn, "run") == 0) {
        const std::string cmd = argMetin(vm, 0);
        if (cmd.empty()) {
            return -1.0;
        }
        std::fflush(stdout);
        return static_cast<double>(std::system(cmd.c_str()));
    }

    if (std::strcmp(fn, "read") == 0) {
        rs_return_str(vm, dosyaOku(argMetin(vm, 0)).c_str());
        return 0.0;
    }

    /* Komut çıktısını dosyaya yazdırıp okurken kenar boşluğu istemiyoruz —
     * git rev-parse'ın sonundaki satır sonu betikte string karşılaştırmasını
     * sessizce bozar. */
    if (std::strcmp(fn, "readTrim") == 0) {
        rs_return_str(vm, kirp(dosyaOku(argMetin(vm, 0))).c_str());
        return 0.0;
    }

    if (std::strcmp(fn, "write") == 0 || std::strcmp(fn, "append") == 0) {
        const bool ekle = std::strcmp(fn, "append") == 0;
        return dosyaYaz(argMetin(vm, 0), argMetin(vm, 1), ekle) ? 0.0 : 1.0;
    }

    if (std::strcmp(fn, "exists") == 0) {
        std::ifstream f(argMetin(vm, 0), std::ios::binary);
        return f.good() ? 1.0 : 0.0;
    }

    /* Kota/limit tespiti dosyanın SONUNDA aranır: 600 KB'lık bir oturum
     * günlüğünün başında geçen 'limit' kelimesi bizi yanlış yere durdurmasın. */
    if (std::strcmp(fn, "grepTail") == 0) {
        const std::string metin = kucuk(dosyaOku(argMetin(vm, 0)));
        const std::string aranan = kucuk(argMetin(vm, 1));
        if (aranan.empty()) {
            return 0.0;
        }
        const std::size_t pencere = 16384;
        const std::string kuyruk =
            metin.size() > pencere ? metin.substr(metin.size() - pencere) : metin;
        return kuyruk.find(aranan) != std::string::npos ? 1.0 : 0.0;
    }

    if (std::strcmp(fn, "now") == 0) {
        return static_cast<double>(std::time(nullptr));
    }

    if (std::strcmp(fn, "sleep") == 0) {
        const double saniye = argc > 0 ? args[0] : 0.0;
        if (saniye > 0.0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(
                static_cast<long long>(saniye * 1000.0)));
        }
        return 0.0;
    }

    if (std::strcmp(fn, "log") == 0) {
        const std::string satir = "[" + zamanDamgasi() + "] " + argMetin(vm, 0) + "\n";
        std::printf("%s", satir.c_str());
        std::fflush(stdout);
        dosyaYaz("logs/selfdev.log", satir, true);
        return 0.0;
    }

    return 0.0;
}

const char* const KAYITLI[] = {"run",    "read",  "readTrim", "write", "append",
                               "exists", "grepTail", "now",   "sleep", "log"};

}  // namespace

int main(int argc, char** argv) {
    const std::string betikYolu = argc > 1 ? argv[1] : "tools/selfdev.rai";
    const std::string kaynak = dosyaOku(betikYolu);
    if (kaynak.empty()) {
        std::fprintf(stderr, "rsdev: betik okunamadi: %s\n", betikYolu.c_str());
        return 2;
    }

    rs_vm* vm = rs_new();
    if (vm == nullptr) {
        std::fprintf(stderr, "rsdev: VM olusturulamadi\n");
        return 2;
    }

    rs_set_host(vm, hostKopru, vm);
    for (const char* ad : KAYITLI) {
        rs_register(vm, "sys", ad);
    }

    if (rs_eval(vm, kaynak.c_str(), betikYolu.c_str()) != 0) {
        std::fprintf(stderr, "rsdev: %s\n", rs_last_error(vm));
        rs_free(vm);
        return 1;
    }

    double sonuc = 0.0;
    if (rs_call(vm, "main", nullptr, 0, &sonuc) != 0) {
        std::fprintf(stderr, "rsdev: %s\n", rs_last_error(vm));
        rs_free(vm);
        return 1;
    }

    rs_free(vm);
    return static_cast<int>(sonuc);
}
