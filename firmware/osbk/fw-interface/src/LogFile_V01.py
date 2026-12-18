class Logfile:

	def __init__(self, imcu_controller, int_rtc):
		self.first_entry = 0
		self.imcu_controller = imcu_controller
		self.internal_rtc = int_rtc


	def LogFileWrite_Entry(self,cmd):

		rtc_time = self.internal_rtc.Get_RTC_LogString()
		Log_Entry = rtc_time + '\t' + str(cmd) +  '\r\n'

		if(self.internal_rtc.rtc_set):
					
			if(self.imcu_controller.SD_CARD):
				with open(self.imcu_controller.LOGFILE_NAME, 'a') as lf:
				#lf = open(self.imcu_controller.LOGFILE_NAME ,'a')
					if (not self.first_entry):
						lf.write("######################## Start ########################\r\n")
						self.first_entry = 1			

					lf.write(Log_Entry)
				#lf.close()
			
			if (not self.first_entry):
				if(self.imcu_controller.DEBUG_TESTPRINT):
						print("######################## Start ########################")
						self.first_entry = 1

		if(self.imcu_controller.DEBUG_TESTPRINT):
			print(Log_Entry)

	def LogFileWrite_LastEntry(self):

		#lf = open(self.imcu_controller.LOGFILE_NAME ,'a')
		with open(self.imcu_controller.LOGFILE_NAME, 'a') as lf:
			lf.write("######################## End ########################\r\n")
		#lf.close()

		if(self.imcu_controller.DEBUG_TESTPRINT):
			print("######################## End ########################")