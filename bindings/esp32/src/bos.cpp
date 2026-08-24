// Kiyas tabani: yorumlayici OLMADAN ayni cerceve, ayni Serial.
// Amac "RaidenScript kac KB yer kapliyor" sorusunu farkla cevaplamak.
#include <Arduino.h>
void setup() { Serial.begin(115200); delay(100); Serial.printf("bos taban, heap %u\n", ESP.getFreeHeap()); }
void loop() { delay(1000); }
