#include "protokol.h"
#include <errno.h>
#include <zephyr/sys/crc.h>
#include <zephyr/sys/byteorder.h>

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

static PROTOKOL_cozucu_t protokol_cozucu =
{
    .durum_et        = PROTOKOL_COZUCU_SYNC1_BEKLENIYOR,
    .tampon_u8       = {0},
    .bayt_sayisi_u32 = 0U,
    .boyut_u8        = 0U,
    .son_bayt_ms_s64 = 0
};

/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 01.12.2026
=====================================================================
Ad      : protokol_paket_olustur
Param[1]: Gonderilecek paket (SYNC alanlari kullanilmaz, sabitler yazilir)
Param[2]: Paketin bayt bayt yazilacagi tampon
Param[3]: Tamponun boyutu (bayt)
Param[4]: Cikti: tampona yazilan toplam bayt sayisi
Return  : 0 basari, -EINVAL gecersiz parametre ya da yetersiz tampon
Note    : Paketi hattaki bayt dizisine cevirir, CRC-16'yi hesaplayip sona ekler.
=====================================================================*/
int protokol_paket_olustur(const PROTOKOL_paket_t *p_paket            , uint8_t  *p_tampon_u8         ,
                                 uint32_t          d_tampon_boyutu_u32, uint32_t *p_paket_uzunlugu_u32 )
{
    int      geri_donus_degeri_s32 = 0;
    uint32_t d_veri_boyutu_u32     = 0U;
    uint32_t d_sayac_u32           = 0U;
    uint32_t d_crc_idx_u32         = 0U;
    uint16_t d_crc_u16             = 0U;

    if( (p_paket              != NULL                                                                        ) && 
        (p_tampon_u8          != NULL                                                                        ) && 
        (p_paket_uzunlugu_u32 != NULL                                                                        ) &&
        (p_paket->boyut_u8    <= PROTOKOL_VERI_MAKS_BOYUT                                                    ) &&
        (d_tampon_boyutu_u32  >= (PROTOKOL_BASLIK_BOYUTU + (uint32_t)p_paket->boyut_u8 + PROTOKOL_CRC_BOYUTU))    )
    {
        d_veri_boyutu_u32 = (uint32_t)p_paket->boyut_u8;

        p_tampon_u8[PROTOKOL_IDX_SYNC1]  = (uint8_t)PROTOKOL_SYNC1;
        p_tampon_u8[PROTOKOL_IDX_SYNC2]  = (uint8_t)PROTOKOL_SYNC2;
        p_tampon_u8[PROTOKOL_IDX_BOYUT]  = p_paket->boyut_u8;
        p_tampon_u8[PROTOKOL_IDX_TIP]    = p_paket->tip_u8;
        p_tampon_u8[PROTOKOL_IDX_KAYNAK] = p_paket->kaynak_u8;

        while( d_sayac_u32 < d_veri_boyutu_u32 )
        {
            p_tampon_u8[PROTOKOL_IDX_VERI + d_sayac_u32] = p_paket->veri_u8[d_sayac_u32];
            d_sayac_u32++;
        }

        d_crc_u16 = crc16_ccitt(PROTOKOL_CRC_BASLANGIC, &p_tampon_u8[PROTOKOL_IDX_BOYUT], ( (PROTOKOL_BASLIK_BOYUTU - PROTOKOL_IDX_BOYUT) + d_veri_boyutu_u32 ));

        d_crc_idx_u32 = PROTOKOL_IDX_VERI + d_veri_boyutu_u32;
        sys_put_le16(d_crc_u16, &p_tampon_u8[d_crc_idx_u32]);

        *p_paket_uzunlugu_u32 = PROTOKOL_BASLIK_BOYUTU + d_veri_boyutu_u32 + PROTOKOL_CRC_BOYUTU;
    }
    else
    {
        geri_donus_degeri_s32 = -EINVAL;
    }

return geri_donus_degeri_s32;
}

/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 02.12.2026
=====================================================================
Ad      : protokol_cevresel_durum_paketi_hazirla
Param[1]: Gonderilecek cevresel durum
Param[2]: Doldurulacak paket (BOYUT, TIP, KAYNAK, VERI; SYNC ve CRC'ye dokunulmaz)
Return  : 0 basari, -EINVAL gecersiz parametre
Note    : Cevresel durumu VERI'ye bayt bayt (little-endian) yazar.
=====================================================================*/
int protokol_cevresel_durum_paketi_hazirla(const PROTOKOL_cevresel_durum_t *p_durum,
                                                 PROTOKOL_paket_t          *p_paket )
{
    int geri_donus_degeri_s32 = 0;

    if( (p_durum != NULL) && (p_paket != NULL) )
    {
        p_paket->boyut_u8  = (uint8_t)PROTOKOL_CEVRESEL_DURUM_BOYUTU;
        p_paket->tip_u8    = (uint8_t)PROTOKOL_TIP_CEVRESEL_DURUM;
        p_paket->kaynak_u8 = (uint8_t)PROTOKOL_KAYNAK_KART;

        sys_put_le32(p_durum->rcc_ahb1enr_u32,                    &p_paket->veri_u8[PROTOKOL_CEVRESEL_IDX_AHB1ENR]  );
        sys_put_le32(p_durum->rcc_ahb2enr_u32,                    &p_paket->veri_u8[PROTOKOL_CEVRESEL_IDX_AHB2ENR]  );
        sys_put_le32(p_durum->rcc_ahb3enr_u32,                    &p_paket->veri_u8[PROTOKOL_CEVRESEL_IDX_AHB3ENR]  );
        sys_put_le32(p_durum->rcc_apb1enr_u32,                    &p_paket->veri_u8[PROTOKOL_CEVRESEL_IDX_APB1ENR]  );
        sys_put_le32(p_durum->rcc_apb2enr_u32,                    &p_paket->veri_u8[PROTOKOL_CEVRESEL_IDX_APB2ENR]  );
        sys_put_le32(p_durum->kart_ustu_birimler_ut.tumu_u32,     &p_paket->veri_u8[PROTOKOL_CEVRESEL_IDX_KART_USTU]);
        sys_put_le32(p_durum->surucu_hazir_durumlari_ut.tumu_u32, &p_paket->veri_u8[PROTOKOL_CEVRESEL_IDX_SURUCU]   );
    }
    else
    {
        geri_donus_degeri_s32 = -EINVAL;
    }

return geri_donus_degeri_s32;
}

/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 03.12.2026
=====================================================================
Ad      : protokol_cozucu_sifirla
Note    : Cozucuyu basa dondurur: SYNC1 beklenir, tampon bos sayilir.
=====================================================================*/
static void protokol_cozucu_sifirla(void)
{
    protokol_cozucu.durum_et        = PROTOKOL_COZUCU_SYNC1_BEKLENIYOR;
    protokol_cozucu.bayt_sayisi_u32 = 0U;
    protokol_cozucu.boyut_u8        = 0U;
}

/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 03.12.2026
=====================================================================
Ad      : protokol_bayt_isle
Param[1]: UART'tan gelen tek bayt
Param[2]: Simdiki zaman (k_uptime_get, ms)
Param[3]: Cikti: paket tamamlaninca cozulmus paket yazilir
Return  : DEVAM, PAKET_HAZIR ya da -EINVAL/-ETIMEDOUT/-EMSGSIZE/-EBADMSG
Note    : Baytlari durum makinesiyle toplar; CRC tutan paketi p_paket'e yazar.
=====================================================================*/
int protokol_bayt_isle(uint8_t d_bayt_u8, int64_t d_simdi_ms_s64, PROTOKOL_paket_t *p_paket)
{
    int      geri_donus_degeri_s32 = PROTOKOL_BAYT_ISLE_DEVAM;
    uint32_t d_crc_idx_u32         = 0U;
    uint16_t d_hesaplanan_crc_u16  = 0U;
    uint16_t d_gelen_crc_u16       = 0U;
    uint32_t d_sayac_u32           = 0U;

    if( p_paket != NULL )
    {
        if( (protokol_cozucu.durum_et                           != PROTOKOL_COZUCU_SYNC1_BEKLENIYOR    ) &&
            ((d_simdi_ms_s64 - protokol_cozucu.son_bayt_ms_s64) > (int64_t)PROTOKOL_BAYT_ZAMAN_ASIMI_MS)    )
        {
            protokol_cozucu_sifirla();
            geri_donus_degeri_s32 = -ETIMEDOUT;
        }

        protokol_cozucu.son_bayt_ms_s64 = d_simdi_ms_s64;

        switch( protokol_cozucu.durum_et )
        {
            case PROTOKOL_COZUCU_SYNC1_BEKLENIYOR:
            {
                if( PROTOKOL_SYNC1 == d_bayt_u8 )
                {
                    protokol_cozucu.tampon_u8[protokol_cozucu.bayt_sayisi_u32] = d_bayt_u8;
                    protokol_cozucu.bayt_sayisi_u32++;
                    protokol_cozucu.durum_et = PROTOKOL_COZUCU_SYNC2_BEKLENIYOR;
                }
                else
                {
                    /* Paket disi bayt (or. konsol yazisi): sessizce atlanir */
                }
                break;
            }
            case PROTOKOL_COZUCU_SYNC2_BEKLENIYOR:
            {
                if( PROTOKOL_SYNC2 == d_bayt_u8 )
                {
                    protokol_cozucu.tampon_u8[protokol_cozucu.bayt_sayisi_u32] = d_bayt_u8;
                    protokol_cozucu.bayt_sayisi_u32++;
                    protokol_cozucu.durum_et = PROTOKOL_COZUCU_BOYUT_BEKLENIYOR;
                }
                else if( PROTOKOL_SYNC1 == d_bayt_u8 )
                {
                    /* AA AA 55: ikinci AA yeni SYNC1 sayilir, tamponda zaten AA var; SYNC2 beklenmeye devam */
                }
                else
                {
                    protokol_cozucu_sifirla();
                }
                break;
            }
            case PROTOKOL_COZUCU_BOYUT_BEKLENIYOR:
            {
                if( d_bayt_u8 <= PROTOKOL_VERI_MAKS_BOYUT )
                {
                    protokol_cozucu.tampon_u8[protokol_cozucu.bayt_sayisi_u32] = d_bayt_u8;
                    protokol_cozucu.bayt_sayisi_u32++;
                    protokol_cozucu.boyut_u8 = d_bayt_u8;
                    protokol_cozucu.durum_et = PROTOKOL_COZUCU_TIP_BEKLENIYOR;
                }
                else
                {
                    protokol_cozucu_sifirla();
                    geri_donus_degeri_s32 = -EMSGSIZE;
                }
                break;
            }
            case PROTOKOL_COZUCU_TIP_BEKLENIYOR:
            {
                protokol_cozucu.tampon_u8[protokol_cozucu.bayt_sayisi_u32] = d_bayt_u8;
                protokol_cozucu.bayt_sayisi_u32++;
                protokol_cozucu.durum_et = PROTOKOL_COZUCU_KAYNAK_BEKLENIYOR;
                break;
            }
            case PROTOKOL_COZUCU_KAYNAK_BEKLENIYOR:
            {
                protokol_cozucu.tampon_u8[protokol_cozucu.bayt_sayisi_u32] = d_bayt_u8;
                protokol_cozucu.bayt_sayisi_u32++;

                if( 0U == protokol_cozucu.boyut_u8 )
                {
                    protokol_cozucu.durum_et = PROTOKOL_COZUCU_CRC_L_BEKLENIYOR;
                }
                else
                {
                    protokol_cozucu.durum_et = PROTOKOL_COZUCU_VERI_BEKLENIYOR;
                }
                break;
            }
            case PROTOKOL_COZUCU_VERI_BEKLENIYOR:
            {
                protokol_cozucu.tampon_u8[protokol_cozucu.bayt_sayisi_u32] = d_bayt_u8;
                protokol_cozucu.bayt_sayisi_u32++;

                if( (PROTOKOL_BASLIK_BOYUTU + (uint32_t)protokol_cozucu.boyut_u8) == protokol_cozucu.bayt_sayisi_u32 )
                {
                    protokol_cozucu.durum_et = PROTOKOL_COZUCU_CRC_L_BEKLENIYOR;
                }
                break;
            }
            case PROTOKOL_COZUCU_CRC_L_BEKLENIYOR:
            {
                protokol_cozucu.tampon_u8[protokol_cozucu.bayt_sayisi_u32] = d_bayt_u8;
                protokol_cozucu.bayt_sayisi_u32++;
                protokol_cozucu.durum_et = PROTOKOL_COZUCU_CRC_H_BEKLENIYOR;
                break;
            }
            case PROTOKOL_COZUCU_CRC_H_BEKLENIYOR:
            {
                protokol_cozucu.tampon_u8[protokol_cozucu.bayt_sayisi_u32] = d_bayt_u8;
                protokol_cozucu.bayt_sayisi_u32++;

                d_hesaplanan_crc_u16 = crc16_ccitt(   PROTOKOL_CRC_BASLANGIC                                                             , 
                                                     &protokol_cozucu.tampon_u8[PROTOKOL_IDX_BOYUT]                                      ,
                                                   ( (PROTOKOL_BASLIK_BOYUTU - PROTOKOL_IDX_BOYUT) + (uint32_t)protokol_cozucu.boyut_u8 ) );

                d_crc_idx_u32   = PROTOKOL_IDX_VERI + (uint32_t)protokol_cozucu.boyut_u8;
                d_gelen_crc_u16 = sys_get_le16(&protokol_cozucu.tampon_u8[d_crc_idx_u32]);

                if( d_hesaplanan_crc_u16 == d_gelen_crc_u16 )
                {
                    p_paket->sync1_u8  = protokol_cozucu.tampon_u8[PROTOKOL_IDX_SYNC1];
                    p_paket->sync2_u8  = protokol_cozucu.tampon_u8[PROTOKOL_IDX_SYNC2];
                    p_paket->boyut_u8  = protokol_cozucu.tampon_u8[PROTOKOL_IDX_BOYUT];
                    p_paket->tip_u8    = protokol_cozucu.tampon_u8[PROTOKOL_IDX_TIP];
                    p_paket->kaynak_u8 = protokol_cozucu.tampon_u8[PROTOKOL_IDX_KAYNAK];

                    while( d_sayac_u32 < (uint32_t)protokol_cozucu.boyut_u8 )
                    {
                        p_paket->veri_u8[d_sayac_u32] = protokol_cozucu.tampon_u8[PROTOKOL_IDX_VERI + d_sayac_u32];
                        d_sayac_u32++;
                    }

                    p_paket->crc_u16 = d_gelen_crc_u16;

                    geri_donus_degeri_s32 = PROTOKOL_BAYT_ISLE_PAKET_HAZIR;
                }
                else
                {
                    geri_donus_degeri_s32 = -EBADMSG;
                }

                protokol_cozucu_sifirla();
                break;
            }
            default:
            {
                protokol_cozucu_sifirla();
                break;
            }
        }
    }
    else
    {
        geri_donus_degeri_s32 = -EINVAL;
    }

return geri_donus_degeri_s32;
}


/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 03.12.2026
=====================================================================
Ad      : protokol_led_komut_coz
Param[1]: Yakalanmis paket (CRC'si tutmus)
Param[2]: Cikti: istenen LED bitleri (PROTOKOL_kart_ustu_t duzeni)
Return  : 0 basari, -EINVAL NULL ya da paket LED komutu degil
Note    : LED komut paketinin VERI'sini uint32_t'ye cozer, yazilabilir maskeyi uygular.
=====================================================================*/
int protokol_led_komut_coz(const PROTOKOL_paket_t *p_paket, uint32_t *p_istenen_durum_u32)
{
    int      geri_donus_degeri_s32 = 0;
    uint32_t d_gelen_bitler_u32    = 0U;

    if( (p_paket                            != NULL                          ) &&
        (p_istenen_durum_u32                != NULL                          ) &&
        ((uint8_t)PROTOKOL_TIP_LED_KOMUT    == p_paket->tip_u8               ) &&
        ((uint8_t)PROTOKOL_KAYNAK_PC        == p_paket->kaynak_u8            ) &&
        ((uint8_t)PROTOKOL_LED_KOMUT_BOYUTU == p_paket->boyut_u8             )    )
    {
        d_gelen_bitler_u32   = sys_get_le32(p_paket->veri_u8);
        *p_istenen_durum_u32 = d_gelen_bitler_u32 & KART_USTU_YAZILABILIR_MASKE;
    }
    else
    {
        geri_donus_degeri_s32 = -EINVAL;
    }

return geri_donus_degeri_s32;
}