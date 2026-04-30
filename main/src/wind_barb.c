#include "../ui/ui.h"
#include "draw/lv_draw_line.h"
#include "lvgl_port.h"

#include <math.h>
#include <stdio.h>

// Geometry
#define STAFF_LENGTH 60   // px  – length of the main staff
#define BARB_SPACING 8    // px  – gap between successive barbs along staff
#define BARB_LONG_LEN 20  // px  – full barb length (⊥ to staff)
#define BARB_SHORT_LEN 10 // px  – half-barb length
#define FLAG_BASE 8       // px  – half-width of flag base (triangle)
#define CALM_R1 30        // px  – outer calm-circle radius
#define CALM_R2 26        // px  – inner calm-circle radius
#define LINE_WIDTH 2      // px  – stroke width

#define BARB_SIDE (1) // -1 = left side (NH standard); +1 = right

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Draw a 2-point line on a widget parent using raw lv_line
static lv_obj_t *make_line(lv_obj_t *parent, lv_coord_t x1, lv_coord_t y1,
                           lv_coord_t x2, lv_coord_t y2, lv_style_t *sty) {
  // Points must be static/persistent – allocate on the heap
  lv_point_t *pts = lv_mem_alloc(2 * sizeof(lv_point_t));
  if (!pts)
    return NULL;
  pts[0].x = x1;
  pts[0].y = y1;
  pts[1].x = x2;
  pts[1].y = y2;

  lv_obj_t *ln = lv_line_create(parent);
  lv_line_set_points(ln, pts, 2);
  lv_obj_add_style(ln, sty, 0);
  return ln;
}

// Draw a triangle (flag)
static void draw_flag(lv_obj_t *parent, float x1, float y1, float x2, float y2,
                      float x3, float y3, lv_style_t *sty) {

  // Convert to LVGL coordinates
  lv_coord_t px1 = (lv_coord_t)x1, py1 = (lv_coord_t)y1;
  lv_coord_t px2 = (lv_coord_t)x2, py2 = (lv_coord_t)y2;
  lv_coord_t px3 = (lv_coord_t)x3, py3 = (lv_coord_t)y3;

  // Outline the triangle
  make_line(parent, px1, py1, px2, py2, sty); // Staff to Peak
  make_line(parent, px2, py2, px3, py3, sty); // Peak back to Staff
  make_line(parent, px3, py3, px1, py1, sty); // Close the base on the staff
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void draw_wind_barb(float speed_kts, int direction_deg) {

  lv_obj_t *parent = ui_Graph;

  // Centre of the widget
  // int x_center = (ui_Container5->coords.x2 - parent->coords.x1) / 2;
  // int y_center = (ui_Container5->coords.y2 - parent->coords.y1) / 2;
  int x_center = 160;
  int y_center = 125;
  printf("Drawing wind barb at center (%d, %d)\n", x_center, y_center);
  printf("Widget coords: x1=%d, y1=%d, x2=%d, y2=%d\n",
         ui_Container5->coords.x1, ui_Container5->coords.y1,
         ui_Container5->coords.x2, ui_Container5->coords.y2);

  // Shared line style
  static lv_style_t s_line_style;
  static bool s_style_init = false;
  if (!s_style_init) {
    s_style_init = true;
    lv_style_init(&s_line_style);
    lv_style_set_line_width(&s_line_style, LINE_WIDTH);
    lv_style_set_line_color(&s_line_style, lv_palette_main(LV_PALETTE_BLUE));
    lv_style_set_line_rounded(&s_line_style, true);
  }

  // CALM  (speed < 1 kt) – two concentric circles, no staff
  if (speed_kts < 1.0f) {
    // Outer circle
    lv_obj_t *c1 = lv_obj_create(parent);
    lv_obj_set_size(c1, CALM_R1 * 2, CALM_R1 * 2);
    lv_obj_set_pos(c1, x_center - CALM_R1, y_center - CALM_R1);
    lv_obj_set_style_radius(c1, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(c1, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(c1, lv_palette_main(LV_PALETTE_BLUE), 0);
    lv_obj_set_style_border_width(c1, LINE_WIDTH, 0);
    lv_obj_clear_flag(c1, LV_OBJ_FLAG_SCROLLABLE);

    // Inner circle
    lv_obj_t *c2 = lv_obj_create(parent);
    lv_obj_set_size(c2, CALM_R2 * 2, CALM_R2 * 2);
    lv_obj_set_pos(c2, x_center - CALM_R2, y_center - CALM_R2);
    lv_obj_set_style_radius(c2, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(c2, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_color(c2, lv_palette_main(LV_PALETTE_BLUE), 0);
    lv_obj_set_style_border_width(c2, LINE_WIDTH, 0);
    lv_obj_clear_flag(c2, LV_OBJ_FLAG_SCROLLABLE);
    return;
  }

  // Round speed to nearest 5 kts, then decompose
  int speed = (int)(roundf(speed_kts / 5.0f) * 5);
  int flags = speed / 50;         // each flag  = 50 kts
  int lbarbs = (speed % 50) / 10; // each long barb = 10 kts
  int sbarbs = (speed % 10) / 5;  // short barb  =  5 kts

  printf("Wind barb: %.1f kts -> %d flags, %d long, %d short\n", speed_kts,
         flags, lbarbs, sbarbs);

  // Staff direction
  float angle_rad = (float)(direction_deg) * (float)M_PI / 180.0f;

  // Unit vector along the staff (from station toward origin)
  float sx = sinf(angle_rad);  // screen X component
  float sy = -cosf(angle_rad); // screen Y component (inverted)

  // Unit vector perpendicular to the staff
  float px = -sy * (float)BARB_SIDE;
  float py = sx * (float)BARB_SIDE;

  // Staff endpoints
  int x_tip = x_center; // station end (circle)
  int y_tip = y_center;
  int x_end = (int)(x_center + sx * STAFF_LENGTH);
  int y_end = (int)(y_center + sy * STAFF_LENGTH);

  // Draw staff
  make_line(parent, x_tip, y_tip, x_end, y_end, &s_line_style);

  // Current position along the staff (starts at far end)
  float cx = (float)x_end;
  float cy = (float)y_end;

  // Walk-back step along the staff (toward station)
  float step_x = -sx * (float)BARB_SPACING;
  float step_y = -sy * (float)BARB_SPACING;

  // Flags (triangles, filled, 50 kts each)
  for (int i = 0; i < flags; i++) {
    // Vertex 1: Current position on the staff
    float v1_x = cx;
    float v1_y = cy;

    // Vertex 2: The "outer" peak of the flag (perpendicular to staff)
    float v2_x = cx + (px * BARB_LONG_LEN * BARB_SIDE);
    float v2_y = cy + (py * BARB_LONG_LEN * BARB_SIDE);

    // Vertex 3: The point where the flag connects back to the staff
    float v3_x = cx + step_x;
    float v3_y = cy + step_y;

    // Draw the triangle
    draw_flag(parent, v1_x, v1_y, v2_x, v2_y, v3_x, v3_y, &s_line_style);

    // Move the cursor to the end of this flag (v3)
    cx = v3_x;
    cy = v3_y;

    // Standard spacing: add a small gap before the next flag/barb
    cx += step_x * 0.5f;
    cy += step_y * 0.5f;
  }

  // Small gap after flags before barbs
  if (flags > 0) {
    cx += step_x * 0.5f;
    cy += step_y * 0.5f;
  }

  // Long barbs (10 kts each)
  for (int i = 0; i < lbarbs; i++) {
    int bx2 = (int)(cx + px * (float)BARB_LONG_LEN);
    int by2 = (int)(cy + py * (float)BARB_LONG_LEN);
    make_line(parent, (lv_coord_t)cx, (lv_coord_t)cy, bx2, by2, &s_line_style);
    cx += step_x;
    cy += step_y;
  }

  // Short barb (5 kts)
  if (sbarbs) {
    // If no long barbs were drawn yet, offset slightly from end
    if (lbarbs == 0 && flags == 0) {
      cx += step_x;
      cy += step_y;
    }
    int bx2 = (int)(cx + px * (float)BARB_SHORT_LEN);
    int by2 = (int)(cy + py * (float)BARB_SHORT_LEN);
    make_line(parent, (lv_coord_t)cx, (lv_coord_t)cy, bx2, by2, &s_line_style);
  }
}
