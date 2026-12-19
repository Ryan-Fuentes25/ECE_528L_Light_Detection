/**
 * @file main.c
 *
 * @brief Main source code for the Light_Detection (I2C) program.
 *
 * This file contains the main entry point for the Light_Detection (I2C) program.
 *
 * It establishes communication with the following peripheral using I2C to demonstrate light detection:
 *  - OPT3001 Ambient Light Sensor (TI BP-BASSENSORSMKII BoosterPack)
 *
 * The following Timer_A modules are used in this lab:
 *  - Timer_A0: Used to generate PWM signals that will be used to drive the DC motors
 *  - Timer_A1: Used to generate periodic interrupts at a specified rate (1 kHz)
 *
 * @author Ryan Fuentes
 */

#include <stdint.h>
#include <math.h>
#include "msp.h"

#include "inc/Clock.h"
#include "inc/CortexM.h"
#include "inc/GPIO.h"
#include "inc/EUSCI_A0_UART.h"
#include "inc/Motor.h"
#include "inc/Timer_A1_Interrupt.h"
#include "inc/OPT3001.h"

// Enable DEBUG_ACTIVE to view the output of the printf statements
#define DEBUG_ACTIVE    1

// Initialize lux threshold. Must be modified based on light intensity
// (Task: the motors stop when the lux is below this value)
#define LUX_THRESHOLD 5000

// Task: lux value where the motors reach their top speed
// (change this to the max lux you measured with the flashlight)
#define LUX_UPPER_LIMIT 26000

// Task: slowest duty cycle once the motors start (25%) and the
// fastest allowed duty cycle (70% of 15000 = 10500)
#define DUTY_CYCLE_MIN 3750
#define DUTY_CYCLE_MAX 10500

// Declare struct for the light sensor
OPT3001_Result Light;

// Declare global variable to store lux value
static double lux = 0;

// Declare global variable to indicate that lux has been measured by the light sensor
static uint8_t lux_done = 0;

// Set initial duty cycle of the left wheel to 25%
static uint16_t Duty_Cycle_Left = 3750;

// Set initial duty cycle of the right wheel to 25%
static uint16_t Duty_Cycle_Right = 3750;

/**
 * @brief This function samples the OPT3001 Ambient Light Sensor and calculates the lux.
 *
 * @param None
 *
 * @return None
 */
void Sample_Light_Sensor();

/**
 * @brief This function maps the measured lux to a motor duty cycle.
 *
 * The duty cycle goes up in a straight line from DUTY_CYCLE_MIN (at LUX_THRESHOLD)
 * to DUTY_CYCLE_MAX (at LUX_UPPER_LIMIT). Any lux above LUX_UPPER_LIMIT is
 * clamped, so the duty cycle never goes over DUTY_CYCLE_MAX (70%).
 *
 * @param lux_value The measured lux value.
 *
 * @return The duty cycle (0 to 15000 counts) to use for the motors.
 */
uint16_t Map_Lux_To_Duty_Cycle(double lux_value);

/**
 * @brief This function controls the motor speed based on the measured lux.
 *
 * If the lux is below LUX_THRESHOLD, the motors stop. Otherwise, the motors move
 * forward and the speed increases gradually as the lux increases (max duty cycle is 70%).
 *
 * @param None
 *
 * @return None
 */
void Controller_1();

/**
 * @brief User-defined function executed by Timer A1 using a periodic interrupt.
 *
 * @param None
 *
 * @return None
 */
void Timer_A1_Periodic_Task(void);

int main(void)
{
    // Initialize the 48 MHz Clock
    Clock_Init48MHz();

    // Ensure that interrupts are disabled during initialization
    DisableInterrupts();

    // Initialize the built-in red LED and the RGB LEDs
    LED1_Init();
    LED2_Init();

    // Initialize the chassis board LEDs
    Chassis_Board_LEDs_Init();

    // Initialize EUSCI_A0_UART to use the printf function
    EUSCI_A0_UART_Init_Printf();

    // Initialize Timer A1 with interrupts enabled and an interrupt rate of 1 kHz
    Timer_A1_Interrupt_Init(&Timer_A1_Periodic_Task, TIMER_A1_INT_CCR0_VALUE);

    // Initialize the DC motors
    Motor_Init();

    // Initialize I2C using EUSCI_B1 module
    EUSCI_B1_I2C_Init();

    P8->OUT |= 0x01;

    // Initialize the OPT3001 Ambient Light Sensor
    OPT3001_Init();

    P8->OUT &= ~0x01;

    // Enable the interrupts used by the timer modules and other peripherals
    EnableInterrupts();

    while(1)
    {
        Sample_Light_Sensor();

#ifdef DEBUG_ACTIVE
        printf("\nLight Sensor Exponent: %d\n", Light.Exponent);
        printf("Light Sensor Mantissa: %d\n", Light.Result);
        printf("Light Sensor Lux: %f\n\n", lux);
        Clock_Delay1ms(100);
#endif
    }
}

void Controller_1()
{
    // Too dark, so stop the motors
    if (lux < LUX_THRESHOLD)
    {
        Motor_Stop();
    }

    else
    {
        // More light = faster motors (both wheels use the same speed)
        Duty_Cycle_Left = Map_Lux_To_Duty_Cycle(lux);
        Duty_Cycle_Right = Duty_Cycle_Left;

        Motor_Forward(Duty_Cycle_Left, Duty_Cycle_Right);
    }
}

uint16_t Map_Lux_To_Duty_Cycle(double lux_value)
{
    // Don't let the lux go past the upper limit so the duty cycle stays at 70% max
    if (lux_value > LUX_UPPER_LIMIT)
    {
        lux_value = LUX_UPPER_LIMIT;
    }

    // Figure out how far we are between the threshold and upper limit (0.0 to 1.0)
    double fraction = (lux_value - LUX_THRESHOLD) / (LUX_UPPER_LIMIT - LUX_THRESHOLD);

    // Scale that fraction between the min and max duty cycle
    double duty = DUTY_CYCLE_MIN + fraction * (DUTY_CYCLE_MAX - DUTY_CYCLE_MIN);

    return (uint16_t)duty;
}

void Timer_A1_Periodic_Task(void)
{
    Controller_1();
}

void Sample_Light_Sensor()
{
    Light = OPT3001_Read_Light();
    lux = (0.01) * (pow(2, Light.Exponent)) * (Light.Result);
}
