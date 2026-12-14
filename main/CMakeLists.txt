# main/CMakeLists.txt - registers every source file of the multi-file HAL
idf_component_register(
    SRCS "main.c"
         "i2c_devices.c"
         "io_hal.c"
    INCLUDE_DIRS "."
)
