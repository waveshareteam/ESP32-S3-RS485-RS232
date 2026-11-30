#include "WS_RS485.h"
#include <algorithm>
#include "driver/uart.h"
#include "esp_heap_caps.h"

uint8_t buf[1000] = {0};          // Data storage area
static const uart_port_t RS485_UART = UART_NUM_1;
uint32_t RS485_frame_wait_us = 100;
volatile bool RS485_Tx_Busy = false;
static bool RS485_uart_installed = false;
char * RS485_Read_Data = nullptr;
size_t RS485_Received_Len = 0;
uint8_t RS485_Read_Data_Type = 0;        
unsigned long RS485_BaudRate = 9600;

static char *RS485_AllocBuffer(size_t len)
{
  char *buffer = (char *)heap_caps_malloc(len, MALLOC_CAP_SPIRAM);
  if (!buffer) {
    buffer = (char *)heap_caps_malloc(len, MALLOC_CAP_8BIT);
  }
  return buffer;
}

static void RS485_UpdateTiming(unsigned long baud)
{
  if (baud == 0) {
    baud = 9600;
  }

  // Wait long enough for a short response frame to finish after the first byte arrives.
  uint32_t byte_time_us = (10UL * 1000000UL + baud - 1) / baud;
  RS485_frame_wait_us = byte_time_us * 16;
  if (RS485_frame_wait_us < 50) {
    RS485_frame_wait_us = 50;
  }
}

static void RS485_ClearRx()
{
  if (RS485_uart_installed) {
    uart_flush_input(RS485_UART);
  }
}

static void RS485_BeginSerial(unsigned long baud)
{
  if (RS485_uart_installed) {
    uart_driver_delete(RS485_UART);
    RS485_uart_installed = false;
  }

  uart_config_t uart_config;
  memset(&uart_config, 0, sizeof(uart_config));
  uart_config.baud_rate = baud;
  uart_config.data_bits = UART_DATA_8_BITS;
  uart_config.parity = UART_PARITY_DISABLE;
  uart_config.stop_bits = UART_STOP_BITS_1;
  uart_config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
#ifdef UART_SCLK_APB
  uart_config.source_clk = UART_SCLK_APB;
#endif

  if (uart_param_config(RS485_UART, &uart_config) != ESP_OK) {
    printf("Failed to configure RS485 UART\r\n");
    return;
  }
  if (uart_set_pin(RS485_UART, TXD1, RXD1, TXD1EN, UART_PIN_NO_CHANGE) != ESP_OK) {
    printf("Failed to set RS485 UART pins\r\n");
    return;
  }
  if (uart_driver_install(RS485_UART, 4096, 0, 0, NULL, 0) != ESP_OK) {
    printf("Failed to install RS485 UART driver\r\n");
    return;
  }
  if (uart_set_mode(RS485_UART, UART_MODE_RS485_HALF_DUPLEX) != ESP_OK) {
    printf("Failed to set RS485 half duplex mode\r\n");
    return;
  }
  uart_set_rx_full_threshold(RS485_UART, 1);
  uart_set_rx_timeout(RS485_UART, 2);

  RS485_uart_installed = true;
  RS485_ClearRx();
}

void RS485_Init()                                             // Initializing serial port
{    
  RS485_BaudRate = 9600;                                            // Set the baud rate of the serial port                                              
  RS485_BeginSerial(RS485_BaudRate);                                // Initializing serial port
  RS485_UpdateTiming(RS485_BaudRate);
  xTaskCreatePinnedToCore(
    RS485Task,    
    "RS485Task",   
    4096,                
    NULL,                 
    3,                   
    NULL,                 
    0                   
  );
}

void RS485_UpdateBaudRate(unsigned long baud)                                             // Initializing serial port
{    
  printf("Update the RS485 baud rate to:%ld\r\n",baud);
  RS485_Tx_Busy = true;
  RS485_BaudRate = baud;
  RS485_UpdateTiming(RS485_BaudRate);
  RS485_BeginSerial(RS485_BaudRate);
  RS485_Tx_Busy = false;
}
void SetData(uint8_t* data, size_t length) {
  RS485_Tx_Busy = true;
  RS485_ClearRx();

  uart_write_bytes(RS485_UART, (const char *)data, length);
  uart_wait_tx_done(RS485_UART, pdMS_TO_TICKS(20));
  RS485_ClearRx();
  RS485_Tx_Busy = false;
}

void ReadData(uint8_t* buf, uint8_t length) {
  size_t Receive_Flag = 0;       
  uart_get_buffered_data_len(RS485_UART, &Receive_Flag);
  if (Receive_Flag >= length) {
    uart_read_bytes(RS485_UART, buf, length, 0);
    printf("Received data: ");
    for (int i = 0; i < length; i++) {
      printf("%02X ", buf[i]); 
    }
    printf("\r\n"); 
    /*************************
    Add a receiving data handler
    *************************/
    Receive_Flag = 0;
    memset(buf, 0, length);   
  }
}
void RS485Task(void *parameter) {
  RS485_Read_Data = RS485_AllocBuffer(RS485_Received_Len_MAX);
  if (RS485_Read_Data) {
    memset(RS485_Read_Data, 0, RS485_Received_Len_MAX);
  } else {
    printf("Failed to allocate RS485_Read_Data buffer\r\n");
  }
  while(1){
    RS485_Loop();
    vTaskDelay(pdMS_TO_TICKS(50));
  }
  vTaskDelete(NULL);
}

void RS485_Loop()
{
  if (RS485_Tx_Busy) {
    return;
  }

  size_t Receive_Flag = 0;       // Receiving mark
  uart_get_buffered_data_len(RS485_UART, &Receive_Flag);

  if (Receive_Flag > 0) {
    delayMicroseconds(RS485_frame_wait_us);
    uart_get_buffered_data_len(RS485_UART, &Receive_Flag);
    if (Receive_Flag == 0) {
      return;
    }
    if (Receive_Flag > sizeof(buf)) {
      Receive_Flag = sizeof(buf);
    }
    int Read_Len = uart_read_bytes(RS485_UART, buf, Receive_Flag, 0);              // The Receive_Flag length is read
    if (Read_Len <= 0) {
      return;
    }
    Receive_Flag = Read_Len;
    
    printf("RS485 Read Data (%d bytes): ", (int)Receive_Flag);
    for (int i = 0; i < Receive_Flag; i++) {
      printf("0x%02x ", buf[i]);
    }
    printf("\r\n");

    
    char datetime_str[50];
    datetime_to_str(datetime_str,datetime);
    if (!RS485_Read_Data) {
      return;
    }
    if(RS485_Received_Len + sizeof(datetime_str) + Receive_Flag + 3 >= RS485_Received_Len_MAX)
    {
      printf("Note : The data received by RS485 is full.\r\n");
      return;
    }    
    if(RS485_Read_Data_Type){
      char temp[Receive_Flag * 6 + 1] = {0};
      for (int i = 0; i < Receive_Flag; i++) {
        char hex_byte[6];
        snprintf(hex_byte, sizeof(hex_byte), "0x%02X ", buf[i]);
        strcat(temp, hex_byte);
      }
      RS485_Received_Len += snprintf(RS485_Read_Data + RS485_Received_Len, RS485_Received_Len_MAX - RS485_Received_Len, "%s :%s\n", datetime_str, temp);
    }
    else{
      char temp[Receive_Flag + 1] = {0};
      memcpy(temp, buf, Receive_Flag);
      temp[Receive_Flag] = '\0';
      RS485_Received_Len += snprintf(RS485_Read_Data + RS485_Received_Len, RS485_Received_Len_MAX - RS485_Received_Len, "%s :%s\n", datetime_str, temp);
    }
    
    Receive_Flag=0;
    memset(buf,0, sizeof(buf));
  }
}
