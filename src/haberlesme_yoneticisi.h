/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 13.12.2026
=====================================================================
Ad      : haberlesme_yoneticisi.h
Note    : Gelen paketi tipine gore isleyicisine yonlendirir.
=====================================================================*/
#ifndef HABERLESME_YONETICISI_H
#define HABERLESME_YONETICISI_H

#include <stdint.h>
#include "protokol.h"

typedef enum
{
    HABERLESME_CEVAP_YOK   = 0,  /* paket islendi, gonderilecek cevap yok */
    HABERLESME_CEVAP_HAZIR = 1   /* p_cevap_st dolduruldu, gonderilecek */
} HABERLESME_isleyici_sonuc_t;

typedef int (*HABERLESME_isleyici_fp_t)(const PROTOKOL_paket_t *p_gelen_st, PROTOKOL_paket_t *p_cevap_st);

typedef struct
{
    uint8_t                  tip_u8;             /* PROTOKOL_tip_t degeri */
    uint8_t                  beklenen_boyut_u8;  /* VERI boyutu; tutmazsa isleyici cagrilmaz */
    HABERLESME_isleyici_fp_t isleyici_fp;        /* bu tipteki paketi isleyen fonksiyon */
} HABERLESME_tablo_satiri_t;

int haberlesme_paket_yonlendir(const PROTOKOL_paket_t *p_gelen_st, PROTOKOL_paket_t *p_cevap_st);

#endif /* HABERLESME_YONETICISI_H */
