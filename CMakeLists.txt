# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.21)
project(islet VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Avisos do compilador ligados no projeto todo: código novo precisa compilar limpo.
add_compile_options(-Wall -Wextra)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick DBus)
find_package(Qt6 6.5 REQUIRED COMPONENTS Test)
find_package(LayerShellQt REQUIRED)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(islet
    src/app/main.cpp
    src/app/application.cpp src/app/application.h
    src/app/commandline.cpp src/app/commandline.h
    src/app/ipcservice.cpp src/app/ipcservice.h
    src/app/layerwindow.cpp src/app/layerwindow.h
    src/app/screenpicker.cpp src/app/screenpicker.h
    src/settings/settingspanel.cpp src/settings/settingspanel.h
    src/settings/autostart.cpp src/settings/autostart.h
    src/settings/motionpreferences.cpp src/settings/motionpreferences.h
)

# Os arquivos QML ficam em qml/, mas dentro do módulo aparecem na raiz
# (assim "Main" e "ArtImage" são carregados por nome).
set_source_files_properties(qml/Main.qml PROPERTIES QT_RESOURCE_ALIAS Main.qml)
set_source_files_properties(qml/ArtImage.qml PROPERTIES QT_RESOURCE_ALIAS ArtImage.qml)
set_source_files_properties(qml/VolumeIcon.qml PROPERTIES QT_RESOURCE_ALIAS VolumeIcon.qml)
set_source_files_properties(qml/MarqueeText.qml PROPERTIES QT_RESOURCE_ALIAS MarqueeText.qml)
set_source_files_properties(qml/ListEditor.qml PROPERTIES QT_RESOURCE_ALIAS ListEditor.qml)
set_source_files_properties(qml/Icon.qml PROPERTIES QT_RESOURCE_ALIAS Icon.qml)
set_source_files_properties(qml/Ring.qml PROPERTIES QT_RESOURCE_ALIAS Ring.qml)
set_source_files_properties(qml/ReplyField.qml PROPERTIES QT_RESOURCE_ALIAS ReplyField.qml)
set_source_files_properties(qml/HistoryList.qml PROPERTIES QT_RESOURCE_ALIAS HistoryList.qml)
set_source_files_properties(qml/NotificationView.qml PROPERTIES QT_RESOURCE_ALIAS NotificationView.qml)
set_source_files_properties(qml/TimerAlert.qml PROPERTIES QT_RESOURCE_ALIAS TimerAlert.qml)
set_source_files_properties(qml/HomePane.qml PROPERTIES QT_RESOURCE_ALIAS HomePane.qml)
set_source_files_properties(qml/PlayerCompact.qml PROPERTIES QT_RESOURCE_ALIAS PlayerCompact.qml)
set_source_files_properties(qml/PlayerExpanded.qml PROPERTIES QT_RESOURCE_ALIAS PlayerExpanded.qml)
set_source_files_properties(qml/Pill.qml PROPERTIES QT_RESOURCE_ALIAS Pill.qml)
set_source_files_properties(qml/HomeTimers.qml PROPERTIES QT_RESOURCE_ALIAS HomeTimers.qml)
set_source_files_properties(qml/TimerView.qml PROPERTIES QT_RESOURCE_ALIAS TimerView.qml)
set_source_files_properties(qml/Theme.qml PROPERTIES QT_RESOURCE_ALIAS Theme.qml QT_QML_SINGLETON_TYPE TRUE)
set_source_files_properties(qml/SettingsWindow.qml PROPERTIES QT_RESOURCE_ALIAS SettingsWindow.qml)

qt_add_qml_module(islet
    URI Islet
    VERSION 1.0
    QML_FILES qml/Main.qml qml/ArtImage.qml qml/VolumeIcon.qml qml/MarqueeText.qml qml/ListEditor.qml qml/SettingsWindow.qml qml/Icon.qml qml/Theme.qml qml/Ring.qml qml/ReplyField.qml qml/HistoryList.qml qml/NotificationView.qml qml/TimerAlert.qml qml/HomePane.qml qml/PlayerCompact.qml qml/PlayerExpanded.qml qml/Pill.qml qml/HomeTimers.qml qml/TimerView.qml
    SOURCES src/sources/mpris.cpp src/sources/mpris.h src/sources/notifications.cpp src/sources/notifications.h src/sources/kdeconnect.cpp src/sources/kdeconnect.h
            src/features/countdown.cpp src/features/countdown.h src/features/demo.cpp src/features/demo.h
            src/settings/config.cpp src/settings/config.h
            src/ui/glyphs.cpp src/ui/glyphs.h src/ui/inputmask.h
            src/core/notification.cpp src/core/notification.h src/core/priorityqueue.cpp src/core/priorityqueue.h src/core/timeformat.cpp src/core/timeformat.h src/core/history.cpp src/core/history.h src/core/phonebattery.cpp src/core/phonebattery.h src/core/calltracker.cpp src/core/calltracker.h src/core/replysession.cpp src/core/replysession.h src/core/notificationflow.cpp src/core/notificationflow.h src/core/islandcoordinator.cpp src/core/islandcoordinator.h
)

# Ícones Phosphor (MIT) embutidos no executável: ficam em :/icons/<nome>.svg.
qt_add_resources(islet icons
    PREFIX /icons
    BASE assets/icons
    FILES
    assets/icons/arrow-bend-up-left-bold.svg
    assets/icons/arrow-up-bold.svg
    assets/icons/battery-charging.svg
    assets/icons/battery-low.svg
    assets/icons/battery-warning.svg
    assets/icons/bell-fill.svg
    assets/icons/bell.svg
    assets/icons/device-mobile.svg
    assets/icons/gear.svg
    assets/icons/lightning-fill.svg
    assets/icons/pause-fill.svg
    assets/icons/phone-incoming-fill.svg
    assets/icons/play-fill.svg
    assets/icons/skip-back-fill.svg
    assets/icons/skip-forward-fill.svg
    assets/icons/timer-fill.svg
    assets/icons/timer.svg
    assets/icons/x-bold.svg
)

# Os fontes incluem por "pasta/arquivo.h" (a raiz é src/). As subpastas entram também
# porque o gerador de tipos do QML procura cada cabeçalho só pelo nome do arquivo.
target_include_directories(islet PRIVATE src src/sources src/features src/settings src/ui src/core)
target_link_libraries(islet PRIVATE Qt6::Quick Qt6::DBus LayerShellQt::Interface)

install(TARGETS islet RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/org.islet.Islet.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

# Serviço de usuário do systemd (autostart). O caminho do programa é preenchido
# conforme o prefixo de instalação (/usr, ~/.local...).
configure_file(packaging/islet.service.in ${CMAKE_CURRENT_BINARY_DIR}/islet.service @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/islet.service
        DESTINATION ${CMAKE_INSTALL_DATADIR}/systemd/user)

# Testes (ctest --test-dir build).
enable_testing()
add_subdirectory(tests)
