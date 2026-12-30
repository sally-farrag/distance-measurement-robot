# Wiring

Target board: Arduino Uno (or Nano with the same pin numbers).

## Pin table

| Function | Arduino pin | Connects to | Notes |
| --- | --- | --- | --- |
| Ultrasonic trigger | D7 | HC-SR04 `Trig` | |
| Ultrasonic echo | D8 | HC-SR04 `Echo` | 5 V output; use a divider on a 3.3 V board |
| Servo signal | D9 | SG90 `PWM` | Signal only; power the servo from 5 V, not from the Arduino's 3.3 V pin |
| Motor left forward | D12 | L298N `IN1` | |
| Motor left back | A1 | L298N `IN2` | Used as a digital pin |
| Motor right forward | A2 | L298N `IN3` | |
| Motor right back | A3 | L298N `IN4` | |
| Status LED | D13 | built-in LED | Lit while the path is blocked |

The L298N's `ENA` and `ENB` jumpers stay fitted: the sketch drives the motors
at full speed and only changes direction, so no PWM is used.

## Mounting

The ultrasonic sensor goes on the servo horn, pointing forward, with nothing
within about 15 cm of it. The HC-SR04 has a wide cone (roughly 15 degrees), so
a wide chassis will see its own body at the extremes of the sweep: keep the
sensor ahead of the front edge, and if 20 or 160 degrees always read short,
narrow `SCAN_MIN_DEG` and `SCAN_MAX_DEG`.

## Power

| Rail | Feeds | Requirement |
| --- | --- | --- |
| 5 V | HC-SR04, servo | servo stalls draw ~700 mA, so a separate 5 V supply is safer than the Arduino regulator |
| 7-12 V | L298N motor supply | battery pack; keep the grounds tied to the Arduino's |

A 100 uF capacitor across the servo's 5 V and ground stops the brownouts that
otherwise reset the board every time the servo starts moving.

## Safety

Test with the wheels off the ground first. The robot only looks forward: it
has no side or rear sensors, and it will reverse into nothing - it never
reverses - but it can turn into a wall while choosing a new direction.
