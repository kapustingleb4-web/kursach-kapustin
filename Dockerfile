FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends g++ libpq-dev
WORKDIR /src
COPY *.cpp *.h ./
RUN g++ -std=c++17 -O2 -I/usr/include/postgresql bridge.cpp auth.cpp console.cpp database.cpp incident.cpp incident_file.cpp incident_repo.cpp sha256.cpp -lpq -o web-api

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends libpq5 ca-certificates gunicorn python3-psycopg2 && rm -rf /var/lib/apt/lists/* && useradd -m -u 1000 incidents
WORKDIR /app
COPY --from=build /src/web-api .
COPY *.sql sql/queries/
COPY *.py *.js *.html *.css demo.json ./
RUN mkdir data && chown incidents data
USER incidents
EXPOSE 10000
CMD ["python3","launch.py"]
