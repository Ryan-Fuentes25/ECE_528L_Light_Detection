# ECE 528/L - Robotics and Embedded Systems with Lab
**CSU Northridge**

**Department of Electrical and Computer Engineering**

## Light Detection (I2C)
The Light Detection (I2C) lab interfaces with the following:
* Pololu Gearmotor with Encoder - [Product Link](https://www.pololu.com/product/3675)
* OPT3001 Ambient Light Sensor - TI BP-BASSENSORSMKII BoosterPack - [Product Link](https://www.ti.com/tool/BP-BASSENSORSMKII)

## Overview

In Lab 5, I used the MSP432 to control both motors based on how much light reached the OPT3001 sensor. The MSP432 reads the sensor over I2C, converts the reading to lux, and adjusts the pulse-width modulation (PWM) duty cycle for both motors.

## Components Used

- MSP432 microcontroller
- TI BP-BASSENSORSMKII BoosterPack with the OPT3001 ambient light sensor
- Two Pololu gearmotors with encoders
- Flashlight to vary the light intensity

## Analysis and Results

The OPT3001 runs continuously with a 100 ms conversion time and automatic range selection. The program converts the exponent and mantissa from the sensor's result register into lux using `lux = 0.01 × 2^exponent × mantissa`.

The table shows the commands calculated from the control logic in [main.c](ece528L_light_detection/main.c) for sample inputs.

| Light level | Motor command | PWM duty cycle per motor |
| ---: | --- | ---: |
| 4,999 lux | Stop | 0% |
| 5,000 lux | Forward | 25% |
| 15,500 lux | Forward | 47.5% |
| 26,000 lux | Forward | 70% |
| 30,000 lux | Forward | 70% |

The largest change occurs at 5,000 lux, where both motors go from stopped to 25% duty cycle. Above that threshold, each additional 1,000 lux adds about 2.14 percentage points until the duty cycle reaches 70%. Increasing the light beyond 26,000 lux has no further effect on the motor command.

## Known Issues or Limitations

- The program uses the same threshold to start and stop the motors. If the reading fluctuates around 5,000 lux, the motors can repeatedly start and stop.
- Both motors receive the same PWM duty cycle. The control loop does not use encoder feedback to correct differences in wheel speed, so the robot can drift even when both commands match.

## References

- Texas Instruments, [OPT3001 Ambient Light Sensor datasheet](https://www.ti.com/lit/ds/symlink/opt3001.pdf)
- Texas Instruments, [MSP432P4xx Technical Reference Manual](https://www.ti.com/lit/ug/slau356i/slau356i.pdf)
- CSUN ECE 528/L, [Light Detection lab template](https://github.com/csun-ece-528-fall26/ECE_528L_Light_Detection)
