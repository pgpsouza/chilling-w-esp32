#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "led_strip.h"

// Tag para o Serial Monitor (ESP_LOG)
static const char *TAG = "SCAN_LED";

void app_main(void)
{
    ESP_LOGI(TAG, "Iniciando varredura de pinos em 3 segundos...");
    vTaskDelay(pdMS_TO_TICKS(3000));

    while (1)
    {
        for (int pin = 0; pin <= 48; pin++)
        {

            // Pula os pinos da porta USB Nativa (D- e D+)
            if (pin == 19 || pin == 20)
            {
                ESP_LOGI(TAG, "Pulando GPIO %d (Reservado para USB)", pin);
                continue;
            }

            // Pula os pinos reservados para a Memória Flash e PSRAM
            if (pin >= 26 && pin <= 32)
            {
                ESP_LOGI(TAG, "Pulando GPIO %d (Reservado para Flash/PSRAM)", pin);
                continue;
            }

            ESP_LOGI(TAG, "Testando GPIO %d", pin);

            // 1. Configura os parâmetros do LED WS2812
            led_strip_config_t strip_config = {
                .strip_gpio_num = pin,
                .max_leds = 1, // Temos apenas 1 LED embutido
                .led_model = LED_MODEL_WS2812,
                .color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB,
                .flags = {
                    .invert_out = false,
                },
            };

            // 2. Configura o driver RMT (responsável por enviar o sinal pro LED)
            led_strip_rmt_config_t rmt_config = {
                .clk_src = RMT_CLK_SRC_DEFAULT,
                .resolution_hz = 10 * 1000 * 1000, // Resolução de 10MHz
                .mem_block_symbols = 0,
                .flags = {
                    .with_dma = false,
                },
            };

            led_strip_handle_t led_strip;
            esp_err_t err = led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip);

            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "Falha ao configurar LED na GPIO %d", pin);
                continue;
            }

            // 3. Liga o LED em Vermelho (R, G, B)
            led_strip_set_pixel(led_strip, 0, 255, 0, 0);
            led_strip_refresh(led_strip);

            // Delay de 800ms
            vTaskDelay(pdMS_TO_TICKS(800));

            // 4. Desliga o LED
            led_strip_clear(led_strip);

            // Delay de 200ms
            vTaskDelay(pdMS_TO_TICKS(200));

            // 5. LIBERA O RECURSO DE HARDWARE (Essencial para não travar o loop)
            led_strip_del(led_strip);
        }

        ESP_LOGI(TAG, "Varredura completa! Reiniciando ciclo em 5 segundos...");
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}