# SPDX-License-Identifier: GPL-3.0-or-later
#
# Cada teste é um executável pequeno que compila só as classes que testa,
# sem subir a ilha nem precisar de D-Bus ou de tela.
add_executable(tst_countdown tst_countdown.cpp ${CMAKE_SOURCE_DIR}/src/features/countdown.cpp)
target_include_directories(tst_countdown PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_countdown PRIVATE Qt6::Test Qt6::Quick)
add_test(NAME countdown COMMAND tst_countdown)
set_tests_properties(countdown PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
