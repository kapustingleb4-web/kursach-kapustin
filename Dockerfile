FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends g++ make libpq-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY Makefile ./
COPY src ./src
COPY include include
RUN make incidents web-api

FROM debian:bookworm-slim AS console
RUN apt-get update && apt-get install -y --no-install-recommends libpq5 locales \
    && sed -i 's/# ru_RU.UTF-8/ru_RU.UTF-8/' /etc/locale.gen && locale-gen \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --create-home --uid 1000 incidents
ENV LANG=ru_RU.UTF-8 LC_ALL=ru_RU.UTF-8 INCIDENTS_SQL_DIR=/app/sql/queries
WORKDIR /app
COPY --from=build /src/incidents ./incidents
COPY sql ./sql
RUN mkdir -p /app/data && chown incidents /app/data
USER incidents
ENTRYPOINT ["./incidents", "/app/data"]

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends libpq5 ca-certificates nodejs node-pg && rm -rf /var/lib/apt/lists/* && useradd -m -u 1000 incidents
WORKDIR /app
COPY --from=build /src/web-api .
COPY sql sql
COPY web web
COPY frontend frontend
COPY demo demo
USER incidents
EXPOSE 3000
CMD ["node","web/launch.js"]
