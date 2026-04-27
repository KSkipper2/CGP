# BUT FIT
# Bachelor's Thesis
# CGP
#
# author: Jakub Peňás (xpenasj00)
# date: 21.11.2025

CC=g++
CFLAGS=-g -std=c++20 -pthread -O3
LDFLAGS=-pthread
SRCS=$(wildcard src/*.cpp)
OBJS=$(patsubst src/%.cpp,$(BUILD_DIR)/%.o,$(SRCS))
BUILD_DIR=build
TARGET=cgp

# debug flags
CFLAGS+=-pedantic -Wall -Wextra -Werror
# developement flags
# CFLAGS+=-fsanitize=address
# LDFLAGS+=-fsanitize=address


.PHONY: all debug clean 


all: clean $(TARGET)

debug: CFLAGS += -DDEBUG
debug: all

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

$(BUILD_DIR)/%.o: src/%.cpp | $(BUILD_DIR)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Iinclude -c $< -o $@


clean:
	rm -rf $(TARGET) $(OBJS) $(BUILD_DIR)
