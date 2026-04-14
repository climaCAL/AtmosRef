file(GLOB UI_SRCS "ui/*.c")

idf_component_register(
    SRCS
        "main.c"
        "neopixel.c"
        "display.c"
        "touch.c"
        "lux.c"
        "lvgl_port.c"
        ${UI_SRCS}
    INCLUDE_DIRS "."
)
