#include <errno.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/byteorder.h>
#include "led_kontrol.h"
#include "paket_icerikleri.h"
#include "haberlesme_yoneticisi.h"
#include "gorev_konf.h"
        
#define LED_YESIL_NODE                     DT_ALIAS(led0)
#define LED_TURUNCU_NODE                   DT_ALIAS(led1)
#define LED_KIRMIZI_NODE                   DT_ALIAS(led2)
#define LED_MAVI_NODE                      DT_ALIAS(led3)

static const struct gpio_dt_spec yesil_led   = GPIO_DT_SPEC_GET(LED_YESIL_NODE  , gpios);
static const struct gpio_dt_spec turuncu_led = GPIO_DT_SPEC_GET(LED_TURUNCU_NODE, gpios);
static const struct gpio_dt_spec kirmizi_led = GPIO_DT_SPEC_GET(LED_KIRMIZI_NODE, gpios);
static const struct gpio_dt_spec mavi_led    = GPIO_DT_SPEC_GET(LED_MAVI_NODE   , gpios);

static volatile uint32_t led_istenen_durum_u32               = 0U;

/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 19.11.2026
=====================================================================
Ad      : led_kontrol_thread
Param[1]: Kullanilmiyor (K_THREAD_DEFINE NULL verir)
Param[2]: Kullanilmiyor (K_THREAD_DEFINE NULL verir)
Param[3]: Kullanilmiyor (K_THREAD_DEFINE NULL verir)
Note    : Dort LED'i led_istenen_durum_u32'nin 0-3. bitlerine gore yakar/sondurur.
=====================================================================*/
static void led_kontrol_thread(void *parametre_1_vp, void *parametre_2_vp, void *parametre_3_vp)
{
    enum { DONGU_DEVAM = 0, DONGU_BITTI = 1 };
    enum { KONFIG_YESIL_LED = 0, KONFIG_TURUNCU_LED, KONFIG_KIRMIZI_LED, KONFIG_MAVI_LED, KONFIG_TOPLAM_LED};

    int                  geri_donus_degeri_s32a[KONFIG_TOPLAM_LED] = {0};
    uint8_t              d_dongu_durumu_u8                         = DONGU_DEVAM;
    LED_bilgi_paketi_t   istenen_durum_ut                          = {0};

    ARG_UNUSED(parametre_1_vp); ARG_UNUSED(parametre_2_vp); ARG_UNUSED(parametre_3_vp);

    if( (gpio_is_ready_dt(&yesil_led)  ) && (gpio_is_ready_dt(&turuncu_led)) &&
        (gpio_is_ready_dt(&kirmizi_led)) && (gpio_is_ready_dt(&mavi_led)   )    )
    {
        geri_donus_degeri_s32a[KONFIG_YESIL_LED]   = gpio_pin_configure_dt(&yesil_led  , GPIO_OUTPUT_INACTIVE);
        geri_donus_degeri_s32a[KONFIG_TURUNCU_LED] = gpio_pin_configure_dt(&turuncu_led, GPIO_OUTPUT_INACTIVE);
        geri_donus_degeri_s32a[KONFIG_KIRMIZI_LED] = gpio_pin_configure_dt(&kirmizi_led, GPIO_OUTPUT_INACTIVE);
        geri_donus_degeri_s32a[KONFIG_MAVI_LED]    = gpio_pin_configure_dt(&mavi_led   , GPIO_OUTPUT_INACTIVE);

        if( (0 == geri_donus_degeri_s32a[KONFIG_YESIL_LED]  ) && (0 == geri_donus_degeri_s32a[KONFIG_TURUNCU_LED]) &&
            (0 == geri_donus_degeri_s32a[KONFIG_KIRMIZI_LED]) && (0 == geri_donus_degeri_s32a[KONFIG_MAVI_LED]   )    )
        {
            while( DONGU_DEVAM == d_dongu_durumu_u8 )
            {
                istenen_durum_ut.tumu_u32 = led_istenen_durum_u32;

                geri_donus_degeri_s32a[KONFIG_YESIL_LED]   = gpio_pin_set_dt(&yesil_led  , (int)istenen_durum_ut.bits_ut.led_yesil_u1  );
                geri_donus_degeri_s32a[KONFIG_TURUNCU_LED] = gpio_pin_set_dt(&turuncu_led, (int)istenen_durum_ut.bits_ut.led_turuncu_u1);
                geri_donus_degeri_s32a[KONFIG_KIRMIZI_LED] = gpio_pin_set_dt(&kirmizi_led, (int)istenen_durum_ut.bits_ut.led_kirmizi_u1);
                geri_donus_degeri_s32a[KONFIG_MAVI_LED]    = gpio_pin_set_dt(&mavi_led   , (int)istenen_durum_ut.bits_ut.led_mavi_u1   );

                if( (0 == geri_donus_degeri_s32a[KONFIG_YESIL_LED]  ) && (0 == geri_donus_degeri_s32a[KONFIG_TURUNCU_LED]) &&
                    (0 == geri_donus_degeri_s32a[KONFIG_KIRMIZI_LED]) && (0 == geri_donus_degeri_s32a[KONFIG_MAVI_LED]   )    )
                {
                    k_msleep(LED_TASK_SLEEP_TIME_MS);
                }
                else
                {
                    d_dongu_durumu_u8 = DONGU_BITTI;
                }
            }
        }
        else
        {
            d_dongu_durumu_u8 = DONGU_BITTI;
        }
    }
    else
    {
        d_dongu_durumu_u8 = DONGU_BITTI;
    }
}

/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 14.12.2026
=====================================================================
Ad      : led_komut_isle
Param[1]: Gelen LED komut paketi (TIP 0x01)
Param[2]: Cikti: LED durum cevabi (TIP 0x02, kabul edilen bitler)
Return  : HABERLESME_CEVAP_HAZIR ya da -EINVAL/protokol_led_komut_coz hatasi
Note    : Istenen LED bitlerini LED thread'ine birakir, kabul edilen bitlerle cevap hazirlar.
=====================================================================*/
int led_komut_isle(const PROTOKOL_paket_t *p_gelen_st, PROTOKOL_paket_t *p_cevap_st)
{
    int      geri_donus_degeri_s32 = -EINVAL;
    uint32_t d_istenen_durum_u32   = 0U;

    if( (p_gelen_st != NULL) &&
        (p_cevap_st != NULL)    )
    {
        /* protokol_led_komut_coz ile bitleri coz, donusunu sonuca yaz */
        geri_donus_degeri_s32 = protokol_led_komut_coz(p_gelen_st,&d_istenen_durum_u32);
        
        if( 0 == geri_donus_degeri_s32 )
        {
            led_istenen_durum_u32 = d_istenen_durum_u32;

            p_cevap_st->boyut_u8  = (uint8_t)LED_BILGI_PAKETI_BOYUTU;
            p_cevap_st->tip_u8    = (uint8_t)PROTOKOL_TIP_LED_DURUM;
            p_cevap_st->kaynak_u8 = (uint8_t)PROTOKOL_KAYNAK_KART;
            sys_put_le32(d_istenen_durum_u32, p_cevap_st->veri_u8);

            geri_donus_degeri_s32 = HABERLESME_CEVAP_HAZIR;
        }
    }

return geri_donus_degeri_s32;
}

K_THREAD_DEFINE(led_kontrol_task, LED_KONTROL_STACK_BOYUTU, led_kontrol_thread, NULL, NULL, NULL, LED_KONTROL_ONCELIK, 0, 0);
