/******************************************************************************
RV-3028-C7.h
RV-3028-C7 Arduino Library
Constantin Koch
July 25, 2019
https://github.com/constiko/RV-3028_C7-Arduino_Library

Development environment specifics:
Arduino IDE 1.8.9

This code is released under the [MIT License](http://opensource.org/licenses/MIT).
Please review the LICENSE.md file included with this example. If you have any questions
or concerns with licensing, please contact constantinkoch@outlook.com.
Distributed as-is; no warranty is given.
******************************************************************************/

#include "rv8263c7.h"

using namespace Rv8263c7Enums;

//****************************************************************************//
//
//  Settings and configuration
//
//****************************************************************************//

// Parse the __DATE__ predefined macro to generate date defaults:
// __Date__ Format: MMM DD YYYY (First D may be a space if <10)
// <MONTH>
#define BUILD_MONTH_JAN ((__DATE__[0] == 'J') && (__DATE__[1] == 'a')) ? 1 : 0
#define BUILD_MONTH_FEB (__DATE__[0] == 'F') ? 2 : 0
#define BUILD_MONTH_MAR \
    ((__DATE__[0] == 'M') && (__DATE__[1] == 'a') && (__DATE__[2] == 'r')) ? 3 : 0
#define BUILD_MONTH_APR ((__DATE__[0] == 'A') && (__DATE__[1] == 'p')) ? 4 : 0
#define BUILD_MONTH_MAY \
    ((__DATE__[0] == 'M') && (__DATE__[1] == 'a') && (__DATE__[2] == 'y')) ? 5 : 0
#define BUILD_MONTH_JUN \
    ((__DATE__[0] == 'J') && (__DATE__[1] == 'u') && (__DATE__[2] == 'n')) ? 6 : 0
#define BUILD_MONTH_JUL \
    ((__DATE__[0] == 'J') && (__DATE__[1] == 'u') && (__DATE__[2] == 'l')) ? 7 : 0
#define BUILD_MONTH_AUG ((__DATE__[0] == 'A') && (__DATE__[1] == 'u')) ? 8 : 0
#define BUILD_MONTH_SEP (__DATE__[0] == 'S') ? 9 : 0
#define BUILD_MONTH_OCT (__DATE__[0] == 'O') ? 10 : 0
#define BUILD_MONTH_NOV (__DATE__[0] == 'N') ? 11 : 0
#define BUILD_MONTH_DEC (__DATE__[0] == 'D') ? 12 : 0
#define BUILD_MONTH                                                                               \
    BUILD_MONTH_JAN | BUILD_MONTH_FEB | BUILD_MONTH_MAR | BUILD_MONTH_APR | BUILD_MONTH_MAY |     \
        BUILD_MONTH_JUN | BUILD_MONTH_JUL | BUILD_MONTH_AUG | BUILD_MONTH_SEP | BUILD_MONTH_OCT | \
        BUILD_MONTH_NOV | BUILD_MONTH_DEC
// <DATE>
#define BUILD_DATE_0 ((__DATE__[4] == ' ') ? 0 : (__DATE__[4] - 0x30))
#define BUILD_DATE_1 (__DATE__[5] - 0x30)
#define BUILD_DATE ((BUILD_DATE_0 * 10) + BUILD_DATE_1)
// <YEAR>
#define BUILD_YEAR                                                                                \
    (((__DATE__[7] - 0x30) * 1000) + ((__DATE__[8] - 0x30) * 100) + ((__DATE__[9] - 0x30) * 10) + \
     ((__DATE__[10] - 0x30) * 1))

// Parse the __TIME__ predefined macro to generate time defaults:
// __TIME__ Format: HH:MM:SS (First number of each is padded by 0 if <10)
// <HOUR>
#define BUILD_HOUR_0 ((__TIME__[0] == ' ') ? 0 : (__TIME__[0] - 0x30))
#define BUILD_HOUR_1 (__TIME__[1] - 0x30)
#define BUILD_HOUR ((BUILD_HOUR_0 * 10) + BUILD_HOUR_1)
// <MINUTE>
#define BUILD_MINUTE_0 ((__TIME__[3] == ' ') ? 0 : (__TIME__[3] - 0x30))
#define BUILD_MINUTE_1 (__TIME__[4] - 0x30)
#define BUILD_MINUTE ((BUILD_MINUTE_0 * 10) + BUILD_MINUTE_1)
// <SECOND>
#define BUILD_SECOND_0 ((__TIME__[6] == ' ') ? 0 : (__TIME__[6] - 0x30))
#define BUILD_SECOND_1 (__TIME__[7] - 0x30)
#define BUILD_SECOND ((BUILD_SECOND_0 * 10) + BUILD_SECOND_1)

RV8263::RV8263(void) {}

bool RV8263::begin(TwoWire& wirePort, bool set_24Hour) {
    // We require caller to begin their I2C port, with the speed of their choice
    // external to the library
    //_i2cPort->begin();
    _i2cPort = &wirePort;

    delay(1);
    if (set_24Hour) {
        set24Hour();
        delay(1);
    }

    return true;
}

bool RV8263::setTime(uint8_t sec, uint8_t min, uint8_t hour, uint8_t weekday, uint8_t date,
                     uint8_t month, uint16_t year) {
    _time[TIME_SECONDS] = DECtoBCD(sec);
    _time[TIME_MINUTES] = DECtoBCD(min);
    _time[TIME_HOURS] = DECtoBCD(hour);
    _time[TIME_WEEKDAY] = DECtoBCD(weekday);
    _time[TIME_DATE] = DECtoBCD(date);
    _time[TIME_MONTH] = DECtoBCD(month);
    _time[TIME_YEAR] = DECtoBCD(year - 2000);

    bool status = false;

    if (is12Hour()) {
        set24Hour();
        status = setTime(_time, TIME_ARRAY_LENGTH);
        set12Hour();
    } else {
        status = setTime(_time, TIME_ARRAY_LENGTH);
    }
    return status;
}

// setTime -- Set time and date/day registers of RV8263 (using data array)
bool RV8263::setTime(uint8_t* time, uint8_t len) {
    if (len != TIME_ARRAY_LENGTH)
        return false;

    return writeMultipleRegisters(RV8263_SECONDS, time, len);
}

bool RV8263::setSeconds(uint8_t value) {
    _time[TIME_SECONDS] = DECtoBCD(value);
    return setTime(_time, TIME_ARRAY_LENGTH);
}

bool RV8263::setMinutes(uint8_t value) {
    _time[TIME_MINUTES] = DECtoBCD(value);
    return setTime(_time, TIME_ARRAY_LENGTH);
}

bool RV8263::setHours(uint8_t value) {
    _time[TIME_HOURS] = DECtoBCD(value);
    return setTime(_time, TIME_ARRAY_LENGTH);
}

bool RV8263::setWeekday(uint8_t value) {
    _time[TIME_WEEKDAY] = DECtoBCD(value);
    return setTime(_time, TIME_ARRAY_LENGTH);
}

bool RV8263::setDate(uint8_t value) {
    _time[TIME_DATE] = DECtoBCD(value);
    return setTime(_time, TIME_ARRAY_LENGTH);
}

bool RV8263::setMonth(uint8_t value) {
    _time[TIME_MONTH] = DECtoBCD(value);
    return setTime(_time, TIME_ARRAY_LENGTH);
}

bool RV8263::setYear(uint16_t value) {
    _time[TIME_YEAR] = DECtoBCD(value - 2000);
    return setTime(_time, TIME_ARRAY_LENGTH);
}

// Takes the time from the last build and uses it as the current time
// Works very well as an arduino sketch
bool RV8263::setToCompilerTime() {
    _time[TIME_SECONDS] = DECtoBCD(BUILD_SECOND);
    _time[TIME_MINUTES] = DECtoBCD(BUILD_MINUTE);
    _time[TIME_HOURS] = DECtoBCD(BUILD_HOUR);

    // Build_Hour is 0-23, convert to 1-12 if needed
    if (is12Hour()) {
        uint8_t hour = BUILD_HOUR;

        bool pm = false;

        if (hour == 0)
            hour += 12;
        else if (hour == 12)
            pm = true;
        else if (hour > 12) {
            hour -= 12;
            pm = true;
        }

        _time[TIME_HOURS] = DECtoBCD(hour);  // Load the modified hours

        if (pm == true)
            _time[TIME_HOURS] |= (1 << HOURS_AM_PM);  // Set AM/PM bit if needed
    }

    // Calculate weekday (from here: http://stackoverflow.com/a/21235587)
    // 0 = Sunday, 6 = Saturday
    uint16_t d = BUILD_DATE;
    uint16_t m = BUILD_MONTH;
    uint16_t y = BUILD_YEAR;
    uint16_t weekday =
        (d += m < 3 ? y-- : y - 2, 23 * m / 9 + d + 4 + y / 4 - y / 100 + y / 400) % 7 + 1;
    _time[TIME_WEEKDAY] = DECtoBCD(weekday);

    _time[TIME_DATE] = DECtoBCD(BUILD_DATE);
    _time[TIME_MONTH] = DECtoBCD(BUILD_MONTH);
    _time[TIME_YEAR] = DECtoBCD(BUILD_YEAR - 2000);  //! Not Y2K (or Y2.1K)-proof :(

    return setTime(_time, TIME_ARRAY_LENGTH);
}

// Move the hours, mins, sec, etc registers from RV-3028-C7 into the _time array
// Needs to be called before printing time or date
// We do not protect the GPx registers. They will be overwritten. The user has plenty of RAM if they
// need it.
bool RV8263::updateTime() {
    if (readMultipleRegisters(RV8263_SECONDS, _time, TIME_ARRAY_LENGTH) == false)
        return (false);  // Something went wrong

    // Remove the oscillator stop flag
    _time[TIME_SECONDS] &= ~(1 << SECONDS_OS);

    if (is12Hour())
        _time[TIME_HOURS] &= ~(1 << HOURS_AM_PM);  // Remove this bit from value

    return true;
}

// Returns a pointer to array of chars that are the date in mm/dd/yyyy format because they're weird
char* RV8263::stringDateUSA() {
    static char date[14];  // Max of mm/dd/yyyy with \0 terminator would be 11 but %hhu could be 14
    sprintf(date, "%02hhu/%02hhu/20%02hhu", BCDtoDEC(_time[TIME_MONTH]), BCDtoDEC(_time[TIME_DATE]),
            BCDtoDEC(_time[TIME_YEAR]));

    return (date);
}

// Returns a pointer to array of chars that are the date in dd/mm/yyyy format
char* RV8263::stringDate() {
    static char date[14];  // Max of mm/dd/yyyy with \0 terminator would be 11 but %hhu could be 14
    sprintf(date, "%02hhu/%02hhu/20%02hhu", BCDtoDEC(_time[TIME_DATE]), BCDtoDEC(_time[TIME_MONTH]),
            BCDtoDEC(_time[TIME_YEAR]));
    return (date);
}

// Returns a pointer to array of chars that represents the time in hh:mm:ss format
// Adds AM/PM if in 12 hour mode
char* RV8263::stringTime() {
    static char time[14];  // Max of hh:mm:ssXM with \0 terminator would be 11 but %hhu could be 14

    if (is12Hour() == true) {
        char half = 'A';
        if (isPM())
            half = 'P';

        sprintf(time, "%02hhu:%02hhu:%02hhu%cM", BCDtoDEC(_time[TIME_HOURS]),
                BCDtoDEC(_time[TIME_MINUTES]), BCDtoDEC(_time[TIME_SECONDS]), half);
    } else
        sprintf(time, "%02hhu:%02hhu:%02hhu", BCDtoDEC(_time[TIME_HOURS]),
                BCDtoDEC(_time[TIME_MINUTES]), BCDtoDEC(_time[TIME_SECONDS]));

    return (time);
}

char* RV8263::stringTimeStamp() {
    static char timeStamp[31];  // Max of yyyy-mm-ddThh:mm:ss.ss with \0 terminator
                                // would be 25 but %hhu could be 3 instead of 2 so 31

    if (is12Hour() == true) {
        char half = 'A';
        if (isPM())
            half = 'P';

        sprintf(timeStamp, "20%02hhu-%02hhu-%02hhu  %02hhu:%02hhu:%02hhu%cM",
                BCDtoDEC(_time[TIME_YEAR]), BCDtoDEC(_time[TIME_MONTH]), BCDtoDEC(_time[TIME_DATE]),
                BCDtoDEC(_time[TIME_HOURS]), BCDtoDEC(_time[TIME_MINUTES]),
                BCDtoDEC(_time[TIME_SECONDS]), half);
    } else
        sprintf(timeStamp, "20%02hhu-%02hhu-%02hhu  %02hhu:%02hhu:%02hhu",
                BCDtoDEC(_time[TIME_YEAR]), BCDtoDEC(_time[TIME_MONTH]), BCDtoDEC(_time[TIME_DATE]),
                BCDtoDEC(_time[TIME_HOURS]), BCDtoDEC(_time[TIME_MINUTES]),
                BCDtoDEC(_time[TIME_SECONDS]));

    return (timeStamp);
}

bool RV8263::getOscillatorStopFlag() {
    return readBit(RV8263_SECONDS, SECONDS_OS);
}

uint8_t RV8263::getSeconds() {
    return BCDtoDEC(_time[TIME_SECONDS]);
}

uint8_t RV8263::getMinutes() {
    return BCDtoDEC(_time[TIME_MINUTES]);
}

uint8_t RV8263::getHours() {
    return BCDtoDEC(_time[TIME_HOURS]);
}

uint8_t RV8263::getWeekday() {
    return BCDtoDEC(_time[TIME_WEEKDAY]);
}

uint8_t RV8263::getDate() {
    return BCDtoDEC(_time[TIME_DATE]);
}

uint8_t RV8263::getMonth() {
    return BCDtoDEC(_time[TIME_MONTH]);
}

uint16_t RV8263::getYear() {
    return BCDtoDEC(_time[TIME_YEAR]) + 2000;
}

// Returns true if RTC has been configured for 12 hour mode
bool RV8263::is12Hour() {
    uint8_t controlRegister2 = readRegister(RV8263_CTRL1);
    return (controlRegister2 & (1 << CTRL1_12_24));
}

// Returns true if RTC has PM bit set and 12Hour bit set
bool RV8263::isPM() {
    uint8_t hourRegister = readRegister(RV8263_HOURS);
    if (is12Hour() && (hourRegister & (1 << HOURS_AM_PM)))
        return (true);
    return (false);
}

// Configure RTC to output 1-12 hours
// Converts any current hour setting to 12 hour
void RV8263::set12Hour() {
    // Do we need to change anything?
    if (is12Hour() == false) {
        uint8_t hour = BCDtoDEC(readRegister(RV8263_HOURS));  // Get the current hour in the RTC

        // Set the 12/24 hour bit
        uint8_t setting = readRegister(RV8263_CTRL1);
        setting |= (1 << CTRL1_12_24);
        writeRegister(RV8263_CTRL1, setting);

        // Take the current hours and convert to 12, complete with AM/PM bit
        bool pm = false;

        if (hour == 0)
            hour += 12;
        else if (hour == 12)
            pm = true;
        else if (hour > 12) {
            hour -= 12;
            pm = true;
        }

        hour = DECtoBCD(hour);  // Convert to BCD

        if (pm == true)
            hour |= (1 << HOURS_AM_PM);  // Set AM/PM bit if needed

        writeRegister(RV8263_HOURS, hour);  // Record this to hours register
    }
}

// Configure RTC to output 0-23 hours
// Converts any current hour setting to 24 hour
void RV8263::set24Hour() {
    // Do we need to change anything?
    if (is12Hour() == true) {
        // Not sure what changing the CTRL2 register will do to hour register so let's get a copy
        uint8_t hour = readRegister(RV8263_HOURS);  // Get the current 12 hour formatted time in BCD
        bool pm = false;
        if (hour & (1 << HOURS_AM_PM))  // Is the AM/PM bit set?
        {
            pm = true;
            hour &= ~(1 << HOURS_AM_PM);  // Clear the bit
        }

        // Change to 24 hour mode
        uint8_t setting = readRegister(RV8263_CTRL1);
        setting &= ~(1 << CTRL1_12_24);  // Clear the 12/24 hr bit
        writeRegister(RV8263_CTRL1, setting);

        // Given a BCD hour in the 1-12 range, make it 24
        hour = BCDtoDEC(hour);  // Convert core of register to DEC

        if (pm == true)
            hour += 12;  // 2PM becomes 14
        if (hour == 12)
            hour = 0;  // 12AM stays 12, but should really be 0
        if (hour == 24)
            hour = 12;  // 12PM becomes 24, but should really be 12

        hour = DECtoBCD(hour);  // Convert to BCD

        writeRegister(RV8263_HOURS, hour);  // Record this to hours register
    }
}

/*********************************
mode is a bitmask to set which time registers should match on alarm:
1 means disabled, 0 means enabled
bit 0: seconds
bit 1: minutes
bit 2: hours
bit 3: date
bit 4: weekday
********************************/
void RV8263::enableAlarmInterrupt(uint8_t sec, uint8_t min, uint8_t hour, uint8_t date,
                                  uint8_t weekday, uint8_t mode) {
    // disable Alarm Interrupt to prevent accidental interrupts during configuration
    disableAlarmInterrupt();
    clearAlarmInterruptFlag();

    // ENHANCEMENT: Add Alarm in 12 hour mode
    set24Hour();

    // Write alarm settings in registers 0x07 to 0x09
    uint8_t alarmTime[5];
    alarmTime[0] = DECtoBCD(sec);   // seconds
    alarmTime[1] = DECtoBCD(min);   // minutes
    alarmTime[2] = DECtoBCD(hour);  // hours
    alarmTime[3] = DECtoBCD(date);  // date or weekday
    alarmTime[4] = DECtoBCD(weekday);
    // shift alarm enable bits
    if (mode > 0b11111)
        mode = 0b11111;  // 0 to 31 is valid
    if (mode & 0b00001)
        alarmTime[0] |= 1 << SECONDSALM_AE_S;
    if (mode & 0b00010)
        alarmTime[1] |= 1 << MINUTESALM_AE_M;
    if (mode & 0b00100)
        alarmTime[2] |= 1 << HOURSALM_AE_H;
    if (mode & 0b01000)
        alarmTime[3] |= 1 << DATEALM_AE_D;
    if (mode & 0b10000)
        alarmTime[4] |= 1 << WEEKDAYALM_AE_W;
    // Write registers
    writeMultipleRegisters(RV8263_SECONDS_ALM, alarmTime, 5);

    // enable Alarm Interrupt
    enableAlarmInterrupt();
}

void RV8263::enableAlarmInterrupt() {
    setBit(RV8263_CTRL2, CTRL2_AIE);
}

// Only disables the interrupt (not the alarm flag)
void RV8263::disableAlarmInterrupt() {
    clearBit(RV8263_CTRL2, CTRL2_AIE);
}

bool RV8263::readAlarmInterruptFlag() {
    return readBit(RV8263_CTRL2, CTRL6_AF);
}

void RV8263::clearAlarmInterruptFlag() {
    clearBit(RV8263_CTRL2, CTRL6_AF);
}

void RV8263::getAlarmTime(uint8_t* sec, uint8_t* min, uint8_t* hour, uint8_t* date,
                          uint8_t* weekday) {
    uint8_t alarmTime[5];

    readMultipleRegisters(RV8263_SECONDS_ALM, alarmTime, 5);

    *sec = BCDtoDEC(alarmTime[0] & 0b01111111);
    *min = BCDtoDEC(alarmTime[1] & 0b01111111);
    *hour = BCDtoDEC(alarmTime[2] & 0b00111111);
    *date = BCDtoDEC(alarmTime[3] & 0b00111111);
    *weekday = BCDtoDEC(alarmTime[4] & 0b00000111);
}

/*********************************
Countdown Timer Interrupt
********************************/
void RV8263::setTimer(bool timer_int_pulse, timer_frequency_t timer_frequency, uint8_t timer_value,
                      bool set_interrupt, bool start_timer) {
    disableTimer();
    disableTimerInterrupt();
    clearTimerInterruptFlag();

    writeRegister(RV8263_TIMERVAL, timer_value);

    uint8_t timermode_val = readRegister(RV8263_TIMERMODE);
    // pulse or interval mode
    if (timer_int_pulse) {
        timermode_val |= 1 << TIMERMODE_TI_TP;
    } else {
        timermode_val &= ~(1 << TIMERMODE_TI_TP);
    }

    // timer frequency
    // clear frequency bits
    timermode_val &= ~(1 << TIMERMODE_TD3 | 1 << TIMERMODE_TD4);
    // set both bits to requested frequency
    timermode_val |= ((uint8_t)timer_frequency) << TIMERMODE_TD3;

    if (set_interrupt) {
        enableTimerInterrupt();
    }
    if (start_timer) {
        timermode_val |= (1 << TIMERMODE_TE);
    }
    writeRegister(RV8263_TIMERMODE, timermode_val);
}

void RV8263::enableTimerInterrupt() {
    setBit(RV8263_TIMERMODE, TIMERMODE_TIE);
}

void RV8263::disableTimerInterrupt() {
    clearBit(RV8263_TIMERMODE, TIMERMODE_TIE);
}

bool RV8263::readTimerInterruptFlag() {
    return readBit(RV8263_CTRL2, CTRL2_TF);
}

void RV8263::clearTimerInterruptFlag() {
    clearBit(RV8263_CTRL2, CTRL2_TF);
}

void RV8263::enableTimer() {
    setBit(RV8263_TIMERMODE, TIMERMODE_TE);
}

void RV8263::disableTimer() {
    clearBit(RV8263_TIMERMODE, TIMERMODE_TE);
}

/*********************************
FOR INTERNAL USE
********************************/
uint8_t RV8263::BCDtoDEC(uint8_t val) {
    return ((val / 0x10) * 10) + (val % 0x10);
}

// BCDtoDEC -- convert decimal to binary-coded decimal (BCD)
uint8_t RV8263::DECtoBCD(uint8_t val) {
    return ((val / 10) * 0x10) + (val % 10);
}

uint8_t RV8263::readRegister(uint8_t addr) {
    _i2cPort->beginTransmission(RV8263_ADDR);
    _i2cPort->write(addr);
    _i2cPort->endTransmission();

    _i2cPort->requestFrom(RV8263_ADDR, (uint8_t)1);
    if (_i2cPort->available()) {
        return _i2cPort->read();
    } else {
        return (0xFF);  // Error
    }
}

bool RV8263::writeRegister(uint8_t addr, uint8_t val) {
    _i2cPort->beginTransmission(RV8263_ADDR);
    _i2cPort->write(addr);
    _i2cPort->write(val);
    if (_i2cPort->endTransmission() != 0)
        return (false);  // Error: Sensor did not ack
    return (true);
}

bool RV8263::readMultipleRegisters(uint8_t addr, uint8_t* dest, uint8_t len) {
    _i2cPort->beginTransmission(RV8263_ADDR);
    _i2cPort->write(addr);
    if (_i2cPort->endTransmission() != 0)
        return (false);  // Error: Sensor did not ack

    _i2cPort->requestFrom(RV8263_ADDR, len);
    for (uint8_t i = 0; i < len; i++) {
        dest[i] = _i2cPort->read();
    }

    return (true);
}

bool RV8263::writeMultipleRegisters(uint8_t addr, uint8_t* values, uint8_t len) {
    _i2cPort->beginTransmission(RV8263_ADDR);
    _i2cPort->write(addr);
    for (uint8_t i = 0; i < len; i++) {
        _i2cPort->write(values[i]);
    }

    if (_i2cPort->endTransmission() != 0)
        return (false);  // Error: Sensor did not ack
    return (true);
}

void RV8263::reset() {
    uint8_t reset_byte = 1 << CTRL1_SR3;
    reset_byte |= 1 << CTRL1_SR4;
    reset_byte |= 1 << CTRL1_SR6;
    writeRegister(RV8263_CTRL1, reset_byte);
}

void RV8263::setBit(uint8_t reg_addr, uint8_t bit_num) {
    uint8_t value = readRegister(reg_addr);
    value |= (1 << bit_num);  // Set the bit
    writeRegister(reg_addr, value);
}

void RV8263::clearBit(uint8_t reg_addr, uint8_t bit_num) {
    uint8_t value = readRegister(reg_addr);
    value &= ~(1 << bit_num);  // Clear the bit
    writeRegister(reg_addr, value);
}

bool RV8263::readBit(uint8_t reg_addr, uint8_t bit_num) {
    uint8_t value = readRegister(reg_addr);
    value &= (1 << bit_num);
    return value;
}
