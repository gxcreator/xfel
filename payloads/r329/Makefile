# SPDX-License-Identifier: MIT

PAYLOADS := read32 write32 jmp-arm64 ddr spi efuse

.PHONY: all check update clean test $(PAYLOADS)

all: $(PAYLOADS)

$(PAYLOADS):
	$(MAKE) -C $@

check update: all
	python3 tools/embed.py $@

test:
	python3 tools/test.py

clean:
	@set -e; for dir in $(PAYLOADS); do $(MAKE) -C $$dir clean; done
