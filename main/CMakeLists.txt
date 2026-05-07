file(GLOB UI_SRCS "ui/*.c")

idf_component_register(
    SRCS
        "main.c"
        "src/display.c"
        "src/touch.c"
        "src/neopixel.c"
        "src/lvgl_port.c"
        "src/modbus_master.c"
        "src/mb_sensors.c"
        "src/sky_cover.c"
        "src/dht11.c"
        "src/wind_barb.c"
        ${UI_SRCS}
    INCLUDE_DIRS
        "include"
        "ui"
)