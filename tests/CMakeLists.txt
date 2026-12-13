# SPDX-License-Identifier: GPL-3.0-or-later
#
# Cada teste é um executável pequeno que compila só as classes que testa,
# sem subir a ilha nem precisar de D-Bus ou de tela.
add_executable(tst_countdown tst_countdown.cpp ${CMAKE_SOURCE_DIR}/src/features/countdown.cpp ${CMAKE_SOURCE_DIR}/src/ui/alarmsound.cpp)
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
    ${CMAKE_SOURCE_DIR}/src/app/commandline.cpp ${CMAKE_SOURCE_DIR}/src/features/countdown.cpp ${CMAKE_SOURCE_DIR}/src/ui/alarmsound.cpp)
target_include_directories(tst_commandline PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_commandline PRIVATE Qt6::Test Qt6::Quick)
add_test(NAME commandline COMMAND tst_commandline)
set_tests_properties(commandline PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_ipcservice tst_ipcservice.cpp
    ${CMAKE_SOURCE_DIR}/src/app/ipcservice.cpp ${CMAKE_SOURCE_DIR}/src/features/countdown.cpp ${CMAKE_SOURCE_DIR}/src/ui/alarmsound.cpp)
target_include_directories(tst_ipcservice PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_ipcservice PRIVATE Qt6::Test Qt6::Quick Qt6::DBus)
add_test(NAME ipcservice COMMAND tst_ipcservice)
set_tests_properties(ipcservice PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_autostart tst_autostart.cpp ${CMAKE_SOURCE_DIR}/src/settings/autostart.cpp)
target_include_directories(tst_autostart PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_autostart PRIVATE Qt6::Test Qt6::Core)
add_test(NAME autostart COMMAND tst_autostart)

add_executable(tst_motionpreferences tst_motionpreferences.cpp
    ${CMAKE_SOURCE_DIR}/src/settings/motionpreferences.cpp ${CMAKE_SOURCE_DIR}/src/settings/config.cpp ${CMAKE_SOURCE_DIR}/src/core/quickreplies.cpp ${CMAKE_SOURCE_DIR}/src/core/viplist.cpp)
target_include_directories(tst_motionpreferences PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_motionpreferences PRIVATE Qt6::Test Qt6::Gui)
add_test(NAME motionpreferences COMMAND tst_motionpreferences)
set_tests_properties(motionpreferences PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_config tst_config.cpp ${CMAKE_SOURCE_DIR}/src/settings/config.cpp ${CMAKE_SOURCE_DIR}/src/core/quickreplies.cpp ${CMAKE_SOURCE_DIR}/src/core/viplist.cpp)
target_include_directories(tst_config PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_config PRIVATE Qt6::Test Qt6::Gui)
add_test(NAME config COMMAND tst_config)
set_tests_properties(config PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_priorityqueue tst_priorityqueue.cpp
    ${CMAKE_SOURCE_DIR}/src/core/priorityqueue.cpp ${CMAKE_SOURCE_DIR}/src/core/notification.cpp)
target_include_directories(tst_priorityqueue PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_priorityqueue PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME priorityqueue COMMAND tst_priorityqueue)

add_executable(tst_timeformat tst_timeformat.cpp ${CMAKE_SOURCE_DIR}/src/core/timeformat.cpp)
target_include_directories(tst_timeformat PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_timeformat PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME timeformat COMMAND tst_timeformat)

add_executable(tst_history tst_history.cpp
    ${CMAKE_SOURCE_DIR}/src/core/history.cpp ${CMAKE_SOURCE_DIR}/src/core/notification.cpp)
target_include_directories(tst_history PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_history PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME history COMMAND tst_history)

add_executable(tst_phonebattery tst_phonebattery.cpp ${CMAKE_SOURCE_DIR}/src/core/phonebattery.cpp)
target_include_directories(tst_phonebattery PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_phonebattery PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME phonebattery COMMAND tst_phonebattery)

add_executable(tst_calltracker tst_calltracker.cpp ${CMAKE_SOURCE_DIR}/src/core/calltracker.cpp)
target_include_directories(tst_calltracker PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_calltracker PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME calltracker COMMAND tst_calltracker)

add_executable(tst_replysession tst_replysession.cpp
    ${CMAKE_SOURCE_DIR}/src/core/replysession.cpp ${CMAKE_SOURCE_DIR}/src/core/notification.cpp)
target_include_directories(tst_replysession PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_replysession PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME replysession COMMAND tst_replysession)

add_executable(tst_notificationflow tst_notificationflow.cpp
    ${CMAKE_SOURCE_DIR}/src/core/notificationflow.cpp ${CMAKE_SOURCE_DIR}/src/core/priorityqueue.cpp
    ${CMAKE_SOURCE_DIR}/src/core/notification.cpp)
target_include_directories(tst_notificationflow PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_notificationflow PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME notificationflow COMMAND tst_notificationflow)

add_executable(tst_islandcoordinator tst_islandcoordinator.cpp ${CMAKE_SOURCE_DIR}/src/core/islandcoordinator.cpp)
target_include_directories(tst_islandcoordinator PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_islandcoordinator PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME islandcoordinator COMMAND tst_islandcoordinator)

# O provider de ícones lê os SVGs embutidos: o teste leva os mesmos arquivos.
file(GLOB_RECURSE ISLET_TEST_ICON_FILES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/qml/icons/*/*.svg)
add_executable(tst_glyphs tst_glyphs.cpp ${CMAKE_SOURCE_DIR}/src/ui/glyphs.cpp)
qt_add_resources(tst_glyphs icons PREFIX /icons BASE ${CMAKE_SOURCE_DIR}/qml/icons FILES ${ISLET_TEST_ICON_FILES})
target_include_directories(tst_glyphs PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_glyphs PRIVATE Qt6::Test Qt6::Quick)
add_test(NAME glyphs COMMAND tst_glyphs)

add_executable(tst_doctorreport tst_doctorreport.cpp ${CMAKE_SOURCE_DIR}/src/core/doctorreport.cpp)
target_include_directories(tst_doctorreport PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_doctorreport PRIVATE Qt6::Test Qt6::Core)
add_test(NAME doctorreport COMMAND tst_doctorreport)

# Teste visual (tests/visual): desenha cada estado da demo e compara com as imagens de referência.
# Desligado por padrão: precisa de xvfb-run, python3 com Pillow e do ambiente da CI (fontes e Mesa
# iguais aos das referências). Ligue com -DISLET_VISUAL_TESTS=ON.
option(ISLET_VISUAL_TESTS "Roda o teste visual no ctest" OFF)
if(ISLET_VISUAL_TESTS)
    add_test(NAME visual
        COMMAND ${CMAKE_COMMAND} -E env ISLET_BIN=$<TARGET_FILE:islet> ${CMAKE_SOURCE_DIR}/tests/visual/run.sh)
    set_tests_properties(visual PROPERTIES TIMEOUT 400)
endif()

add_executable(tst_verificationcode tst_verificationcode.cpp ${CMAKE_SOURCE_DIR}/src/core/verificationcode.cpp)
target_include_directories(tst_verificationcode PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_verificationcode PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME verificationcode COMMAND tst_verificationcode)

add_executable(tst_linkextractor tst_linkextractor.cpp ${CMAKE_SOURCE_DIR}/src/core/linkextractor.cpp)
target_include_directories(tst_linkextractor PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_linkextractor PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME linkextractor COMMAND tst_linkextractor)

add_executable(tst_phonenumber tst_phonenumber.cpp ${CMAKE_SOURCE_DIR}/src/core/phonenumber.cpp)
target_include_directories(tst_phonenumber PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_phonenumber PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME phonenumber COMMAND tst_phonenumber)

add_executable(tst_quickreplies tst_quickreplies.cpp ${CMAKE_SOURCE_DIR}/src/core/quickreplies.cpp)
target_include_directories(tst_quickreplies PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_quickreplies PRIVATE Qt6::Test Qt6::Core)
add_test(NAME quickreplies COMMAND tst_quickreplies)

add_executable(tst_viplist tst_viplist.cpp ${CMAKE_SOURCE_DIR}/src/core/viplist.cpp)
target_include_directories(tst_viplist PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_viplist PRIVATE Qt6::Test Qt6::Core)
add_test(NAME viplist COMMAND tst_viplist)

add_executable(tst_notificationgate tst_notificationgate.cpp ${CMAKE_SOURCE_DIR}/src/core/notificationgate.cpp)
target_include_directories(tst_notificationgate PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_notificationgate PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME notificationgate COMMAND tst_notificationgate)

add_executable(tst_donotdisturb tst_donotdisturb.cpp ${CMAKE_SOURCE_DIR}/src/ui/donotdisturb.cpp)
target_include_directories(tst_donotdisturb PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_donotdisturb PRIVATE Qt6::Test Qt6::DBus)
add_test(NAME donotdisturb COMMAND tst_donotdisturb)

add_executable(tst_focussession tst_focussession.cpp ${CMAKE_SOURCE_DIR}/src/core/focussession.cpp)
target_include_directories(tst_focussession PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_focussession PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME focussession COMMAND tst_focussession)

add_executable(tst_volumescroll tst_volumescroll.cpp ${CMAKE_SOURCE_DIR}/src/core/volumescroll.cpp)
target_include_directories(tst_volumescroll PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_volumescroll PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME volumescroll COMMAND tst_volumescroll)

add_executable(tst_accentcolor tst_accentcolor.cpp ${CMAKE_SOURCE_DIR}/src/settings/accentcolor.cpp ${CMAKE_SOURCE_DIR}/src/settings/config.cpp ${CMAKE_SOURCE_DIR}/src/core/quickreplies.cpp ${CMAKE_SOURCE_DIR}/src/core/viplist.cpp)
target_include_directories(tst_accentcolor PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_accentcolor PRIVATE Qt6::Test Qt6::Gui)
add_test(NAME accentcolor COMMAND tst_accentcolor)

add_executable(tst_coversampler tst_coversampler.cpp ${CMAKE_SOURCE_DIR}/src/ui/coversampler.cpp)
target_include_directories(tst_coversampler PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_coversampler PRIVATE Qt6::Test Qt6::Quick)
add_test(NAME coversampler COMMAND tst_coversampler)
set_tests_properties(coversampler PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_executable(tst_snoozebox tst_snoozebox.cpp ${CMAKE_SOURCE_DIR}/src/core/snoozebox.cpp)
target_include_directories(tst_snoozebox PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(tst_snoozebox PRIVATE Qt6::Test Qt6::Qml)
add_test(NAME snoozebox COMMAND tst_snoozebox)
