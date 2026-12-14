/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 14.12.2026
=====================================================================
Ad      : led_kontrol.h
Note    : Kart ustu dort LED'in kontrolu ve PC'den gelen LED komutunun islenmesi.
=====================================================================*/
#ifndef LED_KONTROL_H
#define LED_KONTROL_H

#include "protokol.h"

int led_komut_isle(const PROTOKOL_paket_t *p_gelen_st, PROTOKOL_paket_t *p_cevap_st);


#endif /* LED_KONTROL_H */
