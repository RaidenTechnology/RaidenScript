# RaidenScript — Çalışma Günlüğü

> Devlog'ların ham maddesi. Her dönüm noktasında güncellenir.

---

## 📌 BURADAN DEVAM ET (26 Temmuz 2026'da duraklatıldı)

**Durum:** Faz 1'in 4/7 adımı bitti. Her şey commit'li (`1d2d861`), çalışan ağaç temiz.

```
[x] 1  iskelet + kaynak/konum + tanılama motoru
[x] 2  lexer                    15/15 örnek, 6.889 token
[x] 3  AST                      20 ifade + 16 deyim düğümü
[x] 4  parser                   15/15 örnek ayrışıyor
[x] 5  resolver                 15/15 temiz, 1.044 isim çözüldü
[x] 6  yorumlayıcı              ✅ rs run ÇALIŞIYOR — 10/10 örnek
[x] 7  REPL                     ✅ KULLANICI YAZDI
```

# 🎉 FAZ 1 TAMAMLANDI

`rs run` ve `rs` (REPL) çalışıyor. Dil ayakta.

---

## 26 Temmuz 2026 — Faz 1 / adım 7: REPL (kullanıcının kendi kodu)

**Bu adımın kodunu kullanıcı yazdı** — Claude tasarımı verdi, kullanıcı `repl.hpp`,
`repl.cpp`, `interp.hpp`'deki `setDiagnostics` ve `main.cpp` bağlantısını kendi
editöründe yazdı. Hackatime saati bu turdan itibaren işliyor.

### Kritik tasarım noktası (ve neden işe yaradığı)

REPL her turun `Source`/`Diagnostics`/`Program` nesnelerini vektörlerde **yaşatıyor**.
Sebebi: 1. turda tanımlanan bir fonksiyon (`FnObj`) gövdesine `const Stmt*` işaretçisi
tutuyor — o AST silinseydi 2. turda çağırmak çökerdi.

Kabul testi bunu doğruladı:
```
>>> fn kare(x):
...     return x * x
...
>>> kare(kare(3))
81
```
`kare` 3. turda tanımlandı, 5. turda iç içe çağrıldı. Çalışıyor.

### 🐛 REPL'in ortaya çıkardığı gerçek kusur

İlk testte `1 + 2 * 3` **hata verdi**: `tanımsız ad: '﻿1'`. Sebep **BOM**.

`Source::fromFile` BOM'u kırpıyordu ama **kurucu kırpmıyordu**. REPL
`Source("<repl>", metin)` diye doğrudan kurucuyu çağırdığı için boru ile gelen
girdideki BOM içeri sızıyordu. Terminalde elle yazarken görünmez, ama
`rs < betik.rai` ya da betikten besleme yaparken patlıyordu.

**Düzeltme:** BOM kırpma `fromFile`'dan alınıp **kurucuya** taşındı. Artık her iki
yol da (dosya ve bellek içi metin) tek yerden kapsanıyor.

### Kabul testleri — 7/7

| Test | Sonuç |
|---|---|
| `1 + 2 * 3` | `7` — ifade değeri yazdırılıyor (BOM'lu boruda bile) |
| `ad = "Raiden"` → `f"merhaba {ad}"` | `"merhaba Raiden"` — ortam turlar arası yaşıyor |
| `fn kare(x)` → `kare(kare(3))` | `81` — AST ömrü doğru |
| `1 / 0` → `2 + 2` | hata basıldı, REPL ölmedi, `4` verdi |
| `[1,2,3].map((x) => x * 10)` | `[10, 20, 30]` |
| `.cik` | temiz çıkış |

### Regresyon

10/10 çalışabilir örnek hâlâ geçiyor, 0 gerçek hata.

---

## Sırada: yayın turu

1. README'yi İngilizceye çevir (uluslararası hedef)
2. `v0.1` etiketi
3. GitHub'a push → `github.com/RaidenTechnology/raidenscript`
4. Stardance projesi (Hackatime projesi: **`raidenscript`**) + devlog + ship

Sonra **minimal Faz 4**: C API + WASM + `game.*` bağlayıcısı → STAR BREAKER'da
RaidenScript ile tanımlanmış tek bir silah. Faz 2 (tipler) ve Faz 3 (bytecode VM)
atlanıyor — tree-walk yorumlayıcı mod betikleri için fazlasıyla hızlı.

**Derleme:** `powershell -File build.ps1` (w64devkit'i kendi bulur)
**Sınama:** `build\rs.exe ast examples\12-algoritmalar.rai`

### ✅ Adım 5 BİTTİ (26 Tem) — `src/resolver.hpp/.cpp`

15/15 örnek temiz geçiyor, **1.044 isim çözüldü**. Çözümler AST'ye yazılmıyor,
`unordered_map<const Expr*, Resolution>` yan tablosunda duruyor — ağaç değişmedi.

**Doğrulanan davranışlar:**
- Kapanış yakalama: `02-fonksiyonlar` 3 upvalue, `12-algoritmalar` 7 upvalue
  (notlamalı fibonacci'nin `onbellek` + `fib` yakalaması), `09` 1 upvalue
- Host ayrımı kendiliğinden çalıştı: `06` 13 host (`game.*`), `10` 12 host (`mc.*`),
  `13` 5 host (`serial.*`), `07` 7 host (`sys.*`) — gömme tezi veriye yansıdı
- Hata yolları: `outer` dış kapsamda yoksa, `break`/`continue` döngü dışında,
  `return` fonksiyon dışında, `self`/`super` metot dışında, `super` tabansız sınıfta
- Uyarılar: kullanılmayan yerel değişken, hiçbir yerde tanımlanmamış ad

**Eklenen kural (SPEC'e yansıtılacak): fn/class/trait adları HOIST edilir.**
Her blokta gövdeler çözülmeden önce bu adlar tanımlanır, böylece sıralamadan
bağımsız birbirlerini çağırabilirler. `once()` kendinden sonra tanımlanan
`sonra()`'yı çağırabiliyor. Değişkenlerde hoisting YOK — SPEC §2'deki
"ilk atama tanımlamadır" kuralı aynen duruyor.

**🐛 Yazarken çıkan hata:** atama da değişkeni "kullanıldı" sayıyordu, bu yüzden
hiç okunmayan ama sürekli yazılan değişkenler ölü kod uyarısı almıyordu.
`lookup()` artık `used` bayrağını yalnızca OKUMA'da set ediyor.

---

### Adım 5 — Resolver: ne yapacak (plan, tamamlandı)

Yeni dosya `src/resolver.hpp/.cpp`. `ExprVisitor` + `StmtVisitor` uygulayacak
(AstDumper'ın yaptığı gibi — ağaç hiç değişmeyecek).

1. **Kapsam zinciri.** Blok/fonksiyon/sınıf başına bir kapsam. Bir kapsamdaki
   İLK atama tanımlamadır (SPEC §2); sonrakiler yeniden atamadır.
2. **`outer` semantiği.** `outer x = ...` dış kapsamdaki `x`'i hedefler; dışarıda
   yoksa hata.
3. **Kapanış upvalue'ları.** Lambda'nın kapattığı değişkenleri işaretle —
   yorumlayıcı bunları heap'te yaşatacak.
4. **Tanımsız isim hatası.** Kullanılan ama hiç tanımlanmamış her ad burada
   yakalanır; tanılama motoru zaten hazır (satır/sütun + ok işareti + ipucu).
5. **Bildirilmemiş sınıf alanı UYARISI** (SPEC §4, bulgu #3): `init` içinde
   `self.x = ...` ile yaratılan ve sınıf gövdesinde bildirilmeyen alanlar
   `any` tipini alır ve uyarı üretir.
6. **`self` / `super` bağlamı.** Metot dışında kullanılırsa hata.

### ✅ Adım 6 BİTTİ (26 Tem) — `src/value.*` + `src/interp.*`

**`rs run` çalışıyor. 10/10 çalışabilir örnek geçiyor, 0 gerçek hata.**
Kalan 5 örnek (`06/07/08/10/13`) host bağlayıcısı bekliyor — tasarım gereği,
`game.*`/`mc.*`/`sys.*`/`serial.*` Faz 4'te gelecek.

**Temsil kararı:** değerlerde `std::variant` DOĞRU araç (12 alternatif, özyineleme
shared_ptr ile kırılıyor, `std::visit` tam olarak ihtiyaç). AST'de 36 alternatifle
reddedilmişti — aynı araç, farklı ölçekte farklı sonuç.

**Akış kontrolü C++ istisnasıyla:** `ReturnSignal`/`BreakSignal`/`ContinueSignal`/
`ScriptThrow`. Tree-walk'ta en temiz yol; her `visit()`'in sinyal döndürmesi gerekmiyor.

**Prelude'un bir kısmı RaidenScript'te yazıldı.** `Error` sınıfı `PRELUDE_SRC`
içinde dilin kendisiyle tanımlı — bu sayede `class YetersizKredi(Error)` ve
`super.init(msg)` hiçbir özel durum kodu olmadan çalışıyor.

**Doğrulanan spec davranışları:**
- ✅ Doğruluk: `if sayac:` (sayac=0) bloğa GİRDİ, `if bos:` (nil) girmedi
- ✅ `/` her zaman float (`10 / 4 = 2.5`), `//` tam bölme (negatiflerde aşağı yuvarlama)
- ✅ `**` sağ birleşmeli — `2 ** 3 ** 2 = 512` (64 değil)
- ✅ Kapanış + notlama: `fib(50) = 12586269025` anında
- ✅ Kalıtım, `super.init`, metot geçersiz kılma, `is` ile alt sınıf kontrolü
- ✅ try/catch/finally, özel hata sınıfları
- ✅ UTF-8: `'Yıldırım'.len() == 8`, Türkçe i/İ ve ı/I dönüşümü doğru

**🔴 Çalıştırırken çıkan tasarım kararı: haritalarda nokta erişimi.**
`05` çalışmadı çünkü `oyuncu = {"kredi": 300}` bir harita ama `oyuncu.kredi`
yazmıştım. Önce "örnek hatalı" sandım — ama daha derin bir sorun: **host'tan gelen
olay verileri harita olarak gelir.** `06`'daki `olay.hedef.hp`, `10`'daki
`olay.oyuncu` hep bu kalıba dayanıyor. Nokta erişimi haritalarda çalışmazsa
gömme API'si `olay["hedef"]["hp"]` gibi okunmaz hâle gelir.
**Karar: haritalarda nokta erişimi desteklenir** (JS/Lua gibi), okuma ve yazma
ikisi de. **Yerleşik metotlar öncelikli** — `harita.len` metottur, anahtar değil;
çakışan anahtar için `harita["len"]` yazılır.

**Ek:** `std.math` uygulandı (sqrt/sin/cos/tan/log/exp/floor/ceil/abs/atan2/pow/
min/max + PI/E). Tam modül sistemi Faz 4'te ama bu 30 satır `15-mini-hesaplayici`'yi
tam çalışır hâle getirdi.

**Bilinen sınırlama:** döngüsel referanslar (`a.b = a`) sızdırıyor — `shared_ptr`
kullanıldığı için. Çöp toplayıcı Faz 3'ün işi, bilinen ve kabul edilen.

---

### Adım 6 — Yorumlayıcı: ne yapacak (plan, tamamlandı)

Yeni dosya `src/value.hpp` (değer temsili) + `src/interp.hpp/.cpp`.

- Değer: `int64`, `double`, `bool`, `nil`, `string`, `list`, `map`, fonksiyon,
  sınıf, örnek. Faz 1'de `shared_ptr` yeterli — GC Faz 3'te gelecek.
- **Doğruluk kuralı: SADECE `nil` ve `false` yanlıştır** (SPEC §2). `0` ve `""` doğru.
- **`/` her zaman float, `//` tam bölme** (SPEC §2).
- `and`/`or` kısa devre (bu yüzden AST'de `Logical` ayrı düğüm).
- `return`/`break`/`continue` C++ istisnasıyla taşınır (tree-walk'ta en temiz yol).
- `throw`/`try`/`catch`/`finally` → RaidenScript istisnaları.
- Prelude (SPEC §7.2): `print len type int float str bool range assert Error`.

**Bitiş çizgisi:** `rs run examples/01-temeller.rai` çalışsın.

### Aklında tut

- 15 örnek artık **regresyon takımı**. Her değişiklikten sonra hepsini koştur —
  lexer'daki `T?` hatası ve parser'daki brace-block hatası ikisi de bu sayede çıktı.
- Faz 0'da park edilen iki karar Faz 2'ye ait, şimdi uğraşma: tipli `catch` (#12),
  `sys.bekle` async kısıtı (#13).

---

---

## 26 Temmuz 2026 — Faz 0 başladı

**Dönüm noktası:** Projenin kuruluşu ve dil tanımının ilk taslağı.

### Yapılanlar

- **`SPEC.md` yazıldı** — dil tanımının v0 taslağı:
  - Hedefler ve *hedef olmayanlar* (kapsam patlamasına karşı ilk savunma)
  - 14 temel tasarım kararı, her biri gerekçesiyle
  - Sözdizimi turu: değişkenler, string'ler, koleksiyonlar, akış kontrolü, fonksiyonlar, sınıflar, trait'ler, hatalar, async, modüller, `view`, dekoratörler
  - Kademeli tip sistemi ve `T?` nil-güvenliği kuralı
  - Bellek modeli + host sınırında handle tablosu kararı
  - Gömme modeli: C API taslağı ve 5 host bağlayıcısı
  - 28 anahtar kelime (v1.0'a kadar tavan 30)
  - Operatör öncelik tablosu (Pratt parser bunu birebir uygular)
  - Tam EBNF grameri
  - Faz 1 MVP sınırı: neyin içeride, neyin hangi fazda olduğu

- **`examples/` ilk parti — 7 program** (hedef 30):
  - `01-temeller` — değişkenler, doğruluk kuralı, döngüler, aralıklar
  - `02-fonksiyonlar` — kapanışlar, özyineleme, `outer`, yüksek mertebeli fonksiyonlar
  - `03-siniflar` — kalıtım, trait'ler, geçersiz kılma
  - `04-koleksiyonlar` — liste/harita, dilimleme, iç içe yapılar
  - `05-hatalar` — try/catch/finally, özel hata sınıfı
  - `06-oyun-modu` — STAR BREAKER modu (gömme tezinin doğrulaması)
  - `07-otomasyon` — RaidenAI/Crimson betiği

### Bulgular

Örnekleri yazmak spec'te **7 kusur** ortaya çıkardı — Faz 0'ın tüm amacı buydu.
İkisi kırmızı (gramer dili yazamıyor), beşi sarı (karar bekliyor).
Ayrıntılar `SPEC.md` §11a'da.

En kritik ikisi:
1. Koşullu ifade (ternary) gramerde hiç yok, ama refleksle yazıldı.
2. Çok satırlı ok fonksiyonu (`() => { ... }`) gramerde tanımsız — ve gömme
   API'sinin en sık kalıbı tam olarak bu.

### Kararlar

- Dil çekirdeği küçük kalacak; "mod + plugin + uygulama + otomasyon + oyun"
  yeteneği dilden değil **host bağlayıcılarından** gelecek.
- Paket sistemi repo bazlı (Go modeli) — registry, sunucu, hesap, domain yok.
- Yol: tree-walking yorumlayıcı → bytecode VM. Native derleme sonraya.
- Uygulama dili C++ (WASM + native + gömülü tek kaynaktan çıkabilen tek seçenek).

### Sırada

- `examples/` 30'a tamamlanacak.
- §11a'daki 7 bulgu karara bağlanacak, gramer güncellenecek.
- Sonra Faz 1: lexer → Pratt parser → AST → resolver → tree-walking yorumlayıcı.

---

## 26 Temmuz 2026 — İsim kesinleşti: **RaidenScript**

Kullanıcı 8 aday önerdi, hepsi denetlendi. Kazanan **RaidenScript** — aynı adda dil
veya kayda değer proje olmadığı doğrulandı.

**Şema:** `RaidenScript` / kısaltma **RS** / komut `rs` / uzantı `.rai`

### Elenenler ve sebepleri (bir daha tartışılmasın)

| Aday | Neden elendi |
|---|---|
| RaidenScriptus | Uydurma Latince ek, yazım hatası gibi okunuyor |
| RaidenScripter | "Scripter" = betik yazan *kişi*; aracı değil kullanıcıyı adlandırıyor |
| RaidenScripturam | 17 karakter, *scriptura* = kutsal metin çağrışımı |
| RaidenScraptus | **"Scrap" = hurda/çöp.** Bir dil için felaket çağrışım |
| RaidenOS | İşletim sistemi adı — yanlış kategori |
| Raiden++ | `+` paket adı/URL'de geçersiz; arama motorları `++`'ı yutar → aranamaz |
| Raiden# | Yukarıdakiler + **`#` dilin kendi yorum karakteri**; URL'de fragment ayracı |

### Uzantı kararı

`.rai` seçildi. "**Rai**den"in ilk üç harfi *ve* 雷 (rai = gök gürültüsü) kökü —
çift anlam. Örnekler zaten bu uzantıdaydı, sıfır yeniden iş.

**Alınamayan uzantılar (doğrulandı, bir daha araştırılmasın):**
`.rs` Rust'ın · `.rds` R'ın serileştirme formatı + AWS RDS markası ·
`.rsc` MikroTik RouterOS betikleri · `.ra` RealAudio ·
`.raisc`/`.rasc`/`.rdsc`/`.rdnsc` telaffuz/uzunluk sorunları

### Uygulanan değişiklikler

- `SPEC.md` başlık + adlandırma tablosu, C API `rai_*` → `rs_*`,
  modül önbelleği `~/.raidenscript/pkg/`, örnek paket `rs-http`, `rs run dosya.rai`
- `README.md` yeniden yazıldı (adlandırma bölümü eklendi)
- Proje klasörü `rai/` → `raidenscript/`

---

## 26 Temmuz 2026 — 7 kusur çözüldü, örnekler 10/30

**Dönüm noktası:** Faz 0'ın ilk bulgu turu kapandı, gramer güncellendi.

### Çözülen 7 kusur ve spec'e işlenişi

| # | Karar | Nereye |
|---|---|---|
| 1 | `a if kosul else b` eklendi — öncelik 0, sağ birleşmeli | §2, §8, §9 |
| 2 | `=> { ... }` girinti kuralına resmi istisna | §2, §9 lexer kuralı 2 |
| 3 | Bildirilmemiş alan serbest ama **uyarı** üretir, tipi `any` | §4 |
| 4 | `/` her zaman float, `//` tam bölme | §2 |
| 5 | Prelude sabitlendi (dar); matematik `use std.math` ister | §7.2 |
| 6 | f-string `{...}` alt-lexer'la yeniden taranır | §9 lexer kuralı 3 |
| 7 | `Error` prelude'da sınıf, kalıtılabilir | §7.2 |

Ayrıca **§9'a sözcüksel katman kuralları** eklendi (3 istisna: parantez derinliği
girintiyi bastırır, brace_block'ta INDENT/DEDENT yok, f-string alt-lexer'ı).

### Yeni örnekler (10/30)

- `08-tipler` — kademeli tip, `T?` nil-güvenliği, daraltma, `?.`, `any` sınırı
- `09-kosullu-ve-lambda` — yeni eklenen iki gramer yapısının egzersizi
- `10-minecraft-plugin` — **ikinci host bağlayıcısı** (`mc.*`, JVM köprüsü)

`10` özellikle önemli: aynı dilin hem tarayıcı oyununa (`06`) hem Minecraft
sunucusuna girebildiğini gösteriyor. Gömme tezinin asıl kanıtı bu — dil çekirdeği
hiç değişmedi, sadece bağlayıcı farklı.

### Yeni bulgu (#8)

`09`'u yazarken `(olay) => olay.hedef.y = ...` yazdım — **atama bir ifade değil.**
Karar: öyle kalsın (`if (x = 5)` hatasının kapısını açmamak için). Süslü parantezli
gövde bu durumun da çözümü — kural 2'nin ikinci gerekçesi.

### Düzeltme

`02-fonksiyonlar` çıplak `sqrt()` kullanıyordu; prelude kararı gereği
`use std.math` + `math.sqrt()` oldu.

### Sırada

- Örnekler 30'a — özellikle async, string işleme, algoritma, İHA telemetrisi
- Sonra **Faz 1**: lexer → Pratt parser → AST → resolver → tree-walking yorumlayıcı

---

## 26 Temmuz 2026 — Faz 0 TAMAM (15/15 örnek, 13 kusur)

**Dönüm noktası:** Tasarım fazı kapandı. Kod yazmaya hazırız.

### Kapsam kararı

30 örnek hedefi **15'e indirildi**. Gerekçe: 10 örnek zaten 8 kusur bulmuştu ve
getiri azalıyordu; kalan bütçe *tekrar* yerine **test edilmemiş alana** harcandı.
15 hedefli örnek, 30 doldurma örnekten daha çok kusur buldu — nitekim son 5 örnek
tek başına 5 kusur çıkardı.

### Son 5 örnek

- `11-metin` — string API'si, dilimleme, UTF-8/Türkçe, biçimlendirme
- `12-algoritmalar` — kabarcık/hızlı sıralama, ikili arama, notlamalı fibonacci, asal eleği
- `13-iha-telemetri` — **üçüncü host bağlayıcısı** (`serial.*`), SUAS2026 yer istasyonu
- `14-hata-kurtarma` — hata hiyerarşisi, yeniden deneme, `finally` ile kaynak temizliği
- `15-mini-hesaplayici` — **RaidenScript'te yazılmış lexer + Pratt parser + değerlendirici**

`15` kasıtlı olarak meta seçildi: Faz 1'de C++'ta yazacağımız şeyin RaidenScript'teki
provası. En çok kusuru o buldu — çünkü ilk kez 200 satırlık *gerçek* bir program yazıldı.

### Yeni 5 kusur (9-13)

| # | Kusur | Karar |
|---|---|---|
| 9 | **Bileşik atama yoktu** — `self.i = self.i + 1` onlarca kez | ✅ `+= -= *= /= //= %= **=` eklendi |
| 10 | **Açık uçlu dilim gramerde yoktu** — `x[6..]` yazılamıyordu | ✅ İki uç da atlanabilir oldu |
| 11 | **🔴 `=>` sonrası `{` gerçek belirsizlik** — blok mu map mi? | ✅ JS çözümü: `{` her zaman blok, map için `({...})` |
| 12 | Tipli `catch` yok, `is` zinciri + elle rethrow gerekiyor | 🅿 Faz 2'ye park |
| 13 | Bloklayan `sys.bekle()` olay döngüsünü kilitler | ✅ Sadece `async fn` içinde `await` ile |

**11 numara en değerlisi:** `{` hem map literal'i hem `brace_block` başlatıyordu.
Faz 1'de parser yazılırken bulunsaydı yeniden yazım gerekirdi. Faz 0'ın var olma
sebebi tam olarak bu.

### Faz 0 bilançosu

- 3 belge (SPEC / README / WORKLOG), 15 örnek program
- **13 kusur bulundu ve 11'i çözüldü** (2'si bilinçli olarak sonraki faza park)
- Tek satır derleyici kodu yazılmadı — ve yazılmamalıydı

### Sırada: FAZ 1

```
1  Proje iskeleti   CMake + C++20, klasör yapısı, test koşucusu
2  Lexer            token tipleri, satır/sütun, INDENT/DEDENT,
                    f-string alt-lexer'ı, brace-block modu
3  AST              düğüm tipleri + ziyaretçi altyapısı
4  Parser           recursive descent (deyim) + Pratt (ifade)
5  Resolver         kapsam zinciri, isim çözümleme, kapanış upvalue'ları
6  Yorumlayıcı      tree-walking, değer temsili, ortamlar
7  CLI + REPL       `rs run dosya.rai` + etkileşimli kabuk
8  Hata mesajları   kaynak satırı + ok işareti
```

**İlk dönüm noktası:** `rs run examples/01-temeller.rai` çalışsın.

---

## 26 Temmuz 2026 — Faz 1 / adım 1: iskelet + tanılama motoru

**Dönüm noktası:** İlk C++ kodu. `rs.exe` derlenip çalışıyor.

### Araç zinciri kuruldu

Makinede hiçbir C++ derleyicisi yoktu (cmake/g++/clang/MSVC/WinSDK — hepsi yok).
**w64devkit v2.8.0** kuruldu: `C:\Users\imrai\tools\w64devkit`
(tek 7z-SFX, 57.3 MB, kurulum yok, yönetici yetkisi yok, hesap yok).

```
gcc/g++ 16.1.0   make 4.4.1   gdb 17.1   __cplusplus = 202002
```

⚠️ **Tuzak:** `w64devkit\bin` PATH'te olmazsa g++ kendi assembler'ını (`as`)
bulamaz ve "cannot execute 'as'" der. Sistem PATH'i kirletmemek için
`build.ps1` araç zincirini kendisi bulup PATH'i sadece o oturum için ayarlıyor.

### Yazılanlar

| Dosya | İş |
|---|---|
| `Makefile` | `make` / `make run FILE=…` / `make test` / `make clean`, `DEBUG=1` ile sanitizer |
| `build.ps1` | Windows sarmalayıcı; w64devkit'i kendisi bulur, sistem PATH'ine dokunmaz |
| `src/source.hpp/.cpp` | `Span` (bayt ofseti) + `Source` (satır indeksi, UTF-8 farkındalıklı satır/sütun) |
| `src/diag.hpp/.cpp` | Rust tarzı tanılama: `hata: …`, `--> dosya:satır:sütun`, kaynak satırı, ok işareti, ipucu |
| `src/main.cpp` | CLI: `run` / `tani` / `--version` / `--help` / REPL iskeleti |

**Neden önce tanılama motoru?** SPEC §1 hedef 4: "hata mesajları birinci sınıf
vatandaş". Sonradan eklenen hata altyapısı hep yamalı kalır — lexer'dan bile önce
yazıldı ki bundan sonraki her modül ilk günden düzgün hata versin.

### Doğrulama

- `-Wall -Wextra -Wpedantic -Wshadow -Wconversion` ile **sıfır uyarı**
- `rs --version`, `rs run <dosya>` çalışıyor
- **UTF-8 sütun testi geçti:** `öğüşçı = 1   # fn burada` satırında ok işareti
  sütun **16**'ya (doğru) düştü; bayt ofseti kullanılsaydı 22 olup 6 karakter
  kayacaktı. Türkçe kaynakta hata mesajları hizalı.

### Sırada

Faz 1 / adım 2: **lexer** — token tipleri, INDENT/DEDENT üretimi, f-string
alt-lexer'ı, `brace_block` modu, `=>` sonrası `{` ayrımı (SPEC §9 lexer kuralları).

---

## 26 Temmuz 2026 — Faz 1 / adım 2: LEXER çalışıyor

**Dönüm noktası:** 15 örneğin tamamı temiz taranıyor — 6.889 token, sıfır hata.

### Yazılanlar

| Dosya | İş |
|---|---|
| `src/token.hpp/.cpp` | `Tok` enum'u, `Token`, 32 girişlik anahtar kelime tablosu, okunur adlar |
| `src/lexer.hpp/.cpp` | Tarayıcının kendisi (~470 satır) |
| `src/main.cpp` | `rs tokens <dosya>` — girintiye göre hizalanmış token dökümü |

### SPEC §9'daki dört kural da uygulandı ve doğrulandı

| Kural | Sınama | Sonuç |
|---|---|---|
| 1. Parantez derinliği girintiyi bastırır | Çok satırlı map literal'i | ✅ içinde NEWLINE üretilmiyor |
| 2. `brace_block` içinde NEWLINE var, INDENT/DEDENT yok | `(olay) => { ... }` | ✅ deyimler ayrılıyor |
| 3. f-string gövdesi ham tutulur | `f"{olay.hedef.ad} vuruldu"` | ✅ parser'a bırakıldı |
| 4. `=>` sonrası `{` her zaman blok | Aynı dosyada map + blok | ✅ `lastSignificant_` ile ayrılıyor |

### Lexer yazarken netleşen kararlar (SPEC §9'a işlendi)

- **Tanımlayıcılar UTF-8** → `ateş`, `sayaç`, `yıldırım` geçerli isimler.
  Spec söylememişti; Türkçe yazan biri için en somut kolaylık olduğu için evet.
- **Bilimsel gösterim** (`1e10`, `2.5e-3`) eklendi — sayısal kodda kaçınılmaz.
- **`.` ancak ardından RAKAM gelirse ondalık noktadır.** Bu kural olmasa `1..10`
  aralığı `1.` + `.10` diye taranıp aralık sözdizimi çökerdi. Token dökümünde
  doğrulandı: `1` `..` `10`.
- **Girintide sekme yasak** — Python'un en bilinen yarası baştan kapatıldı.

### 🐛 Bütünleşme testinin yakaladığı hata

15 örneğin hepsini taramak **2 dosyada hata** verdi: `08-tipler` ve `13-iha-telemetri`,
ikisi de "beklenmeyen '?'". Sebep: lexer çıplak `?`'i hata sayıyordu, ama SPEC §4'teki
`T?` nullable tip eki tam olarak çıplak `?` kullanıyor (`-> Oyuncu?`).

**Düzeltme:** `Tok::Question` eklendi. Doğrusu lexer'ın karar vermemesi —
`?.` mı `T?` mi olduğunu bağlam belirler, o da parser'ın işi.

Ders: tek dosyalık sınamalar bunu bulamazdı. Örnek koleksiyonunu **regresyon
takımı** olarak koşmak Faz 0'ın beklenmedik ikinci getirisi oldu.

### Doğrulama

- `-Wall -Wextra -Wpedantic -Wshadow -Wconversion` → sıfır uyarı
- 15/15 örnek temiz, 6.889 token
- Hata yolu: kapanmamış metin, bilinmeyen kaçış, `!`, `?`, kapanmamış `(`
  → beşi de konum + ok işareti + ipucu ile raporlandı, **tarama durmadı**
  (kullanıcı hepsini tek seferde görüyor)
- UTF-8 sütunlar doğru: `sayaç = ` satırında `=` sütun 7 (bayt sayılsaydı 8)

### Sırada

Faz 1 / adım 3-4: **AST + parser**. Recursive descent (deyimler) + Pratt (ifadeler),
SPEC §8 öncelik tablosu birebir uygulanacak.

---

## 26 Temmuz 2026 — Faz 1 / adım 3-4: AST + PARSER çalışıyor

**Dönüm noktası:** 15 örneğin tamamı ayrıştırılıyor. Elimizde artık sözdizimi ağacı var.

### Yazılanlar

| Dosya | İş |
|---|---|
| `src/ast.hpp` | 20 ifade + 16 deyim düğümü, `TypeNode`, `Param`, `Program` |
| `src/parser.hpp/.cpp` | Özyinelemeli iniş (deyim) + öncelik tırmanışı (ifade) |
| `src/astdump.hpp/.cpp` | Ağacı yazdıran ziyaretçi |
| `src/main.cpp` | `rs ast <dosya> [--sessiz]` |

### C++ kalıp kararları

- **Temsil: sanal hiyerarşi + Ziyaretçi.** `std::variant` + `std::visit` düşünüldü
  ama 36 alternatifle özyinelemeli variant hem derlemeyi şişiriyor hem hata
  mesajlarını okunmaz kılıyor.
- **`accept()` gövdeleri için CRTP.** `ExprNode<D>` / `StmtNode<D>` sayesinde
  36 düğümde aynı tek satır elle yazılmadı.
- **Öncelik tırmanışı, tablo sürücülü Pratt değil.** Gramer sabit olduğu için
  tablo esneklik kazandırmıyor; 11 kademe = 11 fonksiyon, okunması çok daha kolay.
  `**` ve koşullu ifade sağ birleşmeli — `2**3**2` ağacı doğrulandı (`2**(3**2)`).

### 🔴 En önemli bulgu: SPEC §9 KURAL 2 YANLIŞTI

`brace_block` içinde INDENT/DEDENT bastırılınca şu **ayrıştırılamıyor**:

```
kaydet("vurulma", (olay) => {
    if olay.kritik:
        hasar = hasar * 2      ← bu girinti lexer'a hiç ulaşmıyordu
})
```

Bastırma kararı `(` ve `[` için doğru (içleri tek bir ifade), ama `brace_block`
**deyim** içeriyor ve deyimler blok yapısına muhtaç.

**Düzeltme:** brace_block kendi girinti bağlamını açar — NEWLINE de INDENT/DEDENT
de üretilir. Deyim sonu ayrıca `;` ve `}` önü olarak kabul edilir (tek satırlık
`=> { x = 1 }` için). Lexer + parser + SPEC üçü birden güncellendi.

### Diğer iki bulgu

- **Sınıf alanında tip artık isteğe bağlı** (#15). Gramer `IDENT ":" type` zorunlu
  kılıyordu ama `06`/`10`'da `ad = "PLASMA LANCE"` yazmıştım — kademeli tip
  felsefesiyle çelişiyordu.
- **UTF-8 BOM atlanıyor** (#16). Windows editörleri dosya başına `EF BB BF` koyuyor;
  lexer bunu çok baytlı karakter sanıp **ilk tanımlayıcıya yapıştırıyordu**
  (`kademe` yerine `﻿kademe`). Görünmez bir hataydı, AST dökümünde yakalandı.

### Doğrulama

- Sıfır derleyici uyarısı (`-Wall -Wextra -Wpedantic -Wshadow -Wconversion`)
- **15/15 örnek ayrıştırılıyor**
- Sağ birleşme doğrulandı: `2 ** 3 ** 2` → `2 ** (3 ** 2)`
- Zincirli koşullu ifade doğru iç içe geçiyor
- f-string alt-lexer'ı çalışıyor: `f"{o.ad} → {o.hp:.1f} kaldı"` → 4 parça,
  biçim eki `.1f` ayrı yakalandı
- `a.b?.c[1..]` → indeks(alan?.(alan.(ad))) + açık uçlu aralık

### Sırada

Faz 1 / adım 5-6: **resolver + yorumlayıcı**. Kapsam zinciri, isim çözümleme,
kapanış upvalue'ları; sonra ağaç yürüyen değerlendirici.
Ondan sonra `rs run examples/01-temeller.rai` gerçekten çalışacak.

---

## 26 Temmuz 2026 — Faz 1 / adım 5-6-7: FAZ 1 TAMAMLANDI

> ⚠️ **Bu üç adımın kaydı sonradan, 27 Temmuz'da commit geçmişinden yazıldı.**
> O oturumlarda alınan kararlar ve karşılaşılan tuzaklar burada eksik olabilir;
> hatırlananlar eklenmeli. Aşağıdakiler koddan ve commit'lerden doğrulanabilir olanlar.

| Adım | Commit | Boyut | Sonuç |
|---|---|---|---|
| 5 — resolver | `cfeb7bd` | +654 satır | 15/15 örnek temiz, 1.044 isim çözüldü |
| 6 — yorumlayıcı | `7243d6a` | +1.870 satır | `rs run` çalışıyor, 10/10 çalışabilir örnek |
| 7 — REPL | `548e96a` | +221 satır | Faz 1 tamamlandı |

### Yazılanlar

| Dosya | İş |
|---|---|
| `src/resolver.hpp/.cpp` | Kapsam zinciri, isim çözümleme, prelude denetimi (387+109 satır) |
| `src/value.hpp/.cpp` | Çalışma zamanı değer modeli — variant tabanlı (167+133 satır) |
| `src/interp.hpp/.cpp` | Ağaç yürüyen değerlendirici, std modülleri, yerleşikler (1.197+111 satır) |
| `src/repl.hpp/.cpp` | Etkileşimli kabuk (81+30 satır) |

Faz 1 sonu toplam: **5.175 satır C++20**, sıfır derleyici uyarısı.

### Koddan okunabilen kararlar

- **Prelude 10 isimle sabitlendi** (`resolver.cpp`): `print`, `len`, `type`, `int`,
  `float`, `str`, `bool`, `range`, `assert`, `Error`. Bu listeye girmeyen her şey
  `import std.*` ister.
- **Tanımsız isim hata değil uyarı.** Resolver bilmediği bir adı `Host` olarak işaretleyip
  *"host tarafından sağlandığı varsayılıyor; yazım hatası değilse sorun yok"* diyor.
  Gömülebilir dilde doğru varsayılan bu — 5 örnek (`game`, `sys`, `mc`, `serial`,
  `sunucu`) tam olarak bu yüzden ayrıştırılıyor ama çalışmıyor.
- **Bilinmeyen std modülü de uyarı**, nil olarak tanımlanıyor — Faz 2/3'te dolacak.

### 🐛 REPL'in ilk gün yakaladığı hata

`Source::fromFile` UTF-8 BOM'unu atlıyordu ama **yapıcı atlamıyordu**. REPL, bellekteki
bir metinden `Source` kuran ilk kod yolu olduğu için borulanan girdide BOM doğrudan
lexer'a gidiyor ve ilk tanımlayıcıya yapışıyordu. Görünmez bir hata; yeni bir giriş
noktası, hiçbir gözle taramanın bulamayacağı şeyi buldu.

---

## 27 Temmuz 2026 — Dilin ilk tasarım değişikliği: `use` → `import` + `include`

**Dönüm noktası:** Faz 1 bittikten sonraki ilk gerçek dil kararı. Fikir kullanıcıdan geldi:
donanım ve yazılım bağımlılıkları ayrı kelimelerle yazılsın.

### Karar ve gerekçesi

İlk hâliyle fikir zayıftı: iki kelime aynı işi yaparsa (`include serial` ile
`import math` arasında derleyici için fark yoksa) hiçbir şey beni `include math`
yazmaktan alıkoymaz. **Derleyicinin doğrulayamadığı kılavuz, kılavuz değildir.**

Güçlü hâli, farkı *ne getirdiği* yerine **ne zaman çözüldüğü** üzerine kurmak oldu:

| | `import` | `include` |
|---|---|---|
| Çözülme anı | çalışma zamanı | derleme / gömme anı |
| Kaynak | `std.*`, git reposu, `@ sürüm` | host'un derlemeye kattığı statik bağlayıcı |
| Tırnaklı yol | serbest | yasak |
| `@ sürüm` | serbest | yasak |

Böylece kural **uygulanabilir** oldu: ESP32'de repo çözecek çalışma zamanı yok, o yüzden
`include` tırnaklı yol ve sürüm etiketi kabul etmiyor. Donanım/yazılım ayrımı yan ürün.

**Köprü kalıbı (kullanıcının ikinci katkısı):** bir dosya ikisini birden içerebilir ve
asıl kullanım budur. Donanımı uygulamaya bağlayan dosya `include serial` + `import std.json`
şeklinde görünür; okuyan kişi ilk beş satırda "bu kod donanıma dokunuyor **ve** ağa çıkıyor"
diyebilir. `13-iha-telemetri.rai` bunun canlı örneği oldu.

### İki tur

**Tur 1 (`9c913fd`) — saf yeniden adlandırma.** `KwUse`→`KwImport`, `UseStmt`→`ImportStmt`.
Yeni davranış yok. Ayrı tur olmasının sebebi: bir şey bozulduğunda hangisinin bozduğu
belli olsun.

**Tur 2 (`44ec25d`) — `include`.** Yeni anahtar kelime, iki reddetme, isim çakışması
kontrolü, `13-iha-telemetri.rai`'ye köprü örneği.

### 🐛 Yeniden adlandırmanın öğrettikleri

- **Türkçe yerel ayar tuzağı.** Toplu değiştirme `Kwimport`'u büyütürken `KwİMPORT`
  üretti — Türkçede `i`'nin büyüğü `I` değil `İ` (U+0130). C++ tarafında sadece
  derlenmeyen bir karakter. Dilin lexer'ı UTF-8 tanımlayıcıları destekliyor ama
  derleyicisinin kaynağı desteklemiyor; toplu değiştirmede **büyük/küçük harf duyarlı**
  seçeneği şart.
- **Bayrak yanlış yerde sessizce yanlış davranır.** `isInclude` ataması önce
  `if (check(Tok::Str))` dalının içine düşmüştü; `include serial` için hiç kurulmuyor,
  yani `include` sessizce `import` gibi davranıyordu. Derleyici bunu yakalayamaz.
- **Derleyicinin göremediği dört yer:** AST dökümündeki `"use std"` etiketleri, iki
  kaynak yorumu ve bir örnek yorumu. Yeniden adlandırmada string'ler ve yorumlar
  ayrı bir tarama ister.

### İki sapma (plan dışı ama gerekli)

1. `include serial` std kütüphanesine gidip *"henüz uygulanmadı"* diyordu. `include`
   tanımı gereği std'den çözülmez — host sağlar. Uyarı ayrıldı:
   *"host bağlayıcısı henüz yok, statik bağlayıcılar Faz 4'te gelecek"*.
2. AST dökümü `include serial`'ı `import std serial` diye gösteriyordu; yeni özelliğin
   hata ayıklama görünümü onu ayırt edemiyordu.

### Doğrulama

- Sıfır derleyici uyarısı (`-Wall -Wextra -Wpedantic -Wshadow -Wconversion`)
- **10/10 çalışabilir örnek** geçiyor, 5'i host bağlayıcısı bekliyor (değişmedi)
- Üç hata yolu da konum + kaynak satırı + ok işareti + ipucu ile raporlanıyor:
  `include` tırnaklı yol, `include` sürüm etiketi, aynı adın iki kez bağlanması
- `import` anahtar kelime olarak taranıyor; eski `use` artık sıradan tanımlayıcı
- Anahtar kelime tablosu 33 giriş = **29 anahtar kelime + 4 operatör**

**Anahtar kelime bütçesi: 28 → 29. Tavan 30, geriye bir boşluk kaldı.**

### Sırada

Minimal Faz 4: C API + emscripten ile WASM, `game.*` bağlayıcısı, STAR BREAKER'da
RaidenScript ile tanımlanmış tek bir silah. Faz 2 (tipler) ve Faz 3 (bytecode VM)
kasıtlı olarak atlanıyor — ağaç yürüyen yorumlayıcı olay tabanlı mod betikleri için
fazlasıyla hızlı.

---

## 27 Temmuz 2026 — Faz 4 / adım 1: C gömme API'si (`fc7efd5`)

**Dönüm noktası:** Dil ilk kez kendi terminalinin dışına çıkabilir hâle geldi.

`src/capi.h` saf C: altı fonksiyon + `rs_host_fn` geri çağrısı. İçinde hiçbir C++ tipi
geçmiyor ki emscripten, JNI ve diğer köprüler doğrudan kullanabilsin.

**Kapsam kararları (bilinçli daraltma):**
- **Bir VM = bir betik.** `rs_eval` bir kez çağrılır. Çoklu betik ömür sorusunu
  büyütüyordu; gerektiğinde ikinci VM açmak daha ucuz.
- **Sınırda yalnız `double`.** JSON elendi: `std.json` yok ve köprüsü 200-300 satır ek
  iş. Sayı kopyalanır, sahiplik sorusu doğmaz.

**🐛 Üye sırası yıkım sırasıdır.** `rs_vm` ömür sahibi ve `FnObj` AST'ye ham işaretçi
tutuyor. Sıra `interp` → `prog` → `diag` → `src` olmalı; bozulursa yıkımda serbest
bırakılmış AST okunuyor. Bu sıra bir yorumla kilitlendi.

**🐛 `DEBUG=1`'de `-fsanitize=undefined` kullanılamıyor** — w64devkit'te `libubsan` yok.
Yerine libstdc++'ın denetimli kipi kondu.

`tests/capi_test.cpp` 9 test, `make test`.

---

## 27 Temmuz 2026 — Faz 4 / adım 2-4: WASM, JS köprüsü ve oyundaki ilk silah (`5bafeb8`)

**Dönüm noktası:** Yayınlanmış bir oyunda, tanımı RaidenScript'te olan ilk silah.

emsdk kuruldu (1,9 GB). `make wasm` → `dist/raidenscript.js` 62 KB + `.wasm` 392 KB.
JS köprüsü `bindings/js/rs-host.js`, bundler'sız, düz script etiketiyle çalışıyor.

**🐛 `-fwasm-exceptions` ZORUNLU.** emscripten C++ istisnalarını varsayılan olarak
kapatıyor; açık olmadan ilk `return`'de `__cxa_throw` abort ediyor — çünkü yorumlayıcı
akış kontrolünü (return/break/continue) istisnayla taşıyor. `-fexceptions` alternatifi
her fonksiyon dönüşünde JS'e geçiş demek, kabul edilemez yavaş.

**STAR BREAKER'da PLASMA LANCE.** `scripts/plazma.rai` hem sayıları hem ateş yelpazesini
tanımlıyor; motor `ates(aci)` çağırıyor, betik `game.mermiUret(aci)` ile dönüyor, mermiyi
motor üretiyor. **Mevcut silahların hiçbiri taşınmadı** — yayınlanmış oyunda regresyon
riski almamak için yeni bir giriş eklendi. Bağlama savunmacı: WASM ya da betik hata
verirse sahne motorun kendi yoluna düşüyor.

---

## 27 Temmuz 2026 — Faz 4 / adım 5: dize kanalı ve tarayıcıda çalışan banka (`a1b1422`, `01d9b33`)

**Dönüm noktası:** Sınırın yalnız sayı taşıması Faz 4'te bilinçli bir karardı, ama
metinsiz bir uygulama arayüzü yazılamıyor — IBAN, açıklama, hata mesajı hep dize.

**Çözüm: dizeler sayının İÇİNE sıkıştırılmadı.** `args[]` dizisi bir bayt bile değişmedi;
dizeler yanında ayrı bir kanalda taşınıyor (`rs_arg_str` / `rs_return_str`). `rs_host_fn`
imzası DEĞİŞMEDİ, yani STAR BREAKER'ın köprüsü etkilenmedi. "Şu double aslında bir
tutamak" gibi sessiz bir sözleşme de doğmadı — böyle bir sözleşme ilk yanlış okumada
sessizce yanlış para taşırdı.

**Metin host'tan betiğe ÇEKİLİYOR, itilmiyor:** betik `ui.girdi("iban")` der, host alan
adını okuyup değeri döndürür. Böylece `rs_call`'ın imzasına dokunmadan iki yön de açıldı.

**`demo/banka`:** IBAN mod-97 doğrulama, para biçimleme, transfer limitleri, EFT ücreti,
ekstre, faiz projeksiyonu — hepsi `banka.rai`'de. JavaScript yalnızca DOM. Sınama:
`app.js`'i terminal yazıcısıyla değiştirince `banka.rai` değişmeden çalışıyor.

**🐛 Geri uyumluluk:** `rs-host.js` tek başına kopyalanabiliyor (STAR BREAKER öyle
yapıyor). Yeni köprü + eski `.wasm` eşleşirse `_rs_arg_str` tanımsız olur ve her host
çağrısı çökerdi. Kanal varlığı kurulumda bir kez ölçülüyor; yoksa sayı yoluna düşüyor.

---

## 27-28 Temmuz 2026 — Faz 5: web bağlayıcısı, dört hata ve bir mağaza (`e59553a`, `8352cc6`)

**Soru:** RaidenScript animasyonlu web siteleri yazabilir mi? **Ölçüldü, cevap evet** —
ve dile tek anahtar kelime eklemeden. Eksik olan host bağlayıcısıydı.

| Ölçüm | Sonuç |
|---|---|
| Host çağrısı (DOM ilkeli) | 490 K/s → karede ~8.100 |
| 200 öğe × 2 stil yazımı / kare | **1.45 ms** = bütçenin %9'u |
| Aynı iş düz JS'te | 0.096 ms (RS ~15× yavaş) |

Yani sınır darboğaz değil. **Yine de kare başına sürülmüyor:** animasyon bildirimsel
(WAAPI + ViewTimeline/ScrollTimeline), çünkü compositor'da koşan animasyon betik
yavaşlasa bile 60 fps'i düşürmez.

### 🐛 Dört hata

1. **WASM yığını 64 KB.** `-sSTACK_SIZE` yoktu; ağaç yürüyen yorumlayıcıda **~130
   seviyede** özyineleme yığını taşırıyor ve taşma temiz hata değil, bellek bozulması —
   aynı Module üzerinde yeni VM bile açılamıyor. `-sSTACK_SIZE=8MB` → güvenli derinlik
   1000+, aşınca yakalanabilir hata. Maliyet: `.wasm` 3 bayt.
2. **Kaçan JS istisnası yığını kalıcı sızdırıyor.** Host `throw` ederse istisna WASM
   karelerinden geçerken yığın işaretçisi geri alınmıyor: 5.000 istisnada derinlik
   1000→937, 50.000'de modül ölüyor. Üstüne betik bu hatayı `try/catch` ile
   YAKALAYAMIYOR. Köprüye `try/catch` ağı kondu; C tarafına `rs_host_fail` planlandı.
3. **`s = s + x` karesel.** 12.000 parçada `join`'den 7,3× yavaş; 3.000 birleştirme tek
   başına bir kareyi yiyor.
4. **Betik dize döndürünce `rs_call` sessizce 0 veriyor.** Dize kanalı yalnız
   host→betik yönünde. En azından hata vermeli.

### `demo/site` — RAIDEN PARÇA

Bilgisayar bileşenleri mağazası: katalog, indirim, stok, filtre, sıralama, sepet, KDV,
kargo eşiği, sistem kurucusunun uyumluluk kuralları (soket eşleşmesi, güç bütçesi,
darboğaz tahmini) ve **hangi animasyonun ne zaman oynayacağı** — hepsi `magaza.rai`'de.
Ölçüm: betik derleme 22 ms, sayfa kurulumu 83 ms, 424 düğüm, 0 host hatası.

**🐛 Sınırda daraltma kuralı:** host'tan gelen her sayı `double`. `URUNLER[u]` kayan
noktalı indisi kabul etmiyor — "Sepete ekle" düğmesi bu yüzden çalışmıyordu. Olay
girişlerinde `int()` şart; SPEC'e yazılacak.

---

## 28 Temmuz 2026 — Faz 6: JVM köprüsü ve Minecraft (`133db03`, `95be3a4`, `08b830b`, `0efcdd0`)

**Dönüm noktası:** Aynı yorumlayıcı artık **üç host'ta** koşuyor — terminal, tarayıcı
(WASM), JVM (JNI). Gömülebilirlik tezinin asıl sınavı buydu.

`bindings/jvm/rs_jni.cpp` + `RaidenScript.java`. Tasarım `rs-host.js` ile bilerek aynı:
sayılar `args[]`'ten, dizeler ayrı kanaldan; Java tarafında host fonksiyonu sıradan
`Object[]` alıp `Double` ya da `String` döndürüyor. `make jni` tek bir DLL üretiyor
(hem yorumlayıcı hem JNI girişleri).

**🐛 `-static-libgcc -static-libstdc++` şart** — yoksa DLL w64devkit'in çalışma zamanı
DLL'lerini arar ve sunucuda "kütüphane bulunamadı" ile düşer.

**🐛 Yerel kütüphane JVM'de tek sınıf yükleyicisine bağlanır.** İki plugin aynı DLL
yolunu yüklemeye kalkarsa `UnsatisfiedLinkError`. Önce ayrı dosya adıyla çözüldü,
sonra iki plugin tek pakette birleşince sorun kendiliğinden kalktı.

**🐛 JVM yığını ~500 seviyede taşıyor ve SESSİZCE öldürüyor** — Java istisnası yok,
`hs_err` günlüğü yok, çıkış kodu 127. `-Xss16m` ile güvenli derinlik ~5.000. Bu, WASM'daki
1 numaralı hatanın JVM'deki karşılığı: yorumlayıcı özyinelemeyi yerel yığında taşıyor ve
derinlik sayacı hâlâ yok.

### `RaidenSistem` — kuralları `.rai`'de olan Paper plugin'i

Tek jar, tek VM, tek `sistem.rai` (666 satır): ender sandığı (bekleme, izinler, hedefe
haber) + büyü masası (16 büyü, 7 nadirlik, yuva sınırları, çakışmalar, XP eğrisi, arayüz
düzeni, eşya üzerindeki büyü bloğu). Java 2 sınıf ve tek bir büyü adı geçmiyor.

**Entegrasyon:** statlar mevcut `raiden-combatstats`'ın okuduğu PDC şemasına DELTA olarak
yazılıyor (`raidenrpg:rpg_stat_<stat>`). Mevcut plugin'lerin tek satırı değişmedi.

**🐛 Gerçek sunucuda yakalandı:** `NamespacedKey` yalnız `[a-z0-9/._-]` kabul ediyor,
büyü id'leri ise camelCase (`celikDeri`). Sonuç sessiz değildi ama görünmezdi — köprünün
`try/catch`'i istisnayı yutup 0 döndürüyordu, yani o büyüler "hiç takılı değil" gibi
davranıyordu. Düzeltme Java tarafında; betiği Java'nın kısıtına uydurmak için
çirkinleştirmek yanlış olurdu.

`/rai yenile` sunucu kapanmadan kuralları değiştiriyor — derleme adımı olmamasının
doğrudan faydası.

### Sırada

Faz 5/6'nın açtığı borçlar: özyineleme derinliği sayacı (üç host'ta da aynı sessiz ölüm),
`rs_host_fail`, `rs_call`'ın dize dönüşünde sessiz sıfırı, dize `+=` için yerinde ekleme.

---

## Tur: hata avı (28 Temmuz 2026)

Faz 6 bittikten sonra yeni özellik eklemeden önce bir denetim turu: lexer'dan C
API'ye kadar okuma, bulunan kusurları düzeltme. Yedi hata çıktı, hepsi düzeltildi
ve her biri için koşum yazıldı (`tests/capi_test.cpp` t13-t17, 20/20 geçiyor;
16 örnek programın çalışabilir 11'i hâlâ geçiyor, sıfır derleyici uyarısı).

**1. Özyineleme sayacı yoktu (H6, en kritik).** Betik özyinelemesi host'un yerel
yığınında koşuyordu; taşma yakalanabilir bir hata değil, sürecin sessiz ölümüydü
(JVM'de tüm Minecraft sunucusu, günlükte tek satır iz yok). `cagirFn`'e derinlik
sayacı kondu: varsayılan 800, JNI köprüsü açılışta 400'e çekiyor, host
`rs_set_max_depth` ile ayarlıyor. Sınıra çarpınca normal `Error` doğuyor —
`catch` ile yakalanabiliyor ve VM sonrasında kullanılabilir kalıyor.

**2. Yerleşik metotlar yanlış tipte argümanla ÇÖKÜYORDU.** `"a,b".split(5)`,
`.contains(3)`, `liste.join(1)` ve altı kardeşi `std::get_if<Str>` sonucunu
denetlemeden dereference ediyordu: nullptr → çökme. Gömülü bir dilde bu, betikten
tek satırla host'u düşürmek demek. `dizeArg()` yardımcısı tipi denetleyip normal
bir dil hatası veriyor.

**3. Bit operatörleri gramerde yoktu.** Lexer `& | ^ << >>` token'larını en
baştan üretiyordu, yorumlayıcıda hesaplamaları vardı — ama parser'da hiçbir
kademe onları okumuyordu, yani iki katmandaki kod ulaşılamazdı ve `bayrak & 4`
yazan betik "ifade bekleniyordu" alıyordu. Dört kademe eklendi (öncelik Python/C
ile aynı: `|` < `^` < `&` < kaydırma < `+ -`); SPEC'in öncelik tablosu ve EBNF'i
güncellendi. Dile eklenen anahtar kelime yok, 29/30 duruyor.

**4. Kaçan `Error`'un mesajı host'a ulaşmıyordu (H5).** `run()` mesajı çıkarıyor,
`callGlobal` çıkarmıyordu; `throw Error("tutar girilmedi")` host'a `<Error>`
olarak gidiyordu. İki yol tek `istisnaMetni()` fonksiyonundan geçiyor.

**5. Tek ifadeli lambda gövdesi istisna fırlatınca kapsam bozuluyordu.** `env_`
lambda'nın yerelinde kalıyor, dışarıdaki `catch` bloğu yanlış kapsamda
çalışıyordu. Elle yazılmış geri alma satırları bir çıkış yolunu atlıyordu —
RAII çerçeve bekçisi bunu yapısal olarak imkânsız kıldı (varsayılan argüman
değerlendirmesindeki aynı sızıntı da kapandı).

**6. Tam sayı köşeleri tanımsız davranıyordu.** `2 ** 64` sessizce sarıyordu,
`1 ** 10000000000` saatlerce dönüyordu, `1 << 64` C'de tanımsız (x86'da
"x << 64 == x" yalanı), `int(1e30)` çöp üretiyordu. Hepsi artık açık hata;
`|taban| <= 1` durumu döngüye hiç girmiyor.

**7. Küçük olanlar.** `..` aralığında uzunluk denetimi int64'te taşabiliyordu
(double'da yapılıyor); f-string biçim ekinde aynı koşul iki kez yazılmıştı;
`indeksOku`'da ölü bir dal vardı; `cls` boş bir örnekte üye okuma null
dereference yapabiliyordu.

---

## 28 Temmuz 2026 — Gömme sınırı: kaçan istisna ve dönen dize (selfdev turu 1)

**Dönüm noktası yok, borç kapatma var.** README'nin "bilinen sınırlar" listesinde
duran üç açık sorundan ikisi kapandı. İkisi de aynı yerde: host ile betiğin
buluştuğu C sınırında.

**1. Host fonksiyonundan kaçan istisna.** Ölçülmüş belirti tarayıcıdaydı: 5.000
kaçıştan sonra güvenli özyineleme derinliği 1000'den 937'ye iniyor, 50.000'de
modül ölüyordu. İki ayrı yanlış vardı. İstisna `extern "C"` olan `rs_host_fn`'den
çıkıp `rs_call`'ın dışına ulaşıyordu — bu zaten tanımsız davranış. Ve yolu
üzerinde yorumlayıcının kareleri vardı; JS'ten fırlatılan bir istisnada o
karelerin yıkıcıları çalışmadığı için `derinlik_` her seferinde geri alınmadan
kalıyordu.

Çözüm istisnayı **doğduğu yerde** durdurmak oldu: köprü `cb(...)` çağrısını
sarıyor, istisnayı `HostSonuc.hataMi`'ye yazıyor, yorumlayıcı da bunu tek bir
yerde sıradan bir `Error`'a çeviriyor. İstisna artık tek bir yorumlayıcı
karesine bile girmiyor, dolayısıyla sızacak sayaç da yok. Yan kazanç: host hatası
betikte `catch` ile yakalanabilir hâle geldi — listedeki üçüncü sınırın yarısı.

**🐛 Aynı yerde ikinci hata: ölü `Diagnostics`.** `rs_call` çağrı başına yığında
bir `Diagnostics` açıp yorumlayıcıya takıyor, sonra elle geri takıyordu. O "sonra"
satırı istisna yolunda atlanıyor, geçici nesne yok oluyor, yorumlayıcı ise onu
göstermeye devam ediyordu; bir sonraki hata ölü belleğe yazılırdı. Elle geri alma
yerine RAII (`TaniKapsami`) — bu dosyada aynı dersin üçüncü tekrarı.

**2. Betiğin döndürdüğü dize `rs_call`'da 0 oluyordu.** Dize kanalı yalnızca geri
çağrının içinde çalışıyordu, yani host→betik yönünde. `rs_call`'ın imzasına
dokunmak yasak (gönderilmiş host'lar ona bağlı), o yüzden ek bir fonksiyon:
`rs_result_str(vm)`. `out` dize dönen çağrıda hâlâ 0 — sınır skaler kalıyor —
ama metin yanından okunuyor. Her `rs_call` kanalı sıfırlıyor ki sayı dönen bir
çağrıdan sonra bayat metin okunmasın.

**Yöntem notu.** Dört denetim `tests/capi_test.cpp`'ye önce yazıldı ve
kırmızıda görüldü (`istisna rs_call'dan kacti`, `<NULL>`), sonra düzeltildi.
Denetimlerden biri ilk turda yanlış beklentiyle kırmızı kaldı: `str(a + b)`
`"5.0"` veriyordu, çünkü host sayıları double gelir. Dilin hatası değil,
README'de zaten yazan davranış — testi `int()` kullanacak şekilde düzelttim, ki
aynı zamanda doğru kullanımın örneği olsun.

Anahtar kelime eklenmedi (29/30 duruyor), mevcut C API imzalarına dokunulmadı.
Kalan sınırlar: `string +=` karesel; fırlatmadan hata bildirmek isteyen host için
`rs_host_fail` hâlâ yok.

## 28 Temmuz 2026 — Metin biriktirme artık doğrusal (selfdev turu 2)

README'de kalan tek ölçülmüş sorun kapandı: `s += x` ve `s = s + x` döngüde
karesel değil.

**Sorun.** `ikili()` içindeki `Str` birleştirmesi her adımda `**sa + **sb` ile
birikmiş metnin tamamını yeni bir tampona kopyalıyordu. *n* parça O(n²) iş
demek. 60.000 parçada ölçüm: `+=` 1879 ms, `s = s + x` 2382 ms, `list.push` +
`join` tabanı 54 ms — 35 ve 44 kat.

**Çözüm.** Dize SPEC §2'ye göre değişmez, ve öyle kaldı: değişmezlik
*gözlemsel* bir söz. Üstüne zaten yazılacak olan yuvadaki dizenin başka sahibi
yoksa, onu yerinde büyütmek hiçbir programın göremeyeceği bir iş. `value.hpp`'de
`yerindeTampon(s, sahip)` bu izni tek bir yerde veriyor: `use_count()` beklenen
sayıyı tutmuyorsa `nullptr` döner ve çağıran kopyalar. `makeStr` artık
`make_shared<const string>` değil `make_shared<string>` çağırıyor — gerçekten
const yaratılmış bir nesneyi değiştirmek tanımsız davranış olurdu, bu yüzden
nesne const doğmuyor; görünen tip (`shared_ptr<const string>`) aynı kaldı.

İki çağrı yeri, iki farklı sahip sayısı:
- `s += x` — yuvanın kendisi tek sahip (1). `visit(AssignStmt)` içindeki
  `yerindeEklendi` lambda'sı; yerel, `outer` ve örnek alanı yollarında.
- `s = s + x` — yuva ile elimizdeki yerel kopya (2). Bunun için `visit`'in
  başına bir şekil tanıma eklendi. Şekil tutmazsa hiçbir şey değerlendirilmeden
  genel yola düşülüyor, yoksa sağ taraf iki kez çalışırdı. Değerlendirme sırası
  korunuyor (önce sol yuva okunur, sonra sağ ifade), ve sağ taraf araya girip
  yuvayı değiştirmiş olabilir diye yerinde büyütmeden önce yuvanın hâlâ aynı
  nesneyi tuttuğu doğrulanıyor.

**Sonuç.** İkisi de ~25 ms. Metni doğrudan biriktirmek artık liste kurup
birleştirmekten *hızlı*, yani README'nin "listeye topla, bir kez join et"
öğüdü geri çekildi.

**Yöntem notu.** Denetimler önce yazıldı. İlk hâlleri iki şey öğretti. (1) Eşik
`8 × taban` idi ve 24.000 parçada `s = s + x` testi yeşil geçti: 288 KB metin
L2'ye sığıyor, karesel kopyalama önbellekte ucuz görünüyor. Parça sayısı
60.000'e çıkarılınca (720 KB) ikisi de kırmızı oldu — ölçüm boyutu seçmek testin
bir parçası. (2) Kapanış testim yanlış beklentiyle kırmızı kaldı: `fn oku()`
değeri değil *değişkeni* yakalar, yani `s += "cd"` sonrası "abcd" görmesi doğru.
Dilin hatası değil, benim testimin hatası — yerine parametre yuvasını sınayan
bir denetim yazdım (`buyut(s)` çağıranın dizesini bozmamalı).

Takma adın her biçimi ayrı ayrı denetleniyor: `t = s`, listedeki kopya, `s += s`,
`s = s + s`, fonksiyon parametresi, örnek alanı. Tip hatası da: `s = s + 5` ve
`s += 5` hâlâ hata veriyor, hızlı yol onları yutmuyor. 39 denetim yeşil, temiz
`make` sıfır uyarı, `make DEBUG=1 test` (sanitizer) yeşil.

Anahtar kelime eklenmedi (29/30 duruyor), C API imzalarına dokunulmadı.
Kalan sınırlar: `d["k"] += x` (indeks/harita yolu) hâlâ kopyalıyor — oku-değiştir-
yaz yolunda büyütülecek bir yuva yok; `rs_host_fail` hâlâ yok; f-string
interpolasyonu içinde çift tırnaklı dize hâlâ ayrıştırılamıyor.

## 28 Temmuz 2026 — f-string'de tırnaklı dize: yazılı olan kural uygulandı (selfdev turu 3)

Pass 0'ın bulduğu, iki turdur elde kalan ayrıştırıcı boşluğu kapandı:
`f"kredi: {oyuncu["kredi"]}"` artık çalışıyor.

**Karar önce, kod sonra.** Brief bu maddede iki seçenek bırakıyordu: ya çalıştır,
ya SPEC'e "kasıtlı olarak dışarıda" diye yaz. Seçenek yoktu aslında — SPEC §9
lexer kuralı 3 bu satırı *birebir örnek olarak* geçerli ilan ediyor, karar
tablosunun 6. satırı da ("f-string içinde tırnak çakışması → iç tırnak serbest")
aynı şeyi söylüyor. Yani bu kasıtlı bir boşluk değil, **yazılmış ama
uygulanmamış bir kuraldı**; "dışarıda" diye yazmak spec'i koda uydurmak olurdu.

**Sorun.** Parser gövdeyi zaten doğru çözüyordu — `fstring()` içinde derinlik ve
tırnak sayan bir tarayıcı vardı. Gövdeyi erken kesen yer lexer'dı: `scanString`
ilk eşleşen tırnakta metni kapatıyor, süslü parantez derinliğine hiç bakmıyordu.
Yani `f"kredi: {oyuncu["kredi"]}"` lexer'dan `kredi: {oyuncu[` olarak çıkıyor,
geri kalanı çöp token'lara dönüyordu. Üç tırnaklı hâl tesadüfen çalışıyordu: tek
bir `"` üçlü kapanış şartına uymadığı için gövdede kalıyordu.

**Çözüm.** `scanString` f-string'de `{...}` derinliği sayıyor. Derinlik sıfırken
tırnak metni kapatır (eski davranış aynen duruyor); derinlik varken tırnak bir iç
dize açar, o dizede süslü parantez sayılmaz ve kaçış bir sonraki karakteri yutar.
Düz metin bölgesinde `{{`/`}}` ham korunuyor — kaçışı parser çözüyor, lexer
sadece bunların interpolasyon açmadığını bilmek zorunda.

Parser'daki iki tırnak tarayıcısına da aynı kaçış kuralı eklendi. Bu şart:
lexer gövdeyi nerede kestiyse parser de orada bitirmeli, yoksa `"a\"b"` iki
tarafta farklı yerde biter ve gövde sessizce yanlış bölünür.

**İnce nokta.** Satır sonu kontrolü döngünün başına alındı. Aksi halde
interpolasyonun içindeyken satır sonu yutulur ve tek satırlık bir f-string
gövdesi EOF'a kadar kaçardı — kırık girdi askıda kalırdı. Şimdi `f"{a"` gibi
bozuk girdiler düzgün "kapanmamış metin" tanısı veriyor.

Beklemediğim kazanç: f-string içinde f-string de çalışıyor
(`f"[{f"iç {d["a"]}"}]"`). İç dizeler sırayla açılıp kapandığı için sayaç doğru
yerde bitiriyor. İnce bir denge, denetime bağlandı.

**Yöntem.** Denetim (t22) önce yazıldı, kırmızıda görüldü — dört vaka
"f-string içinde kapanmamış '{'" veriyordu, betik hiç derlenmiyordu. Sekiz
denetim: SPEC örneği, çağrı argümanı, iç dizede süslü parantez, kaçışlı tırnak,
f-string içinde f-string, ve üç gerileme koruması (tek tırnak, `{{`/`}}`, üç
tırnak). 49 denetim yeşil, temiz `make` sıfır uyarı, `make DEBUG=1 test`
(sanitizer) yeşil.

Anahtar kelime eklenmedi (29/30 duruyor), C API imzalarına dokunulmadı.
Kalan sınırlar: tek tırnaklı f-string interpolasyonun içinde bile satırında
kapanmak zorunda (uzun ifade için `f"""..."""`); `d["k"] += x` hâlâ kopyalıyor;
`rs_host_fail` hâlâ yok.

---

## 28 Temmuz 2026 — indeksli hedefte metin biriktirme (selfdev turu 4)

Pass 2'den devredilen ve iki turdur elde kalan madde kapandı: `d["k"] += x`,
`liste[i] += x` ve `d.k += x` artık doğrusal.

**Sorun.** Pass 2 dizeyi yerinde büyütmeyi getirdi ama yalnız *değişken* yuvası
için — `metneEkle` bir `Value*` istiyor, elde bir yuva işaretçisi olan yollar da
sadece onlardı. İndeksli hedef `indeksOku` ile okunuyor ve o fonksiyon değeri
**kopyalayarak** döndürüyor: elde büyütülecek yuva değil, yuvanın kopyası var.
Dolayısıyla her adım tüm metni yeniden kopyalıyordu. 60.000 parçada, 82 ms'lik
`list.push`+`join` tabanına karşı: `d["k"] += x` 3058 ms (36×), `liste[i] += x`
5199 ms (61×), `d.k += x` 4838 ms (57×).

**Çözüm.** `indeksYuvasi(obj, idx)` — yuvanın kendisine işaretçi. Yalnız yuva
gerçekten varsa döner (listede sınır içi eleman, haritada duran anahtar);
başka her durumda `nullptr` ve çağıran eski oku-değiştir-yaz yolundan gider.
Hata bildirmiyor, çünkü bildirmesi gerekmiyor: tanıyı zaten `indeksOku` veriyor
ve o yol olduğu gibi duruyor. Sahip sayısı `s += x` ile aynı (1) — yuva tek
sahip. Üç ölçüm de ~60 ms, yani tabanın altında.

**Neden yeni yuva yaratmıyor.** `d["yok"] += x` hata vermeli, sessizce anahtar
açmamalı. Hızlı yol var olmayan anahtarı görünce çekiliyor ve genel yol eski
hatayı aynen veriyor. Aynısı sınır dışı indeks ve indekslenemez tip için.

**İşaretçinin ömrü — asıl tehlike bu.** Haritanın `entries`'i bir vektör;
eleman eklenirse adresler taşınır ve elde kalan işaretçi sarkar. Güvenlik
şuradan geliyor: `visit(AssignStmt)` sağ tarafı (`deger`), nesneyi ve indeksi
işaretçi alınmadan **önce** değerlendiriyor. İşaretçi alındıktan sonra çalışan
tek şey `metneEkle`'nin `append`'i — kullanıcı koduna dönüş yok. Bu yüzden
işaretçi alındığı satırda tüketiliyor, saklanmıyor; SPEC §2'ye de değişmez
olarak yazıldı. Genel yol (`birlesik`, sayılar, diğer bileşik atamalar) bilerek
işaretçiye taşınmadı — `ikili` ileride kullanıcı koduna dönebilecek tek yer.

**Yöntem.** Önce denetimler yazıldı, kırmızıda görüldü (yukarıdaki üç ölçüm
oradan). t23 süre — t20'nin yöntemi: aynı döngü, aynı parça sayısı, tek fark
biriktirme yöntemi; eşik mutlak süre değil aynı koşumdaki `list.push`+`join`
tabanına oran, sanitizer'lı koşumda da geçerli kalsın diye. t24 doğruluk: takma
ad (harita, liste, listedeki paylaşılan harita), `d[k] += d[k]`, negatif indeks,
sayıda bileşik atama, ve dört tanı denetimi. t24'ün düzeltmeden **önce de**
yeşil olması doğru — o gerileme koruması, kırmızıda olması beklenen t23.

65 denetim yeşil, temiz `make` sıfır uyarı, `make DEBUG=1 test` (sanitizer)
yeşil. Anahtar kelime eklenmedi (29/30), C API imzalarına dokunulmadı.
Kalan sınırlar: `rs_host_fail` hâlâ yok; tek tırnaklı f-string hâlâ tek satır.

---

## 28 Temmuz 2026 — selfdev döngüsünün kendisi (`3bdb295`, `992f85e`, `674b3e4`)

> Bu kayıt ve altındakiler 9 Ağustos'ta, 11 günlük boşluk kapatılırken commit
> geçmişinden yazıldı. Turlar sırasında yazılmadı; aşağıdakiler koddan ve commit
> mesajlarından doğrulanabilir olanlar.

Yukarıdaki dört "selfdev turu"nun altındaki düzenek burada kuruldu: `tools/rsdev.cpp`
(195 satır) `sys.*` host'unu veriyor, **döngünün kendisi `tools/selfdev.rai`'de yazılı**
(117 satır) — yani dil, kendi geliştirme çevrimini koşturan ilk gerçek işini burada
aldı. Ayrıntı `tools/SELFDEV-NOTES.md`'de, burada tekrarlanmıyor.

İki araç hatası aynı gün çıktı ve ikisi de aynı aileden — **yeşil görünen kırmızı**:
`selfdev-build.cmd` günlüğü iki ayrı yönlendirmeyle açıyordu (yarış), ve blok
içindeki `exit /b` yutulduğu için **kırık derleme 0 dönüyordu**. Derleme kırıkken
"geçti" diyen bir döngü, hiç olmayan döngüden kötüdür: turların sonucuna güvenmenin
şartı önce bunun düzelmesiydi.

---

## 28 Temmuz 2026 — ölçülmemiş sayı kayda girmez (`f7767ac`)

`capi.cpp`'deki bir yorum, kaçan istisnanın derinlik sayacını yediğini **ölçülmüş
gibi** anlatıyordu: "5.000 kaçıştan sonra güvenli özyineleme 1000'den 937'ye düşüyor,
50.000'de modül ölüyor."

Ölçüm yapıldığında native'de öyle çıkmadı: 5.000 kaçıştan sonra ulaşılabilen derinlik
**798'de sabit kaldı**, çünkü yığın çözülürken yıkıcılar çalışıyor ve sayaç geri
veriliyor. Sızıntı senaryosu yalnızca yıkıcıların atlandığı host'lar için teorik —
wasm'da ölçülmedi.

Düzeltmenin gerekçesi ortadan kalkmadı, sadece **doğrusuyla değişti**: eski ağaçta
5.000 çağrının 5.000'i `rs_call`'ın dışına çıkıyordu (`extern "C"` sınırını aşan
istisna = tanımsız davranış), yenisinde sıfırı çıkıyor. Yorum bu hâliyle yeniden
yazıldı. Kural: ölçülmemiş bir sayı ne koda ne bu dosyaya yazılır.

---

## 29 Temmuz 2026 — CRLF'li kaynakta boş satır bloğu kapatıyordu (`0dac7c6`)

**Dil kusuru, gerçek bir gömen host'ta yakalandı.** `handleIndentation` boş satır
kontrolünde `\r` karakterini *içerik* sayıyordu. CRLF satır sonlu bir kaynakta
fonksiyonun ortasındaki boş satır girintiyi 0'a düşürüp bloğu kapatıyor, sonraki satır
"beklenmeyen girinti" veriyordu.

**Neden bugüne kadar görülmedi.** `rs.exe` dosyayı Windows'ta metin kipinde açıyor ve
CRLF okurken LF'e çeviriyor. Kusur yalnızca **gömme yolunda** çıkıyor: JNI ve WASM
köprülerinde kaynak host'tan dize olarak geliyor, hiçbir çeviri yok. Yani CLI'da
sorunsuz koşan bir betik, aynı makinede eklentiye konunca reddediliyordu — kusur tam
olarak böyle görünür oldu. `skipInlineSpace` zaten `\r` atlıyordu ama satır başında
`handleIndentation` ondan önce koşuyor; sıra oraya yetişmiyordu.

Ders, tek satırlık hâliyle: **CLI'ın sessiz kolaylıkları dilin garantisi değil.**
Terminalde geçen bir betik, gömüldüğünde aynı betik olmayabilir.

`capi_test` t25 eklendi ve düzeltme geri alınıp testin **gerçekten kırıldığı**
doğrulandı (67 geçen → 66 geçen, 1 kalan).

---

## 30 Temmuz 2026 — JVM köprüsü: `int` döndüren host ilkeli sessizce 0 (`957255a` → main'de `f07b75b`)

Köprünün en pahalı hatası, çünkü hiçbir yerde ses çıkarmıyordu. `HostFn` `Object`
döndürüyor, dolayısıyla lambda içindeki `return birInt;` `Integer`'a kutulanıyor;
oysa `rs_jni.cpp` dönen nesneyi yalnızca `Double` ve `String`'e karşı sınıyor ve
ikisine de uymayan bir nesnede `double cikti = 0` başlangıç değerini olduğu gibi
döndürüyor. **Ne derleme hatası ne çalışma zamanı istisnası** — ilkel "çalışıyor",
ama betiğe her zaman 0 varıyor.

Belirti tipik olarak şöyleydi: 1/2/-1 gibi bir durum kodu döndüren ilkel hep 0
veriyor, betik son dala düşüp "olmadı" diyor — oysa eylemin kendisi çalışmış.
Yani hata, yapıldığı yerde değil bir kat yukarıda görünüyor
(bkz. aynı aile: CLI'da görünmeyen CRLF kusuru).

Çözüm tek yerde: `sayiyaCevir` — köprüden geçen her sayı `Double`'a iniyor,
`Boolean` 1/0'a, `Character` dizeye. Alternatif (her ilkelde tek tek `(double)`)
çözüm değil, çünkü **yeni ilkel yazan herkesin bu tuzağı biliyor olmasını** şart
koşardı.

---

## 4 Ağustos 2026 — `rs_call`: boş hata mesajı ve iç içe çağrıda bozulan dize kanalı (`736c610`, `e6eb885`)

İki gün teşhis edilemeyen bir gömme hatasının iki adımı.

**Adım 1 — teşhis (`736c610`).** Gömen taraf boş mesajlı bir hata alabiliyordu:
hatanın *var olduğu* görünüyor, *ne olduğu* hiçbir yerde yazmıyor. Java tarafına
tür + yığın izi eklemek hatanın kaynağını dile kadar daralttı ama mesaj yine boş
çıktı. `callGlobal`'in üç başarısızlık yolu da tanıya yazdığı hâlde tanı metni boş
dönebiliyordu. **Boş dize döndürmek, host'a "hata var ama söylemeyeceğim" demektir.**
Üç kademeli geri çekilme kondu: çağrı tanısı → VM tanısı → fonksiyon adını içeren
genel mesaj. Bu bir düzeltme değil, hatayı görünür kılma turuydu.

**Adım 2 — asıl kusur (`e6eb885`).** Görünür olur olmaz çıktı: host geri çağrısının
*içinden* `rs_call` yeniden girildiğinde dize kanalı ve `aktifArg` eziliyordu; betiğe
varan şey `int() dönüştüremedi: ""` oluyordu. `ArgKapsami` artık kanalı ve aktif argı
yığın gibi saklayıp geri koyuyor, sonuç kanalı da her çıkış yolunda temizleniyor.
t26 bu senaryoyu bağladı.

Sıra önemliydi: teşhis adımı olmasa, ikinci hata hâlâ "bazen çalışmıyor" olarak
duruyor olurdu.

---

## 9 Ağustos 2026 — Depo düzeni: `main` yalnızca dil

**Bu turun asıl bulgusu tek bir hata değil, hataların nereden geldiği.** 28 Temmuz -
8 Ağustos arasında dil, büyük bir gömen host tarafından sürekli çalıştırıldı (bir
Paper eklentisi; kaynağı şimdilik kapalı, bu depoda yayımlanmıyor). Yukarıdaki üç
gömme kusurunun — CRLF, `int`→0, iç içe `rs_call` — **hiçbiri** terminalde
görünmüyordu; üçü de yalnızca gerçek bir host'un altında ortaya çıktı. Gömülebilirlik
tezinin sınavı üç host'ta koşmak değilmiş, birinin altında **uzun süre** koşmakmış.

Bu sürede yerelde 227 commit birikti ve bunların 216'sı eklenti tarafındaydı. Karar:
`main` yalnızca dil, bağlayıcılar ve araçlar; eklenti işi ayrı dalda kalır. main
`origin/main`'e sarılıp üstüne yalnız 13 dil commit'i ayıklandı; karışık iki commit
(`0dac7c6`, `957255a`) elle bölündü, eklenti kısımları alınmadı.

Doğrulama: ayıklama sonrası ağacın dil tarafı, ayıklanmamış dalla **birebir aynı**;
temiz `make` sıfır uyarı; `make test` **68/68** (65'ten).

### Sırada

- `rs_host_fail` hâlâ yok — host'un hata bildirmesinin tek yolu istisna.
- Tek tırnaklı f-string hâlâ tek satırda kapanmak zorunda.
- Devlog #5 + Stardance ship güncellemesi (devlog #4'ten beri kayıt yok).
- `examples/` 30'a tamamlanacak; 11 çalışabilir örnek dışındakiler hâlâ host bekliyor.
