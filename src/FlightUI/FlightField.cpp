// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright The XCSoar Project

#include "FlightField.hpp"
#include "Interface.hpp"
#include "Components.hpp"
#include "BackendComponents.hpp"
#include "Task/ProtectedTaskManager.hpp"
#include "Engine/Waypoint/Waypoint.hpp"
#include "Units/Units.hpp"
#include "Units/System.hpp"
#include "Language/Language.hpp"
#include "time/FloatDuration.hxx"

#include <chrono>
#include <cmath>
#include <string_view>

namespace FlightUI {

/** the longest waypoint name a field label can carry */
static constexpr unsigned MAX_NAME_CHARS = 8;

/** what is shown when there is nothing to show */
static constexpr char NO_VALUE[] = "--";

Category
GetCategory(Kind kind) noexcept
{
  switch (kind) {
  case Kind::NEXT_DISTANCE:
  case Kind::NEXT_BEARING:
  case Kind::WIND:
  case Kind::NEXT_ARRIVAL:
    return Category::NAVIGATION;

  case Kind::DELTA_TIME:
  case Kind::TASK_SPEED:
  case Kind::TASK_REMAINING:
    return Category::TASK;

  case Kind::ALTITUDE:
  case Kind::HEIGHT_AGL:
  case Kind::VARIO:
    return Category::HEIGHT;

  case Kind::MACCREADY:
  case Kind::GROUND_SPEED:
  case Kind::COUNT:
    break;
  }

  return Category::SPEED;
}

Kind
GetDefaultKind(unsigned slot) noexcept
{
  /* one colour next to the other: navigation, task, height, speed */
  static constexpr Kind kinds[] = {
    Kind::NEXT_DISTANCE, Kind::NEXT_BEARING,
    Kind::WIND, Kind::NEXT_ARRIVAL,
    Kind::DELTA_TIME, Kind::TASK_SPEED,
    Kind::TASK_REMAINING, Kind::MACCREADY,
    Kind::ALTITUDE, Kind::HEIGHT_AGL,
    Kind::VARIO, Kind::GROUND_SPEED,
  };

  return kinds[slot % (sizeof(kinds) / sizeof(kinds[0]))];
}

/** The decimal separator is a comma in this application. */
template<std::size_t N>
static void
UseDecimalComma(StaticString<N> &s) noexcept
{
  for (char *p = s.buffer(); *p != 0; ++p)
    if (*p == '.')
      *p = ',';
}

template<std::size_t N>
static void
FormatNumber(StaticString<N> &s, double value, unsigned decimals,
             bool sign=false) noexcept
{
  if (!std::isfinite(value)) {
    s = NO_VALUE;
    return;
  }

  if (sign)
    s.Format("%+.*f", (int)decimals, value);
  else
    s.Format("%.*f", (int)decimals, value);

  UseDecimalComma(s);
}

/** hours and minutes: "0:12", "1:05" */
template<std::size_t N>
static void
FormatDuration(StaticString<N> &s, FloatDuration duration,
               bool sign=false) noexcept
{
  const double seconds = duration.count();
  if (!std::isfinite(seconds)) {
    s = NO_VALUE;
    return;
  }

  const unsigned minutes = (unsigned)(std::fabs(seconds) / 60. + 0.5);
  const char *prefix = seconds < 0 ? "-" : (sign ? "+" : "");
  s.Format("%s%u:%02u", prefix, minutes / 60u, minutes % 60u);
}

/**
 * The name of the waypoint as a label: no longer than
 * #MAX_NAME_CHARS characters, never cut inside a UTF-8 sequence.
 */
template<std::size_t N>
static void
SetShortName(StaticString<N> &s, std::string_view prefix,
             std::string_view name) noexcept
{
  std::size_t end = 0;
  unsigned chars = 0;
  while (end < name.size() && chars < MAX_NAME_CHARS) {
    ++end;
    while (end < name.size() && ((unsigned char)name[end] & 0xc0) == 0x80)
      ++end;
    ++chars;
  }

  /* no blank at the cut */
  while (end > 0 && name[end - 1] == ' ')
    --end;

  s = prefix;
  s.append(name.substr(0, end));
}

[[gnu::pure]]
static WaypointPtr
GetActiveWaypoint() noexcept
{
  return (backend_components && backend_components->protected_task_manager)
    ? backend_components->protected_task_manager->GetActiveWaypoint()
    : nullptr;
}

/**
 * A height: the pilot's unit large, the other one below.  Glider
 * pilots fly in metres and everybody else on the frequency speaks
 * feet, so both are always in sight.
 */
static void
SetHeight(FieldData &data, double metres, bool sign=false) noexcept
{
  const bool user_feet = Units::GetUserAltitudeUnit() == Unit::FEET;

  FormatNumber(data.value, Units::ToUserAltitude(metres), 0, sign);
  data.unit = Units::GetAltitudeName();

  StaticString<16> other;
  FormatNumber(other,
               Units::ToUserUnit(metres, user_feet ? Unit::METER : Unit::FEET),
               0, sign);
  data.second.Format("%s %s", other.c_str(), user_feet ? "m" : "ft");
}

/** A speed: the pilot's unit large, the other one below. */
static void
SetSpeed(FieldData &data, double mps, double user_value,
         const char *user_name, Unit user_unit) noexcept
{
  const bool user_knots = user_unit == Unit::KNOTS;

  FormatNumber(data.value, user_value, 0);
  data.unit = user_name;

  StaticString<16> other;
  FormatNumber(other,
               Units::ToUserUnit(mps, user_knots
                                 ? Unit::KILOMETER_PER_HOUR
                                 : Unit::KNOTS),
               0);
  data.second.Format("%s %s", other.c_str(), user_knots ? "km/h" : "kt");
}

static void
SetBearing(StaticString<24> &s, Angle bearing) noexcept
{
  s.Format("%03u°", (unsigned)(bearing.AsBearing().Degrees() + 0.5) % 360u);
}

static void
UpdateNextDistance(FieldData &data) noexcept
{
  const auto waypoint = GetActiveWaypoint();
  if (waypoint)
    SetShortName(data.label, {}, waypoint->name);
  else
    data.label = _("POINT");

  const TaskStats &task_stats = CommonInterface::Calculated().task_stats;
  const GeoVector &vector = task_stats.current_leg.vector_remaining;
  if (!task_stats.task_valid || !vector.IsValid())
    return;

  const double distance = Units::ToUserDistance(vector.distance);
  FormatNumber(data.value, distance, distance < 100 ? 1 : 0);
  data.unit = Units::GetDistanceName();

  /* how long until I am there */
  if (task_stats.current_leg.IsAchievable())
    FormatDuration(data.second, task_stats.current_leg.time_remaining_now);
}

static void
UpdateNextBearing(FieldData &data) noexcept
{
  const auto waypoint = GetActiveWaypoint();
  if (waypoint)
    SetShortName(data.label, {}, waypoint->name);
  else
    data.label = _("BEARING");

  const NMEAInfo &basic = CommonInterface::Basic();
  const TaskStats &task_stats = CommonInterface::Calculated().task_stats;
  const GeoVector &vector = task_stats.current_leg.vector_remaining;
  if (!task_stats.task_valid || !vector.IsValid())
    return;

  /* the arrow says "turn this way"; the number is for the map */
  data.value.clear();
  data.arrow = true;
  data.arrow_angle = basic.track_available
    ? vector.bearing - basic.track
    : vector.bearing;
  SetBearing(data.second, vector.bearing);
}

static void
UpdateWind(FieldData &data) noexcept
{
  data.label = _("WIND");

  const NMEAInfo &basic = CommonInterface::Basic();
  const DerivedInfo &calculated = CommonInterface::Calculated();
  if (!calculated.wind_available)
    return;

  const SpeedVector &wind = calculated.wind;
  FormatNumber(data.value, Units::ToUserWindSpeed(wind.norm), 0);
  data.unit = Units::GetWindSpeedName();

  /* the arrow blows with the wind, as seen from the cockpit */
  const Angle to = wind.bearing + Angle::HalfCircle();
  data.arrow = true;
  data.arrow_angle = basic.track_available ? to - basic.track : to;
  SetBearing(data.second, wind.bearing);
}

static void
UpdateNextArrival(FieldData &data) noexcept
{
  const auto waypoint = GetActiveWaypoint();
  if (waypoint)
    SetShortName(data.label, _("ARR. "), waypoint->name);
  else
    data.label = _("ARRIVAL");

  const TaskStats &task_stats = CommonInterface::Calculated().task_stats;
  const GlideResult &solution = task_stats.current_leg.solution_remaining;
  if (!task_stats.task_valid || !solution.IsAchievable())
    return;

  const auto &settings = CommonInterface::GetComputerSettings();
  const double difference =
    solution.SelectAltitudeDifference(settings.task.glide);
  SetHeight(data, difference, true);
  data.tone = difference >= 0 ? Tone::GOOD : Tone::BAD;
}

static void
UpdateDeltaTime(FieldData &data) noexcept
{
  data.label = _("DELTA TIME");
  data.emphasis = true;

  const DerivedInfo &calculated = CommonInterface::Calculated();
  const TaskStats &task_stats = calculated.ordered_task_stats;
  const CommonStats &common_stats = calculated.common_stats;
  if (!task_stats.has_targets || !task_stats.total.IsAchievable())
    return;

  /* positive: I arrive after the minimum time, which is what the
     pilot wants; negative: too early */
  const FloatDuration delta = task_stats.total.time_remaining_start -
    common_stats.aat_time_remaining;
  FormatDuration(data.value, delta, true);
  data.tone = delta.count() < 0 ? Tone::BAD : Tone::GOOD;

  /* the task time which is still to be flown */
  FormatDuration(data.second, common_stats.aat_time_remaining);
}

static void
UpdateTaskSpeed(FieldData &data) noexcept
{
  data.label = _("TASK SPD");

  const TaskStats &task_stats = CommonInterface::Calculated().task_stats;
  if (!task_stats.task_valid || !task_stats.total.travelled.IsDefined())
    return;

  const double speed = task_stats.total.travelled.GetSpeed();
  SetSpeed(data, speed, Units::ToUserTaskSpeed(speed),
           Units::GetTaskSpeedName(), Units::GetUserTaskSpeedUnit());
}

static void
UpdateTaskRemaining(FieldData &data) noexcept
{
  data.label = _("TO GO");

  const TaskStats &task_stats = CommonInterface::Calculated().task_stats;
  if (!task_stats.task_valid || !task_stats.total.remaining.IsDefined())
    return;

  const double remaining = task_stats.total.remaining.GetDistance();
  FormatNumber(data.value, Units::ToUserDistance(remaining), 0);
  data.unit = Units::GetDistanceName();

  /* how much of the task is behind me */
  if (task_stats.total.travelled.IsDefined()) {
    const double travelled = task_stats.total.travelled.GetDistance();
    const double total = travelled + remaining;
    if (total > 0)
      data.second.Format("%u%%", (unsigned)(travelled * 100. / total + 0.5));
  }
}

static void
UpdateMacCready(FieldData &data) noexcept
{
  const ComputerSettings &settings = CommonInterface::GetComputerSettings();
  data.label = settings.task.auto_mc ? _("MCReady AUTO") : _("MCReady MANUAL");

  FormatNumber(data.value,
               Units::ToUserVSpeed(settings.polar.glide_polar_task.GetMC()),
               1);
  data.unit = Units::GetVerticalSpeedName();

  /* the speed this setting asks for */
  const DerivedInfo &calculated = CommonInterface::Calculated();
  if (calculated.V_stf_available) {
    StaticString<16> speed;
    FormatNumber(speed, Units::ToUserSpeed(calculated.V_stf), 0);
    data.second.Format("%s %s", speed.c_str(), Units::GetSpeedName());
  }
}

static void
UpdateAltitude(FieldData &data) noexcept
{
  data.label = _("ALT");

  const MoreData &basic = CommonInterface::Basic();
  if (!basic.NavAltitudeAvailable())
    return;

  SetHeight(data, basic.nav_altitude);
}

static void
UpdateHeightAGL(FieldData &data) noexcept
{
  data.label = _("ALT AGL");

  const DerivedInfo &calculated = CommonInterface::Calculated();
  if (!calculated.altitude_agl_valid)
    return;

  SetHeight(data, calculated.altitude_agl);
  if (calculated.altitude_agl < 300)
    data.tone = Tone::BAD;
}

static void
UpdateVario(FieldData &data) noexcept
{
  data.label = _("VARIO");

  const MoreData &basic = CommonInterface::Basic();
  const DerivedInfo &calculated = CommonInterface::Calculated();

  FormatNumber(data.value, Units::ToUserVSpeed(basic.brutto_vario), 1, true);
  data.unit = Units::GetVerticalSpeedName();
  data.tone = basic.brutto_vario >= 0 ? Tone::GOOD : Tone::BAD;

  /* the average of the last 30 seconds: what the air really gives */
  StaticString<16> average;
  FormatNumber(average, Units::ToUserVSpeed(calculated.average), 1, true);
  data.second.Format("30s %s", average.c_str());
}

static void
UpdateGroundSpeed(FieldData &data) noexcept
{
  data.label = _("GND SPD");

  const NMEAInfo &basic = CommonInterface::Basic();
  if (!basic.ground_speed_available)
    return;

  SetSpeed(data, basic.ground_speed,
           Units::ToUserSpeed(basic.ground_speed),
           Units::GetSpeedName(), Units::GetUserSpeedUnit());
}

void
Update(Kind kind, FieldData &data) noexcept
{
  data.Clear();
  data.value = NO_VALUE;

  switch (kind) {
  case Kind::NEXT_DISTANCE:
    UpdateNextDistance(data);
    break;

  case Kind::NEXT_BEARING:
    UpdateNextBearing(data);
    break;

  case Kind::WIND:
    UpdateWind(data);
    break;

  case Kind::NEXT_ARRIVAL:
    UpdateNextArrival(data);
    break;

  case Kind::DELTA_TIME:
    UpdateDeltaTime(data);
    break;

  case Kind::TASK_SPEED:
    UpdateTaskSpeed(data);
    break;

  case Kind::TASK_REMAINING:
    UpdateTaskRemaining(data);
    break;

  case Kind::MACCREADY:
    UpdateMacCready(data);
    break;

  case Kind::ALTITUDE:
    UpdateAltitude(data);
    break;

  case Kind::HEIGHT_AGL:
    UpdateHeightAGL(data);
    break;

  case Kind::VARIO:
    UpdateVario(data);
    break;

  case Kind::GROUND_SPEED:
    UpdateGroundSpeed(data);
    break;

  case Kind::COUNT:
    break;
  }
}

} // namespace FlightUI
