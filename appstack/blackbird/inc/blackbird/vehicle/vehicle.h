#ifndef BLACKBIRD_VEHICLE_H
#define BLACKBIRD_VEHICLE_H

#include "blackbird/inputs.h"
#include "libcom/algo/pid.h"
#include "libcom/math/mat3x3.h"
#include "libcom/math/vec3f.h"
#include "libcom/types.h"
#include "libcom/util.h"

BEGIN_DECLARATIONS

#define BB_ARM_CHANNEL_THRESHOLD (200)

struct bb_sensors
{
  u32 fresh_accel_data;
  struct nex_vec3f accel_raw;
  struct nex_vec3f accel_abs;

  struct nex_vec3f gyro_raw;

  // Converts the IMU coordinate system to
  // the FC coordinate system.
  // The FC follows the FRD model (Front [x], Right [y], Down [z]),
  // but the IMU may be mounted on a different orientation.
  // If so, we need to convert into the format the FC expects.
  struct nex_mat3x3f rotmat;
};

struct vehicle_config
{
  float max_thrust;
  float min_thrust;

  float yaw_range_min;
  float yaw_range_max;

  float roll_range_min;
  float roll_range_max;

  float pitch_range_min;
  float pitch_range_max;
};

enum bb_flight_mode
{
  BB_FLIGHT_MODE_DDRIVE,
  BB_FLIGHT_MODE_ACRO,
  BB_FLIGHT_MODE_ANGLE,
};

enum bb_vehicle_thrust_range_mode
{
  BB_VEHICLE_THRUST_RANGE_MODE_CLAMP,
  BB_VEHICLE_THRUST_RANGE_MODE_LERP
};

enum bb_vehicle_sflag
{
  BB_VEHICLE_SFLAG_ARMED = BIT(0),
  BB_VEHICLE_SFLAG_TRY_ARMING = BIT(1),
};

enum bb_vehicle_cflag
{
  BB_VEHICLE_FLAG_ENABLE_ARM = BIT(0)
};

struct bb_vehicle
{
  struct nex_pid roll_pid;
  struct nex_pid pitch_pid;
  struct nex_pid yaw_pid;

  struct bb_sensors sensors;

  struct vehicle_config config;

  enum bb_flight_mode flight_mode;

  // See enum bb_vehicle_sflag.
  u32 sflags;

  // See enum bb_vehicle_cflag.
  u32 cflags;

  enum bb_vehicle_thrust_range_mode thrust_mode;

  struct bb_vehicle_commands commands;
};

u32
bb_vehicle_is_sflag_set(
  struct bb_vehicle* vehicle,
  enum bb_vehicle_sflag flag
);

void
bb_vehicle_tick(
  struct bb_vehicle* vehicle,
  struct bb_input_channels* inputs,
  float dt
);

void
bb_vehicle_handle_thrust(
  struct bb_vehicle* vehicle,
  struct bb_input_channels* inputs
);

void
bb_vehicle_refresh_accel_data(
  struct bb_vehicle* vehicle
);

END_DECLARATIONS

#endif
