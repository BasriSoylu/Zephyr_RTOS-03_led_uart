/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 30.11.2026
=====================================================================
Ad      : protokol.h
Note    : PC arayuzu ile kart arasindaki paketin yapisi: alanlar, sinirlar, CRC.
=====================================================================*/
#ifndef PROTOKOL_H
#define PROTOKOL_H

#include <stdint.h>

#define PROTOKOL_BASLIK_BOYUTU             5U
#define PROTOKOL_CRC_BOYUTU                2U
#define PROTOKOL_VERI_MAKS_BOYUT           32U
#define PROTOKOL_PAKET_MAKS_BOYUT          (PROTOKOL_BASLIK_BOYUTU + PROTOKOL_VERI_MAKS_BOYUT + PROTOKOL_CRC_BOYUTU)

#define PROTOKOL_CRC_BASLANGIC             0x0000U

#define PROTOKOL_BAYT_ZAMAN_ASIMI_MS       50U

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
    PROTOKOL_TIP_LED_KOMUT      = 0x01,  /* PC -> kart */
    PROTOKOL_TIP_LED_DURUM            ,  /* kart -> PC, komuta cevap */
    PROTOKOL_TIP_CEVRESEL_DURUM       ,  /* kart -> PC, 100 ms'de bir */

} PROTOKOL_tip_t;

typedef enum
{
    PROTOKOL_KAYNAK_PC   = 0x01,
    PROTOKOL_KAYNAK_KART = 0x02
} PROTOKOL_kaynak_t;

typedef enum
{
    PROTOKOL_BAYT_ISLE_DEVAM       = 0,  /* bayt alindi, paket henuz tamamlanmadi */
    PROTOKOL_BAYT_ISLE_PAKET_HAZIR = 1   /* paket tamamlandi, CRC tuttu */
} PROTOKOL_bayt_isle_sonuc_t;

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

typedef enum
{
    PROTOKOL_COZUCU_SYNC1_BEKLENIYOR  = 0,
    PROTOKOL_COZUCU_SYNC2_BEKLENIYOR  = 1,
    PROTOKOL_COZUCU_BOYUT_BEKLENIYOR  = 2,
    PROTOKOL_COZUCU_TIP_BEKLENIYOR    = 3,
    PROTOKOL_COZUCU_KAYNAK_BEKLENIYOR = 4,
    PROTOKOL_COZUCU_VERI_BEKLENIYOR   = 5,
    PROTOKOL_COZUCU_CRC_L_BEKLENIYOR  = 6,
    PROTOKOL_COZUCU_CRC_H_BEKLENIYOR  = 7
} PROTOKOL_cozucu_durum_t;

typedef struct
{
    PROTOKOL_cozucu_durum_t durum_et;                            
    uint8_t                 tampon_u8[PROTOKOL_PAKET_MAKS_BOYUT];
    uint32_t                bayt_sayisi_u32;                     
    uint8_t                 boyut_u8;                            
    int64_t                 son_bayt_ms_s64;                     
} PROTOKOL_cozucu_t;

typedef struct
{
    PROTOKOL_cozucu_t cozucu_st;   /* yarim paketin durumu ve tamponu */
    PROTOKOL_paket_t  paket_st;    /* CRC'si tutan son paket          */
} PROTOKOL_kanal_t;


int protokol_paket_olustur                (const PROTOKOL_paket_t          *p_paket   , uint8_t          *p_tampon_u8        , uint32_t d_tampon_boyutu_u32, uint32_t *p_paket_uzunlugu_u32);
int protokol_bayt_isle                    (      PROTOKOL_kanal_t          *p_kanal_st, uint8_t           d_bayt_u8          , int64_t  d_simdi_ms_s64                                     );

#endif /* PROTOKOL_H */
