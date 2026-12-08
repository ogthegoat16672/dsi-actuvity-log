TARGET		:=	$(notdir $(CURDIR))
BUILD		:=	build
SOURCES		:=	source
INCLUDES	:=	include

ARCH	:=	-mthumb -mthumb-interwork
CFLAGS	:=	-g -Wall -O2 -march=armv5te -mtune=arm946e-s -fomit-frame-pointer -ffast-math $(ARCH)
CFLAGS	+=	-I$(CURDIR)/$(BUILD) -I$(DEVKITPRO)/libnds/include -DARM9
CXXFLAGS	:=	$(CFLAGS) -fno-rtti -fno-exceptions
ASFLAGS	:=	-g $(ARCH)
LDFLAGS	=	-specs=ds_arm9.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)
LIBS	:=	-lfat -lnds9

export OUTPUT	:=	$(CURDIR)/$(TARGET)
export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
export OFILES	:=	$(CFILES:.c=.o)

.PHONY: $(BUILD) clean all

all: $(BUILD)

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@rm -fr $(BUILD) $(TARGET).elf $(TARGET).nds

ifneq ($(BUILD),$(notdir $(CURDIR)))
$(OUTPUT).nds	:	$(OUTPUT).elf
	@ndstool -c $@ -9 $<
$(OUTPUT).elf	:	$(OFILES)
	@$(CC) $(LDFLAGS) $(OFILES) $(LIBS) -o $@
%.o	:	%.c
	@$(CC) -MMD -MP -MF $*.d $(CFLAGS) -c $< -o $@
-include $(BUILD)/*.d
endif
