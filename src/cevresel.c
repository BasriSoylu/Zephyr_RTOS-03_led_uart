#include "cevresel.h"
#include <errno.h>
#include <soc.h>                     /* CMSIS: RCC->AHB1ENR ... */
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>

#define CEVRESEL_USART2_NODE               DT_NODELABEL(usart2)
#define CEVRESEL_GPIOA_NODE                DT_NODELABEL(gpioa)
#define CEVRESEL_GPIOB_NODE                DT_NODELABEL(gpiob)
#define CEVRESEL_GPIOC_NODE                DT_NODELABEL(gpioc)
#define CEVRESEL_GPIOD_NODE                DT_NODELABEL(gpiod)
#define CEVRESEL_GPIOE_NODE                DT_NODELABEL(gpioe)

#define CEVRESEL_LED_YESIL_NODE            DT_ALIAS(led0)
#define CEVRESEL_LED_TURUNCU_NODE          DT_ALIAS(led1)
#define CEVRESEL_LED_KIRMIZI_NODE          DT_ALIAS(led2)
#define CEVRESEL_LED_MAVI_NODE             DT_ALIAS(led3)

/* Her dts dugumu icin Zephyr'in tek device nesnesi; burada sadece adresi alinir */
static const struct device *const p_usart2_cihaz = DEVICE_DT_GET(CEVRESEL_USART2_NODE);
static const struct device *const p_gpioa_cihaz  = DEVICE_DT_GET(CEVRESEL_GPIOA_NODE);
static const struct device *const p_gpiob_cihaz  = DEVICE_DT_GET(CEVRESEL_GPIOB_NODE);
static const struct device *const p_gpioc_cihaz  = DEVICE_DT_GET(CEVRESEL_GPIOC_NODE);
static const struct device *const p_gpiod_cihaz  = DEVICE_DT_GET(CEVRESEL_GPIOD_NODE);
static const struct device *const p_gpioe_cihaz  = DEVICE_DT_GET(CEVRESEL_GPIOE_NODE);

static const struct gpio_dt_spec led_yesil   = GPIO_DT_SPEC_GET(CEVRESEL_LED_YESIL_NODE,   gpios);
static const struct gpio_dt_spec led_turuncu = GPIO_DT_SPEC_GET(CEVRESEL_LED_TURUNCU_NODE, gpios);
static const struct gpio_dt_spec led_kirmizi = GPIO_DT_SPEC_GET(CEVRESEL_LED_KIRMIZI_NODE, gpios);
static const struct gpio_dt_spec led_mavi    = GPIO_DT_SPEC_GET(CEVRESEL_LED_MAVI_NODE,    gpios);


/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 02.12.2026
=====================================================================
Ad      : cevresel_led_oku
Param[1]: Okunacak LED pini
Return  : 1 LED yaniyor, 0 sonuk ya da okunamadi
Note    : Pinin gercek durumunu (IDR) okur; hata durumunda 0 doner.
=====================================================================*/
static uint32_t cevresel_led_oku(const struct gpio_dt_spec *p_led)
{
    uint32_t geri_donus_degeri_u32 = 0U;
    int      d_pin_durumu_s32      = 0;

    if( (p_led != NULL) && (gpio_is_ready_dt(p_led)) )
    {
        d_pin_durumu_s32 = gpio_pin_get_dt(p_led);

        if( d_pin_durumu_s32 > 0 )
        {
            geri_donus_degeri_u32 = 1U;
        }
        else
        {
            geri_donus_degeri_u32 = 0U;
        }
    }
    else
    {
        geri_donus_degeri_u32 = 0U;
    }

return geri_donus_degeri_u32;
}

/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 02.12.2026
=====================================================================
Ad      : cevresel_surucu_hazir_mi
Param[1]: Kontrol edilecek cihaz
Return  : 1 surucu hazir, 0 hazir degil
Note    : device_is_ready sonucunu bit alanina yazilabilir 0/1'e cevirir.
=====================================================================*/
static uint32_t cevresel_surucu_hazir_mi(const struct device *p_cihaz)
{
    uint32_t geri_donus_degeri_u32 = 0U;

    if( device_is_ready(p_cihaz) )
    {
        geri_donus_degeri_u32 = 1U;
    }
    else
    {
        geri_donus_degeri_u32 = 0U;
    }

return geri_donus_degeri_u32;
}

/*===================================================================
Yazan   : Hasan Basri Soylu
Tarih   : 02.12.2026
=====================================================================
Ad      : cevresel_durum_topla
Param[1]: Doldurulacak cevresel durum
Return  : 0 basari, -EINVAL p_durum NULL ise
Note    : RCC saat yazmaclarini, LED pinlerini ve surucu hazir durumlarini toplar.
=====================================================================*/
int cevresel_durum_topla(PROTOKOL_cevresel_durum_t *p_durum)
{
    int geri_donus_degeri_s32 = 0;

    if( p_durum != NULL )
    {
        /* RCC saat acma yazmaclari: bit 1 = o birimin saati acik */
        p_durum->rcc_ahb1enr_u32 = RCC->AHB1ENR;
        p_durum->rcc_ahb2enr_u32 = RCC->AHB2ENR;
        p_durum->rcc_ahb3enr_u32 = RCC->AHB3ENR;
        p_durum->rcc_apb1enr_u32 = RCC->APB1ENR;
        p_durum->rcc_apb2enr_u32 = RCC->APB2ENR;

        /* Kart ustu: LED pinlerinin gercek durumu; buton henuz okunmuyor (0) */
        p_durum->kart_ustu_birimler_ut.tumu_u32               = 0U;
        p_durum->kart_ustu_birimler_ut.bits_ut.led_yesil_u1   = cevresel_led_oku(&led_yesil);
        p_durum->kart_ustu_birimler_ut.bits_ut.led_turuncu_u1 = cevresel_led_oku(&led_turuncu);
        p_durum->kart_ustu_birimler_ut.bits_ut.led_kirmizi_u1 = cevresel_led_oku(&led_kirmizi);
        p_durum->kart_ustu_birimler_ut.bits_ut.led_mavi_u1    = cevresel_led_oku(&led_mavi);

        /* Surucu hazir: device_is_ready sonuclari */
        p_durum->surucu_hazir_durumlari_ut.tumu_u32          = 0U;
        p_durum->surucu_hazir_durumlari_ut.bits_ut.usart2_u1 = cevresel_surucu_hazir_mi(p_usart2_cihaz);
        p_durum->surucu_hazir_durumlari_ut.bits_ut.gpio_a_u1 = cevresel_surucu_hazir_mi(p_gpioa_cihaz);
        p_durum->surucu_hazir_durumlari_ut.bits_ut.gpio_b_u1 = cevresel_surucu_hazir_mi(p_gpiob_cihaz);
        p_durum->surucu_hazir_durumlari_ut.bits_ut.gpio_c_u1 = cevresel_surucu_hazir_mi(p_gpioc_cihaz);
        p_durum->surucu_hazir_durumlari_ut.bits_ut.gpio_d_u1 = cevresel_surucu_hazir_mi(p_gpiod_cihaz);
        p_durum->surucu_hazir_durumlari_ut.bits_ut.gpio_e_u1 = cevresel_surucu_hazir_mi(p_gpioe_cihaz);
    }
    else
    {
        geri_donus_degeri_s32 = -EINVAL;
    }

return geri_donus_degeri_s32;
}
