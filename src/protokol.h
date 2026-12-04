/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 30.11.2026
=====================================================================
Ad      : protokol.h
Note    : PC arayuzu ile kart arasindaki ikili paket protokolunun sabitleri.
=====================================================================*/
#ifndef PROTOKOL_H
#define PROTOKOL_H

#include <stdint.h>
#include <zephyr/toolchain.h>

#define PROTOKOL_BASLIK_BOYUTU             5U
#define PROTOKOL_CRC_BOYUTU                2U
#define PROTOKOL_VERI_MAKS_BOYUT           32U
#define PROTOKOL_PAKET_MAKS_BOYUT          (PROTOKOL_BASLIK_BOYUTU + PROTOKOL_VERI_MAKS_BOYUT + PROTOKOL_CRC_BOYUTU)

#define PROTOKOL_LED_KOMUT_BOYUTU          4U
#define PROTOKOL_LED_DURUM_BOYUTU          4U
#define PROTOKOL_CEVRESEL_DURUM_BOYUTU     28U

#define PROTOKOL_CRC_BASLANGIC             0x0000U

#define PROTOKOL_BAYT_ZAMAN_ASIMI_MS       50U

#define KART_USTU_YAZILABILIR_MASKE        0x0000000FU

#define PROTOKOL_SYNC1                     0xAAU
#define PROTOKOL_SYNC2                     0x55U

typedef enum
{
    PROTOKOL_IDX_SYNC1  = 0,
    PROTOKOL_IDX_SYNC2  = 1,
    PROTOKOL_IDX_BOYUT  = 2,
    PROTOKOL_IDX_TIP    = 3,
    PROTOKOL_IDX_KAYNAK = 4,
    PROTOKOL_IDX_VERI   = 5
} PROTOKOL_alan_idx_t;

typedef enum
{
    PROTOKOL_TIP_LED_KOMUT      = 0x01,    /* PC -> kart */
    PROTOKOL_TIP_LED_DURUM      = 0x02,    /* kart -> PC, komuta cevap */
    PROTOKOL_TIP_CEVRESEL_DURUM = 0x03     /* kart -> PC, 100 ms'de bir */
} PROTOKOL_tip_t;

typedef enum
{
    PROTOKOL_KAYNAK_PC   = 0x01,
    PROTOKOL_KAYNAK_KART = 0x02
} PROTOKOL_kaynak_t;

typedef enum
{
    PROTOKOL_BAYT_ISLE_DEVAM       = 0,    /* bayt alindi, paket henuz tamamlanmadi */
    PROTOKOL_BAYT_ISLE_PAKET_HAZIR = 1     /* paket tamamlandi, CRC tuttu */
} PROTOKOL_bayt_isle_sonuc_t;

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
} PROTOKOL_kart_ustu_t;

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
} PROTOKOL_surucu_hazir_t;

typedef struct
{
    uint32_t                rcc_ahb1enr_u32;
    uint32_t                rcc_ahb2enr_u32;
    uint32_t                rcc_ahb3enr_u32;
    uint32_t                rcc_apb1enr_u32;
    uint32_t                rcc_apb2enr_u32;
    PROTOKOL_kart_ustu_t    kart_ustu_birimler_ut;
    PROTOKOL_surucu_hazir_t surucu_hazir_durumlari_ut;
} PROTOKOL_cevresel_durum_t;

typedef enum
{
    PROTOKOL_CEVRESEL_IDX_AHB1ENR    = 0,
    PROTOKOL_CEVRESEL_IDX_AHB2ENR    = 4,
    PROTOKOL_CEVRESEL_IDX_AHB3ENR    = 8,
    PROTOKOL_CEVRESEL_IDX_APB1ENR    = 12,
    PROTOKOL_CEVRESEL_IDX_APB2ENR    = 16,
    PROTOKOL_CEVRESEL_IDX_KART_USTU  = 20,
    PROTOKOL_CEVRESEL_IDX_SURUCU     = 24
} PROTOKOL_cevresel_idx_t;

typedef struct
{
    uint8_t  sync1_u8;
    uint8_t  sync2_u8;
    uint8_t  boyut_u8;
    uint8_t  tip_u8;
    uint8_t  kaynak_u8;
    uint8_t  veri_u8[PROTOKOL_VERI_MAKS_BOYUT];
    uint16_t crc_u16;
} PROTOKOL_paket_t;

BUILD_ASSERT(sizeof(PROTOKOL_kart_ustu_t) == sizeof(uint32_t),                    "PROTOKOL_kart_ustu_t 4 bayt olmali, bit alanlarini kontrol et"    );
BUILD_ASSERT(sizeof(PROTOKOL_surucu_hazir_t) == sizeof(uint32_t),                 "PROTOKOL_surucu_hazir_t 4 bayt olmali, bit alanlarini kontrol et" );
BUILD_ASSERT(sizeof(PROTOKOL_cevresel_durum_t) == PROTOKOL_CEVRESEL_DURUM_BOYUTU, "PROTOKOL_cevresel_durum_t boyutu degisti, padding olabilir"       );
BUILD_ASSERT(PROTOKOL_CEVRESEL_DURUM_BOYUTU <= PROTOKOL_VERI_MAKS_BOYUT,          "Cevresel durum VERI ust sinirini asiyor"                          );



int protokol_paket_olustur                (const PROTOKOL_paket_t          *p_paket  , uint8_t          *p_tampon_u8        , uint32_t d_tampon_boyutu_u32, uint32_t *p_paket_uzunlugu_u32);
int protokol_bayt_isle                    (      uint8_t                    d_bayt_u8, int64_t           d_simdi_ms_s64     , PROTOKOL_paket_t *p_paket                                   );
int protokol_cevresel_durum_paketi_hazirla(const PROTOKOL_cevresel_durum_t *p_durum  , PROTOKOL_paket_t *p_paket             );
int protokol_led_komut_coz                (const PROTOKOL_paket_t          *p_paket  , uint32_t         *p_istenen_durum_u32 );

#endif /* PROTOKOL_H */
