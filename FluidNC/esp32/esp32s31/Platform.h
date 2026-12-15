#pragma once

#include <soc/soc_caps.h>

#define WEAK_LINK __attribute__((weak))
#define WITH_MBEDTLS
#define HAVE_UPDATE

// The LP UART is not exposed, so only the HP UARTs count
#define MAX_N_UARTS (SOC_UART_HP_NUM + MAX_N_USB_HOST)
#define MAX_N_I2C SOC_I2C_NUM
#define MAX_N_ETH 1  // SPI Ethernet (W5500 etc.) via ETH.h, as on the S3; see Machine/EthPhy.h
// USB host UART (esp32/usb/UsbHostUart) on the USB OTG port.  TinyUSB CDC
// uses the same port, so usb_host only starts with $USBCDC/Enable=OFF.
#define MAX_N_USB_HOST 1

// USB-Serial/JTAG console (esp32/usb/HWCDCChannel) on its own full-speed PHY,
// GPIO 33/34.  It is independent of the USB OTG port.
#define HAVE_USB_JTAG_CONSOLE 1

// The number that we support, regardless of how many the chip has
#define MAX_N_DACS 0
#define MAX_N_RMT 0
#define MAX_N_I2SO 0
#define MAX_N_SPI 1
#define MAX_N_SDCARD 1
#define MAX_N_SIMULATOR 0

#define MAX_N_GPIO SOC_GPIO_PIN_COUNT /* 62 */
#define DEFAULT_STEPPING_ENGINE Stepping::TIMED

#define STEPPING_FREQUENCY 20000000

// Serial baud rate
// The ESP32 boot text is 115200, so you will not see early startup
// messages from the ESP32 bootloader if you use a different baud rate,
// and some serial monitor programs that assume 115200 might not work.
const int BAUD_RATE = 115200;

#define LAST_ERROR lastError

#include <esp_task_wdt.h>
#include <esp_log.h>

#include "esp32-hal.h"  // xTaskCreateUniversal

#include "Logging.h"

// The Arduino core's Wire uses the new I2C master driver (driver/i2c_master.h),
// and IDF aborts at startup if the legacy driver (driver/i2c.h) is also used
// anywhere in the firmware.  esp32/i2c.cpp uses the new driver directly.
#define USE_I2C_MASTER_DRIVER 1
#define USE_ARDUINO_I2C_DRIVER 0

#include "wdt.h"  // configure_task_watchdog

inline void platform_preinit() {
    configure_task_watchdog();

    // esp_littlefs logs its own ESP_LOGE for a condition FluidNC treats as
    // normal: localfs_mount()/localfs_format() intentionally probe a
    // partition named "littlefs" first, then fall back to a partition named
    // "spiffs" (see esp32/localfs.cpp); the first probe logs a "partition
    // could not be found" error even though the fallback succeeds.
    // Suppress at the IDF logging level rather than trying to intercept
    // FluidNC's own logger, since this comes from inside the IDF component.
    //
    // Deliberately NOT suppressing the "task_wdt" tag here: TWDT timeout
    // panics/backtraces are logged on that same tag (task_wdt.c uses one
    // TAG for everything), so blanket-suppressing it would also hide real
    // watchdog crash reports -- which is effectively what happened while
    // this code still called esp_task_wdt_add(NULL) below and suppressed
    // "task_wdt" logging at the same time.
    esp_log_level_set("esp_littlefs", ESP_LOG_NONE);

    // The loop task (running setup()/loop()) must NOT be subscribed to the
    // TWDT. FluidNC's watchdog design (see esp32/wdt.cpp, Driver/watchdog.h)
    // is opt-in: only tasks that explicitly call add_watchdog_to_task() and
    // then periodically feed_watchdog() are meant to be monitored. setup()
    // legitimately blocks for long stretches during network bring-up --
    // WifiConfig's STA connect retries for up to ~40s, and EthConfig's
    // link-up wait blocks for up to 5s -- without feeding any watchdog.
    //
    // As of Arduino-ESP32 core 3.x, the framework's own loopTask startup
    // subscribes the loop task to the TWDT before setup() runs (that's what
    // caused the "task is already subscribed" log line previously seen
    // here). That subscription is exactly what was tripping a real TWDT
    // timeout -- and killing the board -- during EthConfig's blocking
    // Ethernet link-up wait, which doesn't feed the watchdog. So instead of
    // adding a second subscription, actively remove whatever subscription
    // the framework already created.
    // Only call esp_task_wdt_delete() if we're actually subscribed --
    // esp_task_wdt_delete() logs its own "task not found" error internally
    // when the current task isn't subscribed, before returning
    // ESP_ERR_NOT_FOUND to us, so checking first (rather than just tolerating
    // that return code below) avoids a spurious log line on every boot where
    // the framework's auto-subscription hasn't happened yet at this point.
    if (esp_task_wdt_status(NULL) == ESP_OK) {
        esp_err_t err = esp_task_wdt_delete(NULL);  // NULL means current task
        if (err != ESP_OK) {
            log_error("esp_task_wdt_delete failed: " << esp_err_to_name(err));
        }
    }
}

inline bool should_exit() {
    return false;
}

inline BaseType_t xTaskCreateAffinitySet(TaskFunction_t      pvTaskCode,
                                         const char* const   pcName,
                                         const uint32_t      usStackDepth,
                                         void* const         pvParameters,
                                         UBaseType_t         uxPriority,
                                         int                 affinityMask,
                                         TaskHandle_t* const pvCreatedTask) {
    BaseType_t core = tskNO_AFFINITY;
    if (affinityMask & 0x1) {
        core = 0;
    } else if (affinityMask & 0x2) {
        core = 1;
    }
    return xTaskCreateUniversal(pvTaskCode, pcName, usStackDepth, pvParameters, uxPriority, pvCreatedTask, core);
}
