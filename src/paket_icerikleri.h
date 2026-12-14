/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 13.12.2026
=====================================================================
Ad      : paket_icerikleri.h
Note    : Paketlerin VERI alaninda tasinan bilgi yapilari ve boyutlari.
=====================================================================*/
#ifndef PAKET_ICERIKLERI_H
#define PAKET_ICERIKLERI_H

#include <stdint.h>
#include <zephyr/toolchain.h>
#include "protokol.h"

#define LED_BILGI_PAKETI_BOYUTU            4U
#define CEVRESEL_BILGI_PAKETI_BOYUTU       28U

#define LED_BILGI_YAZILABILIR_MASKE        0x0000000FU

/* LED komut (TIP 0x01) ve LED durum (TIP 0x02) paketlerinin VERI'si */
typedef union
{
    struct
    {
        uint32_t led_yesil_u1    : 1;    /* bit 0, PD12 */
        uint32_t led_turuncu_u1  : 1;    /* bit 1, PD13 */
        uint32_t led_kirmizi_u1  : 1;    /* bit 2, PD14 */
        uint32_t led_mavi_u1     : 1;    /* bit 3, PD15 */
        uint32_t buton_u1        : 1;    /* bit 4, PA0, yalniz okunur */
        uint32_t sakli_u27       : 27;
    } bits_ut;
    uint32_t tumu_u32;
} LED_bilgi_paketi_t;

/* Cevresel durum paketindeki surucu hazir bitleri (device_is_ready) */
typedef union
{
    struct
    {
        uint32_t usart2_u1       : 1;    /* bit 0 */
        uint32_t gpio_a_u1       : 1;    /* bit 1 */
        uint32_t gpio_b_u1       : 1;    /* bit 2 */
        uint32_t gpio_c_u1       : 1;    /* bit 3 */
        uint32_t gpio_d_u1       : 1;    /* bit 4 */
        uint32_t gpio_e_u1       : 1;    /* bit 5 */
        uint32_t sakli_u26       : 26;
    } bits_ut;
    uint32_t tumu_u32;
} surucu_bilgi_paketi_t;

/* Cevresel durum (TIP 0x03) paketinin VERI'si */
typedef struct
{
    uint32_t              rcc_ahb1enr_u32;
    uint32_t              rcc_ahb2enr_u32;
    uint32_t              rcc_ahb3enr_u32;
    uint32_t              rcc_apb1enr_u32;
    uint32_t              rcc_apb2enr_u32;
    LED_bilgi_paketi_t    kart_ustu_birimler_ut;
    surucu_bilgi_paketi_t surucu_hazir_durumlari_ut;
} cevresel_bilgi_paketi_t;

/* cevresel_bilgi_paketi_t alanlarinin VERI icindeki bayt konumlari */
typedef enum
{
    CEVRESEL_BILGI_IDX_AHB1ENR    = 0,
    CEVRESEL_BILGI_IDX_AHB2ENR    = 4,
    CEVRESEL_BILGI_IDX_AHB3ENR    = 8,
    CEVRESEL_BILGI_IDX_APB1ENR    = 12,
    CEVRESEL_BILGI_IDX_APB2ENR    = 16,
    CEVRESEL_BILGI_IDX_KART_USTU  = 20,
    CEVRESEL_BILGI_IDX_SURUCU     = 24
} cevresel_bilgi_idx_t;

BUILD_ASSERT(sizeof(LED_bilgi_paketi_t)      == sizeof(uint32_t)            , "LED_bilgi_paketi_t 4 bayt olmali, bit alanlarini kontrol et"    );
BUILD_ASSERT(sizeof(surucu_bilgi_paketi_t)   == sizeof(uint32_t)            , "surucu_bilgi_paketi_t 4 bayt olmali, bit alanlarini kontrol et" );
BUILD_ASSERT(sizeof(cevresel_bilgi_paketi_t) == CEVRESEL_BILGI_PAKETI_BOYUTU, "cevresel_bilgi_paketi_t boyutu degisti, padding olabilir"       );
BUILD_ASSERT(CEVRESEL_BILGI_PAKETI_BOYUTU    <= PROTOKOL_VERI_MAKS_BOYUT    , "Cevresel durum VERI ust sinirini asiyor"                        );

/* Icerik <-> paket donusumleri (tanimlari protokol.c'de) */
int protokol_cevresel_durum_paketi_hazirla(const cevresel_bilgi_paketi_t *p_durum, PROTOKOL_paket_t *p_paket            );
int protokol_led_komut_coz                (const PROTOKOL_paket_t        *p_paket, uint32_t         *p_istenen_durum_u32);

#endif /* PAKET_ICERIKLERI_H */
