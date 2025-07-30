cmake_minimum_required(VERSION 3.10)

project(MyRDPServer)

# Установка стандарта языка C
set(CMAKE_C_STANDARD 99)

# Установка флагов компиляции
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -g")

# Поиск необходимых библиотек
find_package(PkgConfig REQUIRED)
find_package(OpenSSL REQUIRED)

pkg_check_modules(X11 REQUIRED x11)
pkg_check_modules(XEXT REQUIRED xext)
pkg_check_modules(XFIXES REQUIRED xfixes)
pkg_check_modules(XRANDR REQUIRED xrandr)
pkg_check_modules(XTST REQUIRED xtst)

# Указание исходных файлов
set(SOURCES
    src/main.c
    src/tcp_server.c
    src/rdp_protocol.c
    src/connection_manager.c
    src/session_manager.c
    src/screen_capture.c
    src/input_handler.c
    src/security.c
)

# Подключение заголовочных файлов
include_directories(include)

# Создание исполняемого файла
add_executable(rdp-server ${SOURCES})

# Линковка с внешними библиотеками
target_link_libraries(rdp-server
    ${OPENSSL_LIBRARIES}
    ${X11_LIBRARIES}
    ${XEXT_LIBRARIES}
    ${XFIXES_LIBRARIES}
    ${XRANDR_LIBRARIES}
    ${XTST_LIBRARIES}
    pthread
)

# Установка исполняемого файла в системную директорию
install(TARGETS rdp-server DESTINATION bin)
