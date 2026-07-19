idf_component_register(SRCS "main.c"
                            "mini_font.c"
                            "wifi_radar.c"
                       INCLUDE_DIRS "."
                       REQUIRES esp_driver_gpio esp_driver_spi esp_event
                                esp_netif esp_wifi nvs_flash)
