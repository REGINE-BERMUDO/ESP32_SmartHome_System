idf_component_register(
    SRCS
        "main.cpp"
    PRIV_INCLUDE_DIRS "../include"
    REQUIRES
        ch9_common esp_driver_gpio esp_driver_i2c
)
