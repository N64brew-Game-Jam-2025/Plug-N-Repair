#Set the ROM filename
TARGET=Plug-N-Repair

#Set the BUILD directory
BUILD_DIR = build

#Include the main LibDragon makefile (stored in the toolchain include directory)
include $(N64_INST)/include/n64.mk

#ASSETS MANAGEMENT

#Build a list of each assets types by gathering all the files located in the "assets/" directory
assets_xm = $(wildcard assets/*.xm)
assets_wav = $(wildcard assets/*.wav)
assets_png = $(wildcard assets/*.png)
assets_ttf = $(wildcard assets/*.ttf)

#Build a list of all assets that needs to be converted to N64 LibDragon format
assets_conv = $(addprefix filesystem/,$(notdir $(assets_xm:%.xm=%.xm64))) \
	$(addprefix filesystem/,$(notdir $(assets_wav:%.wav=%.wav64))) \
	$(addprefix filesystem/,$(notdir $(assets_ttf:%.ttf=%.font64))) \
	$(addprefix filesystem/,$(notdir $(assets_png:%.png=%.sprite)))

#Convert XM music files
filesystem/%.xm64: assets/%.xm
	@mkdir -p $(dir $@)
	@echo "    [AUDIO] $@"
	@$(N64_AUDIOCONV) $(AUDIOCONV_FLAGS) -o filesystem $<

#Convert WAV audio files
filesystem/%.wav64: assets/%.wav
	@mkdir -p $(dir $@)
	@echo "    [AUDIO] $@"
	@$(N64_AUDIOCONV) --wav-compress 0 -o filesystem $<
	#@$(N64_AUDIOCONV) -o filesystem $<

#Convert PNG images
filesystem/%.sprite: assets/%.png
	@mkdir -p $(dir $@)
	@echo "    [SPRITE] $@"
	@$(N64_MKSPRITE) --format RGBA32 $(MKSPRITE_FLAGS) -o filesystem "$<"
	
#Convert TTF fonts
filesystem/%.font64: assets/%.ttf
	@mkdir -p $(dir $@)
	@echo "    [FONT] $@"
	@$(N64_MKFONT) $(MKFONT_FLAGS) -o filesystem "$<"

#Extra parameters for some specific assets (font size, sprite image encoding, etc.)
filesystem/fontGUI.font64: MKFONT_FLAGS+=--size 12 --outline 1.4

#CODE COMPILING AND ROM BUILDING

#ROM building targets
all: $(TARGET).z64
.PHONY: all

#Include DFS package containing assets into the ROM, and sets its title and region
$(TARGET).z64: $(BUILD_DIR)/$(TARGET).dfs
#Set ROM Title
N64_ROM_TITLE = "Plug 'N' Repair"
#Set ROM Region to enable NTSC ("E" => USA) or PAL ("P" => generic PAL)
N64_ROM_REGION = "E" #To force 60hz on emulator
#N64_ROM_REGION = "P" #To force 50hz on emulator
#Set ROM size (actual rom size in kb + 4kb of header data)
#N64_TOOLFLAGS += --size 2M

#Build the DFS package containing assets
$(BUILD_DIR)/$(TARGET).dfs: $(assets_conv)

#List any C source file in the current directory to be compiled and added to the ROM
src = $(wildcard *.c)

#Build the ELF executable gathering all compiled C files (.o objects), and that will be merged with the DFS package to make the final Z64 ROM file
$(BUILD_DIR)/$(TARGET).elf: $(src:%.c=$(BUILD_DIR)/%.o)





#CLEAN
clean:
	rm $(BUILD_DIR)/*
.PHONY: clean