# make            build out/EBOOT.PBP and out/arkcheck_signed.zip
# make test       run the detection tests on the PC
PSPDEV ?= $(shell psp-config --pspdev-path)
SDK    := $(PSPDEV)/psp/sdk
SRC    := src/main.c src/detect.c src/report.c src/text.c src/png.c
B      := build

CFLAGS  := -Os -G0 -std=gnu99 -Wall -Wextra -ffreestanding -fno-strict-aliasing \
           -ffunction-sections -fdata-sections -flto -fno-tree-loop-distribute-patterns \
           -I$(SDK)/include -D_PSP_FW_VERSION=660
LDFLAGS := -nostdlib -nostartfiles -Wl,-q,-T$(SDK)/lib/linkfile.prx -Wl,--gc-sections \
           -Wl,-e,module_start,-u,module_info,-u,__library_exports \
           -Wl,-zmax-page-size=128 -L$(SDK)/lib
LIBS    := -lpspdebug -lpspctrl -lpspdisplay -lpsputility -lpspuser -lgcc

all: out/arkcheck_signed.zip

$(B)/arkcheck.elf: $(SRC) src/imports.S src/arkcheck.h src/lang.h Makefile
	@mkdir -p $(B)
	psp-gcc $(CFLAGS) $(LDFLAGS) $(SRC) src/imports.S $(SDK)/lib/prxexports.o $(LIBS) -o $@
	psp-fixup-imports $@

$(B)/arkcheck.prx: $(B)/arkcheck.elf
	psp-prxgen $< $@

$(B)/signed.prx: $(B)/arkcheck.prx
	PrxEncrypter $< $@

$(B)/PARAM.SFO: Makefile
	@mkdir -p $(B)
	mksfoex -s APP_VER=02.00 arkcheck $@

out/EBOOT.PBP: $(B)/signed.prx $(B)/PARAM.SFO assets/ICON0.PNG assets/SND0.AT3
	@mkdir -p out
	pack-pbp $@ $(B)/PARAM.SFO assets/ICON0.PNG NULL NULL NULL assets/SND0.AT3 $(B)/signed.prx NULL

out/arkcheck_signed.zip: out/EBOOT.PBP
	rm -rf $(B)/zip $@
	mkdir -p $(B)/zip/PSP/GAME/arkcheck
	cp out/EBOOT.PBP $(B)/zip/PSP/GAME/arkcheck/
	cd $(B)/zip && zip -9 -q -r -X $(CURDIR)/$@ PSP

$(B)/font.bin:
	@mkdir -p $(B)
	cd $(B) && psp-ar x $(SDK)/lib/libpspdebug.a font.o && psp-objcopy -O binary -j .data font.o font.bin

$(B)/test: test/test.c src/detect.c src/report.c src/text.c src/png.c src/arkcheck.h src/lang.h
	@mkdir -p $(B)
	$(CC_HOST) -g -O1 -Wall -Wextra -fsanitize=address,undefined -Isrc \
		test/test.c src/detect.c src/report.c src/text.c src/png.c -o $@

CC_HOST ?= gcc
test: $(B)/test $(B)/font.bin
	$(B)/test $(B)/font.bin $(B)

clean:
	rm -rf $(B)

.PHONY: all test clean
