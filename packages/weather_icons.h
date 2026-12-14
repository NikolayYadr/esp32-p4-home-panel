#pragma once
// WMO weather code -> Material Design Icons glyph / Russian description.
// Used by packages/weather.yaml and packages/lvgl_pages.yaml.

static inline const char *wmo_icon(int code, bool day) {
  if (code == 0)
    return day ? "\U000F0599" : "\U000F0594";  // sunny / night
  if (code == 1 || code == 2)
    return "\U000F0595";                       // partly-cloudy
  if (code == 3)
    return "\U000F0590";                       // cloudy
  if (code == 45 || code == 48)
    return "\U000F0591";                       // fog
  if (code >= 51 && code <= 57)
    return "\U000F0597";                       // rainy (drizzle)
  if (code >= 61 && code <= 67)
    return "\U000F0596";                       // pouring
  if (code >= 71 && code <= 77)
    return "\U000F0598";                       // snowy
  if (code >= 80 && code <= 82)
    return "\U000F0596";                       // pouring (showers)
  if (code == 85 || code == 86)
    return "\U000F067F";                       // snowy-rainy
  if (code >= 95)
    return "\U000F067E";                       // lightning-rainy
  return "\U000F0590";                         // cloudy fallback
}

static inline const char *wmo_text(int code) {
  if (code == 0) return "Ясно";
  if (code == 1) return "Преимущественно ясно";
  if (code == 2) return "Переменная облачность";
  if (code == 3) return "Пасмурно";
  if (code == 45 || code == 48) return "Туман";
  if (code >= 51 && code <= 55) return "Морось";
  if (code == 56 || code == 57) return "Ледяная морось";
  if (code == 61) return "Небольшой дождь";
  if (code == 63) return "Дождь";
  if (code == 65) return "Сильный дождь";
  if (code == 66 || code == 67) return "Ледяной дождь";
  if (code == 71) return "Небольшой снег";
  if (code == 73) return "Снег";
  if (code == 75) return "Сильный снег";
  if (code == 77) return "Снежная крупа";
  if (code == 80 || code == 81) return "Ливень";
  if (code == 82) return "Сильный ливень";
  if (code == 85) return "Небольшой снегопад";
  if (code == 86) return "Снегопад";
  if (code == 95) return "Гроза";
  if (code == 96 || code == 99) return "Гроза с градом";
  return "—";
}
