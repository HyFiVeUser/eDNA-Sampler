#import read_config
from machine import I2C, UART
import time
import sys
import re
import uos
import ujson
import uasyncio as asyncio
import _thread
from board_config import ConfigManager


INTERFACE_UART = "uart"
INTERFACE_I2C = "i2c"
INTERFACE_SPI = "spi"
INTERFACE_1_WIRE = "1-wire"
INTERFACE_ADC = "adc"

	


class SensorController:

	def __init__(self, imcu_controll):
		self.imcu_controller = imcu_controll
		self.sensor_active = 0 # 0: start, 1: import ok, 2 prep done
		self.s_functions = []
		self.last_call_time = {}

		self.sensor_fn = self.imcu_controller.SENSOR_FN # "sensor_lib"
		self.sensor_folder = self.imcu_controller.SENSOR_FOLDER
		self.sensor_import_path = "{:s}/{:s}".format(self.imcu_controller.SENSOR_FOLDER, self.imcu_controller.SENSOR_FN) # "sensor_lib"
		self.config_path = "{}/{}".format(self.imcu_controller.SENSOR_FOLDER, self.imcu_controller.CONFIG_FN) #"Sensorfolder/config.json"
		
		self.sensor_implementation = 0  # 0: not done, yet, 1: done
		self.start_measurement = 0  # Flag to start measurement
		self.sensor_interface_list = []

		## interfaces
		#i2c
		self.i2c_sensor = 0  # I2C sensor		
		#self.i2c_sensor_activ = 0  # I2C sensor activation status
		self.sclPIN_sensor = 11  # pin number for sensor SCL
		self.sdaPIN_sensor = 10  # pin number for sensor SDA
		#uart
		self.uart_sensor = 0
		self.uart_tx = 8
		self.uart_rx = 9

		self.sensor_class = None
		self.SENSOR_COUNT = None
		self.SENSOR_INTERFACES = None
		self.SENSOR_VOLTAGE = None
		self.SENSOR_CURRENT = 3
		self.SENSOR_INTERVAL_START = "immediate"
		self.SENSOR_INTERVAL = None
		self.SENSOR_BAUDRATE = 9600
		self.SENSOR_I2C_FREQU = 400000
		self.SENSOR_PARAMETERS = []

		self.timer_sensors = time.ticks_ms()

	def search_value_json(self,data, *keys):
		"""Search in json file """
		try:
			for key in keys:
				data = data[key]
			return data
		except KeyError:
			self.imcu_controller.LOG.LogFileWrite_Entry("Key not found in json: " + key)
			return None		
		except TypeError:
			self.imcu_controller.LOG.LogFileWrite_Entry("Invalid key in json: " + key)
			return None
		

	async def sensor_init(self):
		"""Load configuration data from a JSON file and return the values as variables."""
		# Open and read the JSON file
		try:
			with open(self.config_path, 'r') as file:
				config = ujson.load(file)
		except Exception as e:
			self.imcu_controller.LOG.LogFileWrite_Entry('Error opening JSON config: ' + str(e))
			return -1
		await asyncio.sleep(0)

		#values in config file
		config_values = {
			'SENSOR_INTERFACES': ('interfaceMcu', 'sensorInterfaces'),
			'SENSOR_BAUDRATE': ('interfaceMcu', 'sensorBaudrate'),
			'SENSOR_VOLTAGE': ('interfaceMcu', 'sensorVoltage'),
			'SENSOR_INTERVAL_START': ('interfaceMcu', 'sampleIntervalStart'),
			'SENSOR_INTERVAL': ('interfaceMcu', 'sampleIntervalMs'),
			'SENSOR_I2C_FREQU': ('interfaceMcu', 'i2cFrequency'),
			'SENSOR_PARAMETERS': ('interfaceMcu', 'parameters')
		}

		# set values from config file if they are valid (not None)
		for attribute, keys in config_values.items():
			value = self.search_value_json(config, *keys)
			if value is not None:
				setattr(self, attribute, value)

			await asyncio.sleep(0)
		# Get the sensor_count from the length of the parameters array
		self.SENSOR_COUNT = len(self.SENSOR_PARAMETERS)
		#print("Config: \n", "sensor count: ", self.SENSOR_COUNT, "\nsensor interfaces: ", self.SENSOR_INTERFACES, "\nBaudrate: ", self.SENSOR_BAUDRATE ,"\nsensor volt: ", self.SENSOR_VOLTAGE, "\nsensor curr: ", self.SENSOR_CURRENT, "\nsensor interval: ", self.SENSOR_INTERVAL)
	
		# Power on sensor(s)		
		self.imcu_controller.LOG.LogFileWrite_Entry('Sensor power\toutput enable')
		self.imcu_controller.sensor_buckboost.buckboost_start(float(self.SENSOR_VOLTAGE), float(self.SENSOR_CURRENT))
		await asyncio.sleep(0.1)

		# start interfaces
		for interfaces in self.SENSOR_INTERFACES:
			if interfaces == INTERFACE_I2C:  # start i2c
				self.imcu_controller.LOG.LogFileWrite_Entry('Start I2C interface')
				self.i2c_sensor = I2C(1, scl= self.sclPIN_sensor, sda= self.sdaPIN_sensor, freq=self.SENSOR_I2C_FREQU)
				self.sensor_interface_list.append(self.i2c_sensor)

			elif interfaces == INTERFACE_UART: #start uart
				self.imcu_controller.LOG.LogFileWrite_Entry('Start UART interface')
				self.uart_sensor = UART(1, baudrate=self.SENSOR_BAUDRATE, tx=self.uart_tx, rx=self.uart_rx, txbuf=1024, rxbuf=1024)
				self.sensor_interface_list.append(self.uart_sensor)

			elif interfaces == INTERFACE_SPI: #start SPI
				self.imcu_controller.LOG.LogFileWrite_Entry('Start SPI interface')

			elif interfaces == INTERFACE_1_WIRE: # start 1-Wire
				self.imcu_controller.LOG.LogFileWrite_Entry('Start 1-Wire interface')

			elif interfaces == INTERFACE_ADC: # adc
				self.imcu_controller.LOG.LogFileWrite_Entry('Start I2C interface')
				if "use_internal_i2c_for_adc" in ConfigManager and ConfigManager["use_internal_i2c_for_adc"]:
					# we are on purple module using internal i2c for adc
					self.sensor_interface_list.append(self.imcu_controller.i2c_bus_intern)
				else:
					# on newer boards its on these pins
					self.i2c_adc = I2C(1, scl= self.sclPIN_sensor, sda= self.sdaPIN_sensor, freq=self.SENSOR_I2C_FREQU)
					self.sensor_interface_list.append(self.i2c_adc)

			
			await asyncio.sleep(0)

		self.imcu_controller.LOG.LogFileWrite_Entry('Start sensor preparation in coop task')
		self.sensor_start()
		

	def execute_sensor_prep_in_thread(self):
		#_thread.start_new_thread(self.sensor_class.SensorPrep,())
		self.sensor_class.SensorPrep()
		self.sensor_active = 2
		self.imcu_controller.LOG.LogFileWrite_Entry('Sensor prep done')

		if (self.SENSOR_INTERVAL_START == "delayed"): self.timer_sensors = time.ticks_add(time.ticks_ms(), -100)
		else: self.timer_sensors = time.ticks_add(time.ticks_ms(), -self.SENSOR_INTERVAL - 100)

	def sensor_start(self):
		# check if existing
		if "{:s}.py".format(self.sensor_fn) in uos.listdir(self.sensor_folder):
			try:
				#import sensor_lib
				import Sensorfolder.sensor_lib as sensor_lib

				# init sensorclass
				self.sensor_class = sensor_lib.SensorClass(*self.sensor_interface_list)
				
				# Start sensor prepare in thread
				_thread.start_new_thread(self.execute_sensor_prep_in_thread,())
				#self.execute_sensor_prep_in_thread()
				

				"""
				if hasattr(sensor_lib, "SensorClass"):
					try:
						# Initialize the SensorClass directly with its objects (i2c, uart, adc, spi....)
						self.sensor_class = getattr(sensor_lib, "SensorClass")(*self.sensor_interface_list)
						self.sensor_active = 1  # sensor import ok

						# Check if the SensorPrep method exists in the sensor class
						if hasattr(self.sensor_class, "SensorPrep"):
							# Call the SensorPrep method to prepare the sensor
							self.call_function("SensorPrep")
							
							# Indicate that the sensor preparation is complete
							self.sensor_active = 2
							self.imcu_controller.LOG.LogFileWrite_Entry('Sensor prep done')

							# read first sensor data -> set timer to past, data will be read in main loop 
							# imcu_controller.sensor_controll.timer_sensors + imcu_controller.sensor_controll.SENSOR_INTERVAL) <= time.ticks_ms()
							self.timer_sensors = time.ticks_ms() - self.SENSOR_INTERVAL - 100
							#self.read_sensor_data()							
							return 0
						else:
							# Log an error if SensorPrep method is not found
							self.imcu_controller.LOG.LogFileWrite_Entry(f"Error finding sensor preparation in sensor class")
							return -1

					except Exception as e:
						# Log any exception that occurs during initialization or preparation
						self.imcu_controller.LOG.LogFileWrite_Entry(f"Error initializing sensor prep: {e}")
						return -1
				else:
					# Log an error if the SensorClass is not found in the module
					self.imcu_controller.LOG.LogFileWrite_Entry("Found no SensorClass in the sensor module.")
					return -1
				"""
			except Exception as e:
				# Log any exception that occurs during module import
				self.imcu_controller.LOG.LogFileWrite_Entry(f"Error importing sensor module: {e} in " + self.sensor_import_path)
				return -1			
					
		else:
			self.imcu_controller.LOG.LogFileWrite_Entry("Error: sensor lib not found")
			return -1


	async def read_sensor_data(self):

		# Check if the interval is defined
		if self.SENSOR_INTERVAL is None:
			self.imcu_controller.LOG.LogFileWrite_Entry("Error, no valid sensor interval found")
			return  # Do nothing if no valid interval is set

		# Find all ReadSensorXX functions in the sensor class
		read_sensor_functions = []
		for func in dir(self.sensor_class):
			if re.match(r'ReadSensor\d+', func):  # Regex for functions like ReadSensor01, ReadSensor02, etc.
				read_sensor_functions.append(func)
				
				
			if len(read_sensor_functions) >= self.SENSOR_COUNT:  # maximum sensor count
				break

			await asyncio.sleep(0)

		# Sort the ReadSensorXX functions by name (e.g., ReadSensor01, ReadSensor02)
		read_sensor_functions = sorted(read_sensor_functions)
		sensor_data = []

		for func in read_sensor_functions:
			# Call the ReadSensorXX function dynamically using call_function()
			value = self.call_function(func)
			sensor_number = read_sensor_functions.index(func) + 1  # Sensor index (starts at 1)

			sensor_data.append((str(value), sensor_number))

			# Log the sensor data
			#self.imcu_controller.LOG.LogFileWrite_Entry(f"Sensor {func}, ID: {sensor_number}: {value}")

			# Send data to the mmcu
			#self.imcu_controller.imcu_communication.Send_Data_TS(str(value), sensor_number)

			await asyncio.sleep(0)

		if sensor_data:
			# Send sensor data
			#print("sensor date: ", sensor_data)
			for data in sensor_data:
				value, sensor_number = data  # get data and id
				# select the correct id for this sensor_number from the parameters array in the config
				# matching them by number but in the future we could match the sensor-functionname to the id
				param_id = None
				for param in self.SENSOR_PARAMETERS:
					if sensor_number == int(param["id"]):
						param_id = param["id"]

				if param_id is None:
					# but use the number if we couldn't find the right id
					param_id = sensor_number
				#print(f"Sensor {param_id}: Wert = {value}")
				#self.imcu_controller.LOG.LogFileWrite_Entry("ID: {:s}, Data: {:s}".format(str(param_id), str(value)))
				# Send data to mmcu
				self.imcu_controller.imcu_communication.Send_Data_TS(str(value), param_id)

				await asyncio.sleep(0)
				
		#return sensor_data

	

	def call_function(self, func_name, *args, **kwargs):
		"""
		Calls a function or instantiates a class from the sensor class object.
		
		:param func_name: Name of the function or class to call
		:param args: Arguments to pass to the function/class
		:param kwargs: Keyword arguments to pass to the function/class
		:return: Result of the function call, or None if the function doesn't exist
		"""
		try:
			#sensor_module = __import__(self.sensor_import_path)
			func = getattr(self.sensor_class, func_name, None)
			if callable(func):
				#imcu_controller.LOG.LogFileWrite_Entry(f"Rufe Funktion {func_name} mit Argumenten {args} auf...")
				result = func(*args, **kwargs)  # Die Funktion wird mit den angegebenen Argumenten aufgerufen
				return result
			else:
				self.imcu_controller.LOG.LogFileWrite_Entry(f"{func_name} no valid function.")
				return None
		except AttributeError:
			self.imcu_controller.LOG.LogFileWrite_Entry(f"Function {func_name} not exists in: " + self.sensor_import_path)
			return None
		except Exception as e:
			self.imcu_controller.LOG.LogFileWrite_Entry(f"Error in calling function: {e}")
			return None
	
