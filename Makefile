KDIR      := /lib/modules/$(shell uname -r)/build
SRC_DIR   := $(CURDIR)
BUILD_DIR := $(CURDIR)/build

ifeq ($(KERNELRELEASE),)

all:
	mkdir -p $(BUILD_DIR)
	$(MAKE) -C $(KDIR) M=$(BUILD_DIR) src=$(SRC_DIR) modules

clean:
	rm -rf $(BUILD_DIR)
	rm -f test_driver

test: all
	gcc -Wall -o test_driver test_driver.c

.PHONY: all clean test

else

obj-m := simple_dev.o

endif
