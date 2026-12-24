// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The XCSoar Project

#pragma once

#include "FlightField.hpp"
#include "ui/canvas/Color.hpp"
#include "ui/canvas/Font.hpp"
#include "ui/dim/Size.hpp"

/**
 * How the fields of the flight screen look: dark rounded boxes, one
 * colour for each kind of information.
 */
struct FlightFieldLook {
  /** the gap around each box */
  unsigned margin;

  /** the radius of the corners of a box */
  unsigned radius;

  /** the room between the edge of a box and its text */
  unsigned padding;

  /** the width of the frame of the emphasised field */
  unsigned frame_width;

  Font label_font, value_font, small_font;

  /**
   * @param field_size the size of one field, margin included
   */
  void Initialise(PixelSize field_size);

  /** what is behind and between the boxes */
  [[gnu::const]]
  static Color GetGapColor() noexcept;

  /** the colour of the label: the pure colour of the kind */
  [[gnu::const]]
  static Color GetAccentColor(FlightUI::Category category) noexcept;

  /** the box: the colour of the kind, sunk into near-black */
  [[gnu::const]]
  static Color GetBoxColor(FlightUI::Category category) noexcept;

  [[gnu::const]]
  static Color GetValueColor(FlightUI::Tone tone) noexcept;

  /** the second line of a field */
  [[gnu::const]]
  static Color GetSecondColor() noexcept;

  /** the wind arrow has its own colour everywhere in the application */
  [[gnu::const]]
  static Color GetWindColor() noexcept;
};
