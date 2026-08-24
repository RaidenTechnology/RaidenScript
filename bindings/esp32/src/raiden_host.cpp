// RaidenScript - ESP32 host ilkelleri.
//
// Dilin ceviri birimlerine dokunmadan, capi.h uzerinden uc modul aciyoruz:
//   pin   - dijital/analog giris cikis
//   sure  - zamanlama
//   seri  - seri port
//
// Sinir sozlesmesi degismiyor: sayilar args[] icinde, metin yan kanaldan
// (rs_arg_str / rs_return_str). WASM ve JNI koprulerindeki kalibin aynisi.
#include <Arduino.h>
#include <string.h>

extern "C" {
#include "capi.h"
}

// pin.mod icin yon sabitleri betige sayi olarak gidiyor.
static const double YON_GIRIS = 0;
static const double YON_CIKIS = 1;
static const double YON_GIRIS_YUKARI = 2;

static bool esit(const char* a, const char* b) { return strcmp(a, b) == 0; }

// user = rs_vm*  (rs_set_host cagrilirken VM kendisi veriliyor) - metin kanali
// icin gerekli, cunku rs_arg_str vm istiyor ama geri cagriya vm gelmiyor.
double raidenHost(const char* modul, const char* fn, const double* args, int argc, void* user) {
  rs_vm* vm = (rs_vm*)user;
  // --- pin ---------------------------------------------------------------
  if (esit(modul, "pin")) {
    if (esit(fn, "mod") && argc >= 2) {
      const int bacak = (int)args[0];
      const int yon = (int)args[1];
      pinMode(bacak, yon == (int)YON_CIKIS ? OUTPUT
                    : yon == (int)YON_GIRIS_YUKARI ? INPUT_PULLUP : INPUT);
      return 0;
    }
    if (esit(fn, "yaz") && argc >= 2) { digitalWrite((int)args[0], args[1] != 0 ? HIGH : LOW); return 0; }
    if (esit(fn, "oku") && argc >= 1) return digitalRead((int)args[0]);
    if (esit(fn, "analogOku") && argc >= 1) return analogRead((int)args[0]);
    if (esit(fn, "pwm") && argc >= 2) {
      // 0.0..1.0 -> 8 bit. ESP32'de analogWrite arduino-esp32 3.x'te var.
      int deger = (int)(args[1] * 255.0);
      if (deger < 0) deger = 0;
      if (deger > 255) deger = 255;
      analogWrite((int)args[0], deger);
      return deger;
    }
    // sabitler
    if (esit(fn, "GIRIS")) return YON_GIRIS;
    if (esit(fn, "CIKIS")) return YON_CIKIS;
    if (esit(fn, "GIRIS_YUKARI")) return YON_GIRIS_YUKARI;
  }

  // --- sure --------------------------------------------------------------
  if (esit(modul, "sure")) {
    // delay() FreeRTOS'ta gorevi uyutur, watchdog beslenir - busy-wait yapmiyoruz.
    if (esit(fn, "bekle") && argc >= 1) { delay((uint32_t)args[0]); return 0; }
    if (esit(fn, "mikroBekle") && argc >= 1) { delayMicroseconds((uint32_t)args[0]); return 0; }
    if (esit(fn, "simdi")) return (double)millis();
  }

  // --- seri --------------------------------------------------------------
  if (esit(modul, "seri")) {
    if (esit(fn, "baslat")) { Serial.begin(argc >= 1 ? (uint32_t)args[0] : 115200); return 0; }
    if (esit(fn, "yaz")) {
      const char* s = vm ? rs_arg_str(vm, 0) : nullptr;
      if (s) Serial.print(s);
      else if (argc >= 1) Serial.print(args[0]);
      return 0;
    }
    if (esit(fn, "satir")) {
      const char* s = vm ? rs_arg_str(vm, 0) : nullptr;
      if (s) Serial.println(s);
      else if (argc >= 1) Serial.println(args[0]);
      return 0;
    }
    if (esit(fn, "varMi")) return Serial.available() > 0 ? 1 : 0;
  }
  return 0;
}

// Ilkelleri kaydeder. rs_eval'den ONCE cagrilmali - 'include pin' satiri
// eval sirasinda cozuluyor.
void raidenIlkelleriKaydet(rs_vm* vm) {
  static const char* PIN[] = {"mod", "yaz", "oku", "analogOku", "pwm", "GIRIS", "CIKIS", "GIRIS_YUKARI"};
  static const char* SURE[] = {"bekle", "mikroBekle", "simdi"};
  static const char* SERI[] = {"baslat", "yaz", "satir", "varMi"};
  for (const char* f : PIN) rs_register(vm, "pin", f);
  for (const char* f : SURE) rs_register(vm, "sure", f);
  for (const char* f : SERI) rs_register(vm, "seri", f);
}
