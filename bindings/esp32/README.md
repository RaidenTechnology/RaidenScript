# RaidenScript - ESP32 gomulu host

Dordunc host. Terminal, tarayici (WASM) ve JVM'den sonra sira mikrodenetleyicide.

Bu klasor su an bir urun degil, bir **olcum turu**: yorumlayici xtensa'da derleniyor
mu, ne kadar yer kapliyor, hangi sinirlarla calisiyor.

## Ilk turun sonuclari (24 Agu 2026, ESP32-S3, arduino-esp32 / PlatformIO)

> **Derleniyor.** Kaynakta tek satir degismeden xtensa'ya derlendi.

> **Flash: 494 KB.** Yorumlayicili yapi 772.109 bayt, yorumlayicisiz ayni cerceve
> 266.585 bayt. Fark RaidenScript'in bedeli. 3 MB'lik uygulama bolumunun %16'si.

> **Statik RAM: 7,5 KB.** 26.120 bayta karsi 18.432 bayt. Geriye ~300 KB heap kaliyor;
> VM ve betik oradan beslenecek.

Kod boyutunun dagilimi (derleyici ciktisindan, metin + veri):

    interp     97.331 bayt
    parser     40.764 bayt
    lexer      13.141 bayt
    resolver   12.489 bayt
    capi       11.091 bayt
    value       7.587 bayt
    diag        4.764 bayt
    token       2.651 bayt
    source      1.906 bayt

## Iki derleyici bayragi ve nedenleri

**`-fexceptions`** - RaidenScript istisna kullaniyor, arduino-esp32 ise `-fno-exceptions`
ile geliyor. Bayrak yalnizca bizim ceviri birimlerimize veriliyor; dil istisnayi
iceride kullanip C sinirinda yakaladigi icin unwind ESP-IDF karelerinden gecmiyor.
Ilk derlemede istisna kaynakli **sifir** hata cikti, yani varsayim dogrulandi.

**`-frtti`** - yorumlayici AST dugumlerini dokuz yerde `dynamic_cast` ile ayirt ediyor.
arduino-esp32 `-fno-rtti` ile geliyor, o yuzden geri aciliyor. Bedeli typeinfo
tablolari. `interp.cpp`in 97 KB'i buradan besleniyor olabilir; dugum tipini bir
etikete tasimak bu rakami dusurur, ama o degisiklik `src/` icinde ve olculmeden
yapilmamali.

## Hala olculmedi (donanim gerekiyor)

> Bos VM'in ve yuklenen betigin heap maliyeti

> Gercek ozyineleme derinligi - `src/main.cpp` her denemeden ONCE sayiyi seri porta
> basip flush ediyor, cunku yigin tasmasi yakalanabilir hata degil sessiz oludur.
> Kart resetlenirse son basilan sayi duvarin yeridir.

> Hiz - 100.000 adimlik dongunun milisaniyesi

Kart bagliyken:

    pio run -e deneyapkartv2 -t upload && pio device monitor

## Hedefler

`esp32s3` (genel devkit), `deneyapkartv2`, `deneyapkart1Av2`, `esp32` (duz ESP32) ve
`esp32s3_bos` (yorumlayicisiz kiyas tabani).

## Ilkeller yazildi (24 Agu 2026) - dil karta dokundu

`raiden_host.cpp` uc modul aciyor. Sinir sozlesmesi degismedi: sayilar `args[]`
icinde, metin `rs_arg_str` yan kanalindan. WASM ve JNI koprulerindeki kalibin aynisi.

    pin.mod(bacak, yon)      pin.GIRIS / pin.CIKIS / pin.GIRIS_YUKARI
    pin.yaz(bacak, deger)    pin.oku(bacak)
    pin.analogOku(bacak)     pin.pwm(bacak, 0.0..1.0)

    sure.bekle(ms)           sure.mikroBekle(us)      sure.simdi()

    seri.baslat(hiz)         seri.yaz(x)    seri.satir(x)    seri.varMi()

`main.cpp` icinde gomulu bir ornek betik var ve firmware onu kosuyor: `kur()` bir
kez, `dongu(sayac)` sonsuz. LED yanip soner, her turda seri porta satir duser.
IDE'den gelen betik de ayni yoldan gececek - degisen tek sey kaynagin nereden
okundugu olacak.

**Olcum, ilkeller eklendikten sonra:** flash 802.569 bayt (onceki 772.109),
statik RAM 27.128 bayt (onceki 26.120). Yani uc modulun bedeli **30 KB flash ve
1 KB RAM**. Yorumlayicinin kendi payi degismedi.

⚠️ `rs_set_max_depth(vm, 64)` simdilik tahmin; gercek deger kart baglaninca
olculecek ve buraya yazilacak.

## Kurulum sozlesmesi

`rs_register` cagrilari `rs_eval`den ONCE yapilmali - `include pin` satiri eval
sirasinda cozuluyor. `raidenIlkelleriKaydet(vm)` bunu tek yerde topluyor.

⚠️ Geri cagriya VM isaretcisi gelmiyor; metin kanali icin gerekli oldugundan
`rs_set_host(vm, raidenHost, vm)` diyerek VM'i `user` alanindan geciriyoruz.
