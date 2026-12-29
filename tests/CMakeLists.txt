# Protocol tests: the host library against the real controller sketches, run on the PC.
#   cmake -S . -B build -DBUILD_TESTS=ON && cmake --build build && ctest --test-dir build
find_package(Threads REQUIRED)

add_executable(test_protocol test_protocol.cpp)
target_link_libraries(test_protocol PRIVATE ${LIB_NAME} Threads::Threads)

# add_controller(<board> <address pins> <SDA pin> <SCL pin> <extra definitions>)
function(add_controller board address_pins sda scl)
  add_executable(sim_${board} sim.cpp)
  target_include_directories(sim_${board} PRIVATE arduino)
  target_compile_options(sim_${board} PRIVATE -funsigned-char) # as on these boards
  target_link_libraries(sim_${board} PRIVATE Threads::Threads)
  target_compile_definitions(sim_${board} PRIVATE
    SIM_SKETCH="${PROJECT_SOURCE_DIR}/src/firmwares/uctrl_${board}/uctrl_${board}.ino"
    SIM_ADDRESS_PINS={${address_pins}} SIM_SDA=${sda} SIM_SCL=${scl} ${ARGN})
endfunction()

function(add_protocol_tests board)
  foreach(name ${ARGN})
    add_test(NAME ${board}.${name} COMMAND test_protocol $<TARGET_FILE:sim_${board}> ${name})
    set_tests_properties(${board}.${name} PROPERTIES TIMEOUT 8)
    if(name MATCHES "^wifi_") # they all use TCP port 5000
      set_tests_properties(${board}.${name} PROPERTIES RESOURCE_LOCK port5000)
    endif()
  endforeach()
endfunction()

add_controller(teensy "2,3,4,5,6" 18 19)          # S_TEENSY4
add_controller(pico "2,3,4,5,6" 18 19)            # pins of the sketch, S_PICO is wired differently
add_controller(xiao "1,2,3,4,43" 5 6 SIM_XIAO_ESP32S3) # S_XIAO v1.1: A0..A4 on D0, D1, D2, D3, D6

set(SERIAL_TESTS setup_counts_modules connection_test read_and_write set_led_colours
  read_15_modules read_16_modules read_31_modules)
foreach(board teensy pico xiao)
  add_protocol_tests(${board} ${SERIAL_TESTS})
endforeach()
add_protocol_tests(teensy failed_setup_adds_no_module)
add_protocol_tests(xiao wifi_set_led_colours wifi_read_31_modules wifi_commands_work_after_stream
  wifi_stream_31_modules)
