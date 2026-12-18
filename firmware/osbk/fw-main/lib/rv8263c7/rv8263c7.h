/******************************************************************************
RV-3028-C7.h
RV-3028-C7 Arduino Library
Constantin Koch
July 25, 2019
https://github.com/constiko/RV-3028_C7-Arduino_Library

Resources:
Uses Wire.h for I2C operation

Development environment specifics:
Arduino IDE 1.8.9

This code is released under the [MIT License](http://opensource.org/licenses/MIT).
Please review the LICENSE.md file included with this example. If you have any questions
or concerns with licensing, please contact constantinkoch@outlook.com.
Distributed as-is; no warranty is given.
******************************************************************************/

#pragma once

#if (ARDUINO >= 100)
#include "Arduino.h"
#else
#include "WProgram.h"
#endif

#include <Wire.h>

// The 7-bit I2C ADDRESS of the RV8263
#define RV8263_ADDR (uint8_t)0x51

// REGISTERS
// Clock registers
#define RV8263_SECONDS 0x04
#define RV8263_MINUTES 0x05
#define RV8263_HOURS 0x06
// Calendar registers
#define RV8263_WEEKDAY 0x08
#define RV8263_DATE 0x07
#define RV8263_MONTHS 0x09
#define RV8263_YEARS 0x0A

// Alarm registers
#define RV8263_SECONDS_ALM 0x0B
#define RV8263_MINUTES_ALM 0x0C
#define RV8263_HOURS_ALM 0x0D
#define RV8263_DATE_ALM 0x0E
#define RV8263_WEEKDAY_ALM 0x0F

// Countdown Timer registers
#define RV8263_TIMERVAL 0x10
#define RV8263_TIMERMODE 0x11

// Configuration registers
#define RV8263_CTRL1 0x00
#define RV8263_CTRL2 0x01

// RAM registers
#define RV8263_USER_RAM1 0x03

// BITS IN IMPORTANT REGISTERS

// Bits in Control1 Register
#define CTRL1_TEST 7
#define CTRL1_SR6 6
#define CTRL1_STOP 5
#define CTRL1_SR4 4
#define CTRL1_SR3 3
#define CTRL1_CIE 2
#define CTRL1_12_24 1
#define CTRL1_CAP 0

// Bits in Control2 Register
#define CTRL2_AIE 7
#define CTRL6_AF 6
#define CTRL2_MI 5
#define CTRL2_HMI 4
#define CTRL2_TF 3
#define CTRL2_FD2 2
#define CTRL2_FD1 1
#define CTRL2_FD0 0

// Bits in Seconds register
#define SECONDS_OS 7

// Bits in Hours register
#define HOURS_AM_PM 5

// Bits in Alarm registers
#define SECONDSALM_AE_S 7
#define MINUTESALM_AE_M 7
#define HOURSALM_AE_H 7
#define DATEALM_AE_D 7
#define WEEKDAYALM_AE_W 7

// Bits in Timermode register
#define TIMERMODE_TI_TP 0
#define TIMERMODE_TIE 1
#define TIMERMODE_TE 2
#define TIMERMODE_TD3 3
#define TIMERMODE_TD4 4

// Clock frequency
#define FD_CLKOUT_32k 0b000    // 32.768 kHz – Default value on delivery
#define FD_CLKOUT_8192 0b001   // 8192 Hz
#define FD_CLKOUT_1024 0b010   // 1024 Hz
#define FD_CLKOUT_64 0b011     // 64 Hz
#define FD_CLKOUT_32 0b100     // 32 Hz
#define FD_CLKOUT_1 0b101      // 1 Hz
#define FD_CLKOUT_TIMER 0b110  // Predefined periodic countdown timer interrupt
#define FD_CLKOUT_LOW 0b111    // CLKOUT = LOW

#define TIME_ARRAY_LENGTH 7  // Total number of writable values in device

namespace Rv8263c7Enums {
enum TimeOrder {
    TIME_SECONDS,  // 0
    TIME_MINUTES,  // 1
    TIME_HOURS,    // 2
    TIME_DATE,     // 3
    TIME_WEEKDAY,  // 4
    TIME_MONTH,    // 5
    TIME_YEAR,     // 6
};

typedef enum {
    TIMER_4096KHZ,
    TIMER_64HZ,
    TIMER_1HZ,
    TIMER_1_60_HZ  // 1/60 Hz
} timer_frequency_t;
}  // namespace Rv8263c7Enums

class RV8263 {
   public:
    RV8263(void);

    bool begin(TwoWire& wirePort = Wire, bool set_24Hour = true);

    bool setTime(uint8_t sec, uint8_t min, uint8_t hour, uint8_t weekday, uint8_t date,
                 uint8_t month, uint16_t year);
    bool setTime(uint8_t* time, uint8_t len);
    bool setSeconds(uint8_t value);
    bool setMinutes(uint8_t value);
    bool setHours(uint8_t value);
    bool setWeekday(uint8_t value);
    bool setDate(uint8_t value);
    bool setMonth(uint8_t value);
    bool setYear(uint16_t value);
    bool setToCompilerTime();  // Uses the hours, mins, etc from compile time to set RTC

    bool updateTime();  // Update the local array with the RTC registers

    char* stringDateUSA();    // Return date in mm-dd-yyyy
    char* stringDate();       // Return date in dd-mm-yyyy
    char* stringTime();       // Return time hh:mm:ss with AM/PM if in 12 hour mode
    char* stringTimeStamp();  // Return timeStamp in ISO 8601 format yyyy-mm-ddThh:mm:ss

    bool getOscillatorStopFlag();

    uint8_t getSeconds();
    uint8_t getMinutes();
    uint8_t getHours();
    uint8_t getWeekday();
    uint8_t getDate();
    uint8_t getMonth();
    uint16_t getYear();

    bool is12Hour();  // Returns true if 12hour bit is set
    bool isPM();      // Returns true if is12Hour and PM bit is set
    void set12Hour();
    void set24Hour();

    void enableAlarmInterrupt(uint8_t sec, uint8_t min, uint8_t hour, uint8_t date, uint8_t weekday,
                              uint8_t mode);
    void enableAlarmInterrupt();
    void disableAlarmInterrupt();
    bool readAlarmInterruptFlag();
    void clearAlarmInterruptFlag();

    void getAlarmTime(uint8_t* sec, uint8_t* min, uint8_t* hour, uint8_t* date, uint8_t* weekday);

    void setTimer(bool timer_int_pulse, Rv8263c7Enums::timer_frequency_t timer_frequency,
                  uint8_t timer_value, bool setInterrupt, bool start_timer);
    void enableTimer();
    void disableTimer();
    void enableTimerInterrupt();
    void disableTimerInterrupt();
    bool readTimerInterruptFlag();
    void clearTimerInterruptFlag();

    // void clearInterrupts();

    // Values in RTC are stored in Binary Coded Decimal. These functions convert to/from Decimal
    uint8_t BCDtoDEC(uint8_t val);
    uint8_t DECtoBCD(uint8_t val);

    uint8_t readRegister(uint8_t addr);
    bool writeRegister(uint8_t addr, uint8_t val);
    bool readMultipleRegisters(uint8_t addr, uint8_t* dest, uint8_t len);
    bool writeMultipleRegisters(uint8_t addr, uint8_t* values, uint8_t len);

    void reset();

    void setBit(uint8_t reg_addr, uint8_t bit_num);
    void clearBit(uint8_t reg_addr, uint8_t bit_num);
    bool readBit(uint8_t reg_addr, uint8_t bit_num);

   private:
    uint8_t _time[TIME_ARRAY_LENGTH];
    TwoWire* _i2cPort;
};
