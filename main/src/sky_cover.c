#include "sky_cover.h"
#include "../ui/ui.h"
#include "lvgl_port.h"

#include <stdint.h>

// Dimensions du canvas
#define CV_W  45
#define CV_H  45
#define CV_CX (CV_W / 2)
#define CV_CY (CV_H / 2)
#define CV_R  (CV_W / 2 - 2)    // rayon : 2 px de marge par côté

// Buffer statique
static lv_color_t s_buf[LV_CANVAS_BUF_SIZE_TRUE_COLOR(CV_W, CV_H)];

// Couleurs
#define COLOR_GREEN  lv_color_hex(0x008000)
#define COLOR_WHITE  lv_color_hex(0xFFFFFF)
#define COLOR_BG     lv_color_hex(0xF5F3F4)

// Helpers internes — styles

// Disque plein vert
static inline lv_draw_rect_dsc_t make_fill_dsc(void)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.radius       = LV_RADIUS_CIRCLE;
    d.bg_color     = COLOR_GREEN;
    d.bg_opa       = LV_OPA_COVER;
    d.border_width = 0;
    return d;
}

// Anneau vert
static inline lv_draw_rect_dsc_t make_ring_dsc(void)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.radius       = LV_RADIUS_CIRCLE;
    d.bg_opa       = LV_OPA_TRANSP;
    d.border_color = COLOR_GREEN;
    d.border_width = 2;
    d.border_opa   = LV_OPA_COVER;
    return d;
}

// Masque rectangulaire de la couleur du fond
static inline lv_draw_rect_dsc_t make_mask_dsc(void)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.radius       = 0;
    d.bg_color     = COLOR_BG;
    d.bg_opa       = LV_OPA_COVER;
    d.border_width = 0;
    return d;
}

// Ligne verte
static inline lv_draw_line_dsc_t make_line_dsc(void)
{
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.color = COLOR_GREEN;
    d.width = 2;
    d.opa   = LV_OPA_COVER;
    return d;
}

// Helpers internes — raccourcis dessin

static void canvas_line2(lv_obj_t *cv,
                         lv_coord_t x1, lv_coord_t y1,
                         lv_coord_t x2, lv_coord_t y2,
                         const lv_draw_line_dsc_t *dsc)
{
    lv_point_t pts[2] = {{x1, y1}, {x2, y2}};
    lv_canvas_draw_line(cv, pts, 2, dsc);
}

// Conversion lux -> catégorie
static sky_cover_t lux_to_sky_cover(double lux)
{
    if (lux > 80000.0)  return SKY_CLEAR;
    if (lux > 50000.0)  return SKY_FEW;
    if (lux > 20000.0)  return SKY_SCATTERED;
    if (lux > 8000.0)   return SKY_PARTLY;
    if (lux > 2000.0)   return SKY_MOSTLY;
    if (lux > 0.0)      return SKY_OVERCAST;
    return SKY_MISSING;
}

// Dessin des symboles
static void draw_symbol(lv_obj_t *cv, sky_cover_t cover)
{
    lv_draw_rect_dsc_t fill = make_fill_dsc();
    lv_draw_rect_dsc_t ring = make_ring_dsc();
    lv_draw_rect_dsc_t mask = make_mask_dsc();
    lv_draw_line_dsc_t line = make_line_dsc();

    // Coordonnées du carré englobant le cercle
    lv_coord_t ox = CV_CX - CV_R;   // coin haut-gauche X
    lv_coord_t oy = CV_CY - CV_R;   // coin haut-gauche Y
    lv_coord_t od = CV_R * 2;       // diamètre

    // Fond neutre
    lv_canvas_fill_bg(cv, COLOR_BG, LV_OPA_COVER);

    switch (cover) {

        // CLEAR
        case SKY_CLEAR:
            lv_canvas_draw_rect(cv, ox, oy, od, od, &ring);
            break;

        // FEW
        case SKY_FEW:
            lv_canvas_draw_rect(cv, ox, oy, od, od, &ring);
            canvas_line2(cv, CV_CX, CV_CY - CV_R + 3, CV_CX, CV_CY + CV_R - 3, &line);
            break;

        // SCATTERED
        case SKY_SCATTERED:
            lv_canvas_draw_rect(cv, ox, oy, od, od, &fill);
            lv_canvas_draw_rect(cv, ox - 1, oy - 1, CV_R + 1, od + 2, &mask);
            lv_canvas_draw_rect(cv, ox - 1, CV_CY, od + 2, CV_R + 2, &mask);
            lv_canvas_draw_rect(cv, ox, oy, od, od, &ring);
            break;

        // PARTLY
        case SKY_PARTLY:
            lv_canvas_draw_rect(cv, ox, oy, od, od, &fill);
            lv_canvas_draw_rect(cv, ox, oy - 1, CV_R + 2, od + 2, &mask);
            lv_canvas_draw_rect(cv, ox, oy, od, od, &ring);
            break;

        // MOSTLY
        case SKY_MOSTLY:
            lv_canvas_draw_rect(cv, ox, oy, od, od, &fill);
            lv_canvas_draw_rect(cv, ox - 1, oy - 1, CV_R + 1, CV_R + 1, &mask);
            lv_canvas_draw_rect(cv, ox, oy, od, od, &ring);
            break;

        // OVERCAST
        case SKY_OVERCAST:
            lv_canvas_draw_rect(cv, ox, oy, od, od, &fill);
            lv_canvas_draw_rect(cv, ox, oy, od, od, &ring);
            break;

        // OBSCURED
        case SKY_OBSCURED: {
            int off = CV_R - 5;
            lv_canvas_draw_rect(cv, ox, oy, od, od, &ring);
            canvas_line2(cv, CV_CX - off, CV_CY - off, CV_CX + off, CV_CY + off, &line);
            canvas_line2(cv, CV_CX + off, CV_CY - off, CV_CX - off, CV_CY + off, &line);
            break;
        }

        // MISSING
        case SKY_MISSING: {
            int hw = CV_R / 2 - 1;
            int yt = CV_CY - CV_R / 2 + 2;
            int yb = CV_CY + CV_R / 2 - 2;
            lv_canvas_draw_rect(cv, ox, oy, od, od, &ring);
            canvas_line2(cv, CV_CX - hw, yb, CV_CX - hw, yt, &line);
            canvas_line2(cv, CV_CX - hw, yt, CV_CX, CV_CY,  &line);
            canvas_line2(cv, CV_CX, CV_CY,   CV_CX + hw, yt, &line);
            canvas_line2(cv, CV_CX + hw, yt, CV_CX + hw, yb, &line);
            break;
        }

        default:
            break;
    }
}

// API publique

void sky_cover_init(void)
{
    /* ui_SkyCover a été créé par SquareLine comme un lv_arc.
     * On le supprime et on recrée un lv_canvas enfant de ui_Graph
     * avec exactement les mêmes paramètres de layout. 
     */
    lv_obj_del(ui_SkyCover);
    ui_SkyCover = NULL;

    ui_SkyCover = lv_canvas_create(ui_Graph);
    lv_obj_set_size(ui_SkyCover, CV_W, CV_H);
    lv_obj_set_align(ui_SkyCover, LV_ALIGN_CENTER);
    lv_obj_clear_flag(ui_SkyCover, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);

    lv_canvas_set_buffer(ui_SkyCover, s_buf, CV_W, CV_H, LV_IMG_CF_TRUE_COLOR);

    // Dessin initial
    draw_symbol(ui_SkyCover, SKY_MISSING);
}

void sky_cover_draw(sky_cover_t cover)
{
    if (ui_SkyCover == NULL) return;
    draw_symbol(ui_SkyCover, cover);
}

void sky_cover_update_from_lux(double lux)
{
    lvgl_port_lock();
    sky_cover_draw(lux_to_sky_cover(lux));
    lvgl_port_unlock();
}
