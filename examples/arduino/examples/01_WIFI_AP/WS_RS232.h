#pragma once

#include <HardwareSerial.h>
#include "WS_GPIO.h"
#include "WS_PCF85063.h"

#define RS232_TEST_BAUD_RATE 9600
#define RS232_TEST_INTERVAL_MS 2000
#define RS232_RX_BUFFER_LEN 256
#define RS232_Received_Len_MAX 1000
#define RS232_AUTO_TEST_SEND 0

typedef struct {
  uint8_t DataType = 0;
  uint8_t* Read_Data;
  size_t DataLength;
} RS232_Receive;

extern char * RS232_Read_Data;
extern size_t RS232_Received_Len;
extern uint8_t RS232_Read_Data_Type;
extern unsigned long RS232_BaudRate;

void RS232_Init();
void RS232_UpdateBaudRate(unsigned long baud);
void RS232_SetData(uint8_t* data, size_t length);
void RS232_Loop();
void RS232Task(void *parameter);
void RS232_Test_Send();
