#!/bin/bash

# Конфигурация
RDP_PORT=3389
CERT_FILE="server.crt"
KEY_FILE="server.key"
LOG_FILE="rdp-server.log"

echo "=== Запуск RDP-сервера ==="

# Проверка прав root (для использования порта < 1024)
if [ "$RDP_PORT" -lt 1024 ] && [ "$EUID" -ne 0 ]; then
    echo "Для использования порта $RDP_PORT требуются права root"
    echo "Запустите с sudo или используйте порт > 1024"
    exit 1
fi

# Проверка наличия исполняемого файла
if [ ! -f "./build/rdp-server" ]; then
    echo "Файл rdp-server не найден"
    echo "Сначала выполните сборку: ./build.sh"
    exit 1
fi

# Проверка наличия сертификатов
if [ ! -f "$CERT_FILE" ] || [ ! -f "$KEY_FILE" ]; then
    echo "Сертификаты не найдены, создаём..."
    openssl req -x509 -newkey rsa:2048 -keyout "$KEY_FILE" -out "$CERT_FILE" \
        -days 365 -nodes -subj "/CN=localhost/O=RDP Server/C=RU" 2>/dev/null
fi

# Проверка доступности порта
if netstat -tuln | grep -q ":$RDP_PORT "; then
    echo "Порт $RDP_PORT уже используется"
    echo "Остановите другой процесс или измените порт"
    exit 1
fi

# Создание лог-файла
touch "$LOG_FILE"
echo "Запуск сервера на порту $RDP_PORT..."
echo "Логи пишутся в $LOG_FILE"
echo "Для остановки нажмите Ctrl+C"

# Запуск сервера
./build/rdp-server --port "$RDP_PORT" --cert "$CERT_FILE" --key "$KEY_FILE" --debug 2>&1 | tee "$LOG_FILE"
