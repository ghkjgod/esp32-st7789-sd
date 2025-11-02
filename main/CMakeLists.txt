idf_component_register(SRCS "main.c"
                            "sd_manager.c"
                       INCLUDE_DIRS "."
                       REQUIRES driver fatfs esp_timer)
