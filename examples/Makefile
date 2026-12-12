# Target configuration
MCU      := atmega328p
F_CPU    := 16000000UL
PORT     := /dev/ttyUSB0
BAUD     := 57600

# Toolchain (pure Linux)
CXX      := avr-g++
OBJCOPY  := avr-objcopy
SIZE     := avr-size
AVRDUDE  := avrdude

# Directories & Files
INC_DIR  := ..
TEST_DIR := StackyTests
BUILD    := ../build
TARGET   := $(BUILD)/firmware
SRCS     ?=
OBJS     := $(addprefix $(BUILD)/,$(SRCS:.cpp=.o))

# Compiler & Linker flags
CXXFLAGS := -std=c++11 -Os -DF_CPU=$(F_CPU) -mmcu=$(MCU) -I$(INC_DIR) -Wall -Wextra -ffunction-sections -fdata-sections
LDFLAGS  := -mmcu=$(MCU) -Wl,--gc-sections

# Default goal: print instructions when `make` is invoked without arguments
.DEFAULT_GOAL := help

help:
	@echo "Usage:"
	@echo "  make example<1..5>     Clean, compile example<1..5>.cpp -> $(TARGET).hex, and show size"
	@echo "  make flash             Flash $(TARGET).hex to $(MCU) on $(PORT) ($(BAUD) baud)"
	@echo "  make size              Show Flash and SRAM usage of current $(TARGET).elf"
	@echo "  make clean             Remove build artifacts in $(BUILD)"
	@echo ""
	@echo "Overrides:"
	@echo "  make flash PORT=/dev/ttyACM0 BAUD=57600"

# Build any exampleX.cpp into firmware.hex (cleans first, builds, prints size)
example%:
	@test -f $@.cpp || (echo "Error: $@.cpp not found." && exit 1)
	$(MAKE) clean
	$(MAKE) $(TARGET).hex SRCS=$@.cpp
	$(MAKE) size

# Build dir
$(BUILD):
	@mkdir -p $(BUILD)

# Link ELF
$(TARGET).elf: $(OBJS) | $(BUILD)
	@test -n "$(OBJS)" || (echo "Error: No source file specified. Run 'make help' for usage." && exit 1)
	$(CXX) $(LDFLAGS) -o $@ $^

# Compile C++ sources into $(BUILD)
$(BUILD)/%.o: %.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

# Generate Intel HEX
$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@

# Print Flash and SRAM usage
size:
	@test -f $(TARGET).elf || (echo "Error: $(TARGET).elf not found. Build an example first." && exit 1)
	$(SIZE) --format=avr --mcu=$(MCU) $(TARGET).elf

# Flash existing firmware.hex without rebuilding
flash:
	@test -f $(TARGET).hex || (echo "Error: $(TARGET).hex not found. Build an example first." && exit 1)
	$(AVRDUDE) -V -c arduino -p $(MCU) -P $(PORT) -b $(BAUD) -U flash:w:$(TARGET).hex:i

clean:
	rm -f $(BUILD)/*.o $(TARGET).elf $(TARGET).hex

.PHONY: help size flash clean
