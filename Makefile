TITLE		:= Stickman PS3 Fight
APPID		:= STIK00001
CONTENTID	:= UP0001-$(APPID)_00-0000000000000000

TARGET		:= stickman_ps3
BUILD		:= build
SOURCES		:= source

export PS3DEV := /usr/local/ps3dev
export PSL1GHT := $(PS3DEV)/psl1ght
export PATH := $(PATH):$(PS3DEV)/bin:$(PS3DEV)/ppu/bin:$(PSL1GHT)/bin

CFLAGS		:= -O2 -Wall -I$(PSL1GHT)/ppu/include
LDFLAGS		:= -L$(PSL1GHT)/ppu/lib
LIBS		:= -lrsx -lgcm_sys -lio -lsysutil -lsysmodule -lm

CFILES		:= $(foreach dir,$(SOURCES),$(wildcard $(dir)/*.c))
OFILES		:= $(patsubst $(SOURCES)/%.c,$(BUILD)/%.o,$(CFILES))

all: $(TARGET).pkg

$(BUILD)/%.o: $(SOURCES)/%.c
	@mkdir -p $(BUILD)
	ppu-gcc $(CFLAGS) -c $< -o $@

$(TARGET).elf: $(OFILES)
	ppu-gcc $(LDFLAGS) $(OFILES) $(LIBS) -o $@

$(TARGET).self: $(TARGET).elf
	make_self $< $@

$(TARGET).pkg: $(TARGET).self
	@mkdir -p pkg/USRDIR
	cp $< pkg/USRDIR/EBOOT.BIN
	@echo '<?xml version="1.0" encoding="UTF-8"?><sfo><param key="APP_VER" type="utf8" max_len="8">01.00</param><param key="ATTRIBUTE" type="int32" max_len="4">0</param><param key="BOOTABLE" type="int32" max_len="4">1</param><param key="CATEGORY" type="utf8" max_len="4">HG</param><param key="LICENSE" type="utf8" max_len="512">Homebrew</param><param key="PARENTAL_LEVEL" type="int32" max_len="4">1</param><param key="PS3_SYSTEM_VER" type="utf8" max_len="8">03.5500</param><param key="RESOLUTION" type="int32" max_len="4">63</param><param key="SOUND_FORMAT" type="int32" max_len="4">279</param><param key="TITLE" type="utf8" max_len="128">$(TITLE)</param><param key="TITLE_ID" type="utf8" max_len="16">$(APPID)</param><param key="VERSION" type="utf8" max_len="8">01.00</param></sfo>' > sfo.xml
	sfo.py -f sfo.xml pkg/PARAM.SFO
	pkg.py --contentid $(CONTENTID) pkg/ $@

clean:
	rm -rf $(BUILD) pkg $(TARGET).elf $(TARGET).self $(TARGET).pkg sfo.xml
￼Enter
