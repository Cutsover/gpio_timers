idf_component_register(SRCS "main.c"
                            "app_state.c"
                            "board.c"
                            "dht22.c"
                            "bh1750.c"
                    INCLUDE_DIRS "."
                    REQUIRES esp_driver_gpio esp_driver_i2c esp_timer esp_rom)
