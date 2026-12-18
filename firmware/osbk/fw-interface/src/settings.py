from machine import Pin, I2C, RTC, SPI, UART
import time
import os
import LogFile_V01 as LF
import TPS552892_v1 as TPS
import mmcu_uart
import sensor_interface
import sys
import ujson as json
from board_config import ConfigManager
from pin_extensions import DummyPin


class IMCU_CONTROLLER:

	def __init__(self):
		try:
			with open("board_id.json", "r") as board_id_file:
				board_id_json = json.load(board_id_file)
			self.BOARD_ID_VARIANT = board_id_json.get("variant")
			self.BOARD_ID_VERSION_MINOR = board_id_json.get("version_minor")
			self.BOARD_ID_VERSION_FIX = board_id_json.get("version_fix")
			self.BOARD_ID_BATCH = board_id_json.get("batch")
		except (OSError, ValueError) as e:
			# File missing or corrupted – fall back to safe defaults
			print("board_id load error:", e)
			self.BOARD_ID_VARIANT = "unknown"
			self.BOARD_ID_VERSION_MINOR = 0
			self.BOARD_ID_VERSION_FIX = 0
			self.BOARD_ID_BATCH = 0
		
		print("Board ID - variant:" + str(self.BOARD_ID_VARIANT) + " version_minor:" + str(self.BOARD_ID_VERSION_MINOR) + " version_fix:" + str(self.BOARD_ID_VERSION_FIX) + " batch:" + str(self.BOARD_ID_BATCH))

		ConfigManager.initialise(self.BOARD_ID_VARIANT, self.BOARD_ID_VERSION_MINOR, self.BOARD_ID_VERSION_FIX, self.BOARD_ID_BATCH)

	################################## DEBUG ########################################
		self.DEBUG_TESTPRINT = 1  # Set to 1 to enable debug print statements
		self.SD_CARD = 0  # 0: SD card not connected, 1: SD card connected
		self.WITHOUT_MMCU = 0  # 1: No MMCU UART communication

	################################## IMCU Sequence ################################
		self.IMCU_CASE_WAIT_TS = 0x01  # State: Waiting for timestamp
		self.IMCU_CASE_MEASURING = 0x02  # State: Measuring mode
		self.imcu_sequence = self.IMCU_CASE_WAIT_TS  # Initial state
		self.imcu_old_sequence = 0x00  # Previous state
	
	################################## UART IMCU #####################################
		#self.imcu_tx = Pin(12)  # TX pin for UART
		#self.imcu_rx = Pin(13)  # RX pin for UART
		#self.imcu_baud = 115200  # Baud rate for UART
		# Initialize UART with the specified parameters
		#self.imcu_uart = UART(0, baudrate=self.imcu_baud, tx=self.imcu_tx, rx=self.imcu_rx, timeout_char=1)
		#self.imcu_buffer = ""  # Buffer for UART communication

	################################## RTC ########################################
		#self.int_rtc = RTC()  # Initialize RTC
		#self.rtc_set = 0  # RTC set status (0: not set)

	################################## LED ########################################
		if("pin_power_led" in ConfigManager):
			self.power_led = Pin(ConfigManager["pin_power_led"], Pin.OUT, value=1)
		else:
			self.power_led = DummyPin()

		if("pin_status_led" in ConfigManager):
			self.alive_led = Pin(ConfigManager["pin_status_led"], Pin.OUT, value=1)  # Configure pin as output
		else:
			self.alive_led = DummyPin()
			
		if("pin_error_led" in ConfigManager):
			self.error_led = Pin(ConfigManager["pin_error_led"], Pin.OUT, value=0)
		else:
			self.error_led = DummyPin()

	################################### intern I2C (TPS, ADC) ######################
		self.intern_scl_pin = 1  # Pin number for I2C SCL, adjust as needed
		self.intern_sda_pin = 0  # Pin number for I2C SDA, adjust as needed
		# Initialize I2C with the specified pins and frequency
		self.i2c_bus_intern = I2C(0, scl=Pin(self.intern_scl_pin), sda=Pin(self.intern_sda_pin), freq=400000)

	################################### Sensor Settings ################################
		"""
		self.sensor_implementation = 0  # 0: not active, 1: active, 2: done
		self.start_measurement = 0  # Flag to start measurement
		self.i2c_sensor = 0  # I2C sensor status
		self.i2c_sensor_activ = 0  # I2C sensor activation status
		self.sclPIN_sensor = 11  # pin number for sensor SCL
		self.sdaPIN_sensor = 10  # pin number for sensor SDA
		self.uart_sensor = 0  # UART sensor status
		self.uart_sensor_active = 0  # UART sensor activation status
		"""
	################################### Sensor Folder #########################
		self.SENSOR_FOLDER = 'Sensorfolder'  # Folder to store sensor and config files
		sys.path.append(self.SENSOR_FOLDER)
		# Create folder if it does not exist
		try:
			os.stat(self.SENSOR_FOLDER)  # Check if folder exists
		except OSError:
			os.mkdir(self.SENSOR_FOLDER)  # Create the folder if it does not exist		

		self.CONFIG_FN = "config.json"
		self.SENSOR_FN = "sensor_lib"

	################################### Logfile Folder ################################
		self.fn_global = "Logfile_Debug"  # Base name for log files
		self.DEBUG_TEST = 1  # Set to 1 to enable debug logging
		self.LOGFILE_FOLDER = 'LogFile'  # Folder to store log files
		# Construct the full path for the log file
		self.LOGFILE_NAME = '{:s}/{:s}.log'.format(self.LOGFILE_FOLDER, self.fn_global)

		sys.path.append(self.LOGFILE_FOLDER)

		# Create logfile folder if it does not exist
		try:
			os.stat(self.LOGFILE_FOLDER)  # Check if folder exists
		except OSError:
			os.mkdir(self.LOGFILE_FOLDER)  # Create the folder if it does not exist	

		################################### Class Init ################################

		# Sensor Power 
		self.sensor_buckboost = TPS.BuckBoost_TPS(self.i2c_bus_intern)  # Initialize BuckBoost with I2C
		time.sleep(0.001)  # Small delay to ensure initialization
		self.sensor_buckboost.buckboost_init()  # Initialize the BuckBoost power supply
		
		# Internal RTC
		self.internal_rtc = INTERNAL_RTC()

		# Initialize the Logfile class
		self.LOG = LF.Logfile(self, self.internal_rtc)  # Start Logfile class with the first entry
		
		# Init Sensorcontroll
		self.sensor_controll = sensor_interface.SensorController(self)

		# Init of MMCU UART class
		self.imcu_communication = mmcu_uart.MMCU_UART(self.LOG, self.internal_rtc , self, self.sensor_controll) #, self.SENSOR_FOLDER, self.imcu_tx, self.imcu_rx, self.imcu_baud)

		


	

class INTERNAL_RTC:

	def __init__(self):
		self.int_rtc = RTC()  # Initialize RTC
		self.rtc_set = 0  # RTC set status (0: not set)

	################################### RTC Functions ################################
	def Get_RTC_LogString(self): #dd.mm.yy \t hh:mm:ss
		yy,mm,dd,w,HH,MM,SS,sb = self.int_rtc.datetime() #(year, month, day, weekday, hours, minutes, seconds, subseconds)
		
		time_string = "{:02.d}.{:02.d}.{:d}\t{:02.d}:{:02.d}:{:02.d}".format(dd,mm,yy,HH,MM,SS)

		return time_string

	def Get_RTC_ISOString(self): #dd.mm.yy \t hh:mm:ss
		yy,mm,dd,w,HH,MM,SS,sb = self.int_rtc.datetime() #(year, month, day, weekday, hours, minutes, seconds, subseconds)
		
		time_string = "{:d}-{:02.d}-{:02.d}T{:02.d}:{:02.d}:{:02.d}.{:03.d}Z".format(yy,mm,dd,HH,MM,SS,sb)

		return time_string

	