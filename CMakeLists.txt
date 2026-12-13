# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.21)
project(islet VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Avisos do compilador ligados no projeto todo: código novo precisa compilar limpo.
add_compile_options(-Wall -Wextra)

# Os ícones são SVG: o Qt só os lê com o plugin de imagem SVG (pacote qt6-svg, que vai nas
# dependências de execução dos pacotes em packaging/ e debian/; aqui não precisa do -devel).
find_package(Qt6 6.5 REQUIRED COMPONENTS Quick DBus)
find_package(Qt6 6.5 REQUIRED COMPONENTS Test)
find_package(LayerShellQt REQUIRED)

# O layer-shell-qt mais novo escolhe o monitor por LayerShellQt::Window::setScreen; nas versões
# antigas (por exemplo, a do Debian 13) esse método não existe e vale o QWindow::setScreen.
include(CheckCXXSourceCompiles)
set(CMAKE_REQUIRED_LIBRARIES LayerShellQt::Interface Qt6::Gui)
check_cxx_source_compiles("
#include <LayerShellQt/Window>
#include <QScreen>
int main() { LayerShellQt::Window *w = nullptr; QScreen *s = nullptr; w->setScreen(s); return 0; }
" ISLET_LAYER_HAS_SETSCREEN)
unset(CMAKE_REQUIRED_LIBRARIES)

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
set_source_files_properties(qml/MarqueeText.qml PROPERTIES QT_RESOURCE_ALIAS MarqueeText.qml)
set_source_files_properties(qml/ListEditor.qml PROPERTIES QT_RESOURCE_ALIAS ListEditor.qml)
set_source_files_properties(qml/components/Icon.qml PROPERTIES QT_RESOURCE_ALIAS Icon.qml)
set_source_files_properties(qml/components/Reveal.qml PROPERTIES QT_RESOURCE_ALIAS Reveal.qml)
set_source_files_properties(qml/components/ActionPill.qml PROPERTIES QT_RESOURCE_ALIAS ActionPill.qml)
set_source_files_properties(qml/components/CopyButton.qml PROPERTIES QT_RESOURCE_ALIAS CopyButton.qml)
set_source_files_properties(qml/components/LinkButton.qml PROPERTIES QT_RESOURCE_ALIAS LinkButton.qml)
set_source_files_properties(qml/components/MorphAnimation.qml PROPERTIES QT_RESOURCE_ALIAS MorphAnimation.qml)
set_source_files_properties(qml/Ring.qml PROPERTIES QT_RESOURCE_ALIAS Ring.qml)
set_source_files_properties(qml/ReplyField.qml PROPERTIES QT_RESOURCE_ALIAS ReplyField.qml)
set_source_files_properties(qml/HistoryList.qml PROPERTIES QT_RESOURCE_ALIAS HistoryList.qml)
set_source_files_properties(qml/NotificationView.qml PROPERTIES QT_RESOURCE_ALIAS NotificationView.qml)
set_source_files_properties(qml/TimerAlert.qml PROPERTIES QT_RESOURCE_ALIAS TimerAlert.qml)
set_source_files_properties(qml/HomePane.qml PROPERTIES QT_RESOURCE_ALIAS HomePane.qml)
set_source_files_properties(qml/PlayerCompact.qml PROPERTIES QT_RESOURCE_ALIAS PlayerCompact.qml)
set_source_files_properties(qml/PlayerExpanded.qml PROPERTIES QT_RESOURCE_ALIAS PlayerExpanded.qml)
set_source_files_properties(qml/Pill.qml PROPERTIES QT_RESOURCE_ALIAS Pill.qml)
set_source_files_properties(qml/PillShadow.qml PROPERTIES QT_RESOURCE_ALIAS PillShadow.qml)
set_source_files_properties(qml/HomeTimers.qml PROPERTIES QT_RESOURCE_ALIAS HomeTimers.qml)
set_source_files_properties(qml/HomeActions.qml PROPERTIES QT_RESOURCE_ALIAS HomeActions.qml)
set_source_files_properties(qml/HomeProgress.qml PROPERTIES QT_RESOURCE_ALIAS HomeProgress.qml)
set_source_files_properties(qml/TimerView.qml PROPERTIES QT_RESOURCE_ALIAS TimerView.qml)
set_source_files_properties(qml/Theme.qml PROPERTIES QT_RESOURCE_ALIAS Theme.qml QT_QML_SINGLETON_TYPE TRUE)
set_source_files_properties(qml/SettingsWindow.qml PROPERTIES QT_RESOURCE_ALIAS SettingsWindow.qml)
set_source_files_properties(qml/SettingsGroup.qml PROPERTIES QT_RESOURCE_ALIAS SettingsGroup.qml)
set_source_files_properties(qml/SettingsToggle.qml PROPERTIES QT_RESOURCE_ALIAS SettingsToggle.qml)
set_source_files_properties(qml/SettingsSegmented.qml PROPERTIES QT_RESOURCE_ALIAS SettingsSegmented.qml)
set_source_files_properties(qml/SettingsButton.qml PROPERTIES QT_RESOURCE_ALIAS SettingsButton.qml)

qt_add_qml_module(islet
    URI Islet
    VERSION 1.0
    QML_FILES qml/Main.qml qml/ArtImage.qml qml/MarqueeText.qml qml/ListEditor.qml qml/SettingsWindow.qml qml/SettingsGroup.qml qml/SettingsToggle.qml qml/SettingsSegmented.qml qml/SettingsButton.qml qml/components/Icon.qml qml/components/Reveal.qml qml/components/ActionPill.qml qml/components/CopyButton.qml qml/components/LinkButton.qml qml/components/MorphAnimation.qml qml/Theme.qml qml/Ring.qml qml/ReplyField.qml qml/HistoryList.qml qml/NotificationView.qml qml/TimerAlert.qml qml/HomePane.qml qml/PlayerCompact.qml qml/PlayerExpanded.qml qml/Pill.qml qml/PillShadow.qml qml/HomeTimers.qml qml/HomeActions.qml qml/HomeProgress.qml qml/TimerView.qml
    SOURCES src/sources/mpris.cpp src/sources/mpris.h src/sources/notifications.cpp src/sources/notifications.h src/sources/kdeconnect.cpp src/sources/kdeconnect.h
            src/features/countdown.cpp src/features/countdown.h src/features/demo.cpp src/features/demo.h
            src/settings/config.cpp src/settings/config.h src/settings/accentcolor.cpp src/settings/accentcolor.h
            src/ui/clipboardwriter.cpp src/ui/clipboardwriter.h src/ui/linkopener.cpp src/ui/linkopener.h src/ui/coversampler.cpp src/ui/coversampler.h src/ui/donotdisturb.cpp src/ui/donotdisturb.h src/ui/alarmsound.cpp src/ui/alarmsound.h src/ui/glyphs.cpp src/ui/glyphs.h src/ui/inputmask.h
            src/core/notification.cpp src/core/notification.h src/core/priorityqueue.cpp src/core/priorityqueue.h src/core/timeformat.cpp src/core/timeformat.h src/core/verificationcode.cpp src/core/verificationcode.h src/core/linkextractor.cpp src/core/linkextractor.h src/core/phonenumber.cpp src/core/phonenumber.h src/core/quickreplies.cpp src/core/quickreplies.h src/core/history.cpp src/core/history.h src/core/phonebattery.cpp src/core/phonebattery.h src/core/calltracker.cpp src/core/calltracker.h src/core/replysession.cpp src/core/replysession.h src/core/notificationflow.cpp src/core/notificationflow.h src/core/viplist.cpp src/core/viplist.h src/core/snoozebox.cpp src/core/snoozebox.h src/core/volumescroll.cpp src/core/volumescroll.h src/core/focussession.cpp src/core/focussession.h src/core/notificationgate.cpp src/core/notificationgate.h src/core/islandcoordinator.cpp src/core/islandcoordinator.h src/core/doctorreport.cpp src/core/doctorreport.h src/app/doctorprobe.cpp src/app/doctorprobe.h src/app/snapshotrunner.cpp src/app/snapshotrunner.h
)

# Ícones do Islet (qml/icons/, ver ICONS.md) embutidos no executável: ficam em
# :/icons/outline/<nome>.svg e :/icons/fill/<nome>.svg. O QML usa só o Icon.qml.
file(GLOB_RECURSE ISLET_ICON_FILES CONFIGURE_DEPENDS qml/icons/*/*.svg)
qt_add_resources(islet icons
    PREFIX /icons
    BASE qml/icons
    FILES ${ISLET_ICON_FILES}
)

# Os fontes incluem por "pasta/arquivo.h" (a raiz é src/). As subpastas entram também
# porque o gerador de tipos do QML procura cada cabeçalho só pelo nome do arquivo.
target_include_directories(islet PRIVATE src src/sources src/features src/settings src/ui src/core)
target_link_libraries(islet PRIVATE Qt6::Quick Qt6::DBus LayerShellQt::Interface)
if(ISLET_LAYER_HAS_SETSCREEN)
    target_compile_definitions(islet PRIVATE ISLET_LAYER_HAS_SETSCREEN)
endif()

install(TARGETS islet RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/org.islet.Islet.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES packaging/org.islet.Islet.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
install(FILES packaging/org.islet.Islet.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

# Serviço de usuário do systemd (autostart). O caminho do programa é preenchido
# conforme o prefixo de instalação (/usr, ~/.local...). Nas distribuições (prefixo /usr) o
# serviço vai para lib/systemd/user, o lugar padrão dos pacotes; em ~/.local, o systemd só
# procura em share/systemd/user, então é lá que ele fica.
if(CMAKE_INSTALL_PREFIX STREQUAL "/usr")
    set(ISLET_SYSTEMD_USER_DIR lib/systemd/user)
else()
    set(ISLET_SYSTEMD_USER_DIR ${CMAKE_INSTALL_DATADIR}/systemd/user)
endif()
configure_file(packaging/islet.service.in ${CMAKE_CURRENT_BINARY_DIR}/islet.service @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/islet.service
        DESTINATION ${ISLET_SYSTEMD_USER_DIR})

# Testes (ctest --test-dir build).
enable_testing()
add_subdirectory(tests)
