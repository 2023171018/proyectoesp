idf_component_register(
    SRCS "main.c" "dht.c"
    INCLUDE_DIRS "."
    REQUIRES esp_wifi esp_http_client nvs_flash driver esp_timer esp_netif esp_event lwip esp-tls
)