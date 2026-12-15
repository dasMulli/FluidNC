// Copyright (c) 2026 -  FluidNC contributors
// Use of this source code is governed by a GPLv3 license that can be found in the LICENSE file.

// Console channel on the chip's USB-Serial/JTAG controller, through the
// Arduino HWCDC class.  The controller handles USB enumeration and the
// esptool RTS/DTR reset in hardware, so unlike USBCDCChannel (TinyUSB) this
// needs no USB event handling or reset emulation.
//
// Only built on targets whose Platform.h defines HAVE_USB_JTAG_CONSOLE.

#pragma once

#include "Platform.h"
#ifdef HAVE_USB_JTAG_CONSOLE

#    include <HWCDC.h>

#    include "Channel.h"
#    include "lineedit.h"

class HWCDCChannel : public Channel {
private:
    static constexpr size_t RX_BUFFER_SIZE = 1040;  // 1K + change, as USBCDCChannel

    Lineedit* _lineedit;
    HWCDC&    _cdc;

public:
    HWCDCChannel(bool addCR = false);

    void init() override;

    // Print methods (Stream inherits from Print)
    size_t write(uint8_t c) override;
    size_t write(const uint8_t* buf, size_t len) override;

    // Stream methods (Channel inherits from Stream)
    int peek(void) override;
    int available(void) override;
    int read() override;

    // Channel methods
    int    rx_buffer_available() override;
    size_t timedReadBytes(char* buffer, size_t length, TickType_t timeout) override;
    size_t timedReadBytes(uint8_t* buffer, size_t length, TickType_t timeout) { return timedReadBytes((char*)buffer, length, timeout); };
    bool   realtimeOkay(char c) override;
    bool   lineComplete(char* line, char c) override;
};
extern HWCDCChannel JtagChannel;

#endif  // HAVE_USB_JTAG_CONSOLE
