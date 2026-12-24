// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The XCSoar Project

#include "FlightFieldWindow.hpp"
#include "FlightFieldLook.hpp"
#include "ui/canvas/Canvas.hpp"
#include "ui/canvas/Brush.hpp"
#include "Math/Screen.hpp"
#include "util/Macros.hpp"

#include <algorithm>

FlightFieldWindow::FlightFieldWindow(ContainerWindow &parent, PixelRect rc,
                                     const FlightFieldLook &_look,
                                     FlightUI::Kind _kind,
                                     WindowStyle style) noexcept
  :look(_look), kind(_kind)
{
  data.Clear();

  Create(parent, rc, style);
}

void
FlightFieldWindow::Refresh() noexcept
{
  FlightUI::FieldData new_data;
  FlightUI::Update(kind, new_data);

  if (new_data.Equals(data))
    return;

  data = new_data;
  Invalidate();
}

void
FlightFieldWindow::PaintArrow(Canvas &canvas, PixelRect rc,
                              Color color) noexcept
{
  /* a dart: it has a direction even at the size of a letter */
  BulkPixelPoint arrow[] = {
    { 0, -50 },
    { 34, 46 },
    { 0, 24 },
    { -34, 46 },
  };

  PolygonRotateShift(arrow, rc.GetCenter(), data.arrow_angle,
                     std::min(rc.GetWidth(), rc.GetHeight()));

  canvas.SelectNullPen();
  canvas.Select(Brush{color});
  canvas.DrawPolygon(arrow, ARRAY_SIZE(arrow));
}

void
FlightFieldWindow::OnPaint(Canvas &canvas) noexcept
{
  const FlightUI::Category category = FlightUI::GetCategory(kind);
  const Color value_color = look.GetValueColor(data.tone);

  const PixelRect rc = GetClientRect();
  canvas.DrawFilledRectangle(rc, look.GetGapColor());

  PixelRect box = rc;
  if (rc.GetWidth() > 4 * look.margin && rc.GetHeight() > 4 * look.margin)
    box.Grow(-(int)look.margin);

  const unsigned radius =
    std::min(look.radius, std::min(box.GetWidth(), box.GetHeight()) / 4u);

  canvas.SelectNullPen();
  if (data.emphasis) {
    /* black inside a frame in the colour of the value: nothing else
       on the screen looks like this */
    canvas.Select(Brush{value_color});
    canvas.DrawRoundRectangle(box, {radius * 2, radius * 2});

    PixelRect inner = box;
    inner.Grow(-(int)look.frame_width);
    const unsigned inner_radius =
      radius > look.frame_width ? radius - look.frame_width : 0u;
    canvas.Select(Brush{COLOR_BLACK});
    canvas.DrawRoundRectangle(inner, {inner_radius * 2, inner_radius * 2});
  } else {
    canvas.Select(Brush{look.GetBoxColor(category)});
    canvas.DrawRoundRectangle(box, {radius * 2, radius * 2});
  }

  PixelRect text_rc = box;
  if (box.GetWidth() > 8 * look.padding)
    text_rc.Grow(-(int)look.padding, 0);

  const int width = text_rc.GetWidth();
  canvas.SetBackgroundTransparent();

  /* the label, at the top */
  canvas.Select(look.label_font);
  canvas.SetTextColor(look.GetAccentColor(category));
  const int label_height = look.label_font.GetHeight();
  const int label_width = canvas.CalcTextWidth(data.label.c_str());
  const int label_top = box.top + (int)look.margin;
  canvas.DrawClippedText({text_rc.left +
                          std::max((width - label_width) / 2, 0),
                          label_top},
                         (unsigned)width, data.label.c_str());

  /* the second line, at the bottom */
  canvas.Select(look.small_font);
  const int second_height = look.small_font.GetHeight();
  const int second_top = box.bottom - (int)look.margin - second_height;
  if (!data.second.empty()) {
    canvas.SetTextColor(look.GetSecondColor());
    const int second_width = canvas.CalcTextWidth(data.second.c_str());
    canvas.DrawClippedText({text_rc.left +
                            std::max((width - second_width) / 2, 0),
                            second_top},
                           (unsigned)width, data.second.c_str());
  }

  /* the value in between: [arrow] number unit, centred as one */
  const int middle_top = label_top + label_height;
  const int middle_height = std::max(second_top - middle_top, 1);

  canvas.Select(look.value_font);
  const int value_height = look.value_font.GetHeight();
  const int value_width = data.value.empty()
    ? 0
    : (int)canvas.CalcTextWidth(data.value.c_str());

  canvas.Select(look.small_font);
  const int unit_gap = data.unit.empty() ? 0 : (int)look.margin;
  const int unit_width = data.unit.empty()
    ? 0
    : (int)canvas.CalcTextWidth(data.unit.c_str());

  /* an arrow alone fills the line; beside a number it is as tall as
     the digits */
  const int arrow_size = !data.arrow
    ? 0
    : (data.value.empty()
       ? middle_height
       : std::min(value_height * 3 / 4, middle_height));
  const int arrow_gap = data.arrow && !data.value.empty()
    ? (int)look.padding
    : 0;

  const int total = arrow_size + arrow_gap + value_width +
    unit_gap + unit_width;
  int x = text_rc.left + std::max((width - total) / 2, 0);

  if (data.arrow) {
    const int arrow_top = middle_top + (middle_height - arrow_size) / 2;
    PaintArrow(canvas,
               PixelRect{x, arrow_top, x + arrow_size,
                         arrow_top + arrow_size},
               kind == FlightUI::Kind::WIND
               ? look.GetWindColor()
               : look.GetAccentColor(category));
    x += arrow_size + arrow_gap;
  }

  const int value_top = middle_top + (middle_height - value_height) / 2;
  if (!data.value.empty()) {
    canvas.Select(look.value_font);
    canvas.SetTextColor(value_color);
    canvas.DrawClippedText({x, value_top},
                           (unsigned)std::max(text_rc.right - x, 0),
                           data.value.c_str());
    x += value_width + unit_gap;
  }

  if (!data.unit.empty() && x < text_rc.right) {
    /* the unit sits on the baseline of the number */
    canvas.Select(look.small_font);
    canvas.SetTextColor(look.GetSecondColor());
    const int unit_top = value_top +
      (int)look.value_font.GetAscentHeight() -
      (int)look.small_font.GetAscentHeight();
    canvas.DrawClippedText({x, unit_top},
                           (unsigned)(text_rc.right - x),
                           data.unit.c_str());
  }
}
