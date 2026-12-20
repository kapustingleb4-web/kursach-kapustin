FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends g++ make libpq-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY Makefile ./
COPY src ./src
COPY include include
RUN make web-api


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
