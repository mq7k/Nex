#include "blackbird/vehicle/vehicle.h"
#include "blackbird/modes/acro.h"
#include "blackbird/modes/angle.h"
#include "blackbird/modes/ddrive.h"
#include "blackbird/inputs.h"
#include "libcom/math/nxmath.h"

// Functions declaration
static void
_set_sflag(
  struct bb_vehicle* vehicle,
  enum bb_vehicle_sflag flag
);

static void
_clear_sflag(
  struct bb_vehicle* vehicle,
  enum bb_vehicle_sflag flag
);

static u32
_is_cflag_set(
  struct bb_vehicle* vehicle,
  enum bb_vehicle_cflag flag
);

static void
_try_arm(
  struct bb_vehicle* vehicle,
  struct bb_input_channels* inputs
);

// Functions definition
u32
bb_vehicle_is_sflag_set(
  struct bb_vehicle* vehicle,
  enum bb_vehicle_sflag flag
)
{
  return vehicle->sflags & flag;
}

void
bb_vehicle_tick(
  struct bb_vehicle* vehicle,
  struct bb_input_channels* inputs,
  float dt
)
{
  if (_is_cflag_set(vehicle, BB_VEHICLE_FLAG_ENABLE_ARM))
  {
    _try_arm(vehicle, inputs);
  }
  else
  {
    // Always armed if the features is disabled.
    _set_sflag(vehicle, BB_VEHICLE_SFLAG_ARMED);
  }

  if (vehicle->sensors.fresh_accel_data)
  {
    // New accel data available.
    // Let's convert it from IMU position
    // to world position.
    vehicle->sensors.fresh_accel_data = 0;
    nex_mat3x3f_mul_vec3f(
      &vehicle->sensors.accel_abs,
      &vehicle->sensors.rotmat,
      &vehicle->sensors.accel_raw
    );
  }

  const u32 val = bb_get_input_channel(inputs, BB_IN_FLIGHT_MODE);
  if (bb_is_channel_low(val))
  {
    vehicle->flight_mode = BB_FLIGHT_MODE_ACRO;
  }
  else if (bb_is_channel_centered(val))
  {
    vehicle->flight_mode = BB_FLIGHT_MODE_ANGLE;
  }
  else if (bb_is_channel_high(val))
  {
    vehicle->flight_mode = BB_FLIGHT_MODE_DDRIVE;
  }

  switch (vehicle->flight_mode)
  {
    case BB_FLIGHT_MODE_ACRO:
      bb_mode_acro_compute(vehicle, inputs, &vehicle->commands, dt);
      break;

    case BB_FLIGHT_MODE_ANGLE:
      bb_mode_angle_compute(vehicle, inputs, &vehicle->commands, dt);
      break;

    case BB_FLIGHT_MODE_DDRIVE:
      bb_mode_ddrive_compute(vehicle, inputs, &vehicle->commands, dt);
      break;
  }
}

static void
_try_arm(
  struct bb_vehicle* vehicle,
  struct bb_input_channels* inputs
)
{
  const u32 arm_channel_value = bb_get_input_channel(inputs, BB_IN_ARM);
  const u32 throttle_channel_value = bb_get_input_channel(inputs, BB_IN_THROTTLE);

  if (bb_is_channel_high(arm_channel_value))
  {
    if (!bb_vehicle_is_sflag_set(vehicle, BB_VEHICLE_SFLAG_TRY_ARMING))
    {
      _set_sflag(vehicle, BB_VEHICLE_SFLAG_TRY_ARMING);
      if (throttle_channel_value <= BB_ARM_CHANNEL_THRESHOLD)
      {
        _set_sflag(vehicle, BB_VEHICLE_SFLAG_ARMED);
      }
      else
      {
        _clear_sflag(vehicle, BB_VEHICLE_SFLAG_ARMED);
      }
    }
  }
  else
  {
    if (throttle_channel_value <= BB_ARM_CHANNEL_THRESHOLD)
    {
      _clear_sflag(vehicle, BB_VEHICLE_SFLAG_ARMED);
    }

    _clear_sflag(vehicle, BB_VEHICLE_SFLAG_TRY_ARMING);
  }
}

static void
_set_sflag(
  struct bb_vehicle* vehicle,
  enum bb_vehicle_sflag flag
)
{
  vehicle->sflags |= flag;
}

static void
_clear_sflag(
  struct bb_vehicle* vehicle,
  enum bb_vehicle_sflag flag
)
{
  vehicle->sflags &= ~flag;
}

static u32
_is_cflag_set(
  struct bb_vehicle* vehicle,
  enum bb_vehicle_cflag flag
)
{
  return vehicle->cflags & flag;
}

void
bb_vehicle_handle_thrust(
  struct bb_vehicle* vehicle,
  struct bb_input_channels* inputs
)
{
  const u32 ch_min = 174;
  const u32 ch_max = 1811;
  struct bb_vehicle_commands* commands = &vehicle->commands;
  const u32 throttle = bb_get_input_channel(inputs, BB_IN_THROTTLE);

  switch (vehicle->thrust_mode)
  {
    case BB_VEHICLE_THRUST_RANGE_MODE_CLAMP:
      commands->thrust = nex_lerpf(
        (float) throttle,
        (float) ch_min,
        (float) ch_max,
        0.0f,
        1.0f
      );

      commands->thrust = CLAMP(
        commands->thrust,
        0.0f,
        vehicle->config.max_thrust
      );
      break;

    case BB_VEHICLE_THRUST_RANGE_MODE_LERP:
      commands->thrust = nex_lerpf(
        (float) throttle,
        (float) ch_min,
        (float) ch_max,
        0.0f,
        vehicle->config.max_thrust
      );

      commands->thrust = CLAMP(
        commands->thrust,
        0.0f,
        vehicle->config.max_thrust
      );
      break;
  }

  const u32 flag_status = bb_vehicle_is_sflag_set(vehicle, BB_VEHICLE_SFLAG_ARMED);
  commands->thrust *= (float) flag_status;
}

void
bb_vehicle_refresh_accel_data(
  struct bb_vehicle* vehicle
)
{
  vehicle->sensors.fresh_accel_data = 1;
}
