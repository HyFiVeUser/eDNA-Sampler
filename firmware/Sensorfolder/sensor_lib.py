import time
import machine

# Setup for motor control, running only the first motor for 40 minutes 
WAIT_BEFORE_START_S = 5      # Wait before starting motors
MOTOR_1_RUN_TIME_S = 2400    # Motor 1 runs for 40 minutes
MOTOR_2_RUN_TIME_S = 0    # Motor 2 not used
MOTOR_1_PIN = 11
MOTOR_2_PIN = 10


class SensorClass:
    def __init__(self):
        self.cycle = 0
        self.startTime = time.ticks_ms()
        self.stateMotor1 = 0
        self.prevStateMotor1 = 0
        self.stateMotor2 = 0
        self.prevStateMotor2 = 0
        # Create PWM objects once
        self.m1 = machine.PWM(machine.Pin(MOTOR_1_PIN))
        self.m1.freq(50)
        self.m1.duty_u16(0)
        self.m2 = machine.PWM(machine.Pin(MOTOR_2_PIN))
        self.m2.freq(50)
        self.m2.duty_u16(0)

    def SensorPrep(self):
        pass

    def StopMotor(self, motorId):
        if motorId == 1 and self.stateMotor1 == 1:
            print("Stop motor 1")
            self.stateMotor1 = 0
            self.m1.duty_u16(0)
        elif motorId == 2 and self.stateMotor2 == 1:
            print("Stop motor 2")
            self.stateMotor2 = 0
            self.m2.duty_u16(0)

    def StopAllMotors(self):
        self.StopMotor(1)
        self.StopMotor(2)

    def TurnMotor(self, motorId):
        if motorId == 1:
            if self.stateMotor1 == 0:
                print("Turn motor 1")
                self.stateMotor1 = 1
                self.m1.duty_u16(65535)
        elif motorId == 2:
            if self.stateMotor2 == 0:
                print("Turn motor 2")
                self.stateMotor2 = 1
                self.m2.duty_u16(65535)

    def TurnBothMotors(self):
        self.TurnMotor(1)
        self.TurnMotor(2)

    def UpdateMotors(self):
        if self.cycle == 1:
            return

        timeSinceStartMs = time.ticks_diff(time.ticks_ms(), self.startTime)

        if timeSinceStartMs < WAIT_BEFORE_START_S * 1000:
            # Waiting before starting
            self.StopAllMotors()
            return

        elapsedRunMs = timeSinceStartMs - WAIT_BEFORE_START_S * 1000

        # Motor 1: on until its run time elapses
        if elapsedRunMs < MOTOR_1_RUN_TIME_S * 1000:
            self.TurnMotor(1)
        else:
            self.StopMotor(1)

        # Motor 2: on until its run time elapses
        if elapsedRunMs < MOTOR_2_RUN_TIME_S * 1000:
            self.TurnMotor(2)
        else:
            self.StopMotor(2)

        # Once both have finished their run time, mark cycle complete
        if elapsedRunMs >= MOTOR_1_RUN_TIME_S * 1000 and \
           elapsedRunMs >= MOTOR_2_RUN_TIME_S * 1000:
            self.cycle = 1

    def ReadSensor01(self):
        self.UpdateMotors()
        # Return only if Motor 1 state changed
        if self.stateMotor1 != self.prevStateMotor1:
            self.prevStateMotor1 = self.stateMotor1
            return str(self.stateMotor1)
        return None

    def ReadSensor02(self):
        # Return only if Motor 2 state changed
        if self.stateMotor2 != self.prevStateMotor2:
            self.prevStateMotor2 = self.stateMotor2
            return str(self.stateMotor2)
        return None