
# Use OBJECT library (same as CubeMX's STM32_Drivers) so its .o files link directly
# into the executable. With STATIC, IRQ handlers defined here get shadowed by the
# weak Default_Handler definitions inside startup_stm32g474xx.s and never linked.
add_library(Control_Libs OBJECT
    user_driver.c
    current.c
    signal_cond.c
    reference.c
    voltage_qpr.c
    current_loop.c
    modulation.c
    control_app.c
)

target_include_directories(Control_Libs PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(Control_Libs PUBLIC
    stm32cubemx
)
