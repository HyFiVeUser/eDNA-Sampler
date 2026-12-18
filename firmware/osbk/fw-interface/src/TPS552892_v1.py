"""
Micropython library for TI TPS55289 buckboost converter
https://www.ti.com/lit/ds/slvsga9a/slvsga9a.pdf?ts=1719405803660

Example code for purple module eda v1.1
"""

from machine import Pin, I2C
import time

# Register definitions
BUCKBOOST_REG_REF_LSB = 0x00
BUCKBOOST_REG_REF_MSB = 0x01
BUCKBOOST_REG_IOUT_LIMIT = 0x02
BUCKBOOST_REG_VOUT_SR = 0x03
BUCKBOOST_REG_VOUT_FS = 0x04
BUCKBOOST_REG_CDC = 0x05
BUCKBOOST_REG_MODE = 0x06
BUCKBOOST_REG_STATUS = 0x07

# Voltage limits [V]
BUCKBOOST_VOUT_LIMIT_MIN = 0.8
BUCKBOOST_VOUT_LIMIT_MAX = 20.0


# Current limits [A]
BUCKBOOST_IOUT_LIMIT_MIN = 0 
BUCKBOOST_IOUT_LIMIT_MAX = 5 # 6.3max from chip, 5A max from module layout v1.1

# Mode configuration data values
BUCKBOOST_MODE_OE_EN = 0x80

# Device address setting
BUCKBOOST_DEVICE_ADDRESS_0 = 0x75
#BUCKBOOST_DEVICE_ADDRESS_1 = 0x74


class BuckBoost_TPS:
	def __init__(self, i2c, address=BUCKBOOST_DEVICE_ADDRESS_0):
		self.i2c = i2c
		self.address = address
		self.en_pin = Pin(7, Pin.OUT)
		self.en_pin.value(1)

	def generic_read(self, reg, length, retrys = 3):
		while True:
			try:
				self.i2c.writeto(self.address, bytearray([reg]))
				break
			except OSError as e:
				if retrys > 0:
					retrys -= 1
					time.sleep(0.01)
					continue
				print("couldn't reach TPS dcdc converter.")
				raise e

		time.sleep(0.01)

		result = None
		while True:
			try:
				result = self.i2c.readfrom(self.address, length)
				break
			except OSError as e:
				if retrys > 0:
					retrys -= 1
					time.sleep(0.01)
					continue
				print("couldn't reach TPS dcdc converter.")
				raise e
		return result
	
	def generic_write(self, reg, data, retrys = 3):
		while True:
			try:
				self.i2c.writeto(self.address, bytearray([reg]) + bytearray(data))
				break
			except OSError as e:
				if retrys > 0:
					retrys -= 1
					time.sleep(0.01)
					continue
				print("couldn't reach TPS dcdc converter.")
				raise e

	def device_enable(self):
		self.en_pin.value(1)
		time.sleep(0.1)

	def device_disable(self):
		self.en_pin.value(0)
		
	def output_enable(self):
		self.generic_write(BUCKBOOST_REG_MODE, bytes([BUCKBOOST_MODE_OE_EN]))
		return 0

	def output_disable(self):
		mode = self.generic_read(BUCKBOOST_REG_MODE, 1)[0]
		mode &= ~BUCKBOOST_MODE_OE_EN
		self.generic_write(BUCKBOOST_REG_MODE, bytes([mode]))
		return 0
	
	def set_vout(self, vout_v):  #Output voltage [0.8V-20V]
		if(vout_v >= BUCKBOOST_VOUT_LIMIT_MIN and vout_v <= BUCKBOOST_VOUT_LIMIT_MAX):
			value = int((vout_v - 0.8) / 0.01)
			if(value <= 2000 or value >= 0):
				#write volt_stpp to vref register
				self.generic_write(BUCKBOOST_REG_REF_LSB,value.to_bytes(2, 'little'))
				return 0
			else: #step out of range
				return -2
		else: # not in voltage range
			return -1	  
  
	def set_current_limit(self,alim_a): #Ampere
		if(alim_a >= BUCKBOOST_IOUT_LIMIT_MIN and alim_a <= BUCKBOOST_IOUT_LIMIT_MAX):
			value = int((alim_a*10)/0.5)
			value = value | 128
			 #write current lim register
			self.generic_write(BUCKBOOST_REG_IOUT_LIMIT, bytes([value]))
			return 0
		else: # not in current range
			return -1 
		
	def buckboost_init(self):
		# stop output

		self.output_disable()
		time.sleep(0.01)
		# internal vref
		self.generic_write(BUCKBOOST_REG_VOUT_FS,bytes([0x03]))
		time.sleep(0.01)
		# internal current limit
		self.set_current_limit(5)
		time.sleep(0.01)
		# set to 3.3V output
		self.set_vout(3.3)
		time.sleep(0.01)
		#slew rate default: 128us over current, 2.5mV/us
		self.generic_write(BUCKBOOST_REG_VOUT_SR, bytes([0x01]))
		time.sleep(0.01)
		# output feedback voltage: internal (default)
		self.generic_write(BUCKBOOST_REG_VOUT_FS, bytes([0x03]))
		time.sleep(0.01)
		# default cdc mask
		self.generic_write(BUCKBOOST_REG_CDC, bytes([0xE0]))
		time.sleep(0.01)
		# Mode register; output disable, discharge on
		self.generic_write(BUCKBOOST_REG_MODE, bytes([0x30]))
	

	def buckboost_start(self,vout,alim_a):
		if(self.en_pin.value() != 1):
			self.device_enable()
		time.sleep(0.01)
		self.set_current_limit(alim_a)
		time.sleep(0.1)
		self.set_vout(vout)
		time.sleep(0.1)
		self.output_enable()
	
	def buckboost_stop(self):
		if(self.en_pin.value() != 0):
			self.output_disable()
	
	def get_fault_status(self):
		reg_value = int.from_bytes(self.generic_read(BUCKBOOST_REG_STATUS,1),'big')

		short_circuit_flag = (reg_value >> 7) & 1 # bit_7
		overcurrent_flag = (reg_value >> 6) & 1 # bit_6
		overvoltage_flag = (reg_value >> 5) & 1 # bit_5

		if(not short_circuit_flag and not overcurrent_flag and not overvoltage_flag):
			return 0
		elif(short_circuit_flag):
			print("short circuit")
			return -1
		elif(overcurrent_flag):
			print("overcurrent")
			return -2
		elif(overvoltage_flag):
			print("overvoltage")
			return -3
		
