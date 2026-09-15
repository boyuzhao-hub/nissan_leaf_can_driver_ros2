# CAR-can_AZE0.dbc verification

## Result

The checked-in `car_can_aze0.c` and `.h` match a fresh generation from the
supplied DBC using cantools 41.2.1, excluding the generation date. No bit-position,
byte-order, signedness, scaling, frame-ID, or DLC mismatch was found in the
published mappings. The node publishes 30 signals from 13 CAN IDs. The DBC has
52 message definitions, including Vector's independent-signal placeholder;
the grouped ROS topics intentionally expose a subset. `/car/can_rx` also carries
received classic CAN frames outside that subset.

This establishes conformance to this file. It does not establish that every
reverse-engineered DBC definition describes the particular vehicle correctly.
No physical vehicle or Jetson was available for verification.

Local validation on x86_64 / ROS 2 Humble passed: all three packages built, all
six verification tests passed, and the configured package checks reported zero
failures after rerunning XML validation with schema-download access. The package
checks include skips (in particular, the installed cppcheck 2.7 is skipped by
ament because of its known performance issue). Bridge tests also passed using
the host's distro-provided python-can, independently of cantools' dependencies.

## Published signal review

All multi-byte values below use the DBC's Motorola/big-endian layout; the shifter,
status flags, pressure bytes and cluster-unit bytes use their declared bit fields.

| CAN ID | DLC | ROS destination | Verified interpretation |
| --- | --- | --- | --- |
| `0x002` | 5 | steering | Angle: unsigned 16-bit, scale 1, **deci-degrees**; change rate: unsigned byte, unit unspecified |
| `0x174` | 8 | powertrain | Shifter byte: `AA` Park/Neutral, `BB` Drive, `99` Reverse |
| `0x176` | 7 | powertrain | Two unsigned 16-bit RPM values; cruise request byte in km/h |
| `0x180` | 8 | powertrain | Two signed 12-bit motor values; throttle byte × 0.5 percent |
| `0x1CA` | 8 | brake | Four pressure bytes and a 6-bit regenerative-braking value; scale 1, units unspecified |
| `0x1CB` | 7 | powertrain | Unsigned 11-bit regenerative torque request (Nm) and braking force (N) |
| `0x1D5` | 5 | powertrain | Unsigned 11-bit applied regenerative torque (Nm) |
| `0x280` | 8 | speed | Unsigned 16-bit cluster speed × 0.01 km/h |
| `0x284` | 8 | speed | Front wheel speeds × 0.005 km/h; ABS-derived value × 0.01, unit unspecified |
| `0x285` | 8 | speed | Rear wheel speeds × 0.005 km/h |
| `0x354` | 8 | speed, brake | Unsigned 16-bit **pulse count**, scale 1; ESP-disabled bit 38 |
| `0x355` | 8 | speed | Two unsigned 16-bit values × 0.01, units unspecified; cluster-unit bytes |
| `0x5C5` | 8 | brake | Parking-brake bit 2 |

## DBC limitations to resolve on the vehicle

- **Steering:** the `SG_` definition specifies `7|16@0+ (1,0)` with unit
  `ddeg`. The comment says left is negative and describes `LSB:MSB`. Those
  conflict with the unsigned/big-endian definition. The driver preserves the
  formal definition. `steering_angle` is not a signed angle in degrees or
  radians. Log centre, left and right positions with a physical reference before
  changing the DBC. The steering-rate unit and time base are also unspecified.
- **Motor and pressure units:** field names suggest physical quantities, but
  the DBC gives no unit for the two motor-current values or the `0x1CA` values.
  Do not infer calibrated amperes or pressure units from the ROS field names.
- **Speed:** `0x354` is pulses, not km/h. ABS-derived and VCM values retain the
  specified scale without assigning an undocumented unit. Cluster and wheel
  speed units are explicitly km/h.
- **Model-year differences:** the DBC notes that `0x1CA` is absent on MY2013,
  and mentions uncertainty about the length of `0x355` on other model years.
  This AZE0 definition specifies 8 bytes for `0x355`; the driver intentionally
  rejects 7-byte frames. Do not silently reinterpret a different layout.
- **Bounds/checksums:** many `[0|0]` ranges are placeholders, and some comments
  identify unconfirmed counters or checksums. The driver does not clamp decoded
  values to these ranges or validate proprietary checksums.
- **Freshness:** grouped messages retain previous values. A source stamp of zero
  means that source has not arrived. A stalled source retains its old stamp;
  the aggregate header is the time of the frame that triggered publication.

## Bridge corrections

- Use the SocketCAN kernel receive timestamp supplied by python-can, rather
  than the later time at which the Python loop publishes the frame. Timestamp
  precision is limited by python-can's floating-point representation.
- Reject CAN FD and oversized payloads before filling the fixed 8-byte ROS
  message. The raw topic still preserves classic-CAN RTR/error/extended flags;
  the dynamics decoder ignores those frame types.
- Service the ROS executor between receive calls so ROS callbacks can run.
  An idle bus can delay callbacks by the existing one-second receive timeout.
- Add explicit DBC unit and ambiguity comments to the ROS message definitions.

## Reproduce verification

Build and source the workspace first. Install the test dependencies in a virtual
environment that can also see the system ROS Python packages:

```bash
sudo apt install python3-venv
python3 -m venv --system-site-packages /tmp/nissan-can-tests
source /tmp/nissan-can-tests/bin/activate
pip install -r tests/requirements.txt
source /opt/ros/humble/setup.bash
source install/setup.bash
ROS_LOCALHOST_ONLY=1 ROS_DOMAIN_ID=177 RMW_IMPLEMENTATION=rmw_cyclonedds_cpp \
  python -m unittest discover -s tests -v
```

The suite checks:

- Regeneration of the complete C decoder and header against the checked-in files.
- **3,252 payloads across all 13 published IDs**, comparing all 78 signals in
  those frames with independent Python cantools decoding. Includes zero, all
  ones, alternating bits, every individual bit and its inverse, and seeded
  random payloads. Also checks frame IDs, DLC constants, and short-buffer rejection.
- All 30 published ROS fields through the actual compiled node, including cached
  values, source timestamps, invalid DLCs, unknown IDs, RTR/error/extended-frame
  rejection, and the zero-timestamp fallback. Inputs are synthetic ROS messages;
  this test does not open or transmit on a CAN interface.
- Bridge timestamp preservation, padding, frame flags and CAN FD rejection.

The same suite is available through `docker build --target test .`. The default
runtime image does not install cantools or the test dependencies. Native ROS
compilation and these tests are separate from the ARM64 container/vehicle test;
see [Jetson deployment](JETSON_DOCKER.md).
