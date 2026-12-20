#!/bin/sh
set -e
cd "$(dirname "$0")"
NET=incidents-net
DB=incidents-db
PASS="${DB_PASSWORD:-incidents_pass}"

docker build --target console -t incidents-app .
docker network inspect $NET >/dev/null 2>&1 || docker network create $NET >/dev/null

if ! docker container inspect $DB >/dev/null 2>&1; then
    docker run -d --name $DB --network $NET \
        -e POSTGRES_DB=incidents -e POSTGRES_USER=incidents -e POSTGRES_PASSWORD="$PASS" \
        -e POSTGRES_INITDB_ARGS="--encoding=UTF8 --locale-provider=icu --icu-locale=ru-RU --locale=C.UTF-8" \
        -v incidents-pgdata:/var/lib/postgresql/data \
        -v "$PWD/sql/schema.sql:/docker-entrypoint-initdb.d/01_schema.sql:ro" \
        postgres:16-alpine >/dev/null
fi
docker start $DB >/dev/null
until docker exec $DB pg_isready -U incidents -d incidents >/dev/null 2>&1; do sleep 1; done

docker run -it --rm --network $NET \
    -e PGHOST=$DB -e PGDATABASE=incidents -e PGUSER=incidents -e PGPASSWORD="$PASS" \
    -v incidents-appdata:/app/data \
    incidents-app
