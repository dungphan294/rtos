TARGET_MODULE := hello_dev
TARGET_MODULE_2 := seven_segment
TARGET_MODULE_3 := buzzer


obj-m += hello_dev.o
obj-m += seven_segment.o
obj-m += buzzer.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean

load:
	sudo insmod $(TARGET_MODULE).ko 
	sudo insmod $(TARGET_MODULE_2).ko
	sudo insmod $(TARGET_MODULE_3).ko

unload:
	sudo rmmod $(TARGET_MODULE) 
	sudo rmmod $(TARGET_MODULE_2)
	sudo rmmod $(TARGET_MODULE_3)

chmod:
	sudo chmod 666 /dev/$(TARGET_MODULE)
	sudo chmod 666 /dev/$(TARGET_MODULE_2)
	sudo chmod 666 /dev/$(TARGET_MODULE_3)