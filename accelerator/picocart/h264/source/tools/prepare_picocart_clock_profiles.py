"""Install explicit clock profiles, preserving the original 150 MHz bus kernel."""
import zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];runtime=ROOT/'build/video-runtime';dest=runtime/'firmware/romemu'
baseline=ROOT/'tools/picocart_bus_stock.inc'
if baseline.exists():
 kernel=baseline.read_text();original=''
else:
 # Bootstrap only: the shipped .inc is the self-contained baseline thereafter.
 with zipfile.ZipFile(ROOT/'web/picocart-video/dist/assets/picocart-video-source.zip') as z:original=z.read('build/video-runtime/firmware/romemu/main.c').decode()
 start=original.index('static void __not_in_flash_func(bus_core)(void) {');end=original.index('// Only while BUS_OFF is high:',start);kernel=original[start:end]
# The snapshot may contain the guarded trial in a later publication. Refuse
# silently accepting a changed baseline instead of guessing at its timing.
if 'write_settle_loops' in kernel:
 with zipfile.ZipFile(ROOT/'build/PicoCart-OC200-Trial-v0.1.zip') as outer:
  import io
  with zipfile.ZipFile(io.BytesIO(outer.read('SOURCE/base-video-v0.4-source.zip'))) as z:original=z.read('build/video-runtime/firmware/romemu/main.c').decode()
 start=original.index('static void __not_in_flash_func(bus_core)(void) {');end=original.index('// Only while BUS_OFF is high:',start);kernel=original[start:end]
assert 'for (volatile int i = 0; i < 4; i++)' in kernel and 'write_settle_loops' not in kernel
kernel=kernel.replace('static void __not_in_flash_func(bus_core)', 'static void __attribute__((noinline,noclone)) __not_in_flash_func(bus_core_150)',1)
def write(p,data):
 if not p.exists() or p.read_bytes()!=data:p.write_bytes(data)
write(dest/'picocart_bus_stock.inc',kernel.encode());write(baseline,kernel.encode())
for name in ['picocart_bus_strobed.inc','picocart_overclock.h','picocart_clock_profiles.h']:write(dest/name,(ROOT/'tools'/name).read_bytes())
p=dest/'main.c';s=p.read_text()
begin='// PICOCART_BUS_PROFILES_BEGIN';finish='// PICOCART_BUS_PROFILES_END'
if begin in s:start=s.index(begin);end=s.index(finish,start)+len(finish)
else:start=s.index('static void __not_in_flash_func(bus_core)(void) {');end=s.index('// Only while BUS_OFF is high:',start)
s=s[:start]+'''// PICOCART_BUS_PROFILES_BEGIN
#include "picocart_bus_stock.inc"
#if defined(PICOCART_OVERCLOCK_KHZ) && PICOCART_OVERCLOCK_KHZ > 150000
#include "picocart_bus_strobed.inc"
#endif
static void __not_in_flash_func(bus_core)(void) {
#if defined(PICOCART_OVERCLOCK_KHZ) && PICOCART_OVERCLOCK_KHZ > 150000
    if(picocart_overclock_running)bus_core_clocked();
#endif
    bus_core_150();
}
// PICOCART_BUS_PROFILES_END

'''+s[end:].lstrip('\r\n');write(p,s.encode())
p=dest/'CMakeLists.txt';s=p.read_text();marker='# PICOCART_CLOCK_PROFILES_BEGIN'
block='''
# PICOCART_CLOCK_PROFILES_BEGIN
foreach(flagvar CMAKE_C_FLAGS CMAKE_C_FLAGS_RELEASE CMAKE_C_FLAGS_DEBUG CMAKE_CXX_FLAGS CMAKE_ASM_FLAGS CMAKE_ASM_FLAGS_RELEASE)
 if("${${flagvar}}" MATCHES "PICOCART_OVERCLOCK_KHZ|PICO_FLASH_SPI_CLKDIV")
  message(FATAL_ERROR "Conflicting clock/flash compiler flags: choose PICOCART_CLOCK_MHZ instead")
 endif()
endforeach()
set(PICOCART_CLOCK_MHZ "300" CACHE STRING "Explicit PicoCart clock profile: 150, 200, 252, 300")
set_property(CACHE PICOCART_CLOCK_MHZ PROPERTY STRINGS 150 200 252 300)
if(NOT PICOCART_CLOCK_MHZ MATCHES "^(150|200|252|300)$")
 message(FATAL_ERROR "Unsupported PICOCART_CLOCK_MHZ; choose 150, 200, 252 or 300")
endif()
math(EXPR PICOCART_PROFILE_KHZ "${PICOCART_CLOCK_MHZ} * 1000")
set_source_files_properties(main.c PROPERTIES COMPILE_DEFINITIONS PICOCART_OVERCLOCK_KHZ=${PICOCART_PROFILE_KHZ})
if(PICOCART_CLOCK_MHZ STREQUAL "150")
 set(PICOCART_FLASH_DIV 2)
elseif(PICOCART_CLOCK_MHZ STREQUAL "300")
 set(PICOCART_FLASH_DIV 6)
else()
 set(PICOCART_FLASH_DIV 4)
endif()
if(TARGET bs2_default)
 target_compile_definitions(bs2_default PRIVATE PICO_FLASH_SPI_CLKDIV=${PICOCART_FLASH_DIV})
else()
 message(FATAL_ERROR "Expected RP2350 boot stage target bs2_default")
endif()
# PICOCART_CLOCK_PROFILES_END
'''
if marker in s:
 start=s.index(marker);end=s.index('# PICOCART_CLOCK_PROFILES_END',start)+len('# PICOCART_CLOCK_PROFILES_END')
 s=s[:start].rstrip()+'\n\n'+block.lstrip()+s[end:].lstrip('\r\n')
else:s=s.rstrip()+'\n\n'+block.lstrip()
write(p,s.encode());print('150 MHz baseline and strobe-qualified overclock server prepared.')
