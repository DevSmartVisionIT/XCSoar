// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The XCSoar Project

#pragma once

#include "Math/Angle.hpp"
#include "util/StaticString.hxx"

#include <cstdint>

/**
 * The fields of the flight screen: what each one shows and the text
 * it is made of.  This is the model only; #FlightFieldWindow draws it.
 */
namespace FlightUI {

/**
 * The kind of information of a field.  Each kind has its own colour,
 * so that the pilot finds a field by its colour before reading it.
 */
enum class Category : uint8_t {
  /** where am I going */
  NAVIGATION,
  /** the task and its goals */
  TASK,
  /** height and climb */
  HEIGHT,
  SPEED,
  COUNT,
};

enum class Kind : uint8_t {
  NEXT_DISTANCE,
  NEXT_BEARING,
  WIND,
  NEXT_ARRIVAL,
  DELTA_TIME,
  TASK_SPEED,
  TASK_REMAINING,
  MACCREADY,
  ALTITUDE,
  HEIGHT_AGL,
  VARIO,
  GROUND_SPEED,
  COUNT,
};

enum class Tone : uint8_t {
  NORMAL,
  GOOD,
  BAD,
};

/**
 * The text of one field.  Every field has the same shape: a short
 * label, one large value with its unit set small beside it, and a
 * second, smaller piece of information below (often the same quantity
 * in the other unit system, for the radio).
 */
struct FieldData {
  StaticString<32> label;
  StaticString<16> value;
  StaticString<8> unit;
  StaticString<24> second;

  /** the angle of the arrow, clockwise from "ahead" */
  Angle arrow_angle;

  Tone tone;

  /** draw an arrow before the value? */
  bool arrow;

  /** the one field the eye must find first (the delta time) */
  bool emphasis;

  void Clear() noexcept {
    label.clear();
    value.clear();
    unit.clear();
    second.clear();
    arrow_angle = Angle::Zero();
    tone = Tone::NORMAL;
    arrow = false;
    emphasis = false;
  }

  [[gnu::pure]]
  bool Equals(const FieldData &other) const noexcept {
    return label == other.label && value == other.value &&
      unit == other.unit && second == other.second &&
      arrow_angle == other.arrow_angle && tone == other.tone &&
      arrow == other.arrow && emphasis == other.emphasis;
  }
};

[[gnu::const]]
Category
GetCategory(Kind kind) noexcept;

/**
 * The field shown at the given position of the flight screen.
 */
[[gnu::const]]
Kind
GetDefaultKind(unsigned slot) noexcept;

/**
 * Fill the field with the current flight data.
 */
void
Update(Kind kind, FieldData &data) noexcept;

} // namespace FlightUI
