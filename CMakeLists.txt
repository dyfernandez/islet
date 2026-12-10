# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.21)
project(islet VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick DBus)
find_package(LayerShellQt REQUIRED)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(islet src/main.cpp)

# Os arquivos QML ficam em qml/, mas dentro do módulo aparecem na raiz
# (assim "Main" e "ArtImage" são carregados por nome).
set_source_files_properties(qml/Main.qml PROPERTIES QT_RESOURCE_ALIAS Main.qml)
set_source_files_properties(qml/ArtImage.qml PROPERTIES QT_RESOURCE_ALIAS ArtImage.qml)
set_source_files_properties(qml/VolumeIcon.qml PROPERTIES QT_RESOURCE_ALIAS VolumeIcon.qml)
set_source_files_properties(qml/MarqueeText.qml PROPERTIES QT_RESOURCE_ALIAS MarqueeText.qml)
set_source_files_properties(qml/ListEditor.qml PROPERTIES QT_RESOURCE_ALIAS ListEditor.qml)
set_source_files_properties(qml/SettingsWindow.qml PROPERTIES QT_RESOURCE_ALIAS SettingsWindow.qml)

qt_add_qml_module(islet
    URI Islet
    VERSION 1.0
    QML_FILES qml/Main.qml qml/ArtImage.qml qml/VolumeIcon.qml qml/MarqueeText.qml qml/ListEditor.qml qml/SettingsWindow.qml
    SOURCES src/mpris.cpp src/mpris.h src/inputmask.h src/notifications.cpp src/notifications.h src/kdeconnect.cpp src/kdeconnect.h src/config.cpp src/config.h
)

target_include_directories(islet PRIVATE src)
target_link_libraries(islet PRIVATE Qt6::Quick Qt6::DBus LayerShellQt::Interface)

install(TARGETS islet RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/org.islet.Islet.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

# Serviço de usuário do systemd (autostart). O caminho do programa é preenchido
# conforme o prefixo de instalação (/usr, ~/.local...).
configure_file(packaging/islet.service.in ${CMAKE_CURRENT_BINARY_DIR}/islet.service @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/islet.service
        DESTINATION ${CMAKE_INSTALL_DATADIR}/systemd/user)
