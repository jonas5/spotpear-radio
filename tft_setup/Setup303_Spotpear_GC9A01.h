// Spotpear ESP32-S3 1.28" AI V4 — GC9A01 round LCD
// Place in TFT_eSPI/User_Setups/ and set USER_SETUP=303
// or symlink as TFT_eSPI/User_Setup.h

#define USER_SETUP_ID 303
#define GC9A01_DRIVER
#define USE_HSPI_PORT

#define TFT_SCLK 4
#define TFT_MOSI 2
#define TFT_CS   5
#define TFT_DC   47
#define TFT_RST  38
#define TFT_BL   42
#define TFT_BACKLIGHT_ON LOW

#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF
#define SMOOTH_FONT

#define SPI_FREQUENCY  40000000
#define SPI_READ_FREQUENCY  20000000
