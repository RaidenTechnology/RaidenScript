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

## Pass 1 — gömme sınırı (28 Tem 2026)

**Alan: C API host sınırı.** README'deki üç açık sorundan ikisi kapandı; üçüncüsü
(`string +=` karesel) bilerek elde kalmadı — o yorumlayıcı/değer tarafı, ayrı bir
tur hak ediyor.

Önce dört denetim `tests/capi_test.cpp`'ye yazıldı (t18, t19), kırmızıda görüldü,
sonra düzeltildi. Kırmızı kanıt: `istisna rs_call'dan kacti` ve `<NULL>`.

1. **Kaçan host istisnası.** `rs_host_fn` `extern "C"`; oradan çıkan bir C++
   istisnası yorumlayıcının karelerinden geçip `rs_call`'ın dışına ulaşıyordu.
   Yıkıcıların çalışmadığı host'larda (tarayıcıda JS istisnası) `derinlik_` her
   kaçışta bir kare sızdırıyordu. İstisna artık **doğduğu yerde** yakalanıyor
   (`capi.cpp`, `cb(...)` çağrısının etrafında), `HostSonuc.hataMi` ile taşınıyor
   ve `interp.cpp` tek bir yerde onu sıradan bir `Error`'a çeviriyor. Yan kazanç:
   host hatası betikte `catch` ile yakalanabiliyor.
2. **Ölü `Diagnostics` (yeni bulundu).** `rs_call` çağrı başına yığında bir
   `Diagnostics` açıp elle geri takıyordu; istisna yolunda o satır atlanıyor ve
   yorumlayıcı yok olmuş nesneyi göstermeye devam ediyordu. RAII (`TaniKapsami`).
3. **`rs_call`'ın dize dönüşü.** Yeni ve ek fonksiyon `rs_result_str(vm)`.
   `rs_call` imzası değişmedi, `out` dize dönen çağrıda hâlâ 0. Kanal her
   `rs_call`'da sıfırlanıyor (bayat metin okunmasın).

Doğrulama: `tools/selfdev-build.cmd` yeşil (26 denetim), temiz `make` sıfır uyarı,
`make DEBUG=1 test` (sanitizer) de yeşil. Anahtar kelime eklenmedi, 29/30 duruyor.

Sıradaki turun bakacağı yerler, öncelik sırasıyla:
- **`string +=` karesel** — README'de kalan tek ölçülmüş sorun. Muhtemelen
  `interp.cpp` `ikili()` içindeki `Str` birleştirmesi her seferinde yeni bir
  `shared_ptr<const string>` üretiyor; SPEC §2 dizeyi değişmez ilan ettiği için
  çözüm kopyayı silmek değil, tek sahipli durumda yerinde büyütmek olmalı.
- **f-string içinde çift tırnaklı dize** (Pass 0'ın bulduğu ayrıştırıcı boşluğu):
  `f{sys.read("a.txt")}` sözdizimi hatası. Ya çalıştır ya SPEC'e "kasıtlı olarak
  dışarıda" diye yaz — ikisi de kabul, kararsız bırakmak değil.
- `rs_host_fail`: fırlatmadan hata bildirmek isteyen host için. Artık altyapısı
  var (`HostSonuc.hataMi`), geriye C tarafında bir fonksiyon kaldı.
