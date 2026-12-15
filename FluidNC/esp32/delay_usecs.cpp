#include "Driver/delay_usecs.h"

#include <esp_attr.h>  // IRAM_ATTR
#if __riscv
#    include <esp_cpu.h>  // esp_cpu_get_cycle_count
#else
#    include <xtensa/core-macros.h>
#endif

#include <sdkconfig.h>
#ifdef CONFIG_IDF_TARGET_ESP32S31
#    if CONFIG_PM_ENABLE
#        error "The per-core cycle-counter sync in timing_init() assumes power management is off (CONFIG_PM_ENABLE)"
#    endif
#    include <esp_rom_sys.h>  // esp_rom_get_cpu_ticks_per_us
#    include <esp_ipc_isr.h>  // esp_ipc_isr_call
#    include <freertos/FreeRTOS.h>
#    include "Logging.h"

// Each core has its own cycle counter.  Core 0's has been counting since the
// bootloader ran, so at boot core 1's counter is about 290 ms behind.  A task
// that moves to the other core in the middle of delay_us() would then wait
// that much too long, or return at once.  Zero both counters at the same
// moment so that they agree.  Both counters run from the CPU clock, so they
// stay together as long as neither core is clock-gated or frequency-scaled,
// i.e. with power management off (CONFIG_PM_ENABLE is not set).
//
// The caller, on either core, enters a critical section and uses
// esp_ipc_isr_call() to run cycle_sync_other_core() on the other core in a
// high-priority interrupt; esp_ipc_isr_call() returns once that callback is
// running.  Neither side depends on the scheduler or the tick.  One atomic
// state decides the outcome exactly once: the caller's compare-and-swap
// WAIT -> GO, or the callback's WAIT -> ABORT when it has waited 1 ms.
// Each side zeroes its counter only if the state is GO, so either both
// counters are zeroed or neither is touched.  The caller zeroes right after
// its compare-and-swap, and the callback is already polling when
// esp_ipc_isr_call() returns, so the two zeroes are apart by the time GO
// takes to reach the other core (measured: 80-150 cycles).
// The callback gives up after 1 ms, and a failure is logged.  The only other
// wait is inside esp_ipc_isr_call(), until the other core takes the
// high-priority interrupt; IDF's own flash and stall code relies on the same.
enum : int { SYNC_WAIT, SYNC_GO, SYNC_ABORT };
static int cycle_sync_state;

static void IRAM_ATTR cycle_sync_other_core(void* arg) {
    uint32_t start = (uint32_t)getCpuTicks();
    uint32_t limit = ticks_per_us * 1000;
    while (__atomic_load_n(&cycle_sync_state, __ATOMIC_ACQUIRE) == SYNC_WAIT) {
        if ((uint32_t)getCpuTicks() - start > limit) {
            int expected = SYNC_WAIT;
            __atomic_compare_exchange_n(&cycle_sync_state, &expected, SYNC_ABORT, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
        }
    }
    if (__atomic_load_n(&cycle_sync_state, __ATOMIC_ACQUIRE) == SYNC_GO) {
        esp_cpu_set_cycle_count(0);
    }
}

static void sync_cycle_counters() {
    static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

    __atomic_store_n(&cycle_sync_state, SYNC_WAIT, __ATOMIC_RELEASE);
    portENTER_CRITICAL(&mux);
    esp_ipc_isr_call(cycle_sync_other_core, NULL);
    int  expected = SYNC_WAIT;
    bool go       = __atomic_compare_exchange_n(&cycle_sync_state, &expected, SYNC_GO, false, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
    if (go) {
        esp_cpu_set_cycle_count(0);
    }
    portEXIT_CRITICAL(&mux);
    if (!go) {
        log_error("CPU cycle counter sync failed; delay_us() is wrong if a task changes cores");
    }
}
#endif

// #include <esp_clk_tree.h>
// esp_clk_cpu_freq() was present in some versions of ESP-IDF but the version
// of framework-arduinoespressif32 that we are using does not have the associated
// libesp_hw_support.a library in the esp32s3 subdirectory.  It is present in the
// other subdirectories (esp32/, esp32s2/ and esp32c3)
int esp_clk_cpu_freq(void) {
    // This is how to do it with newer ESP-IDF versions
    // uint32_t cpu_freq_hz;
    // esp_clk_tree_src_get_freq_hz(SOC_CPU_CLK_SRC_XTAL, ESP_CLK_TREE_SRC_FREQ_PRECISION_APPROX, &cpu_freq_hz);
    // return cpu_freq_hz;

    return 240000000;
}

uint32_t ticks_per_us;

// cppcheck-suppress unusedFunction
void timing_init() {
#ifdef CONFIG_IDF_TARGET_ESP32S31
    ticks_per_us = esp_rom_get_cpu_ticks_per_us();
    sync_cycle_counters();
#else
    ticks_per_us = esp_clk_cpu_freq() / 1000000;
#endif
}

void IRAM_ATTR delay_us(int32_t us) {
    spinUntil(usToEndTicks(us));
}

int32_t IRAM_ATTR usToCpuTicks(int32_t us) {
    return us * ticks_per_us;
}

// The tick arithmetic is done in uint32_t because the counter wraps.  With
// int32_t the overflow is undefined, and GCC turns "(now - end) < 0" into
// "now < end", which returns at once whenever end has wrapped negative.
int32_t IRAM_ATTR usToEndTicks(int32_t us) {
    return (int32_t)((uint32_t)getCpuTicks() + (uint32_t)usToCpuTicks(us));
}

// The usable range is half the 32-bit counter wrap: just under 9 seconds
// at 240 MHz and 6.7 seconds at 320 MHz, but this really should be used
// only for short delays up to a few tens of microseconds.

void IRAM_ATTR spinUntil(int32_t endTicks) {
    while ((int32_t)((uint32_t)getCpuTicks() - (uint32_t)endTicks) < 0) {
#ifdef ESP32
        asm volatile("nop");
#endif
    }
}

// Short delays measured using the CPU cycle counter.  There is a ROM
// routine "esp_delay_us(us)" that almost does what what we need,
// except that it is in ROM and thus dodgy for use from ISRs.  We
// duplicate the esp_delay_us() here, but placed in IRAM, inlined,
// and factored so it can be used in different ways.

int32_t IRAM_ATTR getCpuTicks() {
#if __riscv
    return esp_cpu_get_cycle_count();
#else
    return XTHAL_GET_CCOUNT();
#endif
}
