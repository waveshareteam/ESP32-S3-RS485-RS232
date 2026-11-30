#include "WS_RS232.h"
#include <cstring>
#include "esp_heap_caps.h"

HardwareSerial RS232Serial(2);

static const char RS232_TEST_MESSAGE[] = "RS232 test\r\n";
static uint8_t RS232_Rx_Buffer[RS232_RX_BUFFER_LEN] = {0};
static uint32_t RS232_Last_Test_Tick = 0;
char * RS232_Read_Data = nullptr;
size_t RS232_Received_Len = 0;
uint8_t RS232_Read_Data_Type = 0;
unsigned long RS232_BaudRate = RS232_TEST_BAUD_RATE;

static char *RS232_AllocBuffer(size_t len)
{
  char *buffer = (char *)heap_caps_malloc(len, MALLOC_CAP_SPIRAM);
  if (!buffer) {
    buffer = (char *)heap_caps_malloc(len, MALLOC_CAP_8BIT);
  }
  return buffer;
}

void RS232_Init()
{
  RS232Serial.begin(RS232_BaudRate, SERIAL_8N1, RXD2, TXD2);
  printf("RS232 started: TX GPIO%d, RX GPIO%d, baud %ld\r\n", TXD2, RXD2, RS232_BaudRate);
  RS232_Read_Data = RS232_AllocBuffer(RS232_Received_Len_MAX);
  if (RS232_Read_Data) {
    memset(RS232_Read_Data, 0, RS232_Received_Len_MAX);
  } else {
    printf("Failed to allocate RS232_Read_Data buffer\r\n");
  }

  xTaskCreatePinnedToCore(
    RS232Task,
    "RS232Task",
    4096,
    NULL,
    2,
    NULL,
    0
  );
}

void RS232_UpdateBaudRate(unsigned long baud)
{
  RS232_BaudRate = baud;
  RS232Serial.updateBaudRate(RS232_BaudRate);
  printf("Update the RS232 baud rate to:%ld\r\n", RS232_BaudRate);
}

void RS232_SetData(uint8_t* data, size_t length)
{
  RS232Serial.write(data, length);
}

void RS232_Test_Send()
{
  RS232Serial.write((const uint8_t *)RS232_TEST_MESSAGE, strlen(RS232_TEST_MESSAGE));
  printf("RS232 Send Data: %s", RS232_TEST_MESSAGE);
}

void RS232_Loop()
{
#if RS232_AUTO_TEST_SEND
  uint32_t now = millis();
  if (now - RS232_Last_Test_Tick >= RS232_TEST_INTERVAL_MS) {
    RS232_Last_Test_Tick = now;
    RS232_Test_Send();
  }
#endif

  int receive_len = RS232Serial.available();
  if (receive_len <= 0) {
    return;
  }

  delay(2);
  receive_len = RS232Serial.available();
  if (receive_len >= RS232_RX_BUFFER_LEN) {
    receive_len = RS232_RX_BUFFER_LEN - 1;
  }

  int read_len = RS232Serial.readBytes(RS232_Rx_Buffer, receive_len);
  RS232_Rx_Buffer[read_len] = '\0';

  printf("RS232 Read Data (%d bytes): ", read_len);
  for (int i = 0; i < read_len; i++) {
    printf("0x%02X ", RS232_Rx_Buffer[i]);
  }
  printf("\r\n");

  char datetime_str[50];
  datetime_to_str(datetime_str, datetime);
  if (!RS232_Read_Data) {
    return;
  }
  if (RS232_Received_Len + sizeof(datetime_str) + read_len * 6 + 3 >= RS232_Received_Len_MAX) {
    printf("Note : The data received by RS232 is full.\r\n");
    RS232_Received_Len = 0;
    memset(RS232_Read_Data, 0, RS232_Received_Len_MAX);
  }
  if (RS232_Read_Data_Type) {
    char temp[read_len * 6 + 1] = {0};
    for (int i = 0; i < read_len; i++) {
      char hex_byte[6];
      snprintf(hex_byte, sizeof(hex_byte), "0x%02X ", RS232_Rx_Buffer[i]);
      strcat(temp, hex_byte);
    }
    RS232_Received_Len += snprintf(RS232_Read_Data + RS232_Received_Len, RS232_Received_Len_MAX - RS232_Received_Len, "%s :%s\n", datetime_str, temp);
  }
  else {
    char temp[read_len + 1] = {0};
    memcpy(temp, RS232_Rx_Buffer, read_len);
    temp[read_len] = '\0';
    RS232_Received_Len += snprintf(RS232_Read_Data + RS232_Received_Len, RS232_Received_Len_MAX - RS232_Received_Len, "%s :%s\n", datetime_str, temp);
  }

  memset(RS232_Rx_Buffer, 0, sizeof(RS232_Rx_Buffer));
}

void RS232Task(void *parameter)
{
  while (1) {
    RS232_Loop();
    vTaskDelay(pdMS_TO_TICKS(50));
  }
  vTaskDelete(NULL);
}
