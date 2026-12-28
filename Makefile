TITLE		:= Stickman PS3 Fight
APPID		:= STIK00001
CONTENTID	:= UP0001-$(APPID)_00-0000000000000000

TARGET		:= stickman_ps3
BUILD		:= build
SOURCES		:= source

CFLAGS		:= -O2 -Wall -I/usr/local/ps3dev/psl1ght/ppu/include
LDFLAGS		:= -L/usr/local/ps3dev/psl1ght/ppu/lib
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
	sfo.py --title "$(TITLE)" --appid "$(APPID)" -f /usr/local/ps3dev/bin/sfo.xml pkg/PARAM.SFO
	pkg.py --contentid $(CONTENTID) pkg/ $@

clean:
	rm -rf $(BUILD) pkg $(TARGET).elf $(TARGET).self $(TARGET).pkg
