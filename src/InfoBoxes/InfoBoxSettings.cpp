// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The XCSoar Project

#include "InfoBoxSettings.hpp"
#include "Language/Language.hpp"
#include "util/StringAPI.hxx"
#include "util/TruncateString.hpp"

#include <algorithm>
using namespace InfoBoxFactory;

bool
InfoBoxCustomText::AssignLine(StaticString<MAX_LENGTH> &dest,
                              const char *src) noexcept
{
  /* RowFormWidget::GetValueString() returns nullptr for a #DataField
     which does not implement GetAsString(); treat it like an empty
     line */
  if (src == nullptr)
    src = "";

  char buffer[MAX_LENGTH];
  CopyTruncateString(buffer, sizeof(buffer), src);

  /* KeyValueFileWriter stores an empty value when the text contains
     a quotation mark or a line break */
  char *out = buffer;
  for (const char *in = buffer; *in != '\0'; ++in)
    if (*in != '"' && *in != '\n' && *in != '\r')
      *out++ = *in;
  *out = '\0';

  if (StringIsEqual(buffer, dest))
    return false;

  dest = buffer;
  return true;
}

void
InfoBoxSettings::Panel::Clear() noexcept
{
  name.clear();
  std::fill_n(contents, MAX_CONTENTS, InfoBoxFactory::MIN_TYPE_VAL);
  geometry = INHERIT_GEOMETRY;

  for (auto &i : text)
    i.Clear();
}

bool
InfoBoxSettings::Panel::IsEmpty() const noexcept
{
  for (unsigned i = 0; i < MAX_CONTENTS; ++i)
    if (contents[i] != 0)
      return false;

  return true;
}

void
InfoBoxSettings::SetDefaults() noexcept
{
  use_final_glide = false;

  geometry = Geometry::BOTTOM_3X4_SPLIT_2X6;

  use_colors = true;
  theme = Theme::FOLLOW_GLOBAL;
  border_style = BorderStyle::CARD;

  for (unsigned i = 0; i < MAX_PANELS; ++i)
    panels[i].Clear();

  /* One row of four per kind of information, as the default
     geometry draws them in portrait: where am I going, then the
     task, then height, climb and speed.  The first row is the same
     in every flight mode, so the pilot always finds it. */
  static constexpr unsigned DFLT_CONFIG_BOXES = 12;
  static constexpr unsigned DFLT_CONFIG_PANELS = 4;
  static constexpr Type contents[DFLT_CONFIG_PANELS][DFLT_CONFIG_BOXES] = {
    { e_WP_Distance,   NEXT_ARROW,        WIND_ARROW,         e_WP_AltDiff,
      e_AAT_dT_or_ETA, e_Thermal_Avg,     e_Thermal_Gain,     e_TL_Avg,
      NavAltitude,     e_HeightAGL,       e_Thermal_30s,      e_MacCready },
    { e_WP_Distance,   NEXT_ARROW,        WIND_ARROW,         e_WP_AltDiff,
      e_AAT_dT_or_ETA, e_SpeedTaskAvg,    e_Fin_AltDiff,      e_Fin_Distance,
      NavAltitude,     e_HeightAGL,       e_Speed_GPS,        e_MacCready },
    { e_WP_Distance,   NEXT_ARROW,        WIND_ARROW,         e_Fin_GR,
      e_AAT_dT_or_ETA, e_Fin_TimeLocal,   e_Fin_AltDiff,      e_Fin_Distance,
      NavAltitude,     e_HeightAGL,       e_GR_Instantaneous, e_MacCready },
    { e_WP_Name,       e_WP_Time,         e_Home_Distance,    e_Home_AltDiff,
      e_Fin_TimeLocal, e_Fin_Time,        e_CC_Speed,         e_Fin_Distance,
      e_TimeLocal,     e_TimeSinceTakeoff, e_Battery,         e_GR_Avg }
  };

  assert(MAX_PANELS >= DFLT_CONFIG_PANELS);
  assert(Panel::MAX_CONTENTS >= DFLT_CONFIG_BOXES);

  panels[0].name = N_("Circling");
  panels[1].name = N_("Cruise");
  panels[2].name = N_("FinalGlide");

  for (unsigned i = PREASSIGNED_PANELS; i < MAX_PANELS; i++)
    panels[i].name.Format("AUX-%u", i-2);

  for (unsigned i = 0; i < DFLT_CONFIG_PANELS; i++)
    for (unsigned j = 0; j < DFLT_CONFIG_BOXES; j++)
      panels[i].contents[j] = contents[i][j];
}
