// C API koşumu — Faz 4 / adım 1.
//
// Bu dosya BİLEREK saf C API'sini kullanır: capi.h dışında RaidenScript başlığı
// dahil edilmez. Amaç host'un gördüğü yüzeyi test etmek; iç başlıklar sızarsa
// gömme sözleşmesi test edilmemiş olur.
//
// Koşum:  make test          (hızlı)
//         make DEBUG=1 test  (sanitizer — ömür hatalarını burada yakala)

#include "capi.h"

#include <chrono>
#include <cmath>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

int gecen = 0;
int kalan = 0;

void bildir(bool tamam, const std::string& ad, const std::string& ek = {}) {
    if (tamam) {
        ++gecen;
        std::cout << "  ok    " << ad << '\n';
    } else {
        ++kalan;
        std::cout << "  HATA  " << ad;
        if (!ek.empty()) {
            std::cout << "  <- " << ek;
        }
        std::cout << '\n';
    }
}

bool yakin(double a, double b) { return std::fabs(a - b) < 1e-9; }

// --- host geri çağrısı: kaç kez, hangi argümanlarla çağrıldığını kaydeder ---
struct HostKayit {
    int cagriSayisi = 0;
    std::string sonModul;
    std::string sonFn;
    int sonArgc = 0;
    double sonArg0 = 0.0;
};

double hostGeriCagri(const char* modul, const char* fn, const double* args, int argc,
                     void* user) {
    auto* k = static_cast<HostKayit*>(user);
    ++k->cagriSayisi;
    k->sonModul = modul != nullptr ? modul : "";
    k->sonFn = fn != nullptr ? fn : "";
    k->sonArgc = argc;
    k->sonArg0 = (argc > 0 && args != nullptr) ? args[0] : 0.0;
    return 42.0;  // betiğe dönen sonuç
}

// 1 — argümansız çağrı
void t1() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm, "fn iki():\n    return 2\n", "t1.rai");
    double out = -1.0;
    const int c = rs_call(vm, "iki", nullptr, 0, &out);
    bildir(e == 0 && c == 0 && yakin(out, 2.0), "argumansiz cagri -> 2",
           e != 0 ? rs_last_error(vm) : (c != 0 ? rs_last_error(vm) : "deger " + std::to_string(out)));
    rs_free(vm);
}

// 2 — argümanlı çağrı
void t2() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm, "fn topla(a, b):\n    return a + b\n", "t2.rai");
    const double args[2] = {3.0, 4.0};
    double out = -1.0;
    const int c = rs_call(vm, "topla", args, 2, &out);
    bildir(e == 0 && c == 0 && yakin(out, 7.0), "argumanli cagri 3+4 -> 7",
           c != 0 ? rs_last_error(vm) : "deger " + std::to_string(out));
    rs_free(vm);
}

// 3 — sözdizimi hatası tam tanı metni döndürmeli
void t3() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm, "c = 5 ! 3\n", "t3.rai");
    const std::string h = rs_last_error(vm);
    const bool tamam = e != 0 && h.find("hata:") != std::string::npos &&
                       h.find("-->") != std::string::npos && h.find('^') != std::string::npos &&
                       h.find("ipucu:") != std::string::npos;
    bildir(tamam, "sozdizimi hatasi: konum + ok + ipucu", tamam ? "" : h);
    rs_free(vm);
}

// 4 — olmayan fonksiyon
void t4() {
    rs_vm* vm = rs_new();
    rs_eval(vm, "fn var_olan():\n    return 1\n", "t4.rai");
    double out = 0.0;
    const int c = rs_call(vm, "yok_boyle_bir_sey", nullptr, 0, &out);
    const std::string h = rs_last_error(vm);
    bildir(c != 0 && h.find("yok_boyle_bir_sey") != std::string::npos,
           "olmayan fonksiyon anlamli hata veriyor", h);
    rs_free(vm);
}

// 5 — host köprüsü: include game -> game.zar(5) -> geri çağrı
void t5() {
    HostKayit kayit;
    rs_vm* vm = rs_new();
    rs_set_host(vm, hostGeriCagri, &kayit);
    rs_register(vm, "game", "zar");

    const char* kaynak =
        "include game\n"
        "\n"
        "fn at():\n"
        "    return game.zar(5)\n";
    const int e = rs_eval(vm, kaynak, "t5.rai");
    double out = 0.0;
    const int c = rs_call(vm, "at", nullptr, 0, &out);

    const bool tamam = e == 0 && c == 0 && kayit.cagriSayisi == 1 && kayit.sonModul == "game" &&
                       kayit.sonFn == "zar" && kayit.sonArgc == 1 && yakin(kayit.sonArg0, 5.0) &&
                       yakin(out, 42.0);
    bildir(tamam, "host koprusu: include game -> game.zar(5)",
           tamam ? "" : (e != 0 || c != 0 ? rs_last_error(vm)
                                          : "cagri=" + std::to_string(kayit.cagriSayisi) +
                                                " fn=" + kayit.sonFn +
                                                " arg0=" + std::to_string(kayit.sonArg0) +
                                                " out=" + std::to_string(out)));
    rs_free(vm);
}

// 6 — bir VM = bir betik
void t6() {
    rs_vm* vm = rs_new();
    const int e1 = rs_eval(vm, "fn a():\n    return 1\n", "t6a.rai");
    const int e2 = rs_eval(vm, "fn b():\n    return 2\n", "t6b.rai");
    bildir(e1 == 0 && e2 != 0, "ikinci rs_eval reddediliyor", rs_last_error(vm));
    rs_free(vm);
}

// 7 — kayıtsız modül include edilirse eski davranış: uyarı + nil, çökme yok
void t7() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm, "include bilinmeyen\n\nfn n():\n    return 9\n", "t7.rai");
    double out = 0.0;
    const int c = rs_call(vm, "n", nullptr, 0, &out);
    bildir(e == 0 && c == 0 && yakin(out, 9.0), "kayitsiz include: uyari + nil, cokme yok",
           rs_last_error(vm));
    rs_free(vm);
}

// 8 — betikten fırlatılan istisna hata olarak dönmeli, çökmemeli
void t8() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm, "fn patla():\n    throw Error(\"olmadi\")\n", "t8.rai");
    double out = 0.0;
    const int c = rs_call(vm, "patla", nullptr, 0, &out);
    bildir(e == 0 && c != 0, "betik istisnasi hata olarak donuyor", rs_last_error(vm));
    rs_free(vm);
}

// 9 — aynı VM'de arka arkaya çağrılar (ömür: AST hâlâ yaşıyor mu)
void t9() {
    rs_vm* vm = rs_new();
    rs_eval(vm, "fn kare(x):\n    return x * x\n", "t9.rai");
    bool tamam = true;
    for (int i = 1; i <= 200; ++i) {
        const double a = static_cast<double>(i);
        double out = 0.0;
        if (rs_call(vm, "kare", &a, 1, &out) != 0 || !yakin(out, a * a)) {
            tamam = false;
            break;
        }
    }
    bildir(tamam, "200 ardisik cagri (AST omru)", rs_last_error(vm));
    rs_free(vm);
}

// --- dize kanalı (adım 5) ---

// Betikten gelen dizeyi okur, ters çevirip geri döndürür. Ayrıca sayı
// argümanların args[] yolundan gelmeye devam ettiğini doğrular.
struct DizeKayit {
    std::string gelen;
    bool ikinciSayiMi = false;
    double ikinciSayi = 0.0;
    bool ucuncuNullMu = false;
};

rs_vm* aktifVm = nullptr;

double dizeHost(const char* modul, const char* fn, const double* args, int argc, void* user) {
    (void)modul;
    auto* k = static_cast<DizeKayit*>(user);

    const char* s = rs_arg_str(aktifVm, 0);
    k->gelen = s != nullptr ? s : "<NULL>";

    if (argc > 1) {
        k->ikinciSayiMi = rs_arg_str(aktifVm, 1) == nullptr;
        k->ikinciSayi = args[1];
    }
    k->ucuncuNullMu = rs_arg_str(aktifVm, 7) == nullptr;  // sınır dışı -> NULL

    if (std::strcmp(fn, "yankila") == 0) {
        std::string ters(k->gelen.rbegin(), k->gelen.rend());
        rs_return_str(aktifVm, ters.c_str());
        return 0.0;  // yok sayılmalı
    }
    return 42.0;
}

// 10 — betik -> host dize, host -> betik dize, sayı yolu bozulmadan
void t10() {
    rs_vm* vm = rs_new();
    aktifVm = vm;
    DizeKayit k;
    rs_set_host(vm, dizeHost, &k);
    rs_register(vm, "ui", "yankila");
    const int e = rs_eval(vm,
                          "include ui\n"
                          "fn dene():\n"
                          "    d = ui.yankila(\"RaidenScript\", 7)\n"
                          "    return len(d)\n",
                          "t10.rai");
    double out = 0.0;
    const int c = rs_call(vm, "dene", nullptr, 0, &out);
    bildir(e == 0 && c == 0 && k.gelen == "RaidenScript" && yakin(out, 12.0),
           "dize gidiyor, dize donuyor (uzunluk 12)", rs_last_error(vm));
    bildir(k.ikinciSayiMi && yakin(k.ikinciSayi, 7.0),
           "sayi argumani args[] yolundan geliyor, rs_arg_str NULL");
    bildir(k.ucuncuNullMu, "sinir disi indis NULL donuyor");
    rs_free(vm);
    aktifVm = nullptr;
}

// 11 — rs_return_str çağrılmazsa eski sayı davranışı aynen sürüyor
void t11() {
    rs_vm* vm = rs_new();
    aktifVm = vm;
    DizeKayit k;
    rs_set_host(vm, dizeHost, &k);
    rs_register(vm, "ui", "sayiVer");
    rs_eval(vm,
            "include ui\n"
            "fn dene():\n"
            "    return ui.sayiVer(\"x\") + 1\n",
            "t11.rai");
    double out = 0.0;
    const int c = rs_call(vm, "dene", nullptr, 0, &out);
    bildir(c == 0 && yakin(out, 43.0), "dize donmeyen host cagrisi hala sayi",
           rs_last_error(vm));
    rs_free(vm);
    aktifVm = nullptr;
}

// 12 — geri çağrı dışında rs_arg_str NULL, rs_return_str sessiz
void t12() {
    rs_vm* vm = rs_new();
    const bool a = rs_arg_str(vm, 0) == nullptr;
    rs_return_str(vm, "yoksayilmali");
    const bool b = rs_arg_str(nullptr, 0) == nullptr;
    bildir(a && b, "geri cagri disinda dize kanali kapali");
    rs_free(vm);
}

// 13 — sonsuz özyineleme: yığın taşması yerine yakalanabilir hata
//
// Bu testin asıl işi ÇÖKMEMEK. Sınır yoksa süreç burada sessizce ölüyordu
// (JVM'de tüm Minecraft sunucusu, tek satır günlük bırakmadan).
void t13() {
    rs_vm* vm = rs_new();
    rs_set_max_depth(vm, 100);
    const int e = rs_eval(vm,
                          "fn dip(n):\n"
                          "    return dip(n + 1)\n",
                          "t13.rai");
    const double arg = 0.0;
    double out = 0.0;
    const int c = rs_call(vm, "dip", &arg, 1, &out);
    const std::string hata = rs_last_error(vm);
    bildir(e == 0 && c != 0 && hata.find("derin") != std::string::npos,
           "sonsuz ozyineleme cokme degil hata veriyor", hata);
    rs_free(vm);
}

// 14 — sınır aşımı betikte yakalanabilir ve VM sonrasında kullanılabilir kalıyor
void t14() {
    rs_vm* vm = rs_new();
    rs_set_max_depth(vm, 50);
    const int e = rs_eval(vm,
                          "fn dip(n):\n"
                          "    return dip(n + 1)\n"
                          "fn dene():\n"
                          "    try:\n"
                          "        dip(0)\n"
                          "    catch h:\n"
                          "        return 7\n"
                          "    return 0\n",
                          "t14.rai");
    double out = 0.0;
    const int c = rs_call(vm, "dene", nullptr, 0, &out);
    bildir(e == 0 && c == 0 && yakin(out, 7.0), "derinlik hatasi betikte yakalanabiliyor",
           rs_last_error(vm));

    // Sayaç geri alındı mı? Aynı VM'de sığ bir çağrı hâlâ çalışmalı.
    double out2 = 0.0;
    const int c2 = rs_call(vm, "dene", nullptr, 0, &out2);
    bildir(c2 == 0 && yakin(out2, 7.0), "derinlik sayaci cagri sonrasi sifirlaniyor",
           rs_last_error(vm));
    rs_free(vm);
}

// 15 — yerleşik metoda yanlış tipte argüman: çökme değil hata
void t15() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm,
                          "fn dene():\n"
                          "    return \"a,b\".split(5)\n",
                          "t15.rai");
    double out = 0.0;
    const int c = rs_call(vm, "dene", nullptr, 0, &out);
    const std::string hata = rs_last_error(vm);
    bildir(e == 0 && c != 0 && hata.find("split") != std::string::npos,
           "split(sayi) cokmuyor, tip hatasi veriyor", hata);
    rs_free(vm);
}

// 16 — tam sayı sınırları: taşma ve tanımsız kaydırma sessizce geçmiyor
void t16() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm,
                          "fn tasma():\n"
                          "    return 2 ** 64\n"
                          "fn kaydir():\n"
                          "    return 1 << 64\n"
                          "fn birUssu():\n"
                          "    return 1 ** 10000000000\n",
                          "t16.rai");
    const std::string evalHata = rs_last_error(vm);
    double out = 0.0;
    const int a = rs_call(vm, "tasma", nullptr, 0, &out);
    const int b = rs_call(vm, "kaydir", nullptr, 0, &out);
    double u = 0.0;
    const int d = rs_call(vm, "birUssu", nullptr, 0, &u);
    bildir(e == 0 && a != 0 && b != 0 && d == 0 && yakin(u, 1.0),
           "tasma ve gecersiz kaydirma hata, 1**buyuk aninda 1", evalHata);
    rs_free(vm);
}

// 17 — host'a giden hata metni: tip adı değil betiğin yazdığı mesaj
void t17() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm,
                          "fn dene():\n"
                          "    throw Error(\"tutar girilmedi\")\n",
                          "t17.rai");
    double out = 0.0;
    const int c = rs_call(vm, "dene", nullptr, 0, &out);
    const std::string hata = rs_last_error(vm);
    bildir(e == 0 && c != 0 && hata.find("tutar girilmedi") != std::string::npos,
           "istisna mesaji host'a ulasiyor", hata);
    rs_free(vm);
}

// --- host sınırı: kaçan istisna (adım 18) ---

// Kasten patlayan host: her çağrıda C++ istisnası fırlatır. Gerçek hayatta bu
// JS köprüsünde bir TypeError, JNI'da bir RuntimeException oluyor.
struct PatlayanKayit {
    int cagri = 0;
};

double patlayanHost(const char* modul, const char* fn, const double* args, int argc, void* user) {
    (void)modul;
    (void)fn;
    (void)args;
    (void)argc;
    ++static_cast<PatlayanKayit*>(user)->cagri;
    throw std::runtime_error("host cokuyor");
}

// 18 — host fonksiyonundan kaçan istisna C sınırını GEÇMEMELİ
//
// Eskiden istisna rs_call'ın içinden geçip host'a dönüyordu: 'extern "C"'
// sınırını aşmak tanımsız davranış, üstüne rs_call'ın çağrı başına açtığı
// Diagnostics geri takılmadan yok oluyor ve yorumlayıcı ölü nesneyi gösteriyordu.
void t18() {
    rs_vm* vm = rs_new();
    PatlayanKayit k;
    rs_set_host(vm, patlayanHost, &k);
    rs_register(vm, "ui", "patla");
    const int e = rs_eval(vm,
                          "include ui\n"
                          "fn dene():\n"
                          "    return ui.patla(1)\n"
                          "fn korumali():\n"
                          "    try:\n"
                          "        ui.patla(1)\n"
                          "    catch h:\n"
                          "        return 7\n"
                          "    return 0\n"
                          "fn sag():\n"
                          "    return 5\n",
                          "t18.rai");

    int c = 0;
    bool kacti = false;
    double out = 0.0;
    try {
        c = rs_call(vm, "dene", nullptr, 0, &out);
    } catch (...) {
        kacti = true;
    }
    const std::string hata = rs_last_error(vm);
    bildir(e == 0 && !kacti && c != 0 && hata.find("host") != std::string::npos,
           "host istisnasi C sinirini gecmiyor, hataya donuyor",
           kacti ? "istisna rs_call'dan kacti" : hata);

    // Host hatası betikte yakalanabilir olmalı — sıradan bir Error gibi.
    double y = 0.0;
    int cy = 0;
    bool kacti2 = false;
    try {
        cy = rs_call(vm, "korumali", nullptr, 0, &y);
    } catch (...) {
        kacti2 = true;
    }
    bildir(!kacti2 && cy == 0 && yakin(y, 7.0), "host hatasi betikte catch ile yakalanabiliyor",
           kacti2 ? "istisna kacti" : rs_last_error(vm));

    // VM sonrasında kullanılabilir kalmalı: ne yığın ne tanı sızdı.
    double s = 0.0;
    const int cs = rs_call(vm, "sag", nullptr, 0, &s);
    bildir(cs == 0 && yakin(s, 5.0), "kacan istisnadan sonra VM hala kullanilabilir",
           rs_last_error(vm));
    rs_free(vm);
}

// 19 — betiğin döndürdüğü dize host'a ulaşmalı
//
// rs_call'ın imzası double taşıyor ve öyle kalıyor (shipped host'lar ona bağlı);
// dize yan kanaldan okunuyor — host->betik yönündeki rs_return_str'ın eşi.
void t19() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm,
                          "fn ad():\n"
                          "    return \"Raiden\"\n"
                          "fn sayi():\n"
                          "    return 5\n"
                          // int(): host sayıları double gelir, "#5.0" olmasın.
                          "fn birlestir(a, b):\n"
                          "    return \"#\" + str(int(a + b))\n",
                          "t19.rai");
    double out = -1.0;
    const int c = rs_call(vm, "ad", nullptr, 0, &out);
    const char* s = rs_result_str(vm);
    bildir(e == 0 && c == 0 && s != nullptr && std::strcmp(s, "Raiden") == 0,
           "betikten donen dize rs_result_str ile okunuyor",
           s != nullptr ? std::string(s) : std::string("<NULL>"));

    // Sayı dönen çağrıdan sonra bayat dize kalmamalı.
    const int c2 = rs_call(vm, "sayi", nullptr, 0, &out);
    bildir(c2 == 0 && yakin(out, 5.0) && rs_result_str(vm) == nullptr,
           "sayi donen cagridan sonra rs_result_str NULL", rs_last_error(vm));

    // Hesaplanmış dize de gelmeli, out yine 0 kalmalı (eski sözleşme bozulmuyor).
    const double args[2] = {2.0, 3.0};
    double out3 = -1.0;
    const int c3 = rs_call(vm, "birlestir", args, 2, &out3);
    const char* s3 = rs_result_str(vm);
    bildir(c3 == 0 && s3 != nullptr && std::strcmp(s3, "#5") == 0 && yakin(out3, 0.0),
           "hesaplanmis dize donuyor, out 0 kaliyor",
           s3 != nullptr ? std::string(s3) : std::string("<NULL>"));
    rs_free(vm);
}

// 20 — metin biriktirme döngüde karesel olmamalı
//
// README'de ölçülmüş açık sorun: 12.000 parçada 'list.push + join'den 7,3 kat
// yavaş. Süre testi kırılgan olmasın diye makineyi kendi üstünde ölçüyoruz:
// aynı döngü, aynı parça sayısı, sadece biriktirme yöntemi farklı. Karesel
// davranışta oran parça sayısıyla büyür (60.000'de onlarca kat), doğrusalda
// 1 civarında kalır — 8 kat eşiği ikisinin ortasında geniş bir yer. Oran
// ölçüldüğü için sanitizer'lı koşumda da (her iki taraf birlikte yavaşlar)
// aynı eşik geçerli.
long long sureMs(rs_vm* vm, const char* fn, double* out) {
    const auto t0 = std::chrono::steady_clock::now();
    const int c = rs_call(vm, fn, nullptr, 0, out);
    const auto t1 = std::chrono::steady_clock::now();
    if (c != 0) {
        *out = -1.0;
    }
    return std::chrono::duration_cast<std::chrono::milliseconds>(t1 - t0).count();
}

void t20() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm,
                          // 60.000 parça x 12 harf = 720.000 harflik metin.
                          // Bilerek L2'yi taşırıyor: küçük metinde karesel
                          // kopyalama önbellekte kalıp ucuz görünüyor.
                          "fn listeyle():\n"
                          "    p = []\n"
                          "    for i in 0..60000:\n"
                          "        p.push(\"0123456789ab\")\n"
                          "    return len(p.join(\"\"))\n"
                          "fn ekleyerek():\n"
                          "    s = \"\"\n"
                          "    for i in 0..60000:\n"
                          "        s += \"0123456789ab\"\n"
                          "    return len(s)\n"
                          "fn toplayarak():\n"
                          "    s = \"\"\n"
                          "    for i in 0..60000:\n"
                          "        s = s + \"0123456789ab\"\n"
                          "    return len(s)\n",
                          "t20.rai");
    bildir(e == 0, "t20 betigi derlendi", rs_last_error(vm));

    double nListe = 0.0, nEkle = 0.0, nTopla = 0.0;
    const long long msListe = sureMs(vm, "listeyle", &nListe);
    const long long msEkle = sureMs(vm, "ekleyerek", &nEkle);
    const long long msTopla = sureMs(vm, "toplayarak", &nTopla);

    bildir(yakin(nListe, 720000.0) && yakin(nEkle, 720000.0) && yakin(nTopla, 720000.0),
           "uc yontem de ayni uzunlukta metin uretiyor",
           std::to_string(nListe) + "/" + std::to_string(nEkle) + "/" +
               std::to_string(nTopla));

    // Eşik ayarlamak isteyen insan için ham ölçüm; testin adı sabit kalsın diye
    // ayrı satır.
    std::cout << "  ~     olcum: liste+join " << msListe << "ms, '+=' " << msEkle
              << "ms, 's = s + x' " << msTopla << "ms\n";

    // Taban 0 ms ölçülebilir; mutlak taban payı bölmeyi ve gürültüyü kapatıyor.
    const long long tavan = msListe * 3 + 150;
    bildir(msEkle <= tavan, "'s += x' dogrusal (liste+join tabanina gore)",
           std::to_string(msEkle) + "ms > " + std::to_string(tavan) +
               "ms (taban " + std::to_string(msListe) + "ms)");
    bildir(msTopla <= tavan, "'s = s + x' dogrusal (liste+join tabanina gore)",
           std::to_string(msTopla) + "ms > " + std::to_string(tavan) +
               "ms (taban " + std::to_string(msListe) + "ms)");
    rs_free(vm);
}

// 21 — yerinde büyütme paylaşılan dizeyi bozmamalı
//
// Hızlı yolun tek tehlikesi bu: 't = s' varken 's += x' yaparsak t de değişirse
// dilin "dize değişmezdir" sözü (SPEC §2) kırılır. Takma adın her biçimi burada.
void t21() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm,
                          "fn takmaAd():\n"
                          "    s = \"ab\"\n"
                          "    t = s\n"
                          "    s += \"cd\"\n"
                          "    return t\n"
                          "fn listedeki():\n"
                          "    s = \"ab\"\n"
                          "    l = [s]\n"
                          "    s = s + \"cd\"\n"
                          "    return l[0]\n"
                          "fn kendine():\n"
                          "    s = \"ab\"\n"
                          "    s += s\n"
                          "    return s\n"
                          "fn kendineToplam():\n"
                          "    s = \"ab\"\n"
                          "    s = s + s\n"
                          "    return s\n"
                          // Parametre yuvası da aynı dizeyi tutar: içeride
                          // büyütmek çağıranın değişkenini bozmamalı.
                          "fn buyut(x):\n"
                          "    x += \"cd\"\n"
                          "    return x\n"
                          "fn argumandan():\n"
                          "    t = buyut(\"ab\")\n"
                          "    s = \"ab\"\n"
                          "    u = buyut(s)\n"
                          "    return s + \"|\" + t + \"|\" + u\n"
                          // Alan yuvası da hızlı yoldan geçiyor.
                          "class Kutu:\n"
                          "    ad: str = \"\"\n"
                          "    fn init(self):\n"
                          "        self.ad = \"ab\"\n"
                          "fn alanda():\n"
                          "    k = Kutu()\n"
                          "    eski = k.ad\n"
                          "    k.ad += \"cd\"\n"
                          "    return k.ad + \"|\" + eski\n"
                          // 'outer a = a + x' hızlı yoldan MUAF (hedefi
                          // findOuter, sağdaki adı find çözer — ayrı yuvaya
                          // düşebilirler). Muafiyet doğru sonucu bozmamalı:
                          // 'b' hızlı yolun şekline uymuyor (solda Ident değil
                          // Binary var), referans o.
                          "fn outerDene():\n"
                          "    a = \"dis\"\n"
                          "    b = \"dis\"\n"
                          "    fn ic():\n"
                          "        outer a = a + \"!\"\n"
                          "        outer b = \"\" + b + \"!\"\n"
                          "    ic()\n"
                          "    return a + \"|\" + b\n"
                          // Tip hatası hızlı yolda yutulmamalı.
                          "fn tipHatasiTopla():\n"
                          "    s = \"ab\"\n"
                          "    s = s + 5\n"
                          "    return s\n"
                          "fn tipHatasiEkle():\n"
                          "    s = \"ab\"\n"
                          "    s += 5\n"
                          "    return s\n",
                          "t21.rai");
    bildir(e == 0, "t21 betigi derlendi", rs_last_error(vm));

    struct Bekleme {
        const char* fn;
        const char* deger;
        const char* ad;
    };
    const Bekleme beklenen[] = {
        {"takmaAd", "ab", "takma ad 's += x' ile bozulmuyor"},
        {"listedeki", "ab", "listedeki kopya 's = s + x' ile bozulmuyor"},
        {"kendine", "abab", "'s += s' kendini ikiler"},
        {"kendineToplam", "abab", "'s = s + s' kendini ikiler"},
        {"argumandan", "ab|abcd|abcd", "parametrede buyutmek cagiranin dizesini bozmuyor"},
        {"alanda", "abcd|ab", "alanda 's += x' calisiyor, kopyayi bozmuyor"},
    };
    for (const auto& b : beklenen) {
        double out = 0.0;
        const int c = rs_call(vm, b.fn, nullptr, 0, &out);
        const char* g = rs_result_str(vm);
        bildir(c == 0 && g != nullptr && std::strcmp(g, b.deger) == 0, b.ad,
               g != nullptr ? std::string(g) : std::string("<NULL>"));
    }

    // 'outer' iki yolda da aynı yuvayı görmeli. Değerin kendisini değil, iki
    // yolun ANLAŞMASINI sınıyoruz — kapsam kuralı ne derse desin.
    {
        double out = 0.0;
        const int c = rs_call(vm, "outerDene", nullptr, 0, &out);
        const std::string g = rs_result_str(vm) != nullptr ? rs_result_str(vm) : "<NULL>";
        const std::size_t k = g.find('|');
        bildir(c == 0 && k != std::string::npos && g.substr(0, k) == g.substr(k + 1),
               "'outer a = a + x' genel yolla ayni sonucu veriyor", g);
    }

    // Hızlı yol tip hatasını yutmamalı: metne sayı eklenemez (SPEC §2).
    for (const char* fn : {"tipHatasiTopla", "tipHatasiEkle"}) {
        double out = 0.0;
        const int c = rs_call(vm, fn, nullptr, 0, &out);
        const std::string h = rs_last_error(vm);
        bildir(c != 0 && h.find("metin") != std::string::npos,
               std::string("'") + fn + "' hala tip hatasi veriyor", h);
    }
    rs_free(vm);
}

// 22 — f-string interpolasyonu içinde tırnaklı dize (SPEC §9 lexer kuralı 3).
//
// Spec, `{...}` bölümünün alt-lexer'la yeniden tarandığını ve dış metnin
// tırnağının iç ifadeyi BAĞLAMADIĞINI söylüyor: `f"kredi: {oyuncu["kredi"]}"`
// geçerli (karar tablosu 6. satır). Parser gövdeyi zaten böyle çözüyor; gövdeyi
// erken kesen yer lexer'dı — `scanString` ilk eşleşen tırnakta metni kapatıp
// süslü parantez derinliğine hiç bakmıyordu.
void t22() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm,
                          "fn yankila(x):\n"
                          "    return x\n"
                          // SPEC §9 kural 3'ün birebir örneği.
                          "fn specOrnek():\n"
                          "    oyuncu = {\"kredi\": \"7\"}\n"
                          "    return f\"kredi: {oyuncu[\"kredi\"]}\"\n"
                          // Çağrı argümanı olarak çift tırnaklı dize.
                          "fn cagriIcinde():\n"
                          "    return f\"[{yankila(\"ok\")}]\"\n"
                          // İç dizedeki süslü parantez derinliği bozmamalı.
                          "fn susluIceren():\n"
                          "    return f\"{yankila(\"{}\")}\"\n"
                          // Zaten çalışan hâl — gerileme koruması.
                          "fn tekTirnak():\n"
                          "    d = {\"k\": \"v\"}\n"
                          "    return f\"{d['k']}\"\n"
                          // '{{' / '}}' kaçışları bozulmamalı.
                          "fn susluKacis():\n"
                          "    return f\"{{x}}\"\n"
                          // Üç tırnaklı f-string içinde de aynı kural.
                          "fn ucluTirnak():\n"
                          "    d = {\"a\": \"b\"}\n"
                          "    return f\"\"\"x{d[\"a\"]}y\"\"\"\n"
                          // İç dizede kaçışlı tırnak: gövde ham taşınır, alt-lexer çözer.
                          "fn kacisliTirnak():\n"
                          "    return f\"{yankila(\"a\\\"b\")}\"\n"
                          // f-string içinde f-string: tırnaklar sırayla açılıp
                          // kapandığı için sayaç doğru yerde bitiriyor. İnce vaka,
                          // kilitli dursun.
                          "fn icIce():\n"
                          "    d = {\"a\": \"x\"}\n"
                          "    return f\"[{f\"ic {d[\"a\"]}\"}]\"\n",
                          "t22.rai");
    bildir(e == 0, "t22 betigi derlendi", rs_last_error(vm));

    struct Bekleme {
        const char* fn;
        const char* deger;
        const char* ad;
    };
    const Bekleme beklenen[] = {
        {"specOrnek", "kredi: 7", "SPEC ornegi: f\"...{oyuncu[\"kredi\"]}\""},
        {"cagriIcinde", "[ok]", "interpolasyonda cift tirnakli arguman"},
        {"susluIceren", "{}", "ic dizedeki suslu parantez derinligi bozmuyor"},
        {"tekTirnak", "v", "tek tirnakli ic dize hala calisiyor"},
        {"susluKacis", "{x}", "'{{' / '}}' kacislari bozulmadi"},
        {"ucluTirnak", "xby", "uc tirnakli f-string icinde cift tirnak"},
        {"kacisliTirnak", "a\"b", "ic dizede kacisli tirnak"},
        {"icIce", "[ic x]", "f-string icinde f-string"},
    };
    for (const auto& b : beklenen) {
        double out = 0.0;
        const int c = rs_call(vm, b.fn, nullptr, 0, &out);
        const char* g = rs_result_str(vm);
        bildir(c == 0 && g != nullptr && std::strcmp(g, b.deger) == 0, b.ad,
               g != nullptr ? std::string(g) : std::string("<NULL> ") + rs_last_error(vm));
    }
    rs_free(vm);
}

// 23 — indeksli hedefte metin biriktirme de karesel olmamalı
//
// Pass 2 's += x' ve 's = s + x'i düzeltti ama yalnız DEĞİŞKEN yuvası için. Aynı
// döngü 'd["s"] += x' diye yazılınca oku-değiştir-yaz yolu (indeksOku değeri
// KOPYALAYARAK döndürür) hâlâ her adımda tüm metni kopyalıyor. Ölçüm t20'nin
// yöntemiyle: makineyi kendi üstünde, aynı parça sayısıyla, 'list.push + join'
// tabanına oran olarak — sanitizer'lı koşumda da geçerli kalsın diye.
void t23() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm,
                          "fn listeyle():\n"
                          "    p = []\n"
                          "    for i in 0..60000:\n"
                          "        p.push(\"0123456789ab\")\n"
                          "    return len(p.join(\"\"))\n"
                          "fn haritada():\n"
                          "    d = {\"s\": \"\"}\n"
                          "    for i in 0..60000:\n"
                          "        d[\"s\"] += \"0123456789ab\"\n"
                          "    return len(d[\"s\"])\n"
                          "fn listede():\n"
                          "    L = [\"\"]\n"
                          "    for i in 0..60000:\n"
                          "        L[0] += \"0123456789ab\"\n"
                          "    return len(L[0])\n"
                          // 'd.s' haritada 'd["s"]' ile aynı yol (interp.cpp,
                          // noktayla haritaya yazma) — o da düzelmeli.
                          "fn noktayla():\n"
                          "    d = {\"s\": \"\"}\n"
                          "    for i in 0..60000:\n"
                          "        d.s += \"0123456789ab\"\n"
                          "    return len(d.s)\n",
                          "t23.rai");
    bildir(e == 0, "t23 betigi derlendi", rs_last_error(vm));

    double nListe = 0.0, nHarita = 0.0, nListede = 0.0, nNokta = 0.0;
    const long long msListe = sureMs(vm, "listeyle", &nListe);
    const long long msHarita = sureMs(vm, "haritada", &nHarita);
    const long long msListede = sureMs(vm, "listede", &nListede);
    const long long msNokta = sureMs(vm, "noktayla", &nNokta);

    bildir(yakin(nHarita, 720000.0) && yakin(nListede, 720000.0) &&
               yakin(nNokta, 720000.0),
           "indeksli biriktirme dogru uzunlukta metin uretiyor",
           std::to_string(nHarita) + "/" + std::to_string(nListede) + "/" +
               std::to_string(nNokta));

    std::cout << "  ~     olcum: liste+join " << msListe << "ms, 'd[k] +=' "
              << msHarita << "ms, 'L[i] +=' " << msListede << "ms, 'd.k +=' "
              << msNokta << "ms\n";

    const long long tavan = msListe * 3 + 150;
    struct Olcum {
        long long ms;
        const char* ad;
    };
    const Olcum olculen[] = {
        {msHarita, "'d[\"k\"] += x' dogrusal (liste+join tabanina gore)"},
        {msListede, "'liste[i] += x' dogrusal (liste+join tabanina gore)"},
        {msNokta, "'d.k += x' dogrusal (liste+join tabanina gore)"},
    };
    for (const auto& o : olculen) {
        bildir(o.ms <= tavan, o.ad,
               std::to_string(o.ms) + "ms > " + std::to_string(tavan) +
                   "ms (taban " + std::to_string(msListe) + "ms)");
    }
    rs_free(vm);
}

// 24 — indeksli yuvada yerinde büyütme gözlemlenebilir olmamalı
//
// t21'in indeks yolu için karşılığı. Yuvaya işaretçi alan hızlı yolun tek
// tehlikesi takma ad: 't = d["k"]' varken 'd["k"] += x' t'yi de değiştirirse
// SPEC §2 kırılır. Ayrıca hızlı yol var olmayan yuvayı YARATMAMALI ve tanı
// mesajlarını yutmamalı — hepsi burada.
void t24() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm,
                          "fn haritaTakmaAd():\n"
                          "    d = {\"k\": \"a\"}\n"
                          "    t = d[\"k\"]\n"
                          "    d[\"k\"] += \"b\"\n"
                          "    return t + \"|\" + d[\"k\"]\n"
                          "fn listeTakmaAd():\n"
                          "    L = [\"a\"]\n"
                          "    t = L[0]\n"
                          "    L[0] += \"b\"\n"
                          "    return t + \"|\" + L[0]\n"
                          // Aynı yuva iki yerden görünüyor: harita listede.
                          "fn paylasilanHarita():\n"
                          "    d = {\"k\": \"a\"}\n"
                          "    L = [d]\n"
                          "    t = L[0][\"k\"]\n"
                          "    d[\"k\"] += \"b\"\n"
                          "    return t + \"|\" + L[0][\"k\"]\n"
                          "fn kendine():\n"
                          "    d = {\"k\": \"ab\"}\n"
                          "    d[\"k\"] += d[\"k\"]\n"
                          "    return d[\"k\"]\n"
                          // Negatif indeks yuvayı doğru yerde bulmalı.
                          "fn negatifIndeks():\n"
                          "    L = [\"x\", \"a\"]\n"
                          "    L[-1] += \"b\"\n"
                          "    return L[0] + \"|\" + L[1]\n"
                          // Sayıda '+=' ve diğer bileşik atamalar bozulmamalı.
                          "fn sayilar():\n"
                          "    d = {\"n\": 1}\n"
                          "    d[\"n\"] += 4\n"
                          "    d[\"n\"] *= 3\n"
                          "    return str(d[\"n\"])\n"
                          // Var olmayan anahtar: hızlı yol sessizce yaratmamalı.
                          "fn yokAnahtar():\n"
                          "    d = {}\n"
                          "    d[\"yok\"] += \"x\"\n"
                          "    return \"olmamaliydi\"\n"
                          "fn sinirDisi():\n"
                          "    L = []\n"
                          "    L[0] += \"x\"\n"
                          "    return \"olmamaliydi\"\n"
                          "fn tipHatasi():\n"
                          "    d = {\"n\": 1}\n"
                          "    d[\"n\"] += \"x\"\n"
                          "    return \"olmamaliydi\"\n"
                          // Yuva METİN ama sağ taraf değil: hızlı yol burada
                          // devreye girip vazgeçmek zorunda, tanıyı yutmadan.
                          "fn metneSayi():\n"
                          "    d = {\"s\": \"a\"}\n"
                          "    d[\"s\"] += 1\n"
                          "    return \"olmamaliydi\"\n",
                          "t24.rai");
    bildir(e == 0, "t24 betigi derlendi", rs_last_error(vm));

    struct Bekleme {
        const char* fn;
        const char* deger;
        const char* ad;
    };
    const Bekleme beklenen[] = {
        {"haritaTakmaAd", "a|ab", "haritada takma ad 'd[k] += x' ile bozulmuyor"},
        {"listeTakmaAd", "a|ab", "listede takma ad 'L[i] += x' ile bozulmuyor"},
        {"paylasilanHarita", "a|ab", "paylasilan haritada eski kopya bozulmuyor"},
        {"kendine", "abab", "'d[k] += d[k]' kendini ikiler"},
        {"negatifIndeks", "x|ab", "negatif indeks dogru yuvayi buyutuyor"},
        {"sayilar", "15", "sayida bilesik atama bozulmadi"},
    };
    for (const auto& b : beklenen) {
        double out = 0.0;
        const int c = rs_call(vm, b.fn, nullptr, 0, &out);
        const char* g = rs_result_str(vm);
        bildir(c == 0 && g != nullptr && std::strcmp(g, b.deger) == 0, b.ad,
               g != nullptr ? std::string(g) : std::string("<NULL> ") + rs_last_error(vm));
    }

    // Hızlı yol tanıyı yutmamalı: yuva yoksa hata, tip tutmuyorsa hata.
    struct Hata {
        const char* fn;
        const char* parca;
    };
    // Aranan parçalar bilerek ASCII: kaynak dosyanın kodlaması testin sonucunu
    // belirlemesin.
    const Hata hatalar[] = {
        {"yokAnahtar", "anahtar"},
        {"sinirDisi", "indeksi"},
        {"tipHatasi", "tiplerde"},
        {"metneSayi", "metin"},
    };
    for (const auto& h : hatalar) {
        double out = 0.0;
        const int c = rs_call(vm, h.fn, nullptr, 0, &out);
        const std::string m = rs_last_error(vm);
        bildir(c != 0 && m.find(h.parca) != std::string::npos,
               std::string("'") + h.fn + "' hala hata veriyor", m);
    }
    rs_free(vm);
}

}  // namespace

// 25 — CRLF satir sonlu kaynak: bos satir blogu kapatmamali
//
// Gomulu kullanimda kaynak host'tan DIZE olarak geliyor (JNI/WASM), yani dosyayi
// Windows'ta metin kipinde acmanin CRLF->LF cevirisi devreye girmiyor. Lexer'in
// girinti islemesi bos satirdaki CR karakterini ICERIK sayiyordu: fonksiyonun
// ortasindaki bos bir satir girintiyi 0'a dusurup blogu kapatiyordu, ardindan
// gelen satir "beklenmeyen girinti" veriyordu.
//
// Gercek RaidenMC sunucusunda boyle yakalandi: rs.exe ayni dosyayi sorunsuz
// calistiriyordu (metin kipi CR'yi yutuyor), eklenti ise reddediyordu.
void t25() {
    rs_vm* vm = rs_new();
    const int e = rs_eval(vm,
                          "fn ucGetir():\r\n"
                          "    x = 1\r\n"
                          "\r\n"                // <- bos CRLF satiri, blogun ORTASINDA
                          "    return x + 2\r\n",
                          "t25.rai");
    double out = -1.0;
    const int c = rs_call(vm, "ucGetir", nullptr, 0, &out);
    bildir(e == 0 && c == 0 && yakin(out, 3.0),
           "CRLF kaynakta bos satir blogu kapatmiyor", rs_last_error(vm));
    rs_free(vm);

    // Sadece bosluk + CR iceren satir da bos sayilmali.
    rs_vm* vm2 = rs_new();
    const int e2 = rs_eval(vm2,
                           "fn dortGetir():\r\n"
                           "    y = 2\r\n"
                           "    \r\n"           // <- once bosluk, sonra CR
                           "    return y + 2\r\n",
                           "t25b.rai");
    double out2 = -1.0;
    const int c2 = rs_call(vm2, "dortGetir", nullptr, 0, &out2);
    bildir(e2 == 0 && c2 == 0 && yakin(out2, 4.0),
           "CRLF kaynakta bosluklu bos satir da blogu kapatmiyor", rs_last_error(vm2));
    rs_free(vm2);
}

// 26 — IC ICE rs_call: host geri cagrisinin ICINDEN VM yeniden cagriliyor.
//
// Gercek dunya kaynagi (4 Agu 2026, RaidenMC): mc.warpIsinla ilkeli oyuncuyu
// isinliyor, isinlanma sunucuda PlayerChangedWorldEvent'i basiyor, o olayin
// dinleyicisi de betigin baska bir fonksiyonunu cagiriyor -- yani DIS ilkel
// henuz donmemisken rs_call yeniden giriliyor.
//
// Kusur: ictek cagrinin son ilkeli DIZE dondurdugunde dize kanali (donenDizeVar)
// TRUE kaliyor, dis ilkelin SAYI sonucu da kopruk tarafinda dize saniliyordu.
// Betige bos dize gidiyor ve "int() donusturemedi: \"\"" olarak patliyordu --
// hata betikte aranip bulunamiyordu, cunku betikte degildi.
struct IcIceKayit {
    rs_vm* vm = nullptr;
    bool icerdeyiz = false;
    int icCagriSayisi = 0;
};

double icIceHost(const char* modul, const char* fn, const double* /*args*/, int /*argc*/,
                 void* user) {
    auto* k = static_cast<IcIceKayit*>(user);
    const std::string ad = fn != nullptr ? fn : "";
    (void) modul;

    if (ad == "dizeVer") {
        // Ic cagrinin son ilkeli: DIZE dondururuyor, yani dize kanalini doldurur.
        rs_return_str(k->vm, "merhaba");
        return 0.0;
    }
    if (ad == "isinla" && !k->icerdeyiz) {
        // Host, ilkelin ORTASINDA VM'e geri giriyor (olay dinleyicisi gibi).
        k->icerdeyiz = true;
        double ic = 0.0;
        rs_call(k->vm, "dunyaDegisti", nullptr, 0, &ic);
        ++k->icCagriSayisi;
        k->icerdeyiz = false;
    }
    return 1.0;  // dis ilkelin sonucu SAYI -- betikte int() ile okunuyor
}

void t26() {
    rs_vm* vm = rs_new();
    IcIceKayit kayit;
    kayit.vm = vm;
    rs_set_host(vm, icIceHost, &kayit);
    rs_register(vm, "mc", "isinla");
    rs_register(vm, "mc", "dizeVer");

    const int e = rs_eval(vm,
                          "include mc\n"
                          "fn dunyaDegisti():\n"
                          "    s = mc.dizeVer()\n"
                          "    return 0\n"
                          "\n"
                          "fn warp():\n"
                          "    if int(mc.isinla()) != 1:\n"
                          "        return 0\n"
                          "    return 7\n",
                          "t26.rai");
    double out = -1.0;
    const int c = rs_call(vm, "warp", nullptr, 0, &out);
    bildir(e == 0 && c == 0 && kayit.icCagriSayisi == 1 && yakin(out, 7.0),
           "ic ice rs_call dis ilkelin sayi sonucunu bozmuyor", rs_last_error(vm));
    rs_free(vm);
}

int main() {
    std::cout << "RaidenScript C API kosumu\n";
    t1();
    t2();
    t3();
    t4();
    t5();
    t6();
    t7();
    t8();
    t9();
    t10();
    t11();
    t12();
    t13();
    t14();
    t15();
    t16();
    t17();
    t18();
    t19();
    t20();
    t21();
    t22();
    t23();
    t24();
    t25();
    t26();
    std::cout << "\ngecen: " << gecen << "  kalan: " << kalan << '\n';
    return kalan == 0 ? 0 : 1;
}
