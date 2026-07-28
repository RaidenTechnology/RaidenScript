# selfdev — tur günlüğü

Bu dosyayı döngünün her turu kendi bölümüyle uzatır (`## Pass <etiket>`). Amaç:
bir sonraki tur aynı yeri ikinci kez kazmasın ve insan sabah tek dosyaya bakıp ne
olduğunu görsün.

Döngünün kuralları `tools/selfdev-prompt.txt`'te, karar mantığı `tools/selfdev.rai`
içinde, dosya/süreç köprüsü `tools/rsdev.cpp`'de.

## ⚠ ÖNCE BUNU OKU — `selfdev-build.cmd` kırık derlemeyi YEŞİL bildiriyor

**İnsan eli gerekiyor; döngüyü çalıştıran dosyalara turlar dokunamıyor (kural).**

`tools/selfdev-build.cmd`, `make` başarısız olduğunda 1 değil **0** döndürüyor.
Test kırıldığında (`exit /b 2`) doğru çalışıyor; derleme kırıldığında
(`exit /b 1`) çalışmıyor. Yani "çıkış 0 = yeşil" sözleşmesi derleme tarafında
geçersiz ve döngü **kırmızıda commit edebilir**.

Pass 2'de gerçekten oldu: bayat `.o` dosyaları yüzünden bağlama (link) hatası
alan bir koşum `EXIT=0` bildirdi. Yalıtılmış kopyayla iki kez doğrulandı.

Sebebi `( ... ) >> log 2>&1` bloğunun içindeki `exit /b`: blok yönlendirmeli
olduğu için `exit /b` toptan betiği bitirmiyor, sondaki `exit /b 0`'a düşülüyor.
(İki dalın neden farklı davrandığı tam çözülmedi — 2 geçiyor, 1 geçmiyor.)

Onarana kadar **çıkış koduna güvenme, log'un içine bak**: `logs/selfdev-build.log`
sonunda `warning:`, `undefined reference`, `Error <n>` var mı ve `kalan: 0` yazıyor
mu. (Ararken büyük/küçük harfe dikkat: `HATA` deseni Türkçe test adlarındaki
"hata" kelimesine de takılıyor.)

İkinci tuzak, aynı kökten: `make DEBUG=1` ile `make` aynı `build/` dizinini
paylaşıyor ve Makefile bayrak değişimini izlemiyor. Sanitizer koşumundan sonra
`make clean` yapmadan normal derlersen `_GLIBCXX_DEBUG` bulaşmış `.o`'larla
bağlama hatası alırsın. Sanitizer'a girip çıkarken daima `make clean`.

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

## Pass 2 — metin biriktirme (28 Tem 2026)

**Alan: yorumlayıcı/değer tarafı.** Pass 1 C API sınırındaydı, bu tur bilerek
başka yere baktı. README'de kalan tek ölçülmüş sorun kapandı; artık üçünün üçü
de kapalı.

Önce denetimler yazıldı (t20 süre, t21 doğruluk), kırmızıda görüldü — `+=`
1879 ms ve `s = s + x` 2382 ms, 54 ms'lik `list.push`+`join` tabanına karşı
(35 ve 44 kat). Düzeltmeden sonra ikisi de ~25 ms, yani tabandan hızlı.

Yapılan: dize değişmezliği *gözlemsel* sayıldı. Üstüne zaten yazılacak yuvadaki
dizenin kanıtlanmış tek sahibi varsa yerinde büyütülüyor; izin tek bir yerden
veriliyor (`value.hpp`, `yerindeTampon(s, sahip)` — `use_count()` tutmuyorsa
`nullptr`). `makeStr` artık const olmayan nesne yaratıyor (const doğmuş bir
nesneyi değiştirmek tanımsız davranış olurdu); görünen tip değişmedi. İki çağrı
yeri: `s += x` (sahip 1, yerel/`outer`/örnek alanı) ve `s = s + x` (sahip 2,
`visit(AssignStmt)` başındaki şekil tanıma). Ayrıntı ve gerekçe WORKLOG'da.

İki tuzak, bir sonraki tur için de geçerli:
- **Süre testinde boyut seçimi testin parçası.** 24.000 parçada (288 KB) karesel
  kopyalama L2'ye sığıyor ve ucuz görünüyor; test yeşil geçiyordu. 60.000'de
  (720 KB) gerçek davranış ortaya çıktı. Eşik mutlak süre değil, aynı koşumdaki
  `list.push`+`join` tabanına oran — sanitizer'lı koşumda da geçerli kalsın diye.
- **Kapanış değeri değil değişkeni yakalar.** `fn oku(): return s` yazıp `s`
  büyütülünce yeni değeri görmesi doğru; buna dayalı bir "bozulmadı" testi
  yanlış beklentidir.

Sıradaki turun bakacağı yerler, öncelik sırasıyla:
- **f-string içinde çift tırnaklı dize** — Pass 0'ın bulduğu ayrıştırıcı
  boşluğu, iki turdur el değmedi: `f{sys.read("a.txt")}` sözdizimi hatası. Ya
  çalıştır ya SPEC'e "kasıtlı olarak dışarıda" diye yaz. Bu artık en eski açık
  madde, sıradaki turun ilk işi olmalı.
- `d["k"] += x` ve `liste[i] += x` hâlâ karesel: oku-değiştir-yaz yolu
  (`indeksOku`/`indeksYaz`) değeri kopyalayarak taşıyor, büyütülecek yuva yok.
  Aynı `yerindeTampon` mantığı uygulanabilir ama yuvaya işaretçi almak gerekiyor.
- `rs_host_fail`: fırlatmadan hata bildirmek isteyen host için. Altyapısı Pass
  1'den var (`HostSonuc.hataMi`), geriye C tarafında bir fonksiyon kaldı.

## Pass 3 — f-string'de tırnaklı dize (28 Tem 2026)

**Alan: lexer/parser (sözcüksel katman).** Pass 1 C API sınırı, Pass 2
yorumlayıcı/değer tarafıydı; bu tur bilerek üçüncü bir yere baktı. Pass 0'ın
bulduğu, iki turdur elde kalan en eski açık madde kapandı.

`f"kredi: {oyuncu["kredi"]}"` artık çalışıyor.

**Karar: "SPEC'e kasıtlı olarak dışarıda yaz" seçeneği geçersizdi.** Brief iki
şık bırakıyordu ama SPEC §9 lexer kuralı 3 tam da bu satırı geçerli örnek olarak
gösteriyor, karar tablosu 6. satır da aynısını söylüyor. Yazılmış ama
uygulanmamış bir kuraldı; "dışarıda" demek spec'i koda uydurmak olurdu.

**Kusur lexer'daydı, parser zaten doğruydu.** `parser.cpp/fstring()` gövdeyi
derinlik + tırnak sayarak çözüyor. `lexer.cpp/scanString` ise ilk eşleşen
tırnakta metni kapatıp süslü parantez derinliğine bakmıyordu. Aynı hatayı bir
sonraki tur için özetlersek: **bir kural iki yerde ayrı ayrı uygulanıyorsa,
birinin doğru olması diğerini kurtarmıyor.**

Yapılan (ayrıntı WORKLOG'da):
- `scanString`: f-string'de `{...}` derinliği sayılıyor; derinlik varken tırnak
  iç dize açıyor, iç dizede süslü parantez sayılmıyor ve kaçış bir sonrakini
  yutuyor. `{{`/`}}` düz metin bölgesinde ham korunuyor.
- `fstring()`: iki tırnak tarayıcısına da aynı kaçış kuralı eklendi — iki taraf
  iç dizeyi aynı yerde bitirmezse gövde sessizce yanlış bölünür.
- Satır sonu kontrolü döngünün başına alındı (aşağıdaki tuzağa bak).

t22, sekiz denetim. 49 yeşil, temiz `make` sıfır uyarı, sanitizer yeşil.

**Üç tuzak, bir sonraki tur için de geçerli:**
- **Sözcüksel katmanda "kaçarsa EOF'a kadar kaçar".** Derinlik sayan bir
  duruma girdiğinde satır sonu kontrolünü öne almazsan, bozuk girdi tanı
  vermek yerine dosyanın sonuna kadar yutuluyor. Bozuk girdiyi de dene:
  `f"{a"`, `f"{g("x")`, `f"abc`.
- **Tesadüfen çalışan hâl gerileme koruması ister.** Üç tırnaklı f-string bu
  hatadan etkilenmiyordu (tek `"` üçlü kapanışa uymuyor). Düzeltirken kolayca
  bozulabilirdi; teste bağlandı. `{{`/`}}` ve tek tırnak için de aynısı.
- **Log'daki `HATA` deseni yanıltıyor** (Pass 0'ın notunu tekrarlıyorum, yine
  yakaladı): Türkçe test adlarındaki "hata" kelimesi `ok` satırlarına da
  takılıyor. Gerçek başarısızlık için satır başına demirle (`^\s*HATA`) ya da
  doğrudan `kalan: 0`'a bak.

Sıradaki turun bakacağı yerler, öncelik sırasıyla:
- **`d["k"] += x` ve `liste[i] += x` hâlâ karesel.** Pass 2'den devredildi ve
  artık en eski açık madde bu. Oku-değiştir-yaz yolu (`indeksOku`/`indeksYaz`)
  değeri kopyalayarak taşıyor; `yerindeTampon` mantığı uygulanabilir ama yuvaya
  işaretçi almak gerekiyor. Ölçüm şekli hazır: t20'nin `list.push`+`join`
  tabanına oran yöntemi aynen kullanılabilir.
- `rs_host_fail`: fırlatmadan hata bildirmek isteyen host için. Altyapısı Pass
  1'den var (`HostSonuc.hataMi`), geriye C tarafında bir fonksiyon kaldı. Üç
  turdur listede — küçük iş, biri alsın.
- Tek tırnaklı f-string interpolasyonun içinde bile satırında kapanmak zorunda.
  Bilinçli sınır (SPEC'e yazıldı), ama uzun ifadeler için `f"""..."""` gerekiyor;
  birileri buna takılırsa çok satırlı interpolasyon ayrı bir tur olabilir.

**Pass 2 ek notu — `outer` hızlı yoldan muaf.** `outer a = a + x` şeklinde hedef
`findOuter` ile (bu kapsamı atlayarak), sağdaki `a` ise sıradan `find` ile
çözülür; parametre gölgelerse iki ayrı yuva olur ve hızlı yol yanlış değeri
okurdu. Çözümleyici `outer a`yı `a` bu kapsamda tanımlıyken zaten reddediyor
(`'a' zaten bu kapsamda tanımlı`), yani pratikte aynı yuvaya düşüyorlar — ama bu
güvence çözümleyicinin kapsam kavramının çalışma zamanı `Environment`'ıyla
birebir örtüşmesine bağlı. Nadir bir şeklin hızı o bağı kurmaya değmedi;
`outer` genel yoldan geçiyor ve iki yolun anlaştığı bir denetim var.

## Pass 4 — indeksli hedefte metin biriktirme (28 Tem 2026)

**Alan: yorumlayıcı/atama yolu.** Pass 3 lexer'daydı, bu tur oraya dönmedi.
Pass 2'den devredilen, iki turdur elde kalan en eski açık madde kapandı:
`d["k"] += x`, `liste[i] += x` ve `d.k += x` artık doğrusal.

Kırmızı kanıt (60.000 parça, 82 ms `list.push`+`join` tabanına karşı):
`d["k"] +=` 3058 ms (36×), `liste[i] +=` 5199 ms (61×), `d.k +=` 4838 ms (57×).
Düzeltmeden sonra üçü de ~60 ms — tabanın altında.

Yapılan: `indeksYuvasi(obj, idx)` (`interp.cpp`, `metneEkle`'nin yanında) yuvanın
kendisine işaretçi veriyor; Pass 2'nin `yerindeTampon` mantığı sahip sayısı 1 ile
aynen uygulanıyor. İki çağrı yeri: `visit(AssignStmt)`'in IndexExpr dalı ve
haritaya noktayla yazma dalı. Ayrıntı ve gerekçe WORKLOG'da.

**Üç tuzak, bir sonraki tur için de geçerli:**
- **Yuva işaretçisi aldıktan sonra kullanıcı kodu çalıştırma.** Haritanın
  `entries`'i vektör; ekleme adresleri taşır ve işaretçi sarkar. Burada güvenlik
  sıradan geliyor: sağ taraf, nesne ve indeks işaretçiden ÖNCE değerlendiriliyor.
  Genel yol (`birlesik`/`ikili`) bilerek işaretçiye taşınmadı — ileride kullanıcı
  koduna dönebilecek tek yer orası. SPEC §2'ye değişmez olarak yazıldı.
- **Hızlı yol yeni yuva yaratmamalı.** `d["yok"] += x` hata vermeye devam
  etmeli, sessizce anahtar açmamalı. `indeksYuvasi` var olmayan yuvada `nullptr`
  dönüyor ve tanıyı eski yol veriyor; dört denetim buna bağlı.
- **Gerileme koruması kırmızıda yeşil görünür, bu doğru.** t24 (doğruluk)
  düzeltmeden önce de tamamen yeşildi; kırmızıda olması beklenen t23 (süre).
  "Denetim önce kırmızı olmalı" kuralını doğruluk denetimine uygularsan yanlış
  denetim yazarsın — t24 hızlı yolun BOZMAMASI gerekeni kilitliyor.

Sıradaki turun bakacağı yerler, öncelik sırasıyla:
- `rs_host_fail`: fırlatmadan hata bildirmek isteyen host için. Altyapısı Pass
  1'den var (`HostSonuc.hataMi`), geriye C tarafında bir fonksiyon kaldı. Dört
  turdur listede ve artık en eski açık madde — küçük iş, sıradaki tur bunu alsın.
- Tek tırnaklı f-string interpolasyonun içinde bile satırında kapanmak zorunda
  (SPEC'e yazılı sınır); uzun ifadeler için `f"""..."""` gerekiyor.
- `metneEkle` yalnız `+=`/`s = s + x` şekillerini tanıyor. `p.join`'un kendisi
  ve `f"..."` birleştirmesi ayrı yollar — ölçülmedi, karesel olup olmadıkları
  bilinmiyor. Ölçüm şekli hazır (t20/t23'ün oran yöntemi).
