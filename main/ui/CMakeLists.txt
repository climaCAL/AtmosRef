SET(SOURCES ui_MainScreen.c
    ui_InfoScreen.c
    ui.c
    ui_comp_hook.c
    ui_helpers.c
    ui_img_1470730272.c
    ui_img_weatherimg_png.c
    ui_img_wind_png.c
    ui_img_trend1_png.c
    ui_img_trend2_png.c
    ui_img_trend3_png.c
    ui_img_sky_cover_png.c
    fonts/ui_font_Font1.c)

add_library(ui ${SOURCES})
