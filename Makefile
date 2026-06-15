KDIR      := /lib/modules/$(shell uname -r)/build
SRC_DIR   := $(CURDIR)
BUILD_DIR := $(CURDIR)/build

ifeq ($(KERNELRELEASE),)

all:
	mkdir -p $(BUILD_DIR)
	$(MAKE) -C $(KDIR) M=$(BUILD_DIR) src=$(SRC_DIR) modules

clean:
	rm -rf $(BUILD_DIR)
	rm -f test_driver compile_commands.json

test: all
	gcc -Wall -o test_driver test_driver.c

# 生成 VS Code IntelliSense 数据库，首次 clone 或换内核后运行一次
compdb:
	rm -f compile_commands.json
	bear make

.PHONY: all clean test compdb

else

obj-m := simple_dev.o

endif
