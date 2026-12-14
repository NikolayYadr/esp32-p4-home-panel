#pragma once

#include <lvgl.h>

#include <cmath>
#include <cstdio>
#include <vector>

// Plot area inside the graph card (see lvgl_pages.yaml).
#define GRAPH_W 758
#define GRAPH_H 428
#define GRAPH_MAX_POINTS 160

static lv_point_precise_t g_graph_points[GRAPH_MAX_POINTS];

static void graph_label_range(lv_obj_t *label, float value, bool decimals) {
  if (label == nullptr)
    return;
  char b[16];
  if (decimals)
    snprintf(b, sizeof(b), "%.1f°", value);
  else
    snprintf(b, sizeof(b), "%.0f°", value);
  lv_label_set_text(label, b);
}

// Draw the 24 h history into the `line` widget, update the window title and
// the 5 temperature ticks on the left scale (top, 1/4, 1/2, 3/4, bottom).
// Missing samples are held at the previous value; leading gaps are skipped.
static void show_history_graph(lv_obj_t *line, lv_obj_t *empty_label, lv_obj_t *title,
                               lv_obj_t *tick1, lv_obj_t *tick2, lv_obj_t *tick3,
                               lv_obj_t *tick4, lv_obj_t *tick5, const char *name,
                               const std::vector<float> &data) {
  float mn = NAN, mx = NAN;
  int valid = 0;
  for (float v : data) {
    if (std::isnan(v))
      continue;
    valid++;
    if (std::isnan(mn) || v < mn)
      mn = v;
    if (std::isnan(mx) || v > mx)
      mx = v;
  }

  char tbuf[96];
  if (valid < 2) {
    snprintf(tbuf, sizeof(tbuf), "%s - 24 ч", name);
    lv_label_set_text(title, tbuf);
    lv_obj_add_flag(line, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(empty_label, LV_OBJ_FLAG_HIDDEN);
    graph_label_range(tick1, 0, false);
    graph_label_range(tick2, 0, false);
    graph_label_range(tick3, 0, false);
    graph_label_range(tick4, 0, false);
    graph_label_range(tick5, 0, false);
    return;
  }

  snprintf(tbuf, sizeof(tbuf), "%s - 24 ч   %.1f...%.1f °C", name, mn, mx);
  lv_label_set_text(title, tbuf);
  lv_obj_clear_flag(line, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(empty_label, LV_OBJ_FLAG_HIDDEN);

  float pad = (mx - mn) * 0.12f + 0.2f;
  float lo = mn - pad;
  float hi = mx + pad;
  if (hi - lo < 2.0f) {
    float c = (hi + lo) / 2.0f;
    lo = c - 1.0f;
    hi = c + 1.0f;
  }

  // Left scale: 5 ticks from `hi` at the top to `lo` at the bottom.
  bool decimals = (hi - lo) < 8.0f;
  graph_label_range(tick1, hi, decimals);
  graph_label_range(tick2, hi - (hi - lo) * 0.25f, decimals);
  graph_label_range(tick3, (hi + lo) / 2.0f, decimals);
  graph_label_range(tick4, lo + (hi - lo) * 0.25f, decimals);
  graph_label_range(tick5, lo, decimals);

  int n = (int) data.size();
  int start = 0;
  while (start < n && std::isnan(data[start]))
    start++;

  int k = 0;
  float last = data[start];
  for (int i = start; i < n && k < GRAPH_MAX_POINTS; i++) {
    float v = data[i];
    if (!std::isnan(v))
      last = v;
    int x = (n > 1) ? (int) ((float) i * (GRAPH_W - 1) / (n - 1)) : 0;
    int y = (int) ((hi - last) / (hi - lo) * (GRAPH_H - 1));
    if (y < 0)
      y = 0;
    if (y > GRAPH_H - 1)
      y = GRAPH_H - 1;
    g_graph_points[k].x = x;
    g_graph_points[k].y = y;
    k++;
  }

  lv_line_set_points(line, g_graph_points, k);
  lv_obj_invalidate(line);
}
