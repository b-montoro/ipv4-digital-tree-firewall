CC = gcc
CFLAGS = -O2
BUILD_DIR = build
SRC_DIR = src

FIREWALL = $(BUILD_DIR)/firewall
BENCHMARK = $(BUILD_DIR)/benchmark

SRC_FILES = $(SRC_DIR)/main.c $(SRC_DIR)/firewall_tree.c $(SRC_DIR)/binary_firewall_tree.c
BENCHMARK_FILES = $(SRC_DIR)/benchmark.c $(SRC_DIR)/firewall_tree.c $(SRC_DIR)/binary_firewall_tree.c

all: $(FIREWALL)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(FIREWALL): $(BUILD_DIR) $(SRC_FILES)
	$(CC) $(CFLAGS) -o $@ $(SRC_FILES)

$(BENCHMARK): $(BUILD_DIR) $(BENCHMARK_FILES)
	$(CC) $(CFLAGS) -o $@ $(BENCHMARK_FILES)

benchmark: $(BENCHMARK)
	./$(BENCHMARK)

STRUCTURE ?= m4
IP ?= 8.8.8.8
MODE ?= query
INPUT ?= tests/input_ips.txt

run: $(FIREWALL)
	@echo "Executando: ./build/firewall --blocked tests/blocked_ips.txt --structure $(STRUCTURE) --mode $(MODE) --ip $(IP)"
	./$(FIREWALL) --blocked tests/blocked_ips.txt --structure $(STRUCTURE) --mode $(MODE) --ip $(IP)

plots:
	python3 -m pip install -r requirements.txt
	python3 $(SRC_DIR)/generate_plots.py

clean:
	rm -rf $(BUILD_DIR) figura*.png results.csv

.PHONY: all benchmark plots clean
