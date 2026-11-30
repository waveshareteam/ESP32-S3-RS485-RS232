
#include "WS_Bluetooth.h"
#include "WS_RS485.h"
#include "WS_RS232.h"
#include "WS_RTC.h"
#include "WS_WIFI.h"


uint32_t Simulated_time=0;      // Analog time counting

/********************************************************  Initializing  ********************************************************/
void setup() { 
  printf("Init I2C...\r\n");
  I2C_Init();
  printf("Init RS485...\r\n");
  RS485_Init();
  printf("Init RS232...\r\n");
  RS232_Init();
  printf("Init RTC...\r\n");
  RTC_Init();// RTC
  printf("Init WIFI STA...\r\n");
  WIFI_Init();// WIFI
  printf("Init Bluetooth...\r\n");
  Bluetooth_Init();// Bluetooth
  
  printf("Connect your computer or phone to the same router as the ESP32, then open the ESP32 STA IP address in a browser.\r\n");
}

/**********************************************************  While  **********************************************************/
void loop() {

}
