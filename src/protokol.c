#include "protokol.h"
#include "paket_icerikleri.h"
#include <errno.h>
#include <zephyr/sys/crc.h>
#include <zephyr/sys/byteorder.h>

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
int protokol_cevresel_durum_paketi_hazirla(const cevresel_bilgi_paketi_t *p_durum,
                                                 PROTOKOL_paket_t        *p_paket )
{
    int geri_donus_degeri_s32 = 0;

    if( (p_durum != NULL) && (p_paket != NULL) )
    {
        p_paket->boyut_u8  = (uint8_t)CEVRESEL_BILGI_PAKETI_BOYUTU;
        p_paket->tip_u8    = (uint8_t)PROTOKOL_TIP_CEVRESEL_DURUM;
        p_paket->kaynak_u8 = (uint8_t)PROTOKOL_KAYNAK_KART;

        sys_put_le32(p_durum->rcc_ahb1enr_u32,                    &p_paket->veri_u8[CEVRESEL_BILGI_IDX_AHB1ENR]  );
        sys_put_le32(p_durum->rcc_ahb2enr_u32,                    &p_paket->veri_u8[CEVRESEL_BILGI_IDX_AHB2ENR]  );
        sys_put_le32(p_durum->rcc_ahb3enr_u32,                    &p_paket->veri_u8[CEVRESEL_BILGI_IDX_AHB3ENR]  );
        sys_put_le32(p_durum->rcc_apb1enr_u32,                    &p_paket->veri_u8[CEVRESEL_BILGI_IDX_APB1ENR]  );
        sys_put_le32(p_durum->rcc_apb2enr_u32,                    &p_paket->veri_u8[CEVRESEL_BILGI_IDX_APB2ENR]  );
        sys_put_le32(p_durum->kart_ustu_birimler_ut.tumu_u32,     &p_paket->veri_u8[CEVRESEL_BILGI_IDX_KART_USTU]);
        sys_put_le32(p_durum->surucu_hazir_durumlari_ut.tumu_u32, &p_paket->veri_u8[CEVRESEL_BILGI_IDX_SURUCU]   );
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
Param[1]: Sifirlanacak cozucu (kanalin kendi cozucusu)
Note    : Cozucuyu basa dondurur: SYNC1 beklenir, tampon bos sayilir.
=====================================================================*/
static void protokol_cozucu_sifirla(PROTOKOL_cozucu_t *p_cozucu_st)
{
    p_cozucu_st->durum_et        = PROTOKOL_COZUCU_SYNC1_BEKLENIYOR;
    p_cozucu_st->bayt_sayisi_u32 = 0U;
    p_cozucu_st->boyut_u8        = 0U;
}

/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 03.12.2026
=====================================================================
Ad      : protokol_bayt_isle
Param[1]: Baytin ait oldugu kanal (cozucu durumu + son paket)
Param[2]: UART'tan gelen tek bayt
Param[3]: Simdiki zaman (k_uptime_get, ms)
Return  : DEVAM, PAKET_HAZIR ya da -EINVAL/-ETIMEDOUT/-EMSGSIZE/-EBADMSG
Note    : Baytlari durum makinesiyle toplar; CRC tutan paketi kanalin paket_st'sine yazar.
=====================================================================*/
int protokol_bayt_isle(PROTOKOL_kanal_t *p_kanal_st, uint8_t d_bayt_u8, int64_t d_simdi_ms_s64)
{
    int      geri_donus_degeri_s32 = PROTOKOL_BAYT_ISLE_DEVAM;
    uint32_t d_crc_idx_u32         = 0U;
    uint16_t d_hesaplanan_crc_u16  = 0U;
    uint16_t d_gelen_crc_u16       = 0U;
    uint32_t d_sayac_u32           = 0U;

    if( p_kanal_st != NULL )
    {
        if( (p_kanal_st->cozucu_st.durum_et                           != PROTOKOL_COZUCU_SYNC1_BEKLENIYOR    ) &&
            ((d_simdi_ms_s64 - p_kanal_st->cozucu_st.son_bayt_ms_s64) > (int64_t)PROTOKOL_BAYT_ZAMAN_ASIMI_MS)    )
        {
            protokol_cozucu_sifirla(&p_kanal_st->cozucu_st);
            geri_donus_degeri_s32 = -ETIMEDOUT;
        }

        p_kanal_st->cozucu_st.son_bayt_ms_s64 = d_simdi_ms_s64;

        switch( p_kanal_st->cozucu_st.durum_et )
        {
            case PROTOKOL_COZUCU_SYNC1_BEKLENIYOR:
            {
                if( PROTOKOL_SYNC1 == d_bayt_u8 )
                {
                    p_kanal_st->cozucu_st.tampon_u8[p_kanal_st->cozucu_st.bayt_sayisi_u32] = d_bayt_u8;
                    p_kanal_st->cozucu_st.bayt_sayisi_u32++;
                    p_kanal_st->cozucu_st.durum_et = PROTOKOL_COZUCU_SYNC2_BEKLENIYOR;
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
                    p_kanal_st->cozucu_st.tampon_u8[p_kanal_st->cozucu_st.bayt_sayisi_u32] = d_bayt_u8;
                    p_kanal_st->cozucu_st.bayt_sayisi_u32++;
                    p_kanal_st->cozucu_st.durum_et = PROTOKOL_COZUCU_BOYUT_BEKLENIYOR;
                }
                else if( PROTOKOL_SYNC1 == d_bayt_u8 )
                {
                    /* AA AA 55: ikinci AA yeni SYNC1 sayilir, tamponda zaten AA var; SYNC2 beklenmeye devam */
                }
                else
                {
                    protokol_cozucu_sifirla(&p_kanal_st->cozucu_st);
                }
                break;
            }
            case PROTOKOL_COZUCU_BOYUT_BEKLENIYOR:
            {
                if( d_bayt_u8 <= PROTOKOL_VERI_MAKS_BOYUT )
                {
                    p_kanal_st->cozucu_st.tampon_u8[p_kanal_st->cozucu_st.bayt_sayisi_u32] = d_bayt_u8;
                    p_kanal_st->cozucu_st.bayt_sayisi_u32++;
                    p_kanal_st->cozucu_st.boyut_u8 = d_bayt_u8;
                    p_kanal_st->cozucu_st.durum_et = PROTOKOL_COZUCU_TIP_BEKLENIYOR;
                }
                else
                {
                    protokol_cozucu_sifirla(&p_kanal_st->cozucu_st);
                    geri_donus_degeri_s32 = -EMSGSIZE;
                }
                break;
            }
            case PROTOKOL_COZUCU_TIP_BEKLENIYOR:
            {
                p_kanal_st->cozucu_st.tampon_u8[p_kanal_st->cozucu_st.bayt_sayisi_u32] = d_bayt_u8;
                p_kanal_st->cozucu_st.bayt_sayisi_u32++;
                p_kanal_st->cozucu_st.durum_et = PROTOKOL_COZUCU_KAYNAK_BEKLENIYOR;
                break;
            }
            case PROTOKOL_COZUCU_KAYNAK_BEKLENIYOR:
            {
                p_kanal_st->cozucu_st.tampon_u8[p_kanal_st->cozucu_st.bayt_sayisi_u32] = d_bayt_u8;
                p_kanal_st->cozucu_st.bayt_sayisi_u32++;

                if( 0U == p_kanal_st->cozucu_st.boyut_u8 )
                {
                    p_kanal_st->cozucu_st.durum_et = PROTOKOL_COZUCU_CRC_L_BEKLENIYOR;
                }
                else
                {
                    p_kanal_st->cozucu_st.durum_et = PROTOKOL_COZUCU_VERI_BEKLENIYOR;
                }
                break;
            }
            case PROTOKOL_COZUCU_VERI_BEKLENIYOR:
            {
                p_kanal_st->cozucu_st.tampon_u8[p_kanal_st->cozucu_st.bayt_sayisi_u32] = d_bayt_u8;
                p_kanal_st->cozucu_st.bayt_sayisi_u32++;

                if( (PROTOKOL_BASLIK_BOYUTU + (uint32_t)p_kanal_st->cozucu_st.boyut_u8) == p_kanal_st->cozucu_st.bayt_sayisi_u32 )
                {
                    p_kanal_st->cozucu_st.durum_et = PROTOKOL_COZUCU_CRC_L_BEKLENIYOR;
                }
                break;
            }
            case PROTOKOL_COZUCU_CRC_L_BEKLENIYOR:
            {
                p_kanal_st->cozucu_st.tampon_u8[p_kanal_st->cozucu_st.bayt_sayisi_u32] = d_bayt_u8;
                p_kanal_st->cozucu_st.bayt_sayisi_u32++;
                p_kanal_st->cozucu_st.durum_et = PROTOKOL_COZUCU_CRC_H_BEKLENIYOR;
                break;
            }
            case PROTOKOL_COZUCU_CRC_H_BEKLENIYOR:
            {
                p_kanal_st->cozucu_st.tampon_u8[p_kanal_st->cozucu_st.bayt_sayisi_u32] = d_bayt_u8;
                p_kanal_st->cozucu_st.bayt_sayisi_u32++;

                d_hesaplanan_crc_u16 = crc16_ccitt(   PROTOKOL_CRC_BASLANGIC                                                                   ,
                                                     &p_kanal_st->cozucu_st.tampon_u8[PROTOKOL_IDX_BOYUT]                                      ,
                                                   ( (PROTOKOL_BASLIK_BOYUTU - PROTOKOL_IDX_BOYUT) + (uint32_t)p_kanal_st->cozucu_st.boyut_u8 ) );

                d_crc_idx_u32   = PROTOKOL_IDX_VERI + (uint32_t)p_kanal_st->cozucu_st.boyut_u8;
                d_gelen_crc_u16 = sys_get_le16(&p_kanal_st->cozucu_st.tampon_u8[d_crc_idx_u32]);

                if( d_hesaplanan_crc_u16 == d_gelen_crc_u16 )
                {
                    p_kanal_st->paket_st.sync1_u8  = p_kanal_st->cozucu_st.tampon_u8[PROTOKOL_IDX_SYNC1];
                    p_kanal_st->paket_st.sync2_u8  = p_kanal_st->cozucu_st.tampon_u8[PROTOKOL_IDX_SYNC2];
                    p_kanal_st->paket_st.boyut_u8  = p_kanal_st->cozucu_st.tampon_u8[PROTOKOL_IDX_BOYUT];
                    p_kanal_st->paket_st.tip_u8    = p_kanal_st->cozucu_st.tampon_u8[PROTOKOL_IDX_TIP];
                    p_kanal_st->paket_st.kaynak_u8 = p_kanal_st->cozucu_st.tampon_u8[PROTOKOL_IDX_KAYNAK];

                    while( d_sayac_u32 < (uint32_t)p_kanal_st->cozucu_st.boyut_u8 )
                    {
                        p_kanal_st->paket_st.veri_u8[d_sayac_u32] = p_kanal_st->cozucu_st.tampon_u8[PROTOKOL_IDX_VERI + d_sayac_u32];
                        d_sayac_u32++;
                    }

                    p_kanal_st->paket_st.crc_u16 = d_gelen_crc_u16;

                    geri_donus_degeri_s32 = PROTOKOL_BAYT_ISLE_PAKET_HAZIR;
                }
                else
                {
                    geri_donus_degeri_s32 = -EBADMSG;
                }

                protokol_cozucu_sifirla(&p_kanal_st->cozucu_st);
                break;
            }
            default:
            {
                protokol_cozucu_sifirla(&p_kanal_st->cozucu_st);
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
Param[2]: Cikti: istenen LED bitleri (LED_bilgi_paketi_t duzeni)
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
        ((uint8_t)LED_BILGI_PAKETI_BOYUTU   == p_paket->boyut_u8             )    )
    {
        d_gelen_bitler_u32   = sys_get_le32(p_paket->veri_u8);
        *p_istenen_durum_u32 = d_gelen_bitler_u32 & LED_BILGI_YAZILABILIR_MASKE;
    }
    else
    {
        geri_donus_degeri_s32 = -EINVAL;
    }

return geri_donus_degeri_s32;
}