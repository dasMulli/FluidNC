# ESP32-S31 linker files

`vtable_in_dram.ld` lists the files whose vtables must be in RAM. It has the
same file list as the S3 version, with the Xtensa `.xt.prop` sections replaced
by the RISC-V `.srodata` and `.data.rel.ro` sections. See `../esp32/README.md`
for why vtables must be in DRAM.

There is no copy of the framework's `sections.ld` here. `vtable_in_dram.py`
runs before the build, copies the framework's `esp32s31/ld/sections.ld` into
the build directory, and adds `INCLUDE vtable_in_dram.ld` at the end of
`.dram0.data`, just before `_data_end`. The build stops with an error if the
framework's script no longer has exactly one `_data_end` assignment. Written
against Arduino-ESP32 4.0.0 / ESP-IDF v6.1.1 (`051e4c4eb20`).
