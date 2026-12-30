# Distance Measurement Robot

An Arduino robot that measures the distance to whatever is in front of it with
an HC-SR04 ultrasonic sensor mounted on a servo, sweeps that sensor across the
front to build a simple range profile, and drives itself around obstacles by
heading toward the direction with the most room.

**What it does not handle:** obstacles below the sensor cone or beside the robot, soft
surfaces that absorb the echo, and any turn it cannot complete on the surface it is driving
on, because the turn is timed rather than measured.

**This is firmware for physical hardware.** It compiles cleanly, but it has not
been run on a robot.

## Build status

| Check | Result |
| --- | --- |
| Compiles for Arduino Uno (`arduino:avr:uno`) | Yes, with arduino-cli 1.6.1, arduino:avr 1.8.8 and Servo 1.3.0 |
| Flash used | 4,664 bytes (14% of 32,256) |
| RAM used | 265 bytes (12% of 2,048) |
| Libraries | `Servo` only, which ships with the Arduino IDE |
| Run on hardware | No |

## How it works

1. The servo sweeps from 20 to 160 degrees in 20-degree steps.
2. At each angle the distance is measured three times and the middle value is
   kept, so one bad echo cannot steer the robot.
3. If the way ahead is at least 30 cm clear, it drives forward for 400 ms and
   scans again.
4. If it is blocked, it turns toward the angle with the largest clearance and
   then scans again.
5. Distances are printed to the serial monitor at 9600 baud.

```
 20°   40°   60°   80°  90°  100° 120° 140° 160°
  |     |     |     |    |    |    |    |    |
  120   118    95    40   28   35    90   115  122   cm
                                     ▲
                            blocked ahead at 28 cm,
                            clearest direction is 160°
```

The scan is a range profile, not a map: it is a single row of distances at one
height, which is enough to pick a direction and not enough to plan a route.

## Wiring

See [WIRING.md](WIRING.md). In short:

| Part | Pins |
| --- | --- |
| HC-SR04 ultrasonic | trig D7, echo D8 |
| SG90 servo signal | D9 |
| L298N motor driver | D12, A1, A2, A3 |
| Status LED | D13 (lit while blocked) |

## Getting it running

```bash
# Arduino IDE: open firmware/distance_robot/distance_robot.ino
# or from the command line:
arduino-cli lib install Servo
arduino-cli compile --fqbn arduino:avr:uno firmware/distance_robot
arduino-cli upload  --fqbn arduino:avr:uno -p /dev/ttyUSB0 firmware/distance_robot
```

Then open the serial monitor at 9600 baud. You should see `ahead: NN cm` lines
and, when something is in the way, a full angle-by-angle table.

## What it does not claim

* **No hardware run.** The sketch compiles; it has not driven a real chassis.
  Servo timing, motor direction and the 30 cm safety distance all depend on
  the actual build and will need adjusting.
* **No accuracy figure for the sensor.** HC-SR04 is quoted by its
  manufacturer at a few millimetres in good conditions; nothing here measures
  that, and soft or angled surfaces will read short or fail entirely.
* **Not a mapping robot.** There is no SLAM, no odometry and no memory of
  where it has been. It re-scans the same arc every cycle.
* **The turn is timed, not measured.** `turnTo()` pulses the motors for a
  duration proportional to the angle. Without wheel encoders that turn will
  drift, and it should be calibrated on the real robot.

## Layout

```
firmware/distance_robot/distance_robot.ino   scanning, decision, motors, telemetry
WIRING.md                                    pin table and power notes
```

## Licence

MIT, see `LICENSE`.
