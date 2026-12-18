
import time
import urandom


## s1 tsys-01
# TSYS01: Temperature
TSYS01_ADDRESS = 0x77
TSYS01_RESET = 0x1E
#TSYS01_READ_ADDRESS = 0xA2
TSYS01_CONV_D1_CMD = 0x48
TSYS01_READ_ADC_CMD = 0x00

READ_PROM_COMMANDS = [0xA2, 0xA4, 0xA6, 0xA8, 0xAA]

class SensorClass:

	def __init__(self, i2c_sensor):
		self.i2c = i2c_sensor

	def SensorPrep(self):
		# debug some time to wait for prep
		time.sleep(0)

	def ReadSensor01(self):
		return str((urandom.getrandbits(7) % 100))

	def ReadSensor02(self):
		return str((urandom.getrandbits(7) % 100) + 100)
