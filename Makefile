# Name of the module
obj-m := mymod.o

# Kernel build directory
KDIR := /lib/modules/$(shell uname -r)/build

# Current directory
PWD := $(shell pwd)

# Build the kernel module
all:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

# Clean up build artifacts
clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean