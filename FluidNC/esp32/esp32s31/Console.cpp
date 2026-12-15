#include "Platform.h"

#include "HWCDCChannel.h"
#include "USBCDCChannel.h"

HWCDCChannel  JtagChannel(true);
USBCDCChannel CDCChannel(true);

#include "UartChannel.h"

#include "Settings.h"
#include "NutsBolts.h"  // delay_ms

// This derived class overrides init() to setup the primary UART
class UartConsole : public UartChannel {
public:
    UartConsole() : UartChannel(0, true) {}
    void init() override {
        auto uart0 = new Uart(uint32_t(0));
        uart0->setTxBufferSize(TX_BUFFER_SIZE);
        uart0->begin(BAUD_RATE, UartData::Bits8, UartStop::Bits1, UartParity::None);
        UartChannel::init(uart0);

        // Start the USB consoles from the NVS setting, before the config is
        // loaded, so boot messages are visible on boards that have no
        // USB-serial chip.
        static auto* cdc_enable = new EnumSetting("USB CDC Enable", WEBSET, WG, NULL, "USBCDC/Enable", true, &onoffOptions);
        if (cdc_enable->get()) {
            // USB-Serial/JTAG takes GPIO 33/34; a config that uses those
            // pins for anything else breaks this console.
            JtagChannel.init();
            // TinyUSB CDC on the USB OTG port (high-speed UTMI PHY).  If USB
            // host is later configured, UsbHostUart::begin() refuses to start
            // while TinyUSB holds the OTG port.
            CDCChannel.init();
            // Give a terminal emulator time to connect before any
            // startup/boot messages are sent.
            delay_ms(1000);
        }
    }
};
UartConsole Uart0;
Channel&    Console = Uart0;
