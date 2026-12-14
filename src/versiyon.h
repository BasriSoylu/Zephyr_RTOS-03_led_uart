#define MAJOR   0
#define MINOR   2
#define BUILD   1

#define YAZILIM_VERSIYONU = MAJOR + '.' + MINOR + '.' + BUILD;

/*******************************************************************
 * Versiyon       : v0.2.1
 * Branch         : main
 * Kullanilan SDK : Zephyr RTOS v4.5.0 (Zephyr SDK 1.0.1)
 * Kullanilan IDE : Visual Studio Code
 *=================================================================
* Yazar           : Hasan Basri SOYLU
* Tarih           : 14.12.2026
*==================================================================
* Aciklama        : - README v0.2.0 yapisina gore guncellendi: dort LED,
*                     kanal yapisi, yonlendirme tablosu, LED cevabi
*                     (TIP 0x02) ve 250 ms cevresel periyot anlatildi.
*                   - main.c'de p_uart tanimindaki hizalama duzeltildi.
*******************************************************************/

/*******************************************************************
 * Versiyon       : v0.2.0
 * Branch         : main
 * Kullanilan SDK : Zephyr RTOS v4.5.0 (Zephyr SDK 1.0.1)
 * Kullanilan IDE : Visual Studio Code
 *=================================================================
* Yazar           : Hasan Basri SOYLU
* Tarih           : 14.12.2026
*==================================================================
* Aciklama        : - Dort LED arayuzden ayri ayri yakilip sonduruluyor.
*                   - Paket yapisi (protokol.h) ile VERI icerikleri
*                     (paket_icerikleri.h) ayrildi.
*                   - Paket cozucu kanal yapisina (PROTOKOL_kanal_t)
*                     tasindi; her UART kendi cozucusunu tutabiliyor.
*                   - Gelen paketler tablo tabanli haberlesme
*                     yoneticisiyle tipine gore isleyicisine
*                     yonlendiriliyor.
*                   - LED komutuna kabul edilen bitlerle LED durum
*                     cevabi (TIP 0x02) donuluyor.
*                   - LED kodu led_kontrol modulune, thread stack,
*                     oncelik ve periyot ayarlari gorev_konf.h'ye
*                     tasindi.
*                   - CONFIG_INIT_STACKS ile stack kullanimi
*                     olculebilir oldu.
*                   - Arayuze thread bellek yerlesimini gosteren
*                     Hafiza sekmesi eklendi (kart tarafi henuz veri
*                     gondermiyor).
*                   - Cevresel durum periyodu 250 ms.
*******************************************************************/

/*******************************************************************
 * Versiyon       : v0.1.1
 * Branch         : main
 * Kullanilan SDK : Zephyr RTOS v4.5.0 (Zephyr SDK 1.0.1)
 * Kullanilan IDE : Visual Studio Code
 *=================================================================
* Yazar           : Hasan Basri SOYLU
* Tarih           : 04.12.2026
*==================================================================
* Aciklama        : - Sunum icin thread, stack, oncelik, devicetree ve
*                     protokolu anlatan README eklendi.
*                   - Arayuzun gercek kartla alinan ekran goruntuleri
*                     gorseller klasorune eklendi.
*                   - Cevresel durum periyodu metinlerde 100 ms olarak
*                     duzeltildi.
*******************************************************************/

/*******************************************************************
 * Versiyon       : v0.1.0
 * Branch         : main
 * Kullanilan SDK : Zephyr RTOS v4.5.0 (Zephyr SDK 1.0.1)
 * Kullanilan IDE : Visual Studio Code
 *=================================================================
* Yazar           : Hasan Basri SOYLU
* Tarih           : 04.12.2026
*==================================================================
* Aciklama        : - LED ve UART icin K_THREAD_DEFINE ile iki thread
*                     olusturuldu (stack 1024, oncelik 5).
*                   - usart2 kesmeyle okunup 256 baytlik dongusel
*                     tampona yaziliyor.
*                   - SYNC, BOYUT, TIP, KAYNAK, VERI ve CRC-16/KERMIT
*                     alanli ikili paket protokolu tanimlandi.
*                   - Kart 100 ms'de bir RCC saat yazmaclarini, LED
*                     durumlarini ve surucu hazir bitlerini cevresel
*                     durum paketiyle gonderiyor.
*                   - Gelen baytlar 50 ms zaman asimli durum
*                     makinesiyle pakete toplanip CRC ile dogrulaniyor.
*                   - LED komut paketi cozulup flag uzerinden LED
*                     thread'ine aktariliyor; yesil LED arayuzden
*                     yakilip sonduruluyor.
*                   - Kartin durumunu gosteren Web Serial tabanli
*                     HTML arayuz eklendi.
*******************************************************************/
