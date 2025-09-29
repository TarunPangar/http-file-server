BASE_DIR := $(shell pwd)
CC		:= gcc
INCLUDE	:= -I$(BASE_DIR)/inc
SOURCE  := $(BASE_DIR)/src
BIN		:= $(BASE_DIR)/bin
BUILD	:= $(BASE_DIR)/build
EXEC 	:= $(BIN)/http_server
CFLAGS	:= -g $(INCLUDE) -MMD -MP -D_GNU_SOURCE
RM		:= rm -rf

SRCS	:=  $(SOURCE)/main.c \
			$(SOURCE)/client_ops.c \
			$(SOURCE)/http_response_status.c

OBJECTS := $(SRCS:$(SOURCE)/%.c=$(BUILD)/%.o)
DEPS    := $(OBJECTS:.o=.d)

.PHONY: all clean run

default: all

all: $(EXEC)

$(EXEC): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) -o $(EXEC)

$(BUILD):
	mkdir -p $(BUILD)
	mkdir -p $(BIN)

$(OBJECTS): | $(BUILD)

# Compile .c files into .o files
$(BUILD)/%.o: $(SOURCE)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Include dependency files for incremental builds
-include $(DEPS)

clean:
	$(RM) $(EXEC) $(BUILD) $(BIN)

run: all
	./$(EXEC)
