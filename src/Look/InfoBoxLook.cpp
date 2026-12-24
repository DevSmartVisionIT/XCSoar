// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The XCSoar Project

#include "InfoBoxLook.hpp"
#include "InfoBoxes/Data.hpp"
#include "FontDescription.hpp"
#include "Colors.hpp"
#include "ui/canvas/Features.hpp" // for HAVE_TEXT_CACHE
#include "Screen/Layout.hpp"
#include "AutoFont.hpp"
#include "Asset.hpp"
#include "ui/canvas/Color.hpp"

#ifdef HAVE_TEXT_CACHE
#include "ui/canvas/custom/Cache.hpp"
#endif

#include <algorithm>

/** Scale InfoBox auto-size width by the Text size setting (%).
    Cap at the box so a larger Text size cannot overlap the next one. */
static unsigned
AutoSizeTargetWidth(unsigned width) noexcept
{
  if (Layout::vdpi == 0)
    return width;

  const unsigned scaled =
    unsigned((uint64_t)width * Layout::FontScale(100) * 72u
             / (100u * Layout::vdpi));
  return std::min(scaled, width);
}

void
InfoBoxLook::Initialise(bool _inverse, bool use_colors,
                        unsigned width, unsigned scale_title_font)
{
  inverse = _inverse;

  value.fg_color = title.fg_color = comment.fg_color =
    inverse ? COLOR_WHITE : COLOR_BLACK;
  background_color = inverse ? COLOR_BLACK : COLOR_WHITE;
  caption_background_color = inverse
    ? Color(0x40, 0x40, 0x40)
    : Color(0xe0, 0xe0, 0xe0);
  focused_background_color = COLOR_XCSOAR_LIGHT;
  pressed_background_color = COLOR_YELLOW;
  /* the arrange backdrop is the dialog background; on e-paper the
     XCSoar fill becomes a mid-tone, so use the opposite of the
     card so the text stays black-on-white or the reverse */
  preview_active_color = HasColors()
    ? COLOR_XCSOAR
    : (inverse ? COLOR_WHITE : COLOR_BLACK);
  /* same COLOR_GRAY as border_pen; white on dark is focus-level
     contrast and NASA reserves that for important items */
  preview_border_color = inverse ? COLOR_GRAY : COLOR_BLACK;

  if (inverse) {
    focused_background_color = DarkColor(focused_background_color);
    pressed_background_color = DarkColor(pressed_background_color);
  }

  ReinitialiseLayout(width, scale_title_font);
  InitialiseCards();

  colors[0] = COLOR_GRAY;
  if (HasColors() && use_colors) {
    colors[1] = inverse ? COLOR_INVERSE_RED : COLOR_RED;
    colors[2] = inverse ? COLOR_INVERSE_BLUE : COLOR_BLUE;
    colors[3] = inverse ? COLOR_INVERSE_GREEN : COLOR_LIGHT_GREEN;
    colors[4] = inverse ? COLOR_INVERSE_YELLOW : COLOR_AMBER;
    colors[5] = inverse ? COLOR_INVERSE_MAGENTA : COLOR_MAGENTA;
    colors[InfoBoxData::COLOR_ORANGE] = COLOR_ORANGE;
  } else
    std::fill(colors + 1, colors + ARRAY_SIZE(colors),
              inverse ? COLOR_WHITE : COLOR_BLACK);
}

/**
 * The accent of each kind of information in the "Cards" style.  The
 * kinds which the pilot reads together share one accent: where am I
 * going (blue), the task (violet), time (amber), speed (mint),
 * height and climb (white), everything else (grey).
 */
static constexpr Color
GetCardAccent(InfoBoxFactory::Group group) noexcept
{
  using InfoBoxFactory::Group;

  switch (group) {
  case Group::WAYPOINT:
  case Group::GLIDE:
  case Group::WIND:
    return Color(0x8a, 0xb4, 0xff);

  case Group::TASK:
    return Color(0xd6, 0xb3, 0xff);

  case Group::TIME:
    return Color(0xf2, 0xcb, 0x84);

  case Group::SPEED:
  case Group::SETTING:
    return Color(0x90, 0xee, 0xd1);

  case Group::ALTITUDE:
  case Group::VARIO:
    return Color(0xf2, 0xf3, 0xf5);

  case Group::AIRSPACE_TEAM:
  case Group::SYSTEM:
  case Group::OTHER:
  case Group::COUNT:
    break;
  }

  return Color(0xb9, 0xbe, 0xc5);
}

/** 30% of the accent over the near-black card. */
static Color
GetCardTint([[maybe_unused]] Color accent) noexcept
{
#ifdef GREYSCALE
  /* no colour channels to mix; a greyscale screen has no cards */
  return COLOR_BLACK;
#else
  constexpr unsigned base_r = 0x0b, base_g = 0x0d, base_b = 0x0f;
  return Color(uint8_t((accent.Red() * 3u + base_r * 7u) / 10u),
               uint8_t((accent.Green() * 3u + base_g * 7u) / 10u),
               uint8_t((accent.Blue() * 3u + base_b * 7u) / 10u));
#endif
}

void
InfoBoxLook::InitialiseCards() noexcept
{
  card_gap_color = COLOR_BLACK;

  for (unsigned i = 0; i < ARRAY_SIZE(card_accent_colors); ++i) {
    const Color accent = HasColors()
      ? GetCardAccent(InfoBoxFactory::Group(i))
      : COLOR_WHITE;
    card_accent_colors[i] = accent;
    card_background_colors[i] = HasColors()
      ? GetCardTint(accent)
      : COLOR_BLACK;
  }
}

static_assert(sizeof(InfoBoxLook::colors) / sizeof(Color) ==
              InfoBoxData::COLOR_COUNT,
              "InfoBox colour table must match InfoBoxData::COLOR_COUNT");

void
InfoBoxLook::ReinitialiseLayout(unsigned width, unsigned scale_title_font)
{
  border_width = Layout::ScaleFinePenWidth(1);

  Color border_color = COLOR_GRAY;
  border_pen.Create(border_width, border_color);
  /* one device pixel; ScaleFinePenWidth(1) is the live InfoBox
     chrome and looks like a frame on a tablet */
  preview_border_width = 1;
  /* halo outside the card hairline; filled, not a thick stroke */
  preview_focus_width = Layout::ScalePenWidth(2);

  preview_padding = Layout::Scale(4);
  preview_radius = Layout::Scale(6);

  card_margin = std::max(Layout::Scale(1u), 1u);
  card_radius = Layout::Scale(6u);
  card_padding = std::max(Layout::Scale(3u), 2u);

  unit_fraction_pen.Create(Layout::ScaleFinePenWidth(1), value.fg_color);

  FontDescription title_font_d(8);
  /* scale_title_font can exceed 100%. Cap before AutoSizeTargetWidth(),
     which only limits the result to the width it is given. */
  const unsigned title_width =
    std::min(width, (width * scale_title_font) / 100U);
  AutoSizeFont(title_font_d,
               AutoSizeTargetWidth(title_width),
               "1234567890A");

  title_font.Load(title_font_d);
  title_font_bold.Load(title_font_d.WithBold(true));

  preview_number_font.Load(FontDescription(std::max(title_font_d.GetHeight()
                                                    * 2u / 3u, 7u)));

  FontDescription value_font_d(10, true);
  AutoSizeFont(value_font_d, AutoSizeTargetWidth(width), "1234m");
  value_font.Load(value_font_d);

  FontDescription small_value_font_d(10);
  AutoSizeFont(small_value_font_d, AutoSizeTargetWidth(width), "12345m");
  small_value_font.Load(small_value_font_d);

  unsigned unit_font_height = std::max(value_font_d.GetHeight() * 2u / 5u, 7u);
  FontDescription unit_font_d(unit_font_height);
  unit_font.Load(unit_font_d);

#ifdef HAVE_TEXT_CACHE
  TextCache::Flush();
#endif
}

Color
InfoBoxLook::GetPreviewGlowColor() const noexcept
{
  return HasColors()
    ? LightColor(preview_active_color)
    : title.fg_color;
}
