idf_component_register(
    SRCS "dht11.c"
    INCLUDE_DIRS "."
    REQUIRES driver freertos esp_timer
)
