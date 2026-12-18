from machine import Pin, UART
import machine
import time
import os
import uasyncio as asyncio
from board_config import ConfigManager

class MMCU_UART:
	# Class constants for UART headers
	# from MMCU
	UART_HEADER_TIMESTRING = "M_Time"   # Update time from IMCU
	UART_HEADER_ERASE = "M_EraseFile"        # Erase file (payload filename)
	UART_HEADER_SENSOR_CODE = "M_SensorCode"  # New sensor code

	UART_HEADER_START_MEAS = "M_StartMeasurement"  # Start measurement
	UART_HEADER_STOP_MEAS = "M_StopMeasurement"   # Stop all / stop measurement
	UART_HEADER_IMCU_RESTART = "M_ImcuRestart"  # Imcu Restart
	#for MMCU
	UART_READY_CMD = "I_Ready"
	UART_SEND_DATA_TS = "I_DataTimestamp"
	UART_HEADER_IMCU_RESTART_ACK = "I_ImcuRestartAck" # send by Imcu just before restart
	UART_HEADER_SENSOR_CODE_ACK = "I_SensorCodeAck" # send by Imcu after every sensor code chunk to signal readiness for new chunk
	#UART_HEADER_READY_SHUTDOWN = "I_ReadyForShutdown"  # IMCU is ready for shutdown 

	UART_MESSAGE_REQUEST = "M_?"
	UART_END_OF_MESSAGES = "I_!"

	UART_START_CMD = "\n"
	UART_STOP_CMD = UART_START_CMD
	UART_HEADER_DEL = "|"
	UART_ESCAPE = "~"	

	def __init__(self, log, rtc, imcu_controll, sensor_controller): #sensor_folder, tx, rx, baud):
		self.LOG = log
		self.internal_rtc = rtc
		self.imcu_controller = imcu_controll		
		self.SENSOR_FOLDER = self.imcu_controller.SENSOR_FOLDER
		self.sensor_controll = sensor_controller		

		self.imcu_tx = Pin(12)  # TX pin for UART
		self.imcu_rx = Pin(13)  # RX pin for UART
		self.imcu_baud = 115200  # Baud rate for UART

		# Initialize UART with the specified parameters
		self.imcu_uart = UART(0, baudrate=self.imcu_baud, tx=self.imcu_tx, rx=self.imcu_rx, timeout_char = 10, timeout = 50, txbuf=1024, rxbuf=1024) # char 10ms,20ms doesn't work; 
		self.imcu_buffer = bytearray()  # Buffer for UART communication
		self.byte_buffer = bytearray()

		self.message_out_queue = []  # Queue for outgoing messages
		self.bus_state_sending = False
		self.pin_uart_de_re = Pin(14, Pin.OUT)	# Pin for UART RS485 DE/RE control
		self.pin_uart_de_re.value(0) # set to receive mode

		self.reset_in_progress_waiting_to_send_ack = False

	# read available data
	async def uart_read(self):
		#print("#1")
		"""read all available data at once, accumulating in the buffer"""
		while(True): # keep task alive
			while self.imcu_uart.any():
				cmd_in = self.imcu_uart.read()  # Read all available data from UART
				
				if cmd_in:			
					#print(len(cm(d_in))	
					try:
						# Append the received chunk to the buffer
						#self.imcu_buffer += cmd_in.decode('utf-8')
						self.byte_buffer.extend(cmd_in)
					except Exception as e:
						self.LOG.LogFileWrite_Entry(f"Error in appending bytes: {str(e)}\n{str(cmd_in)}")
			self.Send_All_Message_From_Queue()
			await asyncio.sleep(0)


	async def process_buffer(self):
		"""Process the buffer, extract and handle complete messages, accounting for escape characters"""
		# decode byte buffer to string
		if(len(self.byte_buffer) >= 1):
			#print("length: ", len(self.byte_buffer), ", ", self.byte_buffer)
			self.imcu_buffer += self.byte_buffer # append messages to buffer
			self.byte_buffer = bytearray()# clear raw buffer
			#print(self.imcu_buffer)

			#await asyncio.sleep(0)

		# discard until first start byte
		idx = self.imcu_buffer.find(self.UART_START_CMD.encode("utf-8"))
		if idx != -1:
			self.imcu_buffer = self.imcu_buffer[idx:]
		else:
			self.imcu_buffer = bytearray()


		# Continue processing as long as we find valid messages in the buffer
		while True:
			# Find the first start and stop commands
			end_index = self.find_unescaped_stop(self.imcu_buffer, 1)
			if end_index == -1:
				break
			
			await asyncio.sleep(0)

			# Extract the message and remove it from the buffer but keep the stop cmd
			try:
				extracted_message_raw = self.imcu_buffer[1:end_index].decode("utf-8")
			except UnicodeError as e:
				print(f"Decode error in message segment: {e}\n\nDropping message: {self.imcu_buffer[1:end_index]}")
				self.imcu_buffer = self.imcu_buffer[end_index:]
				continue
			self.imcu_buffer = self.imcu_buffer[end_index:]
			""" process message """
			if len(extracted_message_raw) > 0:
				await self.process_message(extracted_message_raw)

			await asyncio.sleep(0)
			
		# check buffer for size
		if len(self.imcu_buffer) > 4048:
			self.imcu_buffer = bytearray()
			self.LOG.LogFileWrite_Entry(f"Buffer size too big, buffer cleared")


	def clear_buffers(self):
		self.imcu_buffer = bytearray()
		self.byte_buffer = bytearray()

	async def remove_checksum(self,string_cmd):
		"""Removes the checksum at the at of a string"""
		# Find the position of the last occurrence of the UART_HEADER_DEL character
		last_pipe_index = string_cmd.rfind(self.UART_HEADER_DEL)
		await asyncio.sleep(0)
		# Ensure that there are up to 3 characters (checksum) after the last UART_HEADER_DEL
		if last_pipe_index != -1 and len(string_cmd) - last_pipe_index - 1 <= 3:
			# Remove only the digits after the last UART_HEADER_DEL, keeping the UART_HEADER_DEL itself
			return string_cmd[:last_pipe_index + 1]
		else:
			# If no valid checksum is found, return the original string unchanged
			return string_cmd
		
	async def split_message(self, message_raw):
		# Split message by header delimiter to extract components
		parts = []  # List to store split segments
		current_segment = []  # List to build current segment
		i = 0
		while i < len(message_raw):
			if message_raw[i] == self.UART_HEADER_DEL and (i == 0 or message_raw[i-1] != self.UART_ESCAPE):
				# If the current character is '|' and it's not preceded by '~', split here
				parts.append(''.join(current_segment))  # Add the current segment to the result
				current_segment = []  # Start a new segment
			else:
				current_segment.append(message_raw[i])  # Add character to the current segment
			i += 1
			await asyncio.sleep(0)
		# Add the last segment if there's any remaining
		parts.append(''.join(current_segment))

		return parts

	async def process_message(self, message_raw):
		"""Process an individual message once it has been extracted"""
		header = None
		file_name = None
		msg_clean = None
		received_checksum = None

		# split message
		parts = await self.split_message(message_raw)
		try:
			#print("Laenge: ", len(message_raw))
			#print("Msg: ", message_raw)
			#print("parts: ", parts)
			
			await asyncio.sleep(0)
			# Case 1: Header | Filename | Message | Checksum
			if len(parts) == 4:				
				header, file_name, msg, received_checksum = parts
				self.LOG.LogFileWrite_Entry(f"Received message with file: Header={header}")#, Filename={file_name}, Message={msg}, Checksum={received_checksum}")
			
			# Case 2: Header | Message | Checksum
			elif len(parts) == 3:
				header, msg, received_checksum = parts
				#self.LOG.LogFileWrite_Entry(f"Received message: Header={header}")#, Filename={file_name}, Message={msg}, Checksum={received_checksum}")

			else:
				self.LOG.LogFileWrite_Entry(f"Received broken message parts: {parts}")

				self.imcu_uart.deinit()
				time.sleep(0.01)
				self.imcu_uart.init()
				self.imcu_buffer = bytearray()
				
				return -1
			
			# Validate checksum
			extracted_message_raw = await self.remove_checksum(message_raw) # remove checksum "header|f_name|content|" for calculations
			calculated_checksum = self.Get_Checksum(extracted_message_raw)
			await asyncio.sleep(0)
			
			if received_checksum != None and str(calculated_checksum) == received_checksum:
				# Process the extracted message, after removing escape sequences					
				msg_clean = await self.remove_escape_characters(msg)
				#self.LOG.LogFileWrite_Entry("Checksum validation successful.")
				await self.Check_Message_Content(str(header), str(file_name), str(msg_clean), received_checksum) # header, fn_name, content, checksum

			else:
				self.LOG.LogFileWrite_Entry(f"Checksum mismatch: Expected {calculated_checksum}, got {received_checksum}")
				self.LOG.LogFileWrite_Entry(f"Received message: Header={header}, Filename={file_name}, Message={msg}, Checksum={received_checksum}")
		except Exception as e:
			self.LOG.LogFileWrite_Entry(f"Error processing message: {str(e)}")

	def find_unescaped_stop(self, buffer, start_index):
		"""Find the next unescaped UART_STOP_CMD (\n) in the buffer starting from start_index"""
		while True:
			stop_index = buffer.find(self.UART_STOP_CMD.encode("utf-8"), start_index)
			if stop_index == -1:
				return -1  # No stop found
			# Check if the stop is escaped
			if stop_index > 0 and buffer[stop_index - 1] == ord(self.UART_ESCAPE):
				# Escaped stop, look for the next one
				start_index = stop_index + 1
			else:
				return stop_index  # Unescaped stop found

	async def remove_escape_characters(self, message):
		"""Remove escape characters from the message (e.g., ~\n becomes \n)"""
		clean_message = ""
		
		for i in range(len(message)):

			if message[i] == self.UART_ESCAPE and i + 1 < len(message): # found escape char in message
				if message[i + 1] == self.UART_START_CMD or message[i + 1] == self.UART_STOP_CMD or message[i + 1] == self.UART_HEADER_DEL: # 
					# If this is an escaped stop, start or header delimiter, remove escape
					#clean_message += self.UART_STOP_CMD
					#skip_next = True  # Skip the next character as it's part of the escape sequence
					i += 1 # skip escape char
			else:
				clean_message += message[i]

			
			await asyncio.sleep(0)
		return clean_message
	
	def Send_All_Message_From_Queue(self):
		if ConfigManager["imcu_uart_rs485"] and self.bus_state_sending == False:
			return
		while self.message_out_queue:
			serialized_message = self.message_out_queue.pop(0)
			self.imcu_uart.write(serialized_message)
			self.LOG.LogFileWrite_Entry('SENT: ' + serialized_message)

		if ConfigManager["imcu_uart_rs485"]:
			# sending end of messages command
			cmd = self.UART_END_OF_MESSAGES + self.UART_HEADER_DEL + self.UART_HEADER_DEL
			serialized_end_of_message_cmd = self.UART_START_CMD + cmd + str(self.Get_Checksum(cmd)) + self.UART_STOP_CMD
			self.imcu_uart.write(serialized_end_of_message_cmd)
			#self.LOG.LogFileWrite_Entry('SENT: ' + serialized_end_of_message_cmd)
			self.imcu_uart.flush()

			self.pin_uart_de_re.value(0)
			self.bus_state_sending = False

		if (self.reset_in_progress_waiting_to_send_ack):
			while(not self.imcu_uart.txdone()):
				time.sleep(0.01) # wait until all is send

			machine.reset()
			while(True):
				time.sleep(0.1)


	def Queue_Message_With_Chksum(self, data):
		"""Add checksum to data for mmcu"""
		chksum = self.Get_Checksum(data)
		data = self.UART_START_CMD + data + str(chksum) + self.UART_STOP_CMD
		if(self.imcu_controller.WITHOUT_MMCU):
			self.LOG.LogFileWrite_Entry(data)
		else:	
			self.message_out_queue.append(data)

	def Send_Data_TS(self, data, id):
		"""Send sensor data with timestamp to mmcu"""
		# Get timestamp
		t_stamp = 0
		if self.internal_rtc.int_rtc:
			t_stamp = self.internal_rtc.Get_RTC_ISOString()

		uart_cmd = "{:s}|{:s}|{:s}|{:s}|".format(self.UART_SEND_DATA_TS, str(t_stamp), str(id), str(data))
		self.Queue_Message_With_Chksum(uart_cmd)

	def Send_Respond(self, msg_data):
		cmd = self.UART_READY_CMD + self.UART_HEADER_DEL + str(msg_data) + self.UART_HEADER_DEL
		self.Queue_Message_With_Chksum(cmd)

	def Send_Reset_Ack(self):
		cmd = self.UART_HEADER_IMCU_RESTART_ACK + self.UART_HEADER_DEL + self.UART_HEADER_DEL
		self.Queue_Message_With_Chksum(cmd)

	def Send_Sensor_Code_Ack(self):
		cmd = self.UART_HEADER_SENSOR_CODE_ACK + self.UART_HEADER_DEL + self.UART_HEADER_DEL
		self.Queue_Message_With_Chksum(cmd)

	def Get_Checksum(self, string_cmd):
		string_cmd = str.encode(string_cmd)
		# Calculating checksum
		checksum = 0
		for char in string_cmd:
			checksum += char
		checksum %= 256
		return int(checksum)

	async def Check_Message_Content(self, header, fn_name, content, checksum):
		if header == self.UART_MESSAGE_REQUEST:
			self.bus_state_sending = True
			self.pin_uart_de_re.value(1)
		elif header == self.UART_HEADER_TIMESTRING:
			self.LOG.LogFileWrite_Entry("New TS arrived: {:s}".format(content))
			yyyy_rtc, mm_rtc, dd_rtc, HH_rtc, MM_rtc, SS_rtc, wd, yd = time.gmtime(int(content))
			self.internal_rtc.int_rtc.datetime((yyyy_rtc, mm_rtc, dd_rtc, 0, HH_rtc, MM_rtc, SS_rtc, 0))
			self.internal_rtc.rtc_set = 1
			self.Send_Respond(checksum)
			await asyncio.sleep(0)
			self.LOG.LogFileWrite_Entry("New time: {:d}.{:02d}.{:02d} {:02d}:{:02d}:{:02d}".format(
				self.internal_rtc.int_rtc.datetime()[0], self.internal_rtc.int_rtc.datetime()[1],
				self.internal_rtc.int_rtc.datetime()[2], self.internal_rtc.int_rtc.datetime()[4],
				self.internal_rtc.int_rtc.datetime()[5], self.internal_rtc.int_rtc.datetime()[6]
			))


		elif header == self.UART_HEADER_SENSOR_CODE:
			self.sensor_controll.sensor_implementation = 0 # sensor not implemented, yet
			self.LOG.LogFileWrite_Entry("File arrived: " + fn_name)
			file_path = self.SENSOR_FOLDER + '/' + fn_name
			# save with header name
			with open(file_path, 'a') as lf:
				lf.write(content)
			await asyncio.sleep(0)
			self.Send_Sensor_Code_Ack()

		elif header == self.UART_HEADER_START_MEAS:
			self.LOG.LogFileWrite_Entry("Start measuring")
			self.sensor_controll.start_measurement = 1

		elif header == self.UART_HEADER_STOP_MEAS:
			self.LOG.LogFileWrite_Entry("Stop measuring")
			self.sensor_controll.start_measurement = 0

		elif header == self.UART_HEADER_IMCU_RESTART:
			self.LOG.LogFileWrite_Entry("Machine reset")
			self.Send_Reset_Ack() # send acknowledge to mmcu
			self.reset_in_progress_waiting_to_send_ack = True
			
		
		elif header == self.UART_HEADER_ERASE: 
			file_path = self.SENSOR_FOLDER + '/' + content
			self.LOG.LogFileWrite_Entry("Delete file: " + file_path)

			if content in os.listdir(self.SENSOR_FOLDER):
				# Delete file
				#print("debug no delete")
				os.remove(file_path)
		else:
			self.LOG.LogFileWrite_Entry("Wrong header cmd: " + header)

			await asyncio.sleep(0)
			return 0
			
		await asyncio.sleep(0)
		return 1
