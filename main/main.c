#include <stdio.h>
#include <string.h>
#include <time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_http_client.h"
#include "esp_tls.h"
#include "esp_sntp.h"
#include "dht.h"

// Configuración WiFi
#define WIFI_SSID "MEGACABLE-2.4G-F7AB"
#define WIFI_PASS "Alleye$onme"

// Configuración Servidor (HTTP temporal para pruebas)
#define SERVER_URL "http://proyecto-backend-o6fb.onrender.com/api/telemetry/add"

// Configuración DHT22
#define DHT_GPIO 4
#define DHT_TYPE DHT_TYPE_DHT22

// Configuración de tiempo
#define SEND_INTERVAL_MS (1 * 1 * 1000) // 1 segundo

static const char *TAG = "ESP32_TELEMETRY";
static bool wifi_connected = false;

// Estructura para datos de telemetría
typedef struct {
    float temperature;
    float humidity;
    char timestamp[64];
} telemetry_data_t;

// Handler para eventos HTTP
esp_err_t http_event_handler(esp_http_client_event_t *evt) {
    switch(evt->event_id) {
        case HTTP_EVENT_ON_DATA:
            ESP_LOGI(TAG, "Respuesta: %.*s", evt->data_len, (char*)evt->data);
            break;
        default:
            break;
    }
    return ESP_OK;
}

// Obtener timestamp en formato ISO 8601
void get_timestamp(char *buffer, size_t size) {
    time_t now;
    struct tm timeinfo;
    
    time(&now);
    localtime_r(&now, &timeinfo);
    
    strftime(buffer, size, "%Y-%m-%dT%H:%M:%S.000Z", &timeinfo);
}

// Inicializar SNTP para sincronización de tiempo
void initialize_sntp(void) {
    ESP_LOGI(TAG, "Inicializando SNTP");
    esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
    esp_sntp_setservername(0, "pool.ntp.org");
    esp_sntp_init();
    
    // Esperar sincronización
    time_t now = 0;
    struct tm timeinfo = { 0 };
    int retry = 0;
    const int retry_count = 10;
    
    while (sntp_get_sync_status() == SNTP_SYNC_STATUS_RESET && ++retry < retry_count) {
        ESP_LOGI(TAG, "Esperando sincronización de tiempo... (%d/%d)", retry, retry_count);
        vTaskDelay(2000 / portTICK_PERIOD_MS);
    }
    
    time(&now);
    localtime_r(&now, &timeinfo);
    
    // Configurar timezone (CST6 = Central Standard Time UTC-6)
    setenv("TZ", "CST6", 1);
    tzset();
}

// Leer datos del sensor DHT22
esp_err_t read_dht22(telemetry_data_t *data) {
    esp_err_t ret = dht_read_float_data(DHT_TYPE, DHT_GPIO, 
                                        &data->humidity, 
                                        &data->temperature);
    
    if (ret == ESP_OK) {
        get_timestamp(data->timestamp, sizeof(data->timestamp));
        ESP_LOGI(TAG, "Temperatura: %.1f°C, Humedad: %.1f%%", 
                 data->temperature, data->humidity);
        return ESP_OK;
    } else {
        ESP_LOGE(TAG, "Error leyendo DHT22: %s", esp_err_to_name(ret));
        return ret;
    }
}

// Enviar datos al servidor
esp_err_t send_telemetry(telemetry_data_t *data) {
    char post_data[512];
    
    // Crear JSON payload
    snprintf(post_data, sizeof(post_data),
             "{\"temperature\":%.2f,\"humidity\":%.2f,\"timestamp\":\"%s\",\"device_id\":\"ESP32_DHT22\"}",
             data->temperature, data->humidity, data->timestamp);
    
    ESP_LOGI(TAG, "Enviando: %s", post_data);
    
    // Configurar cliente HTTP (sin SSL por ahora)
    esp_http_client_config_t config = {
        .url = SERVER_URL,
        .method = HTTP_METHOD_POST,
        .event_handler = http_event_handler,
        .timeout_ms = 10000,
    };
    
    esp_http_client_handle_t client = esp_http_client_init(&config);
    
    // Configurar headers
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_post_field(client, post_data, strlen(post_data));
    
    // Realizar petición
    esp_err_t err = esp_http_client_perform(client);
    
    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "HTTP POST Status = %d", status);
        
        if (status >= 200 && status < 300) {
            ESP_LOGI(TAG, "✓ Datos enviados exitosamente");
        } else {
            ESP_LOGW(TAG, "Servidor respondió con código: %d", status);
        }
    } else {
        ESP_LOGE(TAG, "HTTP POST falló: %s", esp_err_to_name(err));
    }
    
    esp_http_client_cleanup(client);
    return err;
}

// Handler de eventos WiFi
static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                                int32_t event_id, void* event_data) {
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI(TAG, "WiFi desconectado, reconectando...");
        wifi_connected = false;
        esp_wifi_connect();
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "✓ IP obtenida: " IPSTR, IP2STR(&event->ip_info.ip));
        wifi_connected = true;
    }
}

// Inicializar WiFi
void wifi_init(void) {
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    
    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        &instance_got_ip));
    
    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
        },
    };
    
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
    
    ESP_LOGI(TAG, "WiFi inicializado. Conectando a %s...", WIFI_SSID);
}

// Tarea principal de telemetría
void telemetry_task(void *pvParameters) {
    telemetry_data_t data;
    
    // Esperar conexión WiFi
    while (!wifi_connected) {
        ESP_LOGI(TAG, "Esperando conexión WiFi...");
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
    
    // Inicializar SNTP
    initialize_sntp();
    
    ESP_LOGI(TAG, "=== Sistema iniciado: enviando datos cada 3 minutos ===");
    
    while (1) {
        if (wifi_connected) {
            // Leer sensor
            if (read_dht22(&data) == ESP_OK) {
                // Enviar datos
                if (send_telemetry(&data) == ESP_OK) {
                    ESP_LOGI(TAG, "✓ Ciclo completado exitosamente");
                } else {
                    ESP_LOGE(TAG, "✗ Error en envío de datos");
                }
            } else {
                ESP_LOGE(TAG, "✗ Error leyendo sensor");
            }
        } else {
            ESP_LOGW(TAG, "⚠ Sin conexión WiFi, saltando envío");
        }
        
        ESP_LOGI(TAG, "Próximo envío en 3 minutos...\n");
        
        // Esperar 3 minutos
        vTaskDelay(SEND_INTERVAL_MS / portTICK_PERIOD_MS);
    }
}

void app_main(void) {
    ESP_LOGI(TAG, "\n");
    ESP_LOGI(TAG, "╔════════════════════════════════════╗");
    ESP_LOGI(TAG, "║  ESP32 Telemetry System v1.0       ║");
    ESP_LOGI(TAG, "║  DHT22 → HTTPS → Backend           ║");
    ESP_LOGI(TAG, "╚════════════════════════════════════╝");
    ESP_LOGI(TAG, "\n");
    
    // Inicializar NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    // Inicializar WiFi
    wifi_init();
    
    // Crear tarea de telemetría
    xTaskCreate(telemetry_task, "telemetry_task", 8192, NULL, 5, NULL);
}