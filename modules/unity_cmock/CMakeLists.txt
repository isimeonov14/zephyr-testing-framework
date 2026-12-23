# Unity and CMock for native_sim unit tests. West fetches both (see west.yml).
#
#   unity_test(<test.c>)    Build a Unity test file; every test_*() runs automatically.
#   cmock_mock(<header.h>)  Replace the functions in a header with mock_<header>.h.
#
# Call both after find_package(Zephyr) and project().
if(CONFIG_UNITY_CMOCK)
  find_program(RUBY_EXECUTABLE ruby REQUIRED)

  set(unity_dir ${ZEPHYR_BASE}/../modules/test/unity)
  set(cmock_dir ${ZEPHYR_BASE}/../modules/test/cmock)
  set_property(GLOBAL PROPERTY UNITY_CMOCK_CONFIG ${CMAKE_CURRENT_SOURCE_DIR}/cmock.yml)
  set_property(GLOBAL PROPERTY UNITY_CMOCK_UNITY_DIR ${unity_dir})
  set_property(GLOBAL PROPERTY UNITY_CMOCK_CMOCK_DIR ${cmock_dir})

  zephyr_include_directories(${unity_dir}/src ${cmock_dir}/src)
  zephyr_library()
  zephyr_library_sources(src/main.c ${unity_dir}/src/unity.c ${cmock_dir}/src/cmock.c)
endif()

function(unity_test source)
  get_property(config GLOBAL PROPERTY UNITY_CMOCK_CONFIG)
  get_property(unity_dir GLOBAL PROPERTY UNITY_CMOCK_UNITY_DIR)
  get_filename_component(source ${source} ABSOLUTE)
  set(runner ${CMAKE_CURRENT_BINARY_DIR}/unity_runner.c)

  add_custom_command(
    OUTPUT ${runner}
    COMMAND ${RUBY_EXECUTABLE} ${unity_dir}/auto/generate_test_runner.rb
            ${config} ${source} ${runner}
    DEPENDS ${source} ${config}
    COMMENT "Generating Unity test runner"
  )
  target_sources(app PRIVATE ${source} ${runner})
endfunction()

function(cmock_mock header)
  get_property(config GLOBAL PROPERTY UNITY_CMOCK_CONFIG)
  get_property(unity_dir GLOBAL PROPERTY UNITY_CMOCK_UNITY_DIR)
  get_property(cmock_dir GLOBAL PROPERTY UNITY_CMOCK_CMOCK_DIR)
  get_filename_component(header ${header} ABSOLUTE)
  get_filename_component(name ${header} NAME_WE)
  get_filename_component(header_dir ${header} DIRECTORY)
  set(mock_dir ${CMAKE_CURRENT_BINARY_DIR}/mocks)

  add_custom_command(
    OUTPUT ${mock_dir}/mock_${name}.c ${mock_dir}/mock_${name}.h
    COMMAND ${CMAKE_COMMAND} -E env UNITY_DIR=${unity_dir}
            ${RUBY_EXECUTABLE} ${cmock_dir}/lib/cmock.rb
            -o${config} --mock_path=${mock_dir} ${header}
    DEPENDS ${header} ${config}
    COMMENT "Generating mock_${name}"
  )
  target_sources(app PRIVATE ${mock_dir}/mock_${name}.c ${mock_dir}/mock_${name}.h)
  target_include_directories(app PRIVATE ${mock_dir} ${header_dir})
endfunction()
