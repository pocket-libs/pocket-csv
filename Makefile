CC      ?= cc
CXX     ?= c++
CFLAGS  ?= -O2 -g -std=c99 -Wall -Wextra
SAN      = -fsanitize=address,undefined -fno-omit-frame-pointer
BUILD    = build

.PHONY: all test bench clean

all: test

$(BUILD):
	mkdir -p $(BUILD)
$(BUILD)/api: tests/api.c pocketcsv.h | $(BUILD)
	$(CC) $(CFLAGS) $(SAN) $< -o $@
$(BUILD)/cxx: tests/api.c pocketcsv.h | $(BUILD)
	$(CXX) -O1 -x c++ -std=c++11 -Wall $< -o $@
$(BUILD)/dump: tests/dump.c pocketcsv.h | $(BUILD)
	$(CC) $(CFLAGS) $< -o $@
$(BUILD)/bench: tests/bench.c pocketcsv.h | $(BUILD)
	$(CC) -O3 -std=c99 $< -o $@

test: $(BUILD)/api $(BUILD)/cxx $(BUILD)/dump
	$(BUILD)/api
	$(BUILD)/cxx

# bench FILES="a.csv b.csv"
bench: $(BUILD)/bench
	$(BUILD)/bench $(FILES)

clean:
	rm -rf $(BUILD)
