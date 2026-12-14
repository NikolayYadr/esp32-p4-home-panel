#pragma once
// Split-flap animation for the flip-clock tiles.
//
// Phase 1 (450 ms): the old top half (flap) is hinged at the seam and scales
//                   down to zero, revealing the new top half behind it.
// Phase 2 (300 ms): a bottom flap with the new bottom half rises from the
//                   bottom edge of the tile up to the seam, covering the old
//                   bottom half. When it lands, the static bottom half is
//                   swapped and the flap is hidden.

#include <lvgl.h>

namespace flipclock {

struct Ctx {
  lv_obj_t *top{nullptr};
  lv_obj_t *bottom{nullptr};
  lv_obj_t *flap{nullptr};
  lv_obj_t *flap_bottom{nullptr};
  char digit{'0'};
};

inline Ctx *store() {
  static Ctx ctx[4];
  return ctx;
}

inline Ctx *ctx_for(lv_obj_t *top) {
  Ctx *c = store();
  for (int i = 0; i < 4; i++) {
    if (c[i].top == top)
      return &c[i];
  }
  for (int i = 0; i < 4; i++) {
    if (c[i].top == nullptr) {
      c[i].top = top;
      return &c[i];
    }
  }
  return &c[0];
}

inline void set_scale(void *var, int32_t value) {
  lv_obj_set_style_transform_scale_y(static_cast<lv_obj_t *>(var), value, 0);
}

// ---- phase 2: bottom flap rises from the bottom edge ----

inline void bottom_done(lv_anim_t *a) {
  auto *ctx = static_cast<Ctx *>(a->user_data);
  char b[2] = {ctx->digit, 0};
  lv_label_set_text(ctx->bottom, b);
  lv_obj_set_style_opa(ctx->flap_bottom, LV_OPA_TRANSP, 0);
  lv_obj_set_style_transform_scale_y(ctx->flap_bottom, 256, 0);
}

inline void bottom_rise(Ctx *ctx) {
  lv_obj_set_style_transform_pivot_x(ctx->flap_bottom, lv_obj_get_width(ctx->flap_bottom) / 2, 0);
  lv_obj_set_style_transform_pivot_y(ctx->flap_bottom, lv_obj_get_height(ctx->flap_bottom), 0);
  lv_obj_set_style_transform_scale_y(ctx->flap_bottom, 0, 0);
  lv_obj_set_style_opa(ctx->flap_bottom, LV_OPA_COVER, 0);

  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, ctx->flap_bottom);
  lv_anim_set_exec_cb(&a, set_scale);
  lv_anim_set_values(&a, 0, 256);
  lv_anim_set_duration(&a, 300);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_set_user_data(&a, ctx);
  lv_anim_set_completed_cb(&a, bottom_done);
  lv_anim_start(&a);
}

// ---- phase 1: the top flap falls ----

inline void collapse_done(lv_anim_t *a) {
  auto *ctx = static_cast<Ctx *>(a->user_data);
  lv_obj_set_style_opa(ctx->flap, LV_OPA_TRANSP, 0);
  lv_obj_set_style_transform_scale_y(ctx->flap, 256, 0);
  bottom_rise(ctx);
}

inline void flip_to(lv_obj_t *top, lv_obj_t *bottom, lv_obj_t *flap, lv_obj_t *flap_label,
                    lv_obj_t *flap_bottom, lv_obj_t *flap_bottom_label, char digit) {
  const char *cur = lv_label_get_text(top);
  if (cur != nullptr && cur[0] == digit && cur[1] == 0)
    return;  // digit did not change

  Ctx *ctx = ctx_for(top);
  ctx->bottom = bottom;
  ctx->flap = flap;
  ctx->flap_bottom = flap_bottom;
  ctx->digit = digit;

  char old = (cur != nullptr) ? cur[0] : '0';
  char nb[2] = {digit, 0};
  char ob[2] = {old, 0};
  lv_label_set_text(top, nb);                 // new top half sits behind the top flap
  lv_label_set_text(flap_label, ob);          // top flap carries the old top half
  lv_label_set_text(flap_bottom_label, nb);   // bottom flap carries the new bottom half

  // Hide the bottom flap until phase 2.
  lv_obj_set_style_opa(flap_bottom, LV_OPA_TRANSP, 0);
  lv_obj_set_style_transform_scale_y(flap_bottom, 256, 0);
  lv_obj_set_style_opa(bottom, LV_OPA_COVER, 0);

  // Hinge the top flap at the bottom edge = the seam in the middle.
  lv_obj_set_style_transform_pivot_x(flap, lv_obj_get_width(flap) / 2, 0);
  lv_obj_set_style_transform_pivot_y(flap, lv_obj_get_height(flap), 0);
  lv_obj_set_style_transform_scale_y(flap, 256, 0);
  lv_obj_set_style_opa(flap, LV_OPA_COVER, 0);

  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, flap);
  lv_anim_set_exec_cb(&a, set_scale);
  lv_anim_set_values(&a, 256, 0);
  lv_anim_set_duration(&a, 450);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
  lv_anim_set_user_data(&a, ctx);
  lv_anim_set_completed_cb(&a, collapse_done);
  lv_anim_start(&a);
}

}  // namespace flipclock
