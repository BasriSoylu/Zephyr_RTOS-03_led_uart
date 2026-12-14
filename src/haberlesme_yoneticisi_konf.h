/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 14.12.2026
=====================================================================
Ad      : haberlesme_yoneticisi_konf.h
Note    : Paket tipi -> isleyici tablosu; yeni komut buraya bir 
          satir olarak eklenir.
=====================================================================*/
#ifndef HABERLESME_YONETICISI_KONF_H
#define HABERLESME_YONETICISI_KONF_H

#include "protokol.h"
#include "paket_icerikleri.h"
#include "led_kontrol.h"

/*                           { tip                           , beklenen boyut                   , isleyici fonksiyon } */  
#define HABERLESME_TABLOSU { {(uint8_t)PROTOKOL_TIP_LED_KOMUT, (uint8_t)LED_BILGI_PAKETI_BOYUTU, led_komut_isle      },   \
                           /*{ tip                           , beklenen boyut                   , isleyici fonksiyon } */  }

#endif /* HABERLESME_YONETICISI_KONF_H */