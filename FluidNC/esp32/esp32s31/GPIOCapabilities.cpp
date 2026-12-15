#include "Pins/GPIOPinDetail.h"

#include "esp_bit_defs.h"
#include "soc/soc_caps.h"

// ESP32-S31 pin capabilities, for the ESP32-S31-WROOM-3 module on the
// ESP32-S31-Function-CoreBoard-1.
//
// Sources (headers win where they disagree with the datasheet):
// - IDF v6.1.1 headers from framework-arduinoespressif32-libs/esp32s31:
//   soc/soc_caps.h (SOC_GPIO_PIN_COUNT, SOC_GPIO_VALID_GPIO_MASK),
//   soc/io_mux_reg.h (pad functions, strapping notes, USB_INT_PHY0_D[MP]_GPIO_NUM),
//   soc/spi_pins.h (MSPI_IOMUX_PIN_NUM_*), soc/adc_channel.h, soc/uart_pins.h.
// - ESP32-S31-WROOM-3 & WROOM-3U Datasheet, Pre-release v0.7
//   (Table 3-1 pin definitions, block diagram, Chapter 4 boot configurations),
//   and the ESP32-S31-Function-CoreBoard-1 user guide (J2 header table).
//
// Pin classes:
// - GPIO 29 and 41 are not bonded (SOC_GPIO_VALID_GPIO_MASK); 29 is the
//   VDD_SPI pad.  Indexes >= 62 do not exist.
// - GPIO 26, 27, 28, 30, 31, 32 (SPICS, SPIQ, SPIWP, SPIHD, SPICLK, SPID) carry
//   the module's quad SPI flash and are not led out of the module.  The octal
//   PSRAM is in the chip package (ESP32-S31NRV16) on dedicated MSPI pads, not on
//   GPIOs, so it does not remove any GPIO.
// - GPIO 33/34 are the USB-Serial/JTAG PHY D-/D+.  Using them as GPIO takes the
//   USB-Serial/JTAG console away, so they get plain input/output only.
// - GPIO 58/59 are UART0 TXD/RXD (console); they stay usable, as on the S3.
// - Strapping pins stay usable, as on the S3.  soc/io_mux_reg.h marks GPIO 36
//   (LDO sel), 37 (USB2JTAG select), 38, 39, 40 (boot mode select 0/1/2), 60 and
//   61 (boot mode select 3/4).  The datasheet (Chapter 4) lists only 36 (VDD_SPI
//   voltage), 37 (JTAG source), 60 and 61 (boot mode; 60 also ROM message
//   printing); it does not name 38/39/40 as strapping pins.  On the CoreBoard,
//   GPIO60 drives the RGB LED and GPIO61 is the BOOT button.
// - ADC: GPIO 42..49 are ADC1 channels 0..7 and GPIO 50..57 are ADC2 channels
//   0..7 (soc/adc_channel.h).  The datasheet names them as differential pairs
//   (ADC1_CH0_N/P ... ADC2_CH3_N/P); the set of pins is the same.

namespace Pins {
    PinCapabilities GPIOPinDetail::GetDefaultCapabilities(pinnum_t index) {
        if (index < 0 || index >= SOC_GPIO_PIN_COUNT || !(SOC_GPIO_VALID_GPIO_MASK & (1ULL << index))) {
            // Not bonded, or not a GPIO number at all
            return PinCapabilities::None;
        }
        switch (index) {
            case 26:  // SPICS  - flash CS
            case 27:  // SPIQ   - flash Q
            case 28:  // SPIWP  - flash WP
            case 30:  // SPIHD  - flash HOLD
            case 31:  // SPICLK - flash CLK
            case 32:  // SPID   - flash D
                return PinCapabilities::None;
            case 33:  // USB-Serial/JTAG D-
            case 34:  // USB-Serial/JTAG D+
                return PinCapabilities::Native | PinCapabilities::Input | PinCapabilities::Output;
            default:
                break;
        }
        return PinCapabilities::Native | PinCapabilities::Input | PinCapabilities::Output | PinCapabilities::PullUp |
               PinCapabilities::PullDown | PinCapabilities::PWM | PinCapabilities::ISR | PinCapabilities::UART |
               ((index >= 42 && index <= 57) ? PinCapabilities::ADC : PinCapabilities::None);
    }
}
