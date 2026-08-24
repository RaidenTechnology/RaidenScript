// RaidenScript - ESP32 OLCUM turu.
//
// Bu program bir urun degil, bir sorunun cevabi: agac yuruyen yorumlayici bu cipe
// sigiyor mu, ve sigiyorsa hangi sinirlarla. Dort sayi ariyoruz ve hicbirini
// tahmin etmiyoruz:
//
//   1) FLASH   - derleme ciktisindan okunur, burada degil
//   2) RAM     - bos VM ve betik yuklendikten sonraki heap farki
//   3) DERINLIK- betik kac ic ice cagriyi kaldiriyor
//   4) HIZ     - sabit bir dongunun milisaniyesi
//
// DERINLIK OLCUMUNUN KURALI: yigin tasmasi yakalanabilir bir hata degil, sessiz
// oludur. O yuzden her denemeden ONCE sayiyi seri porta basiyoruz. Kart resetlenirse
// son basilan sayi duvarin yeridir - JVM'de de boyle olculmustu.

#include <Arduino.h>

extern "C" {
#include "capi.h"
}

// Olcumu ana gorevde degil, yigin boyutunu bizim sectigimiz bir gorevde yapiyoruz.
// Arduino'nun loop gorevi 8 KB ile gelir; yorumlayici icin bu az olabilir ve
// olcumun kendisi o sinira takilmamali.
static const uint32_t GOREV_YIGIN = 40 * 1024;

static double host(const char*, const char*, const double*, int, void*) { return 0; }

static void satir() { Serial.println(F("--------------------------------------------------")); }

static void yaz(const char* etiket, uint32_t deger, const char* birim) {
  Serial.printf("%-34s %8u %s\n", etiket, deger, birim);
}

static const char* BETIK =
    "fn derin(n):\n"
    "    if n <= 0:\n"
    "        return 0\n"
    "    return 1 + derin(n - 1)\n"
    "\n"
    "fn dongu(n):\n"
    "    t = 0\n"
    "    i = 0\n"
    "    while i < n:\n"
    "        t = t + i\n"
    "        i = i + 1\n"
    "    return t\n";

static void olcum(void*) {
  satir();
  Serial.println(F("RaidenScript - ESP32 olcum turu"));
  satir();
  Serial.printf("cip                                %s rev %d, %d cekirdek\n",
                ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores());
  yaz("cpu", ESP.getCpuFreqMHz(), "MHz");
  yaz("flash", ESP.getFlashChipSize() / 1024, "KB");
  yaz("psram", ESP.getPsramSize() / 1024, "KB");
  satir();

  uint32_t h0 = ESP.getFreeHeap();
  yaz("heap - VM'den once", h0, "bayt");

  rs_vm* vm = rs_new();
  if (!vm) { Serial.println(F("rs_new BASARISIZ - bellek yetmedi")); vTaskDelete(nullptr); return; }
  uint32_t h1 = ESP.getFreeHeap();
  yaz("heap - bos VM sonrasi", h1, "bayt");
  yaz("  bos VM maliyeti", h0 - h1, "bayt");

  rs_set_host(vm, host, nullptr);
  uint32_t t0 = millis();
  int hata = rs_eval(vm, BETIK, "olcum.rai");
  uint32_t tEval = millis() - t0;
  if (hata) { Serial.printf("eval hatasi: %s\n", rs_last_error(vm)); vTaskDelete(nullptr); return; }
  uint32_t h2 = ESP.getFreeHeap();
  yaz("heap - betik yuklendikten sonra", h2, "bayt");
  yaz("  betigin maliyeti", h1 - h2, "bayt");
  yaz("eval suresi", tEval, "ms");
  satir();

  // 4) HIZ
  double arg = 100000, sonuc = 0;
  t0 = millis();
  rs_call(vm, "dongu", &arg, 1, &sonuc);
  uint32_t tDongu = millis() - t0;
  Serial.printf("%-34s %8u ms  (sonuc %.0f)\n", "100.000 adimlik dongu", tDongu, sonuc);
  if (tDongu > 0) yaz("  adim/saniye", (uint32_t)(100000.0 / (tDongu / 1000.0)), "adim");
  satir();

  // 3) DERINLIK - her denemeden ONCE bas, reset olursa son sayi duvardir
  Serial.println(F("derinlik taramasi (her satir denemeden ONCE basilir):"));
  rs_set_max_depth(vm, 100000);   // sinir bizde degil, yiginda olsun
  for (int n = 10; n <= 4000; n = (n < 100) ? n + 10 : (n < 500 ? n + 25 : n + 100)) {
    Serial.printf("  deniyorum n=%d ... ", n);
    Serial.flush();
    double a = n, s = 0;
    int h = rs_call(vm, "derin", &a, 1, &s);
    if (h) { Serial.printf("HATA: %s\n", rs_last_error(vm)); break; }
    Serial.printf("tamam (%.0f)\n", s);
    Serial.flush();
  }
  satir();
  Serial.printf("gorev yigini: %u bayt, kalan: %u bayt\n",
                GOREV_YIGIN, uxTaskGetStackHighWaterMark(nullptr));
  Serial.println(F("olcum bitti."));
  rs_free(vm);
  vTaskDelete(nullptr);
}

void setup() {
  Serial.begin(115200);
  delay(2000);
  xTaskCreate(olcum, "rs_olcum", GOREV_YIGIN, nullptr, 5, nullptr);
}

void loop() { delay(1000); }
