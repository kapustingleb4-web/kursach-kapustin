#!/bin/sh
set -eu
cd "$(dirname "$0")"
fail() {
    echo "$1" >&2
    if command -v zenity >/dev/null; then zenity --error --text="$1"
    elif command -v notify-send >/dev/null; then notify-send "Контур" "$1"; fi
    exit 1
}
if ! docker compose version >/dev/null 2>&1; then
    if command -v pkexec >/dev/null && command -v zenity >/dev/null && command -v apt-get >/dev/null; then
        zenity --question --title="Контур" --text="Для запуска требуется Docker Compose. Установить системный пакет docker-compose-v2 из репозитория Ubuntu? Потребуется пароль администратора." || exit 1
        pkexec /usr/bin/apt-get install -y --no-remove docker-compose-v2 || fail 'Не удалось установить Compose. Проверьте подключение к репозиторию Ubuntu.'
    fi
    docker compose version >/dev/null 2>&1 || fail 'Установите пакет docker-compose-v2.'
fi
docker info >/dev/null 2>&1 || fail 'Нет доступа к Docker. Проверьте запуск Docker и права пользователя.'
umask 077
if ! docker compose up -d --build --wait >start-web.log 2>&1; then
    docker compose logs --tail 30 app db >>start-web.log 2>&1 || true
    fail 'Ошибка запуска. Подробности в файле start-web.log в папке проекта.'
fi
xdg-open http://127.0.0.1:3000/ || echo http://127.0.0.1:3000/
