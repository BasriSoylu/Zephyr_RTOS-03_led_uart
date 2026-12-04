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
*                   - Kart saniyede bir RCC saat yazmaclarini, LED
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
