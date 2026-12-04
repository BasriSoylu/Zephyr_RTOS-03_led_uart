#include <string.h>
#include <errno.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/uart.h>
#include "protokol.h"
#include "cevresel.h"
         
#define LED_TASK_SLEEP_TIME_MS             50U
#define UART_TASK_SLEEP_TIME_MS            10U
#define MAIN_TASK_SLEEP_TIME_MS            1000U
#define CEVRESEL_GONDERME_PERIYODU_MS      100U


#define YESIL_LED_STACK_BOYUTU             1024U          
#define UART_TASK_STACK_BOYUTU             1024U          
#define UART_TAMPON_BOYUTU                 256U

#define YESIL_LED_ONCELIK                  5U             
#define UART_TASK_ONCELIK                  5U             

#define LED_YESIL_NODE                     DT_ALIAS(led0)
#define LED_YESIL_NODE                     DT_ALIAS(led1)
#define UART_NODE                          DT_NODELABEL(usart2)


static const struct gpio_dt_spec yesil_led = GPIO_DT_SPEC_GET(LED_YESIL_NODE, gpios);
static const struct device *const p_uart   = DEVICE_DT_GET(UART_NODE);


static volatile uint8_t  uart_rx_tamponu[UART_TAMPON_BOYUTU] = {0};
static volatile uint32_t uart_rx_tampon_yazma_idx_u32        = 0U;
static volatile uint32_t uart_rx_tampon_okuma_idx_u32        = 0U;
static volatile uint32_t uart_rx_dusen_bayt_sayisi_u32       = 0U;

static volatile uint32_t led_istenen_durum_u32               = 0U;

/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 19.11.2026
=====================================================================
Ad      : yesil_led_thread
Param[1]: Kullanilmiyor (K_THREAD_DEFINE NULL verir)
Param[2]: Kullanilmiyor (K_THREAD_DEFINE NULL verir)
Param[3]: Kullanilmiyor (K_THREAD_DEFINE NULL verir)
Note    : Yesil LED'i led_istenen_durum_u32'nin 0. bitine gore yakar/sondurur.
=====================================================================*/
static void yesil_led_thread(void *parametre_1_vp, void *parametre_2_vp, void *parametre_3_vp)
{
    enum { DONGU_DEVAM = 0, DONGU_BITTI = 1 };

    int                  geri_donus_degeri_s32 = 0;
    uint8_t              d_dongu_durumu_u8     = DONGU_DEVAM;
    PROTOKOL_kart_ustu_t istenen_durum_ut      = {0};

    ARG_UNUSED(parametre_1_vp); ARG_UNUSED(parametre_2_vp); ARG_UNUSED(parametre_3_vp);

    if( gpio_is_ready_dt(&yesil_led) )
    {
        geri_donus_degeri_s32 = gpio_pin_configure_dt(&yesil_led, GPIO_OUTPUT_INACTIVE);

        if( 0 == geri_donus_degeri_s32 )
        {
            while( DONGU_DEVAM == d_dongu_durumu_u8 )
            {
                istenen_durum_ut.tumu_u32 = led_istenen_durum_u32;
                geri_donus_degeri_s32     = gpio_pin_set_dt(&yesil_led, (int)istenen_durum_ut.bits_ut.led_yesil_u1);
                
                if( 0 == geri_donus_degeri_s32 )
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
        geri_donus_degeri_s32 = -ENODEV;
        d_dongu_durumu_u8     = DONGU_BITTI;
    }
}

/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 30.11.2026
=====================================================================
Ad      : uart_veri_gonder
Param[1]: Gonderilecek verinin baslangic adresi
Param[2]: Gonderilecek bayt sayisi
Return  : 0 basari, -EINVAL p_metin_u8 NULL ise
Note    : Veriyi uart_poll_out ile bayt bayt usart2'den gonderir.
=====================================================================*/
static int uart_veri_gonder(const uint8_t *p_metin_u8, uint32_t d_veri_boyutu_u32)
{
    int      geri_donus_degeri_s32    = 0;
    char     gonderilecek_karakter_ch = '\0';

    if( p_metin_u8 != NULL )
    {
        while( d_veri_boyutu_u32 > 0U)
        {
            gonderilecek_karakter_ch = (char)*p_metin_u8;
            uart_poll_out(p_uart, gonderilecek_karakter_ch);
            p_metin_u8++;
            d_veri_boyutu_u32--;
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
Tarih   : 30.11.2026
=====================================================================
Ad      : uart_rx_callback
Param[1]: Kesmeyi ureten UART (p_uart ile ayni)
Param[2]: Kullanilmiyor (kayit sirasinda NULL verilecek)
Note    : RX kesmesinde gelen baytlari dongusel tampona yazar.
=====================================================================*/
static void uart_rx_callback(const struct device *p_cihaz, void *p_kullanici_verisi_v)
{
    uint8_t  okunan_byte_u8        = 0U;
    uint32_t sonraki_yazma_idx_u32 = 0U;

    ARG_UNUSED(p_kullanici_verisi_v);

    uart_irq_update(p_cihaz);

    while( uart_irq_rx_ready(p_cihaz) > 0 )
    {
        uart_fifo_read(p_cihaz, &okunan_byte_u8, 1);

        sonraki_yazma_idx_u32 = ( (uart_rx_tampon_yazma_idx_u32 + 1U) % UART_TAMPON_BOYUTU );

        if( sonraki_yazma_idx_u32 != uart_rx_tampon_okuma_idx_u32)
        {
            uart_rx_tamponu[uart_rx_tampon_yazma_idx_u32] = okunan_byte_u8;

            uart_rx_tampon_yazma_idx_u32 = sonraki_yazma_idx_u32;
        }
        else
        {
              uart_rx_dusen_bayt_sayisi_u32++; 
        }
    }
}


/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 02.12.2026
=====================================================================
Ad      : uart_cevresel_durum_gonder
Return  : 0 basari, negatif deger zincirdeki ilk hatanin kodu
Note    : Cevresel durumu toplar, pakete cevirir ve usart2'den gonderir.
=====================================================================*/
static int uart_cevresel_durum_gonder(void)
{
    int                       geri_donus_degeri_s32                          = 0;
    uint32_t                  d_paket_uzunlugu_u32                           = 0U;
    PROTOKOL_cevresel_durum_t cevresel_durum                                 = {0};
    PROTOKOL_paket_t          giden_paket                                    = {0};
    uint8_t                   gonderme_tamponu_u8[PROTOKOL_PAKET_MAKS_BOYUT] = {0};

    geri_donus_degeri_s32 = cevresel_durum_topla(&cevresel_durum);

    if( 0 == geri_donus_degeri_s32 )
    {
        geri_donus_degeri_s32 = protokol_cevresel_durum_paketi_hazirla(&cevresel_durum, &giden_paket);
    }

    if( 0 == geri_donus_degeri_s32 )
    {
        geri_donus_degeri_s32 = protokol_paket_olustur(&giden_paket, gonderme_tamponu_u8, sizeof(gonderme_tamponu_u8), &d_paket_uzunlugu_u32);
    }

    if( 0 == geri_donus_degeri_s32 )
    {
        geri_donus_degeri_s32 = uart_veri_gonder(gonderme_tamponu_u8, d_paket_uzunlugu_u32);
    }

return geri_donus_degeri_s32;
}


/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 30.11.2026
=====================================================================
Ad      : uart_thread
Param[1]: Kullanilmiyor (K_THREAD_DEFINE NULL verir)
Param[2]: Kullanilmiyor (K_THREAD_DEFINE NULL verir)
Param[3]: Kullanilmiyor (K_THREAD_DEFINE NULL verir)
Note    : RX tamponunu bosaltir, CEVRESEL_GONDERME_PERIYODU_MS'de bir cevresel durum gonderir.
=====================================================================*/
static void uart_thread(void *parametre_1_vp, void *parametre_2_vp, void *parametre_3_vp)
{
    enum { DONGU_DEVAM = 0, DONGU_BITTI = 1 };

    uint8_t          d_dongu_durumu_u8                   = DONGU_DEVAM;
    int32_t          uart_callback_geri_donus_degeri_s32 = 0;
    uint8_t          okunan_bayt_u8                      = 0U;
    int64_t          d_simdi_ms_s64                      = 0;
    int64_t          d_sonraki_gonderme_ms_s64           = 0;
    int              d_bayt_isle_sonucu_s32              = 0;
    uint32_t         d_gelen_paket_sayisi_u32            = 0U;
    uint32_t         d_hatali_paket_sayisi_u32           = 0U;
    PROTOKOL_paket_t gelen_paket                         = {0};
    uint32_t         d_istenen_durum_u32                 = 0U;

    ARG_UNUSED(parametre_1_vp); ARG_UNUSED(parametre_2_vp); ARG_UNUSED(parametre_3_vp);

    if( device_is_ready(p_uart) )
    {
        uart_callback_geri_donus_degeri_s32 = uart_irq_callback_user_data_set(p_uart, uart_rx_callback, NULL);

        if(0 == uart_callback_geri_donus_degeri_s32)
        {
            uart_irq_rx_enable(p_uart);

            d_sonraki_gonderme_ms_s64 = k_uptime_get();

            while( DONGU_DEVAM == d_dongu_durumu_u8 )
            {
                d_simdi_ms_s64 = k_uptime_get();

                while( uart_rx_tampon_okuma_idx_u32 != uart_rx_tampon_yazma_idx_u32 )
                {
                    okunan_bayt_u8 = uart_rx_tamponu[uart_rx_tampon_okuma_idx_u32];
                    uart_rx_tampon_okuma_idx_u32 = ( (uart_rx_tampon_okuma_idx_u32 + 1U) % UART_TAMPON_BOYUTU );

                    d_bayt_isle_sonucu_s32 = protokol_bayt_isle(okunan_bayt_u8, d_simdi_ms_s64, &gelen_paket);

                    if( PROTOKOL_BAYT_ISLE_PAKET_HAZIR == d_bayt_isle_sonucu_s32 )
                    {
                        if( 0 == protokol_led_komut_coz(&gelen_paket, &d_istenen_durum_u32) )
                        {
                            led_istenen_durum_u32 = d_istenen_durum_u32;
                        }

                        d_gelen_paket_sayisi_u32++;
                    }
                    else if( d_bayt_isle_sonucu_s32 < 0 )
                    {
                        d_hatali_paket_sayisi_u32++;
                    }
                    else
                    {
                        /* PROTOKOL_BAYT_ISLE_DEVAM: paket henuz tamamlanmadi */
                    }
                }

                if( d_simdi_ms_s64 >= d_sonraki_gonderme_ms_s64 )
                {
                    (void)uart_cevresel_durum_gonder();
                    d_sonraki_gonderme_ms_s64 = d_simdi_ms_s64 + (int64_t)CEVRESEL_GONDERME_PERIYODU_MS;
                }

                k_msleep(UART_TASK_SLEEP_TIME_MS);
            }
        }
        else
        {
            d_dongu_durumu_u8     = DONGU_BITTI;
        }
    }
    else
    {
        d_dongu_durumu_u8                   = DONGU_BITTI;
        uart_callback_geri_donus_degeri_s32 = -ENODEV;
    }

}


K_THREAD_DEFINE(yesil_led_task, YESIL_LED_STACK_BOYUTU, yesil_led_thread, NULL, NULL, NULL, YESIL_LED_ONCELIK, 0, 0);
K_THREAD_DEFINE(uart_task     , UART_TASK_STACK_BOYUTU, uart_thread     , NULL, NULL, NULL, UART_TASK_ONCELIK, 0, 0);


/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 19.11.2026
=====================================================================
Ad      : main
Return  : 0 basari, negatif deger hata kodu
Note    : Isler thread'lerde yapilir; main sadece uyur.
=====================================================================*/
int main(void)
{
    int geri_donus_degeri_et = 0;

    while(true)
    {
        k_msleep(MAIN_TASK_SLEEP_TIME_MS);
    }

    return geri_donus_degeri_et;
}
