if(CONFIG_FAKE_IMU)
  zephyr_library()
  zephyr_library_sources(src/fake_imu.c)
endif()
