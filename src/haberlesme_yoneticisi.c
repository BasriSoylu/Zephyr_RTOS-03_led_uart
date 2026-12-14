#include <errno.h>
#include <zephyr/sys/util.h>              /* ARRAY_SIZE */
#include "haberlesme_yoneticisi.h"
#include "haberlesme_yoneticisi_konf.h"   /* HABERLESME_TABLOSU (adim 4'te yazilacak) */

static const HABERLESME_tablo_satiri_t haberlesme_tablosu[] = HABERLESME_TABLOSU;

/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 13.12.2026
=====================================================================
Ad      : haberlesme_paket_yonlendir
Param[1]: CRC'si tutmus gelen paket
Param[2]: Cikti: isleyici cevap hazirlarsa buraya yazar
Return  : CEVAP_YOK, CEVAP_HAZIR ya da -EINVAL/-ENOTSUP/-EMSGSIZE/isleyici hatasi
Note    : Tabloda paketin tipini arar, boyut tutarsa o tipin isleyicisini cagirir.
=====================================================================*/
int haberlesme_paket_yonlendir(const PROTOKOL_paket_t *p_gelen_st, PROTOKOL_paket_t *p_cevap_st)
{
    enum { DONGU_DEVAM = 0, DONGU_BITTI = 1 };
    int      geri_donus_degeri_s32 = -ENOTSUP;   /* tabloda bu tip yoksa */
    uint32_t d_satir_u32           = 0U;
    uint8_t  d_dongu_durumu_u8     = DONGU_DEVAM;

    if( (p_gelen_st != NULL) && 
        (p_cevap_st != NULL)    )
    {
        while( (DONGU_DEVAM == d_dongu_durumu_u8) && (d_satir_u32 < ARRAY_SIZE(haberlesme_tablosu)) )
        {
            if( haberlesme_tablosu[d_satir_u32].tip_u8 == p_gelen_st->tip_u8 )
            {
                if( haberlesme_tablosu[d_satir_u32].beklenen_boyut_u8 == p_gelen_st->boyut_u8 )
                {
                    geri_donus_degeri_s32 = haberlesme_tablosu[d_satir_u32].isleyici_fp(p_gelen_st, p_cevap_st);
                    d_dongu_durumu_u8     =  DONGU_BITTI;
                }
                else
                {
                    geri_donus_degeri_s32 = -EMSGSIZE   ;
                    d_dongu_durumu_u8     =  DONGU_BITTI;
                }
            }
            else
            {
                d_satir_u32++;
            }
        }
    }
    else
    {
        geri_donus_degeri_s32 = -EINVAL;
    }

return geri_donus_degeri_s32;
}