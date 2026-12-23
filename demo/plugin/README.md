# RaidenSistem: kuralları RaidenScript'te olan bir Paper plugin'i

> Faz 6'nın (JVM köprüsü) kanıtı. Paper 1.21 için iki sistem var: ender sandığı
> (`/ec`, `/ec <oyuncu>`) ve 16 büyülük bir büyü masası (`/buyu`). İzin kontrolü,
> bekleme süresi, büyülerin bedeli ve çakışmaları, mesajların metni ve rengi, ses
> ve parçacık seçimi `sistem.rai` içinde.

## Sınır nerede?

| Dosya | Ne yapıyor |
|---|---|
| `src/main/resources/sistem.rai` | Plugin'in oyun kuralları |
| `McBaglayici.java` | `mc.*` ilkelleri (39 tane). Kural yok, "şu oyuncuya şu metni yaz" düzeyinde işler |
| `SistemPlugin.java` | DLL'i kurar, VM'i açar, betiği yükler, komutları ve arayüz olaylarını iletir |
| `bindings/jvm/rs_jni.cpp` | capi.h ↔ JNI. Dil çekirdeğine dokunmaz |
| `bindings/jvm/java/.../RaidenScript.java` | Köprünün Java yüzü, `rs-host.js`'in karşılığı |

Yeni bir sistem eklemek için ayrı jar gerekmiyor, `sistem.rai` dosyasına yeni bir
bölüm yazılıyor.

## Kurulum

```bash
make jni JDK_HOME=/path/to/jdk21
cd demo/plugin && mvn package
```

`target/RaidenSistem.jar` sunucunun `plugins/` klasörüne kopyalanır. DLL jar'ın
içinde gelir; plugin açılışta onu veri klasörüne çıkarıp yükler, elle kopyalamak
gerekmez.

## Sunucuyu kapatmadan kural değiştirme

`plugins/RaidenSistem/sistem.rai` dosyasını düzenle, oyunda `/rai yenile` yaz.
Örneğin `BEKLEME = 5.0` satırı ender sandığının bekleme süresini saniye olarak
tutuyor.

Düzenleme bozuksa plugin tanıyı sunucu günlüğüne basar ve eski kurallarla devam
eder. Eski VM ancak yenisi sorunsuz kurulunca kapanıyor.

## Sınır kuralları (capi.h)

- Nesne geçmez. Oyuncu kimliği UUID dizesi olarak taşınır.
- Betiğe dize argümanı geçilemez (`rs_call` yalnızca `double` alır). Komut
  bağlamını betik kendisi ister: `mc.komutOyuncu()`, `mc.komutArg(0)`. Banka ve
  mağaza demolarında da böyle.
- Host'tan gelen sayılar `double`'dır. İndis olarak kullanmadan önce `int()`.

`examples/10-minecraft-plugin.rai` bu köprüyle çalışmaz: içinde nesne döndüren
`mc.yakindakiVarliklar()` ve metotlu `oyuncu.mesaj()` var. O dosya hedef taslağı.

## Özyineleme derinliği

Betik özyinelemesi JVM'in yerel yığınını kullanıyor. Yığın taşarsa sunucu Java
istisnası bile vermeden kapanır, o yüzden köprü VM'i açarken çağrı derinliğini
400'le sınırlıyor. Sınırı aşan betik yakalanabilir bir `Error` alıyor. Varsayılan
1 MB yığında ölçtüğüm duvar 500 kare civarındaydı.

## Minecraft olmadan sınama

`mc.*` ilkellerinin sahtesini kaydedip kuralları JVM'de doğrudan koşturabilirsin,
sunucu gerekmez.
