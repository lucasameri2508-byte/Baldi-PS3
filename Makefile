# Baldi's Basics PS3 - PSL1GHT / Tiny3D
.SUFFIXES:

ifeq ($(strip $(PSL1GHT)),)
$(error "PSL1GHT is not set. Use a PS3DEV/PSL1GHT toolchain.")
endif

TITLE       := Baldi's Basics PS3
APPID       := BALDI0001
CONTENTID   := UP0001-$(APPID)_00-0000000000000000
ICON0       := $(PS3DEV)/bin/ICON0.PNG
PKGFILES    := files

include $(PSL1GHT)/ppu_rules

TARGET      := BaldisBasicsPS3
BUILD       := build
SOURCES     := source
INCLUDES    := include
LIBS        := -ltiny3d -lio -lsysutil -lrsx -lgcm_sys -lrt -llv2 -lpngdec -lsysmodule -laudio -lm
CFLAGS      := -O2 -Wall -Werror=implicit-function-declaration -mcpu=cell $(MACHDEP) $(INCLUDE)
CXXFLAGS    := $(CFLAGS)
LDFLAGS     := $(MACHDEP) -Wl,-Map,$(notdir $@).map
LIBDIRS     :=

ifneq ($(BUILD),$(notdir $(CURDIR)))
export OUTPUT := $(CURDIR)/$(TARGET)
export VPATH := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)
export BUILDDIR := $(CURDIR)/$(BUILD)
export CFILES CPPFILES OFILES

CFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
OFILES := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o)

ifeq ($(strip $(CPPFILES)),)
export LD := $(CC)
else
export LD := $(CXX)
endif

export INCLUDE := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) $(LIBPSL1GHT_INC) -I$(CURDIR)/$(BUILD) -I$(PORTLIBS)/include
export LIBPATHS := $(LIBPSL1GHT_LIB) -L$(PORTLIBS)/lib

.PHONY: all clean pkg
all: $(BUILD) $(OUTPUT).self

$(BUILD):
	@mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

pkg: $(BUILD) $(OUTPUT).pkg

clean:
	rm -rf $(BUILD) $(OUTPUT).elf $(OUTPUT).self $(OUTPUT).fake.self $(OUTPUT).pkg $(OUTPUT).gnpdrm.pkg EBOOT.BIN

else
DEPENDS := $(OFILES:.o=.d)
$(OUTPUT).self: $(OUTPUT).elf
$(OUTPUT).elf: $(OFILES)
-include $(DEPENDS)
endif
