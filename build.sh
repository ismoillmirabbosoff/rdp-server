#!/bin/bash

echo "=== Сборка RDP-сервера ==="

# Проверка зависимостей
echo "Проверка зависимостей..."

# Проверка наличия X11 библиотек
if ! pkg-config --exists x11 xext xfixes xrandr xtst; then
    echo "Ошибка: не найдены необходимые X11 библиотеки"
    echo "Установите пакеты разработки X11:"
    echo " Ubuntu/Debian: sudo apt install libx11-dev libxext-dev libxfixes-dev libxrandr-dev libxtst-dev"
    echo " CentOS/RHEL: sudo yum install libX11-devel libXext-devel libXfixes-devel libXrandr-devel libXtst-devel"
    exit 1
fi

# Проверка наличия OpenSSL
if ! pkg-config --exists openssl; then
    echo "Ошибка: не найдена библиотека OpenSSL"
    echo "Установите пакет разработки OpenSSL:"
    echo " Ubuntu/Debian: sudo apt install libssl-dev"
    echo " CentOS/RHEL: sudo yum install openssl-devel"
    exit 1
fi

# Создание директории сборки
mkdir -p build
cd build || exit 1

# Сборка проекта
if command -v cmake &> /dev/null; then
    echo "Сборка с помощью CMake..."
    cmake ..
    make -j$(nproc)
else
    echo "CMake не найден, используется Makefile..."
    cd .. || exit 1
    make
fi

echo "Сборка завершена!"

# Генерация самоподписанного сертификата, если его нет
if [ ! -f server.crt ] || [ ! -f server.key ]; then
    echo "Генерация тестового сертификата..."
    openssl req -x509 -newkey rsa:2048 -keyout server.key -out server.crt -days 365 -nodes \
        -subj "/CN=localhost/O=RDP Server/C=RU"
fi

echo "Готово! Запустите сервер командой: ./rdp-server"
