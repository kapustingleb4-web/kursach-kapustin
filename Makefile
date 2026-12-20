CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
PQ_INC ?= $(shell pg_config --includedir 2>/dev/null || echo /usr/include/postgresql)
CPPFLAGS += -Iinclude -I$(PQ_INC)
COMMON = build/auth.o build/console.o build/database.o build/incident.o \
         build/incident_file.o build/incident_repo.o build/sha256.o

web-api: build/bridge.o $(COMMON)
	$(CXX) $(LDFLAGS) -o $@ $^ -lpq

incidents: build/main.o build/app.o $(COMMON)
	$(CXX) $(LDFLAGS) -o $@ $^ -lpq

build/%.o: src/%.cpp include/*.h
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

test: build/incident.o build/incident_file.o
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) tests/backup.cpp $^ -o build/test-backup
	./build/test-backup

clean:
	rm -rf build incidents web-api

.PHONY: test clean
