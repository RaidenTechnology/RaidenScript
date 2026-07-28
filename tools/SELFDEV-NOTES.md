# selfdev — tur günlüğü

Bu dosyayı döngünün her turu kendi bölümüyle uzatır (`## Pass <etiket>`). Amaç:
bir sonraki tur aynı yeri ikinci kez kazmasın ve insan sabah tek dosyaya bakıp ne
olduğunu görsün.

Döngünün kuralları `tools/selfdev-prompt.txt`'te, karar mantığı `tools/selfdev.rai`
içinde, dosya/süreç köprüsü `tools/rsdev.cpp`'de.

## Pass 0 — kurulum (28 Tem 2026, insan eliyle)

- `tools/rsdev.cpp`: RaidenScript'i gömen host. SPEC 6'daki `sys.*` bağlayıcısını
  açıyor: `run, read, readTrim, write, append, exists, grepTail, now, sleep, log`.
  Dilin CLI'sinde dosya ve süreç yok (tek modül `std.math`) — bu kasıtlı, o yüzden
  döngünün eli host tarafında, beyni betikte.
- `tools/selfdev.rai`: turu yöneten RaidenScript programı — dal ayırma, yeşil
  taban kontrolü, tur çalıştırma, kırmızıda geri sarma, kota sinyalinde durma.
- `tools/selfdev-build.cmd`: `make` + `make test` (w64devkit'i PATH'e koyar).
  Çıkış 0 yeşil, 1 derleme kırık, 2 test kırık.
- `tools/selfdev-pass.cmd`: duran brief'i Claude'a veren tek tur.
- Doğrulandı: host köprüsü çalışıyor (git komutu, dosya okuma/yazma, grepTail,
  zaman). Bulunan dil kusuru: f-string interpolasyonu içinde çift tırnaklı dize
  ayrıştırılamıyor — bir sonraki turun listesine yazıldı.

Sıradaki turun bakacağı ilk yer: README'deki üç açık sorun (host fonksiyonundan
kaçan istisnanın yığın sızdırması, `string +=` karesel davranışı, `rs_call`'ın
dize dönüşünde 0 vermesi).
