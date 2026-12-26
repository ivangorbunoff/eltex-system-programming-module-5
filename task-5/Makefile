obj-m := netlink_lab.o
KDIR := /lib/modules/$(shell uname -r)/build
CFLAGS := -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic

.PHONY: all module clean

all: module client

module:
	$(MAKE) -C $(KDIR) M=$(CURDIR) modules

client: client.c protocol.h
	$(CC) $(CFLAGS) client.c -o client

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
	$(RM) client
