# Kiosk Browser - PS4 Homebrew
# Requer: OpenOrbis PS4 Toolchain instalado e variável de ambiente OO_PS4_TOOLCHAIN apontando pra ele
# https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain

ifeq ($(OO_PS4_TOOLCHAIN),)
$(error "Defina a variável de ambiente OO_PS4_TOOLCHAIN apontando para a pasta do OpenOrbis PS4 Toolchain")
endif

TARGET    := kiosk_browser
BUILD_DIR := build
SRC_DIR   := src

CC      := clang
CFLAGS  := -target x86_64-scei-ps4 \
           -I$(OO_PS4_TOOLCHAIN)/include \
           -I$(OO_PS4_TOOLCHAIN)/include/libwebkit \
           -Wall -O2

LD      := ld.lld
LDFLAGS := -m elf_x86_64 \
           -L$(OO_PS4_TOOLCHAIN)/lib \
           --eh-frame-hdr -pie \
           --script $(OO_PS4_TOOLCHAIN)/link.x \
           $(OO_PS4_TOOLCHAIN)/lib/crt1.o \
           -lSceWebKit2_stub_weak \
           -lSceSysmodule_stub_weak \
           -lSceSystemService_stub_weak \
           -lSceUserService_stub_weak \
           -lScePad_stub_weak \
           -lkernel_stub_weak \
           -lc

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

all: $(BUILD_DIR)/$(TARGET).elf eboot

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJS)
	$(LD) $(LDFLAGS) $(OBJS) -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Empacota o ELF como eboot.bin + gera o PKG/fpkg instalável
eboot: $(BUILD_DIR)/$(TARGET).elf
	create-fself -in=$(BUILD_DIR)/$(TARGET).elf -out=$(BUILD_DIR)/eboot.bin --lib
	create-gp4 --name "Kiosk Browser Project" \
	           --app-id "KIOSK00001" \
	           --content-id "IV0000-KIOSK00001_00-KIOSKBROWSER001" \
	           --eboot $(BUILD_DIR)/eboot.bin \
	           --sce-sys sce_sys \
	           --out $(BUILD_DIR)/kiosk_browser.gp4
	create-fpkg $(BUILD_DIR)/kiosk_browser.gp4 $(BUILD_DIR)/kiosk_browser.pkg

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean eboot
