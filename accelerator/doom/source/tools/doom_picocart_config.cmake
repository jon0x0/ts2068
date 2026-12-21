# Dedicated application adaptation, applied after upstream creates its targets.
if(NOT PROJECT_NAME STREQUAL "Chocolate Doom")
  return()
endif()
get_filename_component(DOOM_WORKSPACE "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
function(doom_picocart_adaptation)
  set(root "${DOOM_WORKSPACE}")
  get_target_property(sources common INTERFACE_SOURCES)
  list(FILTER sources EXCLUDE REGEX "(^|/)i_main\\.c$")
  set_property(TARGET common PROPERTY INTERFACE_SOURCES "${sources}")
  target_sources(common INTERFACE "${root}/firmware/doom/main.c")
  get_target_property(sources common_pico INTERFACE_SOURCES)
  list(FILTER sources EXCLUDE REGEX "(^|/)(i_video|i_input|i_picosound|piconet|i_system|i_timer)\\.c$")
  set_property(TARGET common_pico PROPERTY INTERFACE_SOURCES "${sources}")
  target_sources(common_pico INTERFACE "${root}/build/doom/generated/i_video.c"
    "${root}/build/doom/generated/i_system.c"
    "${root}/firmware/doom/input.c" "${root}/firmware/doom/bridge.c"
    "${root}/firmware/doom/timer.c"
    "${root}/firmware/doom/sound.c" "${root}/modules/doom/display.c" "${root}/modules/doom/overlay.c" "${root}/modules/doom/mode9_codegen.c" "${root}/modules/doom/block_modes.c"
    "${root}/modules/doom/ecm_sierra.c" "${root}/build/doom/generated/cart.S")
  get_target_property(sources game INTERFACE_SOURCES)
  list(FILTER sources EXCLUDE REGEX "(^|/)(i_sound|i_oplmusic|d_loop)\\.c$")
  set_property(TARGET game PROPERTY INTERFACE_SOURCES "${sources}")
  target_sources(game INTERFACE "${root}/build/doom/generated/d_loop.c")
  set_property(TARGET render_newhope PROPERTY INTERFACE_SOURCES "${root}/build/doom/generated/pd_render.cpp")
  get_target_property(sources doom INTERFACE_SOURCES)
  list(FILTER sources EXCLUDE REGEX "(^|/)(m_menu|g_game)\\.c$")
  set_property(TARGET doom PROPERTY INTERFACE_SOURCES "${sources}")
  target_sources(doom INTERFACE "${root}/build/doom/generated/m_menu.c" "${root}/build/doom/generated/g_game.c")
  target_include_directories(doom_tiny PRIVATE "${root}/third_party/rp2040-doom/src/doom")
  foreach(t common_pico doom_tiny)
    if(t STREQUAL "common_pico")
      set(prop INTERFACE_COMPILE_DEFINITIONS)
    else()
      set(prop COMPILE_DEFINITIONS)
    endif()
    get_target_property(defs ${t} ${prop})
    list(REMOVE_ITEM defs "PICO_USE_SW_SPIN_LOCKS=0" "USE_PICO_NET=1")
    set_property(TARGET ${t} PROPERTY ${prop} "${defs}")
  endforeach()
  target_compile_definitions(doom_tiny PRIVATE PICO_USE_SW_SPIN_LOCKS=1 USE_PICO_NET=0
    NO_USE_SAVE=1 NO_USE_LOAD=1 NO_USE_ENDDOOM=1 NO_USE_UART=1 PICO_STACK_SIZE=4096)
  target_include_directories(doom_tiny PRIVATE "${root}/firmware/doom" "${root}/modules/doom"
    "${root}/third_party/rp2040-doom/src" "${root}/third_party/rp2040-doom/src/pico")
  target_link_libraries(doom_tiny PRIVATE hardware_adc)
  # The fixed three-component diffusion loops need speed optimisation; the
  # rest of the image remains size optimised to fit internal flash.
  set_property(SOURCE "${root}/modules/doom/ecm_sierra.c" DIRECTORY "${PROJECT_SOURCE_DIR}/src"
    APPEND PROPERTY COMPILE_OPTIONS "-O3")
  # SDK 2.2's exclusive-handler setter calls a helper compiled only when
  # shared handlers are enabled. Keep that implementation for the power alarm.
  foreach(irq_source irq.c irq_handler_chain.S)
    set_property(SOURCE "${PICO_SDK_PATH}/src/rp2_common/hardware_irq/${irq_source}"
      DIRECTORY "${PROJECT_SOURCE_DIR}/src" APPEND PROPERTY COMPILE_DEFINITIONS
      PICO_DISABLE_SHARED_IRQ_HANDLERS=0)
  endforeach()
  set(DOOM_CLOCK_MHZ "150" CACHE STRING "DOOM CPU profile: 150, 200, 252, 300")
  if(NOT DOOM_CLOCK_MHZ MATCHES "^(150|200|252|300)$")
    message(FATAL_ERROR "Unsupported DOOM_CLOCK_MHZ")
  endif()
  math(EXPR khz "${DOOM_CLOCK_MHZ} * 1000")
  set_property(SOURCE "${root}/firmware/doom/bridge.c" DIRECTORY "${PROJECT_SOURCE_DIR}/src"
    APPEND PROPERTY COMPILE_DEFINITIONS "PICOCART_OVERCLOCK_KHZ=${khz}")
  if(DOOM_CLOCK_MHZ STREQUAL "150")
    set(divider 2)
  elseif(DOOM_CLOCK_MHZ STREQUAL "300")
    set(divider 6)
  else()
    set(divider 4)
  endif()
  target_compile_definitions(bs2_default PRIVATE PICO_FLASH_SPI_CLKDIV=${divider})
  pico_enable_stdio_uart(doom_tiny 0)
  pico_enable_stdio_usb(doom_tiny 0)
endfunction()
cmake_language(DEFER CALL doom_picocart_adaptation)
