#ifndef DHT_H_
#define DHT_H_

#include "driver/gpio.h"
#include "esp_err.h"

typedef enum {
    DHT_TYPE_DHT11 = 0,
    DHT_TYPE_DHT22,
    DHT_TYPE_AM2301
} dht_sensor_type_t;

esp_err_t dht_read_float_data(dht_sensor_type_t sensor_type, gpio_num_t pin,
                               float *humidity, float *temperature);

#endif