# 03_led_uart: Zephyr RTOS ile UART üzerinden LED kontrolü

STM32F407 Discovery kartında Zephyr RTOS ile iki thread'li bir uygulama. Bilgisayardaki HTML arayüzü UART üzerinden karta komut paketi gönderir, kart LED'i yakar/söndürür ve 100 ms'de bir kendi durumunu arayüze geri bildirir.

Sunumun üç konusu:

1. **Thread'ler**: nasıl oluşturuldu, ne kadar stack ve hangi öncelikle
2. **Devicetree**: LED ve UART donanım bilgisinin C koduna nasıl ulaştığı
3. **Haberleşme**: kesmeli UART okuma ve ikili paket protokolü

![Arayüz](gorseller/arayuz_genel.png)

---

## 1. Donanım

| Parça | Bağlantı |
|---|---|
| Kart | STM32F407G-DISC1 (Zephyr kart adı: `stm32f4_disco`) |
| LED'ler | Kart üstü: yeşil PD12, turuncu PD13, kırmızı PD14, mavi PD15 |
| UART | `usart2`, 115200 baud |
| USB-TTL dönüştürücü | Dönüştürücü RX → PA2 (kart TX), TX → PA3 (kart RX), GND → GND |

Kartın ST-Link USB'si yalnızca yükleme ve debug için kullanılır. ST-Link'in sanal COM portu bu kartta işlemcinin UART'ına bağlı olmadığı için haberleşme ayrı bir USB-TTL dönüştürücüyle yapılır.

---

## 2. Genel yapı

```
  PC (HTML, Web Serial)
        │  ▲
  komut │  │ çevresel durum (100 ms)
        ▼  │
  ┌─────────────── usart2 (PA2/PA3) ───────────────┐
  │ RX kesmesi ──▶ döngüsel tampon (256 bayt)      │
  │                     │                          │
  │               uart_thread                      │
  │   paket yakala (durum makinesi) ──▶ CRC kontrol│
  │   LED komutunu çöz ──▶ flag                    │
  │                          │                     │
  │                    yesil_led_thread ──▶ PD12   │
  └────────────────────────────────────────────────┘
```

Bir LED komutunun izlediği yol:

```
kesme → döngüsel tampon → protokol_bayt_isle → protokol_led_komut_coz → flag → LED thread'i → pin
```

---

## 3. Thread'ler

### Oluşturma

İki thread de `K_THREAD_DEFINE` ile oluşturuldu (`src/main.c`):

```c
K_THREAD_DEFINE(yesil_led_task, YESIL_LED_STACK_BOYUTU, yesil_led_thread, NULL, NULL, NULL, YESIL_LED_ONCELIK, 0, 0);
K_THREAD_DEFINE(uart_task     , UART_TASK_STACK_BOYUTU, uart_thread     , NULL, NULL, NULL, UART_TASK_ONCELIK, 0, 0);
```

| Parametre | Anlamı |
|---|---|
| `yesil_led_task` | Thread'in adı (tırnaksız; debug'da bu adla görünür) |
| `YESIL_LED_STACK_BOYUTU` | Stack boyutu, bayt |
| `yesil_led_thread` | Thread'in çalıştıracağı fonksiyon |
| `NULL, NULL, NULL` | Fonksiyona verilen üç parametre (kullanılmıyor) |
| `YESIL_LED_ONCELIK` | Öncelik (küçük sayı = yüksek öncelik) |
| `0` | Seçenekler (yok) |
| `0` | Başlama gecikmesi, ms (hemen başlar) |

`K_THREAD_DEFINE` thread'i hem tanımlar hem oluşturur: stack derleme zamanında ayrılır, kernel thread'i `main`'den önce çalışmaya hazır hâle getirir. Ayrıca bir "create" çağrısı gerekmez. FreeRTOS'taki `xTaskCreate`'in derleme zamanındaki karşılığı gibi düşünülebilir.

### Stack ve öncelik

| Thread | Stack | Öncelik | Uyuma | Görevi |
|---|---|---|---|---|
| `yesil_led_task` | 1024 bayt | 5 | 50 ms | Flag'e bakıp LED'i yakar/söndürür |
| `uart_task` | 1024 bayt | 5 | 10 ms | Tamponu okur, paket çözer, 100 ms'de bir durum gönderir |
| `main` | (Zephyr varsayılanı) | 0 | 1000 ms | Yalnızca uyur |

- **Neden eşit öncelik?** İki thread de zamanının çoğunu `k_msleep` ile uyuyarak geçirir. Uyuyan thread işlemciyi bırakır, bu yüzden biri diğerini aç bırakmaz.
- **Dikkat:** Eşit öncelikte Zephyr thread'ler arasında zaman paylaştırmaz. Thread'lerden biri uyumadan sonsuz döngüde kalırsa diğeri hiç çalışamaz. Aynı şekilde `main` (öncelik 0) uyumadan dönseydi öncelik 5'teki thread'ler hiç çalışamazdı.
- **Neden 1024 bayt?** Thread'lerin yerel değişkenleri küçük: en büyükleri UART thread'inde 39 baytlık paket tamponu ve 40 baytlık paket struct'ı. 1024 bayt bu iş için bol bir pay bırakır. Gerçek kullanım ölçülmedi; Zephyr'in thread analyzer'ı (`CONFIG_THREAD_ANALYZER`) ile ölçülebilir.

### Thread'ler arası haberleşme: flag

UART thread'i çözdüğü LED komutunu bir değişkene yazar, LED thread'i oradan okur:

```c
static volatile uint32_t led_istenen_durum_u32 = 0U;
```

- `volatile`: Derleyici, LED thread'inde bu değişkeni değiştiren bir satır görmediği için değeri bir kez okuyup hep o kopyayı kullanabilir. `volatile` her seferinde bellekten okumayı zorunlu kılar.
- `uint32_t`: Cortex-M4'te hizalı 32 bitlik okuma/yazma tek komuttur ve yarıda kesilemez. Okuyan thread hiçbir zaman yarım yazılmış bir değer görmez.
- Seçim nedeni: Semafor henüz derste görülmediği için flag + polling seçildi. LED thread'i 50 ms'de bir uyanıp flag'e bakar.

---

## 4. Devicetree

Zephyr'de donanım bilgisi ("hangi pin, hangi adres") devicetree'de, davranış ("ne yapılacak") C kodunda durur. C kodu pin numarasını bilmez, devicetree'den alır. STM32CubeMX'te `.ioc` dosyasının yaptığı işi Zephyr'de devicetree yapar.

Derleme sırasında üç kaynak tek dosyada birleşir: `build/zephyr/zephyr.dts`.

| Katman | Dosya | İçerik |
|---|---|---|
| İşlemci | `dts/arm/st/f4/stm32f4.dtsi` | Çevre birimlerin adresleri, kesmeleri, saatleri; hepsi `disabled` |
| Kart | `boards/st/stm32f4_disco/stm32f4_disco.dts` | Kartta kullanılanları açar (`okay`), pinleri ve LED'leri tanımlar |
| Uygulama | `app.overlay` (bu projede yok) | Projeye özel değişiklikler |

### LED

```dts
aliases {
    led0 = &green_led_4;
};

leds {
    compatible = "gpio-leds";
    green_led_4: led_4 {
        gpios = < &gpiod 0xc 0x0 >;   /* D portu, pin 12, aktif yüksek */
    };
};

gpiod: gpio@40020c00 {
    reg = < 0x40020c00 0x400 >;       /* GPIOD yazmaçlarının adresi */
    clocks = < &rcc 0x30 0x8 >;       /* RCC AHB1ENR (0x30), bit 3 = GPIODEN */
};
```

Zincir: `led0` (takma ad) → `green_led_4` (düğüm) → `gpiod` pin 12 → `0x40020c00`.

- **Takma ad (`aliases`)** bütün kartlarda ortaktır: her kart "birinci LED'im" için `led0` tanımlar. `DT_ALIAS(led0)` yazan kod değiştirilmeden her kartta derlenir.
- **Etiket (`green_led_4`)** karta özeldir.

C tarafında:

```c
#define LED_YESIL_NODE   DT_ALIAS(led0)
static const struct gpio_dt_spec yesil_led = GPIO_DT_SPEC_GET(LED_YESIL_NODE, gpios);

gpio_is_ready_dt(&yesil_led);                              /* port sürücüsü hazır mı */
gpio_pin_configure_dt(&yesil_led, GPIO_OUTPUT_INACTIVE);   /* MX_GPIO_Init karşılığı */
gpio_pin_set_dt(&yesil_led, 1);                            /* HAL_GPIO_WritePin karşılığı */
```

`GPIO_DT_SPEC_GET` derleme zamanında port, pin ve bayrağı tek struct'a koyar. Çalışma zamanında hiçbir şey aranmaz. Devicetree'yi `gen_defines.py` betiği `devicetree_generated.h` dosyasına makro olarak yazar, `DT_ALIAS` gibi makrolar oradan çözülür.

### UART

```dts
chosen {
    zephyr,console = &usart2;
};

usart2: serial@40004400 {
    compatible = "st,stm32-usart", "st,stm32-uart";
    reg = < 0x40004400 0x400 >;                       /* stm32f4.dtsi */
    clocks = < &rcc 0x40 0x20000 >;                   /* RCC APB1ENR (0x40), bit 17 = USART2EN */
    interrupts = < 0x26 0x0 >;                        /* kesme 38 */
    pinctrl-0 = < &usart2_tx_pa2 &usart2_rx_pa3 >;    /* kart dosyası: TX PA2, RX PA3 */
    current-speed = < 0x1c200 >;                      /* 115200 baud */
    status = "okay";                                  /* kart dosyası açıyor */
};
```

- Adres, saat ve kesme işlemcinin dosyasından gelir. Pinler, baud hızı ve `okay` kartın dosyasından gelir.
- **Doğrulama:** Kartın gönderdiği çevresel durum paketinde `APB1ENR = 0x10020000` okundu. Bit 17 (USART2) gerçekten açık; bu, `clocks` satırındaki değerle aynı.
- `usart2` aynı zamanda Zephyr'in konsolu. Açılış yazısı da bu hattan gelir; arayüz paket dışındaki baytları SYNC aramasıyla eler ve konsol bölümünde gösterir.

C tarafında:

```c
#define UART_NODE   DT_NODELABEL(usart2)
static const struct device *const p_uart = DEVICE_DT_GET(UART_NODE);
```

`usart2`'nin takma adı olmadığı için etiketle (`DT_NODELABEL`) alınır.

---

## 5. UART okuma: kesme + döngüsel tampon

`prj.conf` içinde `CONFIG_UART_INTERRUPT_DRIVEN=y`.

- **Kesme (`uart_rx_callback`):** Gelen her baytı 256 baytlık döngüsel tampona yazar. Yazma indeksinin sahibi kesmedir.
- **Thread (`uart_thread`):** 10 ms'de bir uyanıp tamponu boşaltır. Okuma indeksinin sahibi thread'dir.
- **Boş / dolu ayrımı:** `yazma == okuma` ise tampon boştur. `(yazma + 1) % 256 == okuma` ise doludur. Bu ikisini ayırt edebilmek için bir hücre hep boş bırakılır, bu yüzden kapasite 255 bayttır. Tampon doluyken gelen bayt atılır ve `uart_rx_dusen_bayt_sayisi_u32` sayacı artar.
- **Hesap:** 115200 baud ≈ 11,5 bayt/ms, yani 10 ms'de en fazla ~115 bayt gelir. Tampon thread ~22 ms gecikse bile taşmaz.

Her indekse yalnızca bir tarafın yazması sayesinde kilit (mutex) gerekmez.

---

## 6. Paket protokolü

```
| SYNC1 | SYNC2 | BOYUT | TIP | KAYNAK | VERI[BOYUT] | CRC_L | CRC_H |
|  AA   |  55   | 0..32 |     |        |             |               |
```

| Alan | Değerler |
|---|---|
| TIP | `0x01` LED komut (PC → kart), `0x02` LED durum (kart → PC), `0x03` çevresel durum (kart → PC) |
| KAYNAK | `0x01` PC, `0x02` kart |
| CRC | CRC-16/KERMIT (`crc16_ccitt(0x0000, ...)`), BOYUT'tan VERİ sonuna kadar, little-endian |

Örnek, yeşil LED'i yak:

```
SYNC   BOYUT TIP KAYNAK VERI          CRC
AA 55 | 04  | 01 | 01  | 01 00 00 00 | A2 7C
```

VERİ `0x00000001` (bit 0 = yeşil), CRC `0x7CA2`. İkisi de little-endian olduğu için düşük bayt önce gider.

- **Gönderme:** Veriler `sys_put_le32` ile bayt bayt yazılır. `memcpy` ve `*(uint32_t*)` kullanılmaz, çünkü bayt sırası ve hizalama işlemciye bırakılmamalı.
- **Alma (`protokol_bayt_isle`):** Gelen her bayt sekiz durumlu bir durum makinesine verilir (SYNC1 → SYNC2 → BOYUT → TIP → KAYNAK → VERİ → CRC_L → CRC_H).
  - SYNC1 beklenirken gelen diğer baytlar (ör. konsol yazısı) atlanır.
  - BOYUT 32'den büyükse paket reddedilir.
  - İki bayt arasında 50 ms'den uzun boşluk olursa yarım paket atılır.
  - CRC tutmazsa paket reddedilir.
- **Çözme (`protokol_led_komut_coz`):** TIP, KAYNAK ve BOYUT kontrol edilir, VERİ `sys_get_le32` ile `uint32_t`'ye çevrilir ve yalnızca LED bitleri (`0x0F`) geçirilir.

### Çevresel durum paketi (28 bayt VERİ, 100 ms'de bir)

Gönderme zamanı `k_uptime_get()` ile ölçülür: gönderimden sonra bir sonraki hedef `şimdi + 100 ms` olur. Thread 10 ms'de bir uyandığı için her gönderim 0-10 ms gecikebilir. Arayüzde ölçülen aralık bununla uyumlu: ortalama 104 ms, en az 100, en çok 108 ms.

| Alan | İçerik |
|---|---|
| RCC `AHB1ENR`, `AHB2ENR`, `AHB3ENR`, `APB1ENR`, `APB2ENR` | Hangi çevre birimin saati açık (ham yazmaç değerleri) |
| Kart üstü | Bit 0-3: LED pinlerinin gerçek durumu, bit 4: buton |
| Sürücü hazır | `device_is_ready` sonuçları: usart2, gpioa..gpioe |

Saat açık olması sürücünün çalıştığını göstermez. Bu yüzden RCC bitlerinin yanında `device_is_ready` sonuçları da gönderilir.

---

## 7. Arayüz

`arayuz/` klasöründeki HTML dosyası Chrome veya Edge'de açılır (Web Serial API). Kütüphane gerektirmez.

- Kartın çizimi: LED'ler kartın gönderdiği bitlere göre yanar.
- Blok şeması: RCC bitlerine göre çevre birimlerin durumu (kapalı / saat açık / sürücü hazır / hazır değil).
- Son paketin renkli hex dökümü ve alan alan çözümü.

![Paket dökümü](gorseller/paket_dokumu.png)

---

## 8. Dosyalar

| Dosya | İçerik |
|---|---|
| `src/main.c` | Thread'ler, UART kesmesi ve döngüsel tampon, LED kontrolü |
| `src/protokol.c/.h` | Paket oluşturma, yakalama (durum makinesi) ve çözme |
| `src/cevresel.c/.h` | RCC yazmaçlarını, LED pinlerini ve sürücü durumlarını toplar |
| `src/versiyon.h` | Sürüm notları |
| `prj.conf` | Kconfig ayarları (GPIO, UART kesmesi, CRC, `-O0`) |
| `arayuz/` | HTML arayüz |

## 9. Derleme ve yükleme

```
west build -b stm32f4_disco
west flash
```

Zephyr v4.5.0, Zephyr SDK 1.0.1, VS Code + Cortex-Debug.

## 10. Durum

- Çalışan: iki thread, kesmeli UART okuma, çevresel durum paketi, paket yakalama ve CRC kontrolü, arayüzden yeşil LED kontrolü.
- Sırada: diğer üç LED, LED durum cevap paketi, buton (PA0), `app.overlay` ile harici bir LED eklemek.
