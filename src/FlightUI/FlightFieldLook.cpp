// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The XCSoar Project

#include "FlightFieldLook.hpp"
#include "Look/FontDescription.hpp"
#include "Look/AutoFont.hpp"
#include "Screen/Layout.hpp"

#include <algorithm>

void
FlightFieldLook::Initialise(PixelSize field_size)
{
  margin = std::max(Layout::Scale(1u), 1u);
  radius = Layout::Scale(6u);
  padding = std::max(Layout::Scale(3u), 2u);
  frame_width = std::max(Layout::Scale(1u), 2u);

  const unsigned height = std::max(field_size.height, 24u);
  const unsigned width = std::max(field_size.width, 32u);

  /* three lines: label, value, second line; the value gets twice the
     height of the others */
  const unsigned small_height = std::max(height * 19u / 100u, 7u);

  /* the widest value there is, with its unit, must fit */
  FontDescription value_d(10, true);
  AutoSizeFont(value_d, width * 3u / 4u, "+1234");
  value_d.SetHeight(std::clamp(height * 40u / 100u, 8u,
                               std::max(value_d.GetHeight(), 8u)));

  label_font.Load(FontDescription(small_height, true));
  small_font.Load(FontDescription(small_height));
  value_font.Load(value_d);
}

Color
FlightFieldLook::GetGapColor() noexcept
{
  return Color(0x0b, 0x0d, 0x0f);
}

Color
FlightFieldLook::GetAccentColor(FlightUI::Category category) noexcept
{
  using FlightUI::Category;

  switch (category) {
  case Category::NAVIGATION:
    return Color(0x8a, 0xb4, 0xff);

  case Category::TASK:
    return Color(0xd6, 0xb3, 0xff);

  case Category::HEIGHT:
    return Color(0xf2, 0xf3, 0xf5);

  case Category::SPEED:
  case Category::COUNT:
    break;
  }

  return Color(0x90, 0xee, 0xd1);
}

Color
FlightFieldLook::GetBoxColor(FlightUI::Category category) noexcept
{
  using FlightUI::Category;

  /* 30% of the accent over the near-black of the gap */
  switch (category) {
  case Category::NAVIGATION:
    return Color(0x31, 0x3f, 0x57);

  case Category::TASK:
    return Color(0x47, 0x3e, 0x57);

  case Category::HEIGHT:
    return Color(0x50, 0x52, 0x54);

  case Category::SPEED:
  case Category::COUNT:
    break;
  }

  return Color(0x32, 0x50, 0x49);
}

Color
FlightFieldLook::GetValueColor(FlightUI::Tone tone) noexcept
{
  using FlightUI::Tone;

  switch (tone) {
  case Tone::GOOD:
    return Color(0x77, 0xef, 0xa0);

  case Tone::BAD:
    return Color(0xff, 0x79, 0x79);

  case Tone::NORMAL:
    break;
  }

  return Color(0xf2, 0xf3, 0xf5);
}

Color
FlightFieldLook::GetSecondColor() noexcept
{
  return Color(0xc9, 0xcd, 0xd3);
}

Color
FlightFieldLook::GetWindColor() noexcept
{
  return Color(0xc4, 0x8d, 0xff);
}
