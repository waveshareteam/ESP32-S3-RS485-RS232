#pragma once

#include "stdio.h"
#include <stdint.h>
#include <WiFi.h>
#include <WebServer.h> 
#include <WiFiClient.h>
#include <WiFiAP.h>
#include "WS_PCF85063.h"
#include "WS_Information.h"
#include "WS_Struct.h"
#include "WS_RTC.h"
#include "WS_RS485.h"
#include "WS_RS232.h"

extern char ipStr[16];

void handleGetRS485Data();
void handleRS485Send();
void handleGetRS232Data();
void handleRS232Send();

void handleSwitch1();
void WIFI_Init();
void WebTask(void *parameter);

bool ParseRTCData(const char* Text, datetime_t* dt, Web_Receive* SerialData, Repetition_event* cycleEvent);
bool ParseRtcConfig(const char* Text, datetime_t* dt);
bool ParseRS485Config(const char* Text,uint8_t* RS485_Read_Data_Type);
bool ParseRS485Data(const char* Text, RS485_Receive* RS485Data);
bool ParseRS485BaudRateConfig(const char* Text,  unsigned long * RS485_BaudRate);
bool ParseRS232Config(const char* Text,uint8_t* RS232_Read_Data_Type);
bool ParseRS232Data(const char* Text, RS232_Receive* RS232Data);
bool ParseRS232BaudRateConfig(const char* Text,  unsigned long * RS232_BaudRate);




