#include "dht.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "rom/ets_sys.h"

static int _waitOrTimeout(gpio_num_t pin, int level, int timeout)
{
    int micros_ticks = 0;
    while(gpio_get_level(pin) == level) { 
        if(micros_ticks++ > timeout) 
            return -1;
        ets_delay_us(1);
    }
    return micros_ticks;
}

esp_err_t dht_read_float_data(dht_sensor_type_t sensor_type, gpio_num_t pin,
                               float *humidity, float *temperature)
{
    uint8_t data[5] = {0, 0, 0, 0, 0};

    // Enviar señal de inicio
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_set_level(pin, 0);
    vTaskDelay(20 / portTICK_PERIOD_MS);
    gpio_set_level(pin, 1);
    ets_delay_us(40);
    gpio_set_direction(pin, GPIO_MODE_INPUT);

    // Esperar respuesta del sensor
    if(_waitOrTimeout(pin, 0, 80) < 0) return ESP_ERR_TIMEOUT;
    if(_waitOrTimeout(pin, 1, 80) < 0) return ESP_ERR_TIMEOUT;

    // Leer 40 bits de datos
    for(int i = 0; i < 40; i++) {
        if(_waitOrTimeout(pin, 0, 50) < 0) return ESP_ERR_TIMEOUT;
        
        int high_time = _waitOrTimeout(pin, 1, 70);
        if(high_time < 0) return ESP_ERR_TIMEOUT;

        if(high_time > 28) {
            data[i / 8] |= (1 << (7 - (i % 8)));
        }
    }

    // Verificar checksum
    if(data[4] != ((data[0] + data[1] + data[2] + data[3]) & 0xFF)) {
        return ESP_ERR_INVALID_CRC;
    }

    // Convertir datos según el tipo de sensor
    if(sensor_type == DHT_TYPE_DHT22) {
        *humidity = ((data[0] << 8) | data[1]) * 0.1;
        *temperature = (((data[2] & 0x7F) << 8) | data[3]) * 0.1;
        if(data[2] & 0x80) *temperature *= -1;
    } else { // DHT11
        *humidity = data[0];
        *temperature = data[2];
    }

    return ESP_OK;
}
