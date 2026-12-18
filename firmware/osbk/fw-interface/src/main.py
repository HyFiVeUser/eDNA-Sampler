"""
MicroPython v1.22.2 on 2024-02-22; RP2040

Firmware vor eda purple module v1.1
"""
import settings as var
import time
import _thread
from machine import UART, I2C, Pin
import os
#import mmcu_uart
import uos
import sys
import re
import machine
import read_config
import uasyncio as asyncio
from board_config import ConfigManager

def Alive_Blink():
	imcu_controller.alive_led.value( 1 - imcu_controller.alive_led.value())


def find_read_sensor_functions(functions):
	"""Findet alle Funktionen im sensor_lib.py, die dem Muster ReadSensorXX folgen"""
	read_sensor_functions = []
	for func in functions:
		if re.match(r'ReadSensor\d+', func):  # RegEx fuer Funktionen wie ReadSensor01, ReadSensor02, etc.
			read_sensor_functions.append(func)
	return sorted(read_sensor_functions)  # Sortiert die Funktionen nach dem Namen (z.B. ReadSensor01, ReadSensor02)
			
async def imcu_sequence():	
	# wait for timestamp from MMCU -> do nothing before
	if(imcu_controller.imcu_sequence == imcu_controller.IMCU_CASE_WAIT_TS):
		if(not imcu_controller.imcu_sequence == imcu_controller.imcu_old_sequence):
			imcu_controller.LOG.LogFileWrite_Entry('IMCU Case\tWait for timestamp')
			imcu_controller.imcu_old_sequence = imcu_controller.imcu_sequence

		if(imcu_controller.internal_rtc.rtc_set):
			imcu_controller.imcu_sequence = imcu_controller.IMCU_CASE_MEASURING

	# Measurement mode
	elif(imcu_controller.imcu_sequence == imcu_controller.IMCU_CASE_MEASURING):
		if(not imcu_controller.imcu_sequence == imcu_controller.imcu_old_sequence):
			imcu_controller.LOG.LogFileWrite_Entry('IMCU Case\tMeasuring Mode')
			imcu_controller.imcu_old_sequence = imcu_controller.imcu_sequence

		if(imcu_controller.sensor_controll.start_measurement): #start signal from mmcu
			
			# start sensorfile implementation
			if(not imcu_controller.sensor_controll.sensor_implementation): 
				imcu_controller.LOG.LogFileWrite_Entry("Start sensor implementation")			

				await imcu_controller.sensor_controll.sensor_init()
				imcu_controller.sensor_controll.sensor_implementation = 1 # implementation done
				
		else:
			if(imcu_controller.sensor_controll.sensor_implementation):
				imcu_controller.sensor_controll.sensor_implementation = 0
	
	await asyncio.sleep(0)


def create_intervals(sensor_count, sensor_intervals):
	sensor_intervals_ms = {}
	for i in range(sensor_count):
		sensor_name = f"ReadSensor{i+1:02d}"  # Format function names like ReadSensor01, ReadSensor02, etc.
		sensor_intervals_ms[sensor_name] = sensor_intervals[i]

	# Create last_call_time dynamically based on the number of sensors
	last_call_time = {sensor: time.ticks_ms() for sensor in sensor_intervals_ms}

	return sensor_intervals_ms, last_call_time

#global sensor_intervals_ms
#lobal last_call_time
imcu_controller = var.IMCU_CONTROLLER()

async def main_loop():

#if __name__ == "__main__":	

	if(imcu_controller.WITHOUT_MMCU):
		imcu_controller.internal_rtc.rtc_set = 1
		imcu_controller.sensor_controll.start_measurement = 1
	else:
		# start uart read task cooperative to main
		asyncio.create_task(imcu_controller.imcu_communication.uart_read())

	# timer
	timer_1_sec = time.ticks_ms()	
	
	timeOfLastLoopStart = time.ticks_ms()

	while(True):
		
		## UART IMCU
		if(not imcu_controller.WITHOUT_MMCU): # with normal IMCU communication
			#imcu_controller.imcu_communication.uart_poll_read()

			# Process UART buffer for any complete messages
			await imcu_controller.imcu_communication.process_buffer()

		else: #clear both buffer if no uart communictaion (debug)
			imcu_controller.imcu_communication.clear_buffers()

		# Check UART buffer		
		#imcu_controller.imcu_communication.process_buffer()

		if(time.ticks_diff(time.ticks_ms(), time.ticks_add(timer_1_sec, 1000)) >= 0):
			timer_1_sec = time.ticks_ms()
			Alive_Blink()
		
			await asyncio.sleep(0)
		
		await imcu_sequence()

		# check sensor data in intervals
		if(imcu_controller.sensor_controll.sensor_active == 2 and imcu_controller.sensor_controll.start_measurement == 1 and imcu_controller.imcu_sequence == imcu_controller.IMCU_CASE_MEASURING):
			diff = time.ticks_diff(time.ticks_ms(), time.ticks_add(imcu_controller.sensor_controll.timer_sensors, imcu_controller.sensor_controll.SENSOR_INTERVAL))
			if(diff >= 1):
				# Reset timer
				imcu_controller.sensor_controll.timer_sensors = time.ticks_ms()
				await asyncio.sleep(0)
				
				# Read and send sensor data
				await imcu_controller.sensor_controll.read_sensor_data()
		
				await asyncio.sleep(0)


asyncio.run(main_loop())
