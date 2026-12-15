// Copyright (c) 2026 -  FluidNC contributors
// Use of this source code is governed by a GPLv3 license that can be found in the LICENSE file.

#include "HWCDCChannel.h"
#ifdef HAVE_USB_JTAG_CONSOLE

#    include "Serial.h"     // allChannels
#    include "NutsBolts.h"  // delay_ms

// The core defines no global HWCDC object unless ARDUINO_USB_CDC_ON_BOOT is
// set (see HWCDC.cpp), so this is the only instance.  HWCDC keeps its state
// in file-scope statics, so there must not be another one.
static HWCDC JtagSerial;

HWCDCChannel::HWCDCChannel(bool addCR) : Channel("usbjtag", addCR), _cdc(JtagSerial) {
    _lineedit = new Lineedit(this, _line, Channel::maxLine - 1);
}

// The USB-Serial/JTAG pins (USB_INT_PHY0_DM/DP_GPIO_NUM) are claimed through
// the peripheral manager here, so a config that also uses them as GPIOs
// breaks this console.
void HWCDCChannel::init() {
    _cdc.setRxBufferSize(RX_BUFFER_SIZE);
    _cdc.begin();
    allChannels.registration(this);
}

size_t HWCDCChannel::write(uint8_t c) {
    return _cdc.write(c);
}

// HWCDC::write() does not block when no host has the port open; it keeps the
// newest bytes in its TX ring and drops the oldest.
size_t HWCDCChannel::write(const uint8_t* buffer, size_t length) {
    // Replace \n with \r\n
    if (_addCR) {
        size_t rem      = length;
        char   lastchar = '\0';
        size_t j        = 0;
        while (rem) {
            const int bufsize = 80;
            uint8_t   modbuf[bufsize];
            // bufsize-1 in case the last character is \n
            size_t k = 0;
            while (rem && k < (bufsize - 1)) {
                char c = buffer[j++];
                if (c == '\n' && lastchar != '\r') {
                    modbuf[k++] = '\r';
                }
                lastchar    = c;
                modbuf[k++] = c;
                --rem;
            }
            _cdc.write(modbuf, k);
        }
        return length;
    }
    return _cdc.write(buffer, length);
}

int HWCDCChannel::available() {
    return _cdc.available();
}

int HWCDCChannel::peek() {
    return _cdc.peek();
}

int HWCDCChannel::read() {
    return _cdc.read();
}

int HWCDCChannel::rx_buffer_available() {
    return std::max(0, int(RX_BUFFER_SIZE) - _cdc.available());
}

bool HWCDCChannel::realtimeOkay(char c) {
    return _lineedit->realtime(c);
}

bool HWCDCChannel::lineComplete(char* line, char c) {
    if (_lineedit->step(c)) {
        _linelen        = _lineedit->finish();
        _line[_linelen] = '\0';
        strcpy(line, _line);
        _linelen = 0;
        return true;
    }
    return false;
}

size_t HWCDCChannel::timedReadBytes(char* buffer, size_t length, TickType_t timeout) {
    size_t remlen = length;

    uint8_t queued = 0;
    while (remlen && try_pop_queued_byte(queued)) {
        *buffer++ = queued;
        --remlen;
    }

    // HWCDC has no timed read, so poll once per millisecond
    while (remlen && timeout) {
        size_t thislen = _cdc.read(reinterpret_cast<uint8_t*>(buffer), remlen);
        if (thislen > remlen) {
            return 0;  // read() returns (size_t)-1 if begin() has not run
        }
        buffer += thislen;
        remlen -= thislen;
        if (remlen) {
            delay_ms(1);
            timeout -= 1;
        }
    }

    return length - remlen;
}

#endif  // HAVE_USB_JTAG_CONSOLE
