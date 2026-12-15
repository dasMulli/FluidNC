# FluidNC calls virtual methods from interrupt handlers, so the vtables of
# the classes involved must be in RAM (see ../esp32/README.md).
# vtable_in_dram.ld lists them; it has to be included at the end of the
# .dram0.data output section of the framework's sections.ld.
#
# Copy the framework's sections.ld into the build directory with that
# INCLUDE added, and put that directory first on the linker search path so
# "-T sections.ld" finds the patched copy.  This directory goes on the path
# too, so the linker finds vtable_in_dram.ld.

Import("env")

import os

ANCHOR = "    _data_end = ABSOLUTE(.);\n"
INCLUDE = "    INCLUDE vtable_in_dram.ld\n\n"


def find_sections_ld():
    # The framework adds its ld directory to LIBPATH when it is built, which
    # can be after this script runs, so locate it from the package instead.
    libs = env.PioPlatform().get_package_dir("framework-arduinoespressif32-libs")
    variant = env.BoardConfig().get("build.chip_variant", env.BoardConfig().get("build.mcu"))
    if libs:
        path = os.path.join(libs, variant, "ld", "sections.ld")
        if os.path.isfile(path):
            return path
    return None


src = find_sections_ld()
if src is None:
    env.Exit("vtable_in_dram.py: framework sections.ld not found")

with open(src) as f:
    text = f.read()

if text.count(ANCHOR) != 1:
    env.Exit("vtable_in_dram.py: expected one _data_end assignment in " + src)
text = text.replace(ANCHOR, INCLUDE + ANCHOR)

out_dir = os.path.join(env.subst("$BUILD_DIR"), "ld_vtable_in_dram")
os.makedirs(out_dir, exist_ok=True)
out = os.path.join(out_dir, "sections.ld")
# Rewrite only on change, so the link isn't redone needlessly
old = None
if os.path.isfile(out):
    with open(out) as f:
        old = f.read()
if old != text:
    with open(out, "w") as f:
        f.write(text)

env.Prepend(LIBPATH=[out_dir, os.path.join(env.subst("$PROJECT_DIR"), "FluidNC", "ld", "esp32s31")])
# SCons does not track linker scripts, so relink when either one changes
env.Depends("$BUILD_DIR/${PROGNAME}.elf", [out, os.path.join(env.subst("$PROJECT_DIR"), "FluidNC", "ld", "esp32s31", "vtable_in_dram.ld")])
