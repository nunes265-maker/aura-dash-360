.RECIPEPREFIX := >

DEVKITXENON ?= /usr/local/xenon

CXX     := xenon-g++
CC      := xenon-gcc
OBJCOPY := xenon-objcopy

TARGET  := dashboard360
MACHDEP := -DXENON -m32 -maltivec -fno-pic -mpowerpc64 -mhard-float -mcpu=cell -mtune=cell

CXXFLAGS := -O2 -g -Wall $(MACHDEP) -fno-exceptions -fno-rtti -I$(DEVKITXENON)/usr/include
LDFLAGS  := $(MACHDEP) -n -T $(DEVKITXENON)/app.lds -u read -u _start -u exc_base
LIBS     := -L$(DEVKITXENON)/usr/lib -L$(DEVKITXENON)/xenon/lib/32 -lxenon -lm -lc

all: $(TARGET).elf32

main.o: source/main.cpp
> $(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET).elf: main.o
> $(CC) $(LDFLAGS) $^ $(LIBS) -o $@

$(TARGET).elf32: $(TARGET).elf
> $(OBJCOPY) -O elf32-powerpc --adjust-vma 0x80000000 $< $@

clean:
> rm -f main.o $(TARGET).elf $(TARGET).elf32
