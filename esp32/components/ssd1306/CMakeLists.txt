idf_component_register(
    SRCS "ssd1306.c"
    INCLUDE_DIRS "."
    REQUIRES driver i2c esp_idf_lib_helpers
)
