// Read the AS5601 once per second and print the angle in degrees to stdout.
// Wire SDA to P6.4 and SCL to P6.5 with pull-ups.

#include <stdio.h>

#include "MSP432I2C.h"
#include "AS5601.h"

// Run eUSCI_B1 at 100 kHz using the 3 MHz SMCLK.
const eUSCI_I2C_MasterConfig i2cB1Config = {
    EUSCI_B_I2C_CLOCKSOURCE_SMCLK,
    3000000,
    EUSCI_B_I2C_SET_DATA_RATE_100KBPS,
    0,
    EUSCI_B_I2C_NO_AUTO_STOP
};

// Count 32768 ACLK ticks per sample period.
const Timer_A_UpModeConfig upConfig0 = {
    TIMER_A_CLOCKSOURCE_ACLK,
    TIMER_A_CLOCKSOURCE_DIVIDER_1,
    32767,
    TIMER_A_TAIE_INTERRUPT_DISABLE,
    TIMER_A_CCIE_CCR0_INTERRUPT_DISABLE,
    TIMER_A_DO_CLEAR
};

// Initialize the clocks, bus, and timer before sampling the angle.
int main(void){
    MAP_WDT_A_holdTimer();
    MAP_CS_setDCOFrequency(24.0E+6);
    MAP_CS_initClockSignal(CS_SMCLK, CS_DCOCLK_SELECT, CS_CLOCK_DIVIDER_8);
    MAP_CS_initClockSignal(CS_ACLK, CS_REFOCLK_SELECT, CS_CLOCK_DIVIDER_1);

    MSP432I2C I2CB1(EUSCI_B1_BASE, &i2cB1Config, i2c_master);
    AS5601<MSP432I2C*> hall_sensor(&I2CB1);

    MAP_Timer_A_configureUpMode(TIMER_A0_BASE, &upConfig0);
    MAP_Timer_A_startCounter(TIMER_A0_BASE, TIMER_A_UP_MODE);

    while(1){
        // Poll CCR0 so the blocking read and printf run in main.
        while(!MAP_Timer_A_getCaptureCompareInterruptStatus(
            TIMER_A0_BASE, TIMER_A_CAPTURECOMPARE_REGISTER_0,
            TIMER_A_CAPTURECOMPARE_INTERRUPT_FLAG)){}
        MAP_Timer_A_clearCaptureCompareInterrupt(
            TIMER_A0_BASE, TIMER_A_CAPTURECOMPARE_REGISTER_0);

        float angle = hall_sensor.readAngle();
        printf("%.2f deg\n", angle);
    }
}
