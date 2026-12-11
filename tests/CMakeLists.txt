# SPDX-License-Identifier: GPL-3.0-or-later
#
# Cada teste é um executável pequeno que compila só as classes que testa,
# sem subir a ilha nem precisar de D-Bus ou de tela.
add_executable(tst_countdown tst_countdown.cpp ${CMAKE_SOURCE_DIR}/src/features/countdown.cpp)
target_include_directories(tst_countdown PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_countdown PRIVATE Qt6::Test Qt6::Quick)
add_test(NAME countdown COMMAND tst_countdown)
set_tests_properties(countdown PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_screenpicker tst_screenpicker.cpp ${CMAKE_SOURCE_DIR}/src/app/screenpicker.cpp)
target_include_directories(tst_screenpicker PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_screenpicker PRIVATE Qt6::Test Qt6::Gui)
add_test(NAME screenpicker COMMAND tst_screenpicker)
set_tests_properties(screenpicker PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_commandline tst_commandline.cpp
    ${CMAKE_SOURCE_DIR}/src/app/commandline.cpp ${CMAKE_SOURCE_DIR}/src/features/countdown.cpp)
target_include_directories(tst_commandline PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_commandline PRIVATE Qt6::Test Qt6::Quick)
add_test(NAME commandline COMMAND tst_commandline)
set_tests_properties(commandline PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_ipcservice tst_ipcservice.cpp
    ${CMAKE_SOURCE_DIR}/src/app/ipcservice.cpp ${CMAKE_SOURCE_DIR}/src/features/countdown.cpp)
target_include_directories(tst_ipcservice PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_ipcservice PRIVATE Qt6::Test Qt6::Quick Qt6::DBus)
add_test(NAME ipcservice COMMAND tst_ipcservice)
set_tests_properties(ipcservice PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
