// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The XCSoar Project

#pragma once

#include "FlightField.hpp"
#include "ui/window/PaintWindow.hpp"

struct FlightFieldLook;
class Color;

/**
 * One field of the flight screen.
 */
class FlightFieldWindow final : public PaintWindow {
  const FlightFieldLook &look;

  const FlightUI::Kind kind;

  FlightUI::FieldData data;

public:
  FlightFieldWindow(ContainerWindow &parent, PixelRect rc,
                    const FlightFieldLook &_look, FlightUI::Kind _kind,
                    WindowStyle style) noexcept;

  /**
   * Read the current flight data and repaint if anything has
   * changed.
   */
  void Refresh() noexcept;

protected:
  void OnPaint(Canvas &canvas) noexcept override;

private:
  void PaintArrow(Canvas &canvas, PixelRect rc, Color color) noexcept;
};
