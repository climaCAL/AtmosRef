#include "../ui/ui.h"
#include "lvgl_port.h"

#include <math.h>
#include <stdio.h>

// Geometry
#define STAFF_LENGTH 60   // px  – length of the main staff
#define BARB_SPACING 8    // px  – gap between successive barbs along staff
#define BARB_LONG_LEN 20  // px  – full barb length (⊥ to staff)
#define BARB_SHORT_LEN 10 // px  – half-barb length
#define FLAG_BASE 8       // px  – half-width of flag base (triangle)
#define CALM_R1 10        // px  – outer calm-circle radius
#define CALM_R2 6         // px  – inner calm-circle radius
#define LINE_WIDTH 2      // px  – stroke width

#define BARB_SIDE (+1) // -1 = left side (NH standard); +1 = right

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

// Draw a filled triangle (flag)
static void draw_flag(lv_obj_t *parent, float tip_x, float tip_y, float base_x,
                      float base_y,               // midpoint of flag base
                      float perp_x, float perp_y, // unit perp vector
                      int base_half, lv_style_t *sty) {
  // Triangle vertices:  tip, base+, base-
  lv_coord_t bpx = (lv_coord_t)(base_x + perp_x * base_half);
  lv_coord_t bpy = (lv_coord_t)(base_y + perp_y * base_half);
  lv_coord_t bmx = (lv_coord_t)(base_x - perp_x * base_half);
  lv_coord_t bmy = (lv_coord_t)(base_y - perp_y * base_half);
  lv_coord_t tx = (lv_coord_t)tip_x;
  lv_coord_t ty = (lv_coord_t)tip_y;

  make_line(parent, tx, ty, bpx, bpy, sty);
  make_line(parent, tx, ty, bmx, bmy, sty);
  make_line(parent, bpx, bpy, bmx, bmy, sty);
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void draw_wind_barb(float speed_kts, int direction_deg) {

  lv_obj_t *parent = ui_Graph;

  // Centre of the widget
  //   int x_center = (parent->coords.x1 + parent->coords.x2) / 2;
  //   int y_center = (parent->coords.y1 + parent->coords.y2) / 2;
  int x_center = 160;
  int y_center = 103;
  printf("Drawing wind barb at center (%d, %d)\n", x_center, y_center);
  printf("Widget coords: x1=%d, y1=%d, x2=%d, y2=%d\n", parent->coords.x1,
         parent->coords.y1, parent->coords.x2, parent->coords.y2);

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
    // Base of flag is at current position; tip is one BARB_SPACING back
    float base_cx = cx;
    float base_cy = cy;
    float tip_fx = cx + step_x; // one spacing toward station = tip
    float tip_fy = cy + step_y;

    draw_flag(parent, tip_fx, tip_fy, // triangle tip
              base_cx, base_cy,       // base midpoint on staff
              px, py,                 // perpendicular direction
              FLAG_BASE, &s_line_style);

    cx += step_x;
    cy += step_y;
    // Flags are drawn back-to-back; add an extra half-step gap after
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
