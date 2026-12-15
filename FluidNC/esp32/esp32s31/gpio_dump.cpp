#include <Driver/gpio_dump.h>
#include <Driver/fluidnc_gpio.h>
#include "driver/gpio.h"
#include "esp_bit_defs.h"
#include "hal/gpio_ll.h"
#include "soc/gpio_pins.h"
#include "soc/gpio_sig_map.h"
#include "soc/gpio_struct.h"
#include "soc/soc_caps.h"
#include <cstring>
#include "Protocol.h"

// ESP32-S31 version of gpio_dump.  Same output as the ESP32-S3 version.
//
// Register access goes through gpio_ll (hal/gpio_ll.h) and the GPIO struct
// (soc/gpio_struct.h), because GPIO_PIN_MUX_REG[] is declared but not linked
// in the S31 libs (see FluidNC/esp32/gpio.cpp).
//
// The tables below were generated from the IDF v6.1.1 headers in
// framework-arduinoespressif32-libs/esp32s31:
// - pins[]: soc/io_mux_reg.h.  The pad name is the FUNC_<pad>_* prefix and
//   functions[n] is the FUNC_* macro with value n (MCU_SEL), with the "_PAD"
//   suffix dropped.  The header names function 0 of most pads "GPIOn_0"; it is
//   shown as "GPIOn", as in the S3 table.  The ESP32-S31-WROOM-3 datasheet v0.7
//   lists SDIO_* as the first function of GPIO 20..25; the header wins here.
// - gpio_matrix[]: soc/gpio_sig_map.h, *_IDX values 0..255, with "_PAD_IN" /
//   "_PAD_OUT" dropped.

// Support functions for gpio_dump
static const uint64_t avail_gpios = SOC_GPIO_VALID_GPIO_MASK;

static bool exists(gpio_num_t gpio) {
    return gpio >= 0 && gpio < SOC_GPIO_PIN_COUNT && (avail_gpios & (1ULL << gpio));
}
static gpio_io_config_t io_config(gpio_num_t gpio) {
    gpio_io_config_t config;
    gpio_ll_get_io_config(&GPIO, gpio, &config);
    return config;
}
static bool output_level(gpio_num_t gpio) {
    if (gpio < 32) {
        return (GPIO.out.val >> gpio) & 1;
    } else {
        return (GPIO.out1.val >> (gpio - 32)) & 1;
    }
}
static bool is_input(gpio_num_t gpio) {
    return io_config(gpio).ie;
}
static bool is_output(gpio_num_t gpio) {
    return gpio_ll_output_is_enabled(&GPIO, gpio);
}
static uint8_t gpio_function(gpio_num_t gpio) {
    return io_config(gpio).fun_sel;
}
static uint32_t gpio_out_sel(gpio_num_t gpio) {
    return io_config(gpio).sig_out;
}

// clang-format off
struct pin_mux {
    pinnum_t    pinnum;
    const char* pinname;
    const char* functions[5];
} const pins[] = {
    { 0, "XTAL_32K_N", { "GPIO0", "GPIO0", "-", "-", "-" } },
    { 1, "XTAL_32K_P", { "GPIO1", "GPIO1", "-", "-", "-" } },
    { 2, "GPIO2", { "GPIO2", "GPIO2", "-", "LCD_DATA19_OUT", "-" } },
    { 3, "GPIO3", { "GPIO3", "GPIO3", "-", "LCD_DATA20_OUT", "-" } },
    { 4, "GPIO4", { "GPIO4", "GPIO4", "-", "LCD_DATA21_OUT", "-" } },
    { 5, "GPIO5", { "GPIO5", "GPIO5", "-", "LCD_DATA22_OUT", "-" } },
    { 6, "GPIO6", { "GPIO6", "GPIO6", "-", "-", "-" } },
    { 7, "GPIO7", { "GPIO7", "GPIO7", "-", "LCD_DATA23_OUT", "-" } },
    { 8, "GPIO8", { "GPIO8", "GPIO8", "GMAC_PHY_TXD0", "LCD_DATA0_OUT", "-" } },
    { 9, "GPIO9", { "SPI2_HOLD", "GPIO9", "GMAC_PHY_TXD1", "LCD_DATA1_OUT", "DBG_PSRAM_CK" } },
    { 10, "GPIO10", { "SPI2_CS", "GPIO10", "GMAC_PHY_TXD2", "LCD_DATA2_OUT", "DBG_PSRAM_CS" } },
    { 11, "GPIO11", { "SPI2_D", "GPIO11", "GMAC_PHY_TXD3", "LCD_DATA3_OUT", "DBG_PSRAM_D" } },
    { 12, "GPIO12", { "SPI2_CK", "GPIO12", "GMAC_PHY_TXEN", "LCD_DATA4_OUT", "DBG_PSRAM_Q" } },
    { 13, "GPIO13", { "SPI2_Q", "GPIO13", "GMAC_RMII_CLK", "LCD_DATA5_OUT", "DBG_PSRAM_WP" } },
    { 14, "GPIO14", { "SPI2_WP", "GPIO14", "GMAC_RX_CLK", "LCD_DATA6_OUT", "DBG_PSRAM_HOLD" } },
    { 15, "GPIO15", { "SPI2_IO4", "GPIO15", "GMAC_PHY_RXDV", "LCD_DATA7_OUT", "DBG_PSRAM_DQ4" } },
    { 16, "GPIO16", { "SPI2_IO5", "GPIO16", "GMAC_PHY_RXD3", "LCD_DATA8_OUT", "DBG_PSRAM_DQ5" } },
    { 17, "GPIO17", { "SPI2_IO6", "GPIO17", "GMAC_PHY_RXD2", "LCD_DATA9_OUT", "DBG_PSRAM_DQ6" } },
    { 18, "GPIO18", { "SPI2_IO7", "GPIO18", "GMAC_PHY_RXD1", "LCD_DATA10_OUT", "DBG_PSRAM_DQ7" } },
    { 19, "GPIO19", { "SPI2_DQS", "GPIO19", "GMAC_PHY_RXD0", "LCD_DATA11_OUT", "DBG_PSRAM_DQS_0" } },
    { 20, "SDIO_DATA0", { "GPIO20", "GPIO20", "SPI2_CK", "-", "DBG_FLASH_CK" } },
    { 21, "SDIO_DATA1", { "GPIO21", "GPIO21", "SPI2_D", "-", "DBG_FLASH_D" } },
    { 22, "SDIO_DATA2", { "GPIO22", "GPIO22", "SPI2_Q", "-", "DBG_FLASH_CS" } },
    { 23, "SDIO_DATA3", { "GPIO23", "GPIO23", "SPI2_CS", "-", "DBG_FLASH_Q" } },
    { 24, "SDIO_CLK", { "GPIO24", "GPIO24", "SPI2_HOLD", "-", "DBG_FLASH_WP" } },
    { 25, "SDIO_CMD", { "GPIO25", "GPIO25", "SPI2_WP", "-", "DBG_FLASH_HOLD" } },
    { 26, "SPICS", { "FLASH_CS", "GPIO26", "-", "-", "-" } },
    { 27, "SPIQ", { "FLASH_Q", "GPIO27", "-", "-", "-" } },
    { 28, "SPIWP", { "FLASH_WP", "GPIO28", "-", "-", "-" } },
    { 30, "SPIHD", { "FLASH_HOLD", "GPIO30", "-", "-", "-" } },
    { 31, "SPICLK", { "FLASH_CK", "GPIO31", "-", "-", "-" } },
    { 32, "SPID", { "FLASH_D", "GPIO32", "-", "-", "-" } },
    { 33, "GPIO33", { "GPIO33", "GPIO33", "-", "LCD_DATA12_OUT", "-" } },
    { 34, "GPIO34", { "GPIO34", "GPIO34", "-", "LCD_DATA13_OUT", "-" } },
    { 35, "GPIO35", { "GPIO35", "GPIO35", "REF_GMAC_CLK", "LCD_DATA14_OUT", "SD2_CDATA0" } },
    { 36, "GPIO36", { "GPIO36", "GPIO36", "GMAC_PHY_RXDV", "LCD_DATA15_OUT", "SD2_CDATA1" } },
    { 37, "GPIO37", { "GPIO37", "GPIO37", "GMAC_PHY_TXEN", "LCD_DATA16_OUT", "SD2_CDATA2" } },
    { 38, "GPIO38", { "GPIO38", "GPIO38", "GMAC_PHY_RXD3", "LCD_DATA17_OUT", "SD2_CDATA3" } },
    { 39, "GPIO39", { "GPIO39", "GPIO39", "GMAC_PHY_RXD2", "LCD_DATA18_OUT", "SD2_CCLK" } },
    { 40, "GPIO40", { "GPIO40", "GPIO40", "GMAC_PHY_RXD1", "LCD_PCLK", "SD2_CCMD" } },
    { 42, "GPIO42", { "GPIO42", "GPIO42", "GMAC_RX_CLK", "-", "-" } },
    { 43, "GPIO43", { "GPIO43", "GPIO43", "GMAC_RMII_CLK", "LCD_H_ENABLE", "-" } },
    { 44, "GPIO44", { "GPIO44", "GPIO44", "GMAC_PHY_TXD0", "LCD_H_SYNC", "-" } },
    { 45, "GPIO45", { "GPIO45", "GPIO45", "GMAC_PHY_TXD1", "LCD_V_SYNC", "-" } },
    { 46, "GPIO46", { "GPIO46", "GPIO46", "GMAC_PHY_TXD2", "CAM_DATA0_IN", "-" } },
    { 47, "GPIO47", { "GPIO47", "GPIO47", "GMAC_PHY_TXD3", "CAM_DATA1_IN", "-" } },
    { 48, "GPIO48", { "GPIO48", "GPIO48", "-", "CAM_DATA2_IN", "-" } },
    { 49, "GPIO49", { "GPIO49", "GPIO49", "-", "CAM_DATA3_IN", "-" } },
    { 50, "GPIO50", { "GPIO50", "GPIO50", "-", "CAM_DATA4_IN", "-" } },
    { 51, "GPIO51", { "GPIO51", "GPIO51", "-", "CAM_DATA5_IN", "-" } },
    { 52, "GPIO52", { "GPIO52", "GPIO52", "SPI2_CS", "CAM_DATA6_IN", "-" } },
    { 53, "GPIO53", { "GPIO53", "GPIO53", "SPI2_CK", "CAM_DATA7_IN", "-" } },
    { 54, "MTDO", { "MTDO", "GPIO54", "SPI2_D", "CAM_PCLK", "-" } },
    { 55, "MTCK", { "MTCK", "GPIO55", "SPI2_Q", "CAM_XCLK", "-" } },
    { 56, "MTDI", { "MTDI", "GPIO56", "SPI2_HOLD", "CAM_V_SYNC", "-" } },
    { 57, "MTMS", { "MTMS", "GPIO57", "SPI2_WP", "CAM_H_SYNC", "-" } },
    { 58, "GPIO58", { "UART0_TXD", "GPIO58", "-", "-", "-" } },
    { 59, "GPIO59", { "UART0_RXD", "GPIO59", "-", "-", "-" } },
    { 60, "GPIO60", { "GPIO60", "GPIO60", "-", "-", "-" } },
    { 61, "GPIO61", { "GPIO61", "GPIO61", "-", "-", "-" } },
    { INVALID_PINNUM, "", { "" } },
};
// clang-format on

const char* pin_function_name(gpio_num_t gpio, uint8_t function) {
    const pin_mux* p;
    for (p = pins; p->pinnum != INVALID_PINNUM; ++p) {
        if (p->pinnum == gpio) {
            // functions[] has 5 entries; MCU_SEL is a 3-bit field
            const char* name = function < 5 ? p->functions[function] : nullptr;
            return name ? name : "?";
        }
    }
    return "";
}

// clang-format off
#define INVALID_MATRIX_NUM 0xffff
struct gpio_matrix_t {
    uint16_t    num;
    const char* in;
    const char* out;
} const gpio_matrix[] = {
{ 0, "SD_CARD_CDATA4_1", "SD_CARD_CDATA4_1" },
{ 1, "SD_CARD_CDATA5_1", "SD_CARD_CDATA5_1" },
{ 2, "SD_CARD_CDATA6_1", "SD_CARD_CDATA6_1" },
{ 3, "SD_CARD_CDATA7_1", "SD_CARD_CDATA7_1" },
{ 4, "SD_CARD_CDATA4_2", "SD_CARD_CDATA4_2" },
{ 5, "SD_CARD_CDATA5_2", "SD_CARD_CDATA5_2" },
{ 6, "SD_CARD_CDATA6_2", "SD_CARD_CDATA6_2" },
{ 7, "SD_CARD_CDATA7_2", "SD_CARD_CDATA7_2" },
{ 8, "", "PAD_MODEM_ANT_SEL0" },
{ 9, "", "PAD_MODEM_ANT_SEL1" },
{ 10, "UART0_RXD", "UART0_TXD" },
{ 11, "UART0_CTS", "UART0_RTS" },
{ 12, "UART0_DSR", "UART0_DTR" },
{ 13, "UART1_RXD", "UART1_TXD" },
{ 14, "UART1_CTS", "UART1_RTS" },
{ 15, "UART1_DSR", "UART1_DTR" },
{ 16, "UART2_RXD", "UART2_TXD" },
{ 17, "UART2_CTS", "UART2_RTS" },
{ 18, "UART2_DSR", "UART2_DTR" },
{ 19, "GPIO_EXTERN_ACTIVE", "GPIO_EXTERN_ACTIVE" },
{ 20, "GPIO_EXTERN_PRIORITY", "GPIO_EXTERN_PRIORITY" },
{ 21, "GPIO_EVENT_MATRIX_IN0", "GPIO_TASK_MATRIX_OUT0" },
{ 22, "GPIO_EVENT_MATRIX_IN1", "GPIO_TASK_MATRIX_OUT1" },
{ 23, "GPIO_EVENT_MATRIX_IN2", "GPIO_TASK_MATRIX_OUT2" },
{ 24, "GPIO_EVENT_MATRIX_IN3", "GPIO_TASK_MATRIX_OUT3" },
{ 25, "I2S0_O_BCK", "I2S0_O_BCK" },
{ 26, "I2S0_MCLK", "I2S0_MCLK" },
{ 27, "I2S0_O_WS", "I2S0_O_WS" },
{ 28, "I2S0_I_SD", "I2S0_O_SD" },
{ 29, "I2S0_I_BCK", "I2S0_I_BCK" },
{ 30, "I2S0_I_WS", "I2S0_I_WS" },
{ 31, "I2S1_O_BCK", "I2S1_O_BCK" },
{ 32, "I2S1_MCLK", "I2S1_MCLK" },
{ 33, "I2S1_O_WS", "I2S1_O_WS" },
{ 34, "I2S1_I_SD", "I2S1_O_SD" },
{ 35, "I2S1_I_BCK", "I2S1_I_BCK" },
{ 36, "I2S1_I_WS", "I2S1_I_WS" },
{ 37, "PCNT1_RST_IN0", "PAD_MODEM_ANT_SEL2" },
{ 38, "PCNT1_RST_IN1", "PAD_MODEM_ANT_SEL3" },
{ 39, "PCNT1_RST_IN2", "PAD_MODEM_ANT_SEL4" },
{ 40, "PCNT1_RST_IN3", "PAD_MODEM_ANT_SEL5" },
{ 41, "", "PAD_MODEM_ANT_SEL6" },
{ 42, "", "PAD_MODEM_ANT_SEL7" },
{ 43, "I2S0_I_SD1", "I2S0_O_SD1" },
{ 44, "I2S0_I_SD2", "SPI2_DQS" },
{ 45, "I2S0_I_SD3", "SPI3_CS2" },
{ 46, "", "SPI3_CS1" },
{ 47, "SPI3_CK", "SPI3_CK" },
{ 48, "SPI3_Q", "SPI3_QO" },
{ 49, "SPI3_D", "SPI3_D" },
{ 50, "SPI3_HOLD", "SPI3_HOLD" },
{ 51, "SPI3_WP", "SPI3_WP" },
{ 52, "SPI3_CS", "SPI3_CS" },
{ 53, "SPI2_CK", "SPI2_CK" },
{ 54, "SPI2_Q", "SPI2_Q" },
{ 55, "SPI2_D", "SPI2_D" },
{ 56, "SPI2_HOLD", "SPI2_HOLD" },
{ 57, "SPI2_WP", "SPI2_WP" },
{ 58, "SPI2_IO4", "SPI2_IO4" },
{ 59, "SPI2_IO5", "SPI2_IO5" },
{ 60, "SPI2_IO6", "SPI2_IO6" },
{ 61, "SPI2_IO7", "SPI2_IO7" },
{ 62, "SPI2_CS", "SPI2_CS" },
{ 63, "PCNT0_RST_IN0", "SPI2_CS1" },
{ 64, "PCNT0_RST_IN1", "SPI2_CS2" },
{ 65, "PCNT0_RST_IN2", "SPI2_CS3" },
{ 66, "PCNT0_RST_IN3", "SPI2_CS4" },
{ 67, "", "SPI2_CS5" },
{ 68, "I2C0_SCL", "I2C0_SCL" },
{ 69, "I2C0_SDA", "I2C0_SDA" },
{ 70, "I2C1_SCL", "I2C1_SCL" },
{ 71, "I2C1_SDA", "I2C1_SDA" },
{ 72, "PCNT1_CTRL_CH0_IN0", "GPIO_SD0_OUT" },
{ 73, "PCNT1_CTRL_CH0_IN1", "GPIO_SD1_OUT" },
{ 74, "PCNT1_CTRL_CH0_IN2", "GPIO_SD2_OUT" },
{ 75, "PCNT1_CTRL_CH0_IN3", "GPIO_SD3_OUT" },
{ 76, "PCNT1_CTRL_CH1_IN0", "GPIO_SD4_OUT" },
{ 77, "PCNT1_CTRL_CH1_IN1", "GPIO_SD5_OUT" },
{ 78, "PCNT1_CTRL_CH1_IN2", "GPIO_SD6_OUT" },
{ 79, "PCNT1_CTRL_CH1_IN3", "GPIO_SD7_OUT" },
{ 80, "TWAI0_RX", "TWAI0_TX" },
{ 81, "TWAI1_RX", "PAD_MODEM_ANT_SEL8" },
{ 82, "GMAC_PHY_RXD4", "PAD_MODEM_ANT_SEL9" },
{ 83, "GMAC_PHY_RXD5", "TWAI1_TX" },
{ 84, "GMAC_PHY_RXD6", "PAD_MODEM_ANT_SEL10" },
{ 85, "GMAC_PHY_RXD7", "PAD_MODEM_ANT_SEL11" },
{ 86, "PWM2_SYNC0", "PWM2_CH0_A" },
{ 87, "PWM2_SYNC1", "PWM2_CH0_B" },
{ 88, "PWM2_SYNC2", "PWM2_CH1_A" },
{ 89, "PWM0_SYNC0", "PWM0_CH0_A" },
{ 90, "PWM0_SYNC1", "PWM0_CH0_B" },
{ 91, "PWM0_SYNC2", "PWM0_CH1_A" },
{ 92, "PWM0_F0", "PWM0_CH1_B" },
{ 93, "PWM0_F1", "PWM0_CH2_A" },
{ 94, "PWM0_F2", "PWM0_CH2_B" },
{ 95, "PWM0_CAP0", "PWM1_CH0_A" },
{ 96, "PWM0_CAP1", "PWM1_CH0_B" },
{ 97, "PWM0_CAP2", "PWM1_CH1_A" },
{ 98, "PWM1_SYNC0", "PWM1_CH1_B" },
{ 99, "PWM1_SYNC1", "PWM1_CH2_A" },
{ 100, "PWM1_SYNC2", "PWM1_CH2_B" },
{ 101, "PWM1_F0", "PAD_MODEM_ANT_SEL12" },
{ 102, "PWM1_F1", "PAD_MODEM_ANT_SEL13" },
{ 103, "PWM1_F2", "PAD_MODEM_ANT_SEL14" },
{ 104, "PWM1_CAP0", "PAD_MODEM_ANT_SEL15" },
{ 105, "PWM1_CAP1", "EMAC_PTP_PPS" },
{ 106, "PWM1_CAP2", "GPIO_EXTERN_GRANT" },
{ 107, "GMII_MDI", "PARLIO_TX_CS" },
{ 108, "GMAC_PHY_COL", "GMII_MDC" },
{ 109, "GMAC_PHY_CRS", "GMII_MDO" },
{ 110, "PWM2_F0", "PWM2_CH1_B" },
{ 111, "PWM2_F1", "PWM2_CH2_A" },
{ 112, "PWM2_F2", "PWM2_CH2_B" },
{ 113, "PWM2_CAP0", "PWM3_CH0_A" },
{ 114, "PWM2_CAP1", "PWM3_CH0_B" },
{ 115, "PWM2_CAP2", "PWM3_CH1_A" },
{ 116, "", "UART3_DTR" },
{ 117, "", "RNG_CHAIN_CLK" },
{ 118, "USB_HSPHY_REFCLK_IN", "HP_PROBE_TOP_OUT0" },
{ 119, "PWM3_SYNC0", "HP_PROBE_TOP_OUT1" },
{ 120, "PWM3_SYNC1", "HP_PROBE_TOP_OUT2" },
{ 121, "PWM3_SYNC2", "HP_PROBE_TOP_OUT3" },
{ 122, "PWM3_F0", "HP_PROBE_TOP_OUT4" },
{ 123, "PWM3_F1", "HP_PROBE_TOP_OUT5" },
{ 124, "PWM3_F2", "HP_PROBE_TOP_OUT6" },
{ 125, "PWM3_CAP0", "HP_PROBE_TOP_OUT7" },
{ 126, "SD_CARD_DETECT_N_1", "LEDC0_LS_SIG_OUT0" },
{ 127, "SD_CARD_DETECT_N_2", "LEDC0_LS_SIG_OUT1" },
{ 128, "SD_CARD_INT_N_1", "LEDC0_LS_SIG_OUT2" },
{ 129, "SD_CARD_INT_N_2", "LEDC0_LS_SIG_OUT3" },
{ 130, "SD_CARD_WRITE_PRT_1", "LEDC0_LS_SIG_OUT4" },
{ 131, "SD_CARD_WRITE_PRT_2", "LEDC0_LS_SIG_OUT5" },
{ 132, "SD_DATA_STROBE_1", "LEDC0_LS_SIG_OUT6" },
{ 133, "SD_DATA_STROBE_2", "LEDC0_LS_SIG_OUT7" },
{ 134, "PWM3_CAP1", "PWM3_CH1_B" },
{ 135, "PWM3_CAP2", "PWM3_CH2_A" },
{ 136, "", "PWM3_CH2_B" },
{ 137, "UART3_RXD", "UART3_TXD" },
{ 138, "UART3_CTS", "UART3_RTS" },
{ 139, "UART3_DSR", "USB_JTAG_SRST_BRIDGE" },
{ 140, "USB_JTAG_TDO_BRIDGE", "USB_JTAG_TDI_BRIDGE" },
{ 141, "PCNT0_SIG_CH0_IN0", "USB_JTAG_TMS_BRIDGE" },
{ 142, "PCNT0_SIG_CH0_IN1", "USB_JTAG_TCK_BRIDGE" },
{ 143, "PCNT0_SIG_CH0_IN2", "USB_JTAG_TRST_BRIDGE" },
{ 144, "PCNT0_SIG_CH0_IN3", "LCD_CS" },
{ 145, "PCNT0_SIG_CH1_IN0", "LCD_DC" },
{ 146, "PCNT0_SIG_CH1_IN1", "SD_RST_N_1" },
{ 147, "PCNT0_SIG_CH1_IN2", "SD_RST_N_2" },
{ 148, "PCNT0_SIG_CH1_IN3", "SD_CCMD_OD_PULLUP_EN_N" },
{ 149, "PCNT0_CTRL_CH0_IN0", "LCD_PCLK" },
{ 150, "PCNT0_CTRL_CH0_IN1", "CAM_CLK" },
{ 151, "PCNT0_CTRL_CH0_IN2", "LCD_H_ENABLE" },
{ 152, "PCNT0_CTRL_CH0_IN3", "LCD_H_SYNC" },
{ 153, "PCNT0_CTRL_CH1_IN0", "LCD_V_SYNC" },
{ 154, "PCNT0_CTRL_CH1_IN1", "LCD_DATA_OUT0" },
{ 155, "PCNT0_CTRL_CH1_IN2", "LCD_DATA_OUT1" },
{ 156, "PCNT0_CTRL_CH1_IN3", "LCD_DATA_OUT2" },
{ 157, "", "LCD_DATA_OUT3" },
{ 158, "CAM_PCLK", "LCD_DATA_OUT4" },
{ 159, "CAM_H_ENABLE", "LCD_DATA_OUT5" },
{ 160, "CAM_H_SYNC", "LCD_DATA_OUT6" },
{ 161, "CAM_V_SYNC", "LCD_DATA_OUT7" },
{ 162, "CAM_DATA0_IN", "LCD_DATA_OUT8" },
{ 163, "CAM_DATA1_IN", "LCD_DATA_OUT9" },
{ 164, "CAM_DATA2_IN", "LCD_DATA_OUT10" },
{ 165, "CAM_DATA3_IN", "LCD_DATA_OUT11" },
{ 166, "CAM_DATA4_IN", "LCD_DATA_OUT12" },
{ 167, "CAM_DATA5_IN", "LCD_DATA_OUT13" },
{ 168, "CAM_DATA6_IN", "LCD_DATA_OUT14" },
{ 169, "CAM_DATA7_IN", "LCD_DATA_OUT15" },
{ 170, "CAM_DATA8_IN", "LCD_DATA_OUT16" },
{ 171, "CAM_DATA9_IN", "LCD_DATA_OUT17" },
{ 172, "CAM_DATA10_IN", "LCD_DATA_OUT18" },
{ 173, "CAM_DATA11_IN", "LCD_DATA_OUT19" },
{ 174, "CAM_DATA12_IN", "LCD_DATA_OUT20" },
{ 175, "CAM_DATA13_IN", "LCD_DATA_OUT21" },
{ 176, "CAM_DATA14_IN", "LCD_DATA_OUT22" },
{ 177, "CAM_DATA15_IN", "LCD_DATA_OUT23" },
{ 178, "GMAC_PHY_RXDV", "GMAC_PHY_TXEN" },
{ 179, "GMAC_PHY_RXD0", "GMAC_PHY_TXD0" },
{ 180, "GMAC_PHY_RXD1", "GMAC_PHY_TXD1" },
{ 181, "GMAC_PHY_RXD2", "GMAC_PHY_TXD2" },
{ 182, "GMAC_PHY_RXD3", "GMAC_PHY_TXD3" },
{ 183, "GMAC_PHY_RXER", "GMAC_PHY_TXER" },
{ 184, "GMAC_RX_CLK", "DBG_CH0_CLK" },
{ 185, "GMAC_TX_CLK", "DBG_CH1_CLK" },
{ 186, "PARLIO_RX_CLK", "PARLIO_RX_CLK" },
{ 187, "PARLIO_TX_CLK", "PARLIO_TX_CLK" },
{ 188, "PARLIO_RX_DATA0", "PARLIO_TX_DATA0" },
{ 189, "PARLIO_RX_DATA1", "PARLIO_TX_DATA1" },
{ 190, "PARLIO_RX_DATA2", "PARLIO_TX_DATA2" },
{ 191, "PARLIO_RX_DATA3", "PARLIO_TX_DATA3" },
{ 192, "PARLIO_RX_DATA4", "PARLIO_TX_DATA4" },
{ 193, "PARLIO_RX_DATA5", "PARLIO_TX_DATA5" },
{ 194, "PARLIO_RX_DATA6", "PARLIO_TX_DATA6" },
{ 195, "PARLIO_RX_DATA7", "PARLIO_TX_DATA7" },
{ 196, "PARLIO_RX_DATA8", "PARLIO_TX_DATA8" },
{ 197, "PARLIO_RX_DATA9", "PARLIO_TX_DATA9" },
{ 198, "PARLIO_RX_DATA10", "PARLIO_TX_DATA10" },
{ 199, "PARLIO_RX_DATA11", "PARLIO_TX_DATA11" },
{ 200, "PARLIO_RX_DATA12", "PARLIO_TX_DATA12" },
{ 201, "PARLIO_RX_DATA13", "PARLIO_TX_DATA13" },
{ 202, "PARLIO_RX_DATA14", "PARLIO_TX_DATA14" },
{ 203, "PARLIO_RX_DATA15", "PARLIO_TX_DATA15" },
{ 204, "PCNT1_SIG_CH0_IN0", "HP_PROBE_TOP_OUT8" },
{ 205, "PCNT1_SIG_CH0_IN1", "HP_PROBE_TOP_OUT9" },
{ 206, "PCNT1_SIG_CH0_IN2", "HP_PROBE_TOP_OUT10" },
{ 207, "PCNT1_SIG_CH0_IN3", "HP_PROBE_TOP_OUT11" },
{ 208, "PCNT1_SIG_CH1_IN0", "HP_PROBE_TOP_OUT12" },
{ 209, "PCNT1_SIG_CH1_IN1", "HP_PROBE_TOP_OUT13" },
{ 210, "PCNT1_SIG_CH1_IN2", "HP_PROBE_TOP_OUT14" },
{ 211, "PCNT1_SIG_CH1_IN3", "HP_PROBE_TOP_OUT15" },
{ 212, "", "CONSTANT0" },
{ 213, "", "CONSTANT1" },
{ 214, "CORE_GPIO_IN0", "CORE_GPIO_OUT0" },
{ 215, "CORE_GPIO_IN1", "CORE_GPIO_OUT1" },
{ 216, "CORE_GPIO_IN2", "CORE_GPIO_OUT2" },
{ 217, "CORE_GPIO_IN3", "CORE_GPIO_OUT3" },
{ 218, "CORE_GPIO_IN4", "CORE_GPIO_OUT4" },
{ 219, "CORE_GPIO_IN5", "CORE_GPIO_OUT5" },
{ 220, "CORE_GPIO_IN6", "CORE_GPIO_OUT6" },
{ 221, "CORE_GPIO_IN7", "CORE_GPIO_OUT7" },
{ 222, "CORE_GPIO_IN8", "CORE_GPIO_OUT8" },
{ 223, "CORE_GPIO_IN9", "CORE_GPIO_OUT9" },
{ 224, "CORE_GPIO_IN10", "CORE_GPIO_OUT10" },
{ 225, "CORE_GPIO_IN11", "CORE_GPIO_OUT11" },
{ 226, "CORE_GPIO_IN12", "CORE_GPIO_OUT12" },
{ 227, "CORE_GPIO_IN13", "CORE_GPIO_OUT13" },
{ 228, "CORE_GPIO_IN14", "CORE_GPIO_OUT14" },
{ 229, "CORE_GPIO_IN15", "CORE_GPIO_OUT15" },
{ 230, "CORE_GPIO_IN16", "LEDC1_LS_SIG_OUT0" },
{ 231, "CORE_GPIO_IN17", "LEDC1_LS_SIG_OUT1" },
{ 232, "CORE_GPIO_IN18", "LEDC1_LS_SIG_OUT2" },
{ 233, "CORE_GPIO_IN19", "LEDC1_LS_SIG_OUT3" },
{ 234, "CORE_GPIO_IN20", "LEDC1_LS_SIG_OUT4" },
{ 235, "CORE_GPIO_IN21", "LEDC1_LS_SIG_OUT5" },
{ 236, "CORE_GPIO_IN22", "LEDC1_LS_SIG_OUT6" },
{ 237, "CORE_GPIO_IN23", "LEDC1_LS_SIG_OUT7" },
{ 238, "CORE_GPIO_IN24", "GMAC_PHY_TXD4" },
{ 239, "CORE_GPIO_IN25", "GMAC_PHY_TXD5" },
{ 240, "CORE_GPIO_IN26", "GMAC_PHY_TXD6" },
{ 241, "CORE_GPIO_IN27", "GMAC_PHY_TXD7" },
{ 242, "CORE_GPIO_IN28", "" },
{ 243, "CORE_GPIO_IN29", "" },
{ 244, "CORE_GPIO_IN30", "ANA_COMP0_OUT" },
{ 245, "CORE_GPIO_IN31", "DBG_CH2_CLK" },
{ 246, "RMT_SIG_IN0", "RMT_SIG_OUT0" },
{ 247, "RMT_SIG_IN1", "RMT_SIG_OUT1" },
{ 248, "RMT_SIG_IN2", "RMT_SIG_OUT2" },
{ 249, "RMT_SIG_IN3", "RMT_SIG_OUT3" },
{ 251, "SIG_IN_FUNC251", "" },
{ 252, "SIG_IN_FUNC252", "" },
{ 253, "SIG_IN_FUNC253", "" },
{ 254, "SIG_IN_FUNC254", "" },
{ 255, "SIG_IN_FUNC255", "" },
{ INVALID_MATRIX_NUM, "", "" }
};
// clang-format on

static const char* out_sel_name(uint32_t function) {
    const gpio_matrix_t* p;
    for (p = gpio_matrix; p->num != INVALID_MATRIX_NUM; ++p) {
        if (p->num == function) {
            return p->out;
        }
    }
    return "";
}

static void show_matrix(Print& out) {
    const gpio_matrix_t* p;
    for (p = gpio_matrix; p->num != INVALID_MATRIX_NUM; ++p) {
        if (!*p->in) {
            continue;
        }
        // -1 if the signal bypasses the matrix, else the GPIO number or a
        // constant-level selector (GPIO_MATRIX_CONST_*_INPUT, >= 0x80).
        // Like the S3 dump, every matrix-routed signal is listed.
        int gpio = gpio_ll_get_in_signal_connected_io(&GPIO, p->num);
        if (gpio >= 0) {
            out << p->num << " " << p->in << " ";
            if (gpio < SOC_GPIO_PIN_COUNT) {
                out << gpio;
            } else {
                out << (gpio == GPIO_MATRIX_CONST_ONE_INPUT ? "const1" : gpio == GPIO_MATRIX_CONST_ZERO_INPUT ? "const0" : "?");
            }
            if (GPIO.func_in_sel_cfg[p->num].in_inv_sel) {
                out << " invert";
            }
            out << '\n';
        }
    }
}

void gpio_dump(Print& out) {
    for (uint32_t gpio = 0; gpio < SOC_GPIO_PIN_COUNT; ++gpio) {
        gpio_num_t gpio_num = static_cast<gpio_num_t>(gpio);
        if (exists(gpio_num)) {
            out << gpio_num << " ";
            const char* function_name = pin_function_name(gpio_num, gpio_function(gpio_num));
            out << function_name;
            if (!strncmp(function_name, "GPIO", 4)) {
                if (is_output(gpio_num)) {
                    out << " O" << output_level(gpio_num);
                }
                if (is_input(gpio_num)) {
                    out << " I" << gpio_get_level(gpio_num);
                }
            }
            uint32_t out_sel = gpio_out_sel(gpio_num);
            if (out_sel != SIG_GPIO_OUT_IDX) {
                out << " " << out_sel_name(out_sel);
            }
            out << '\n';
        }
    }
    out << "Input Matrix\n";
    show_matrix(out);
}
