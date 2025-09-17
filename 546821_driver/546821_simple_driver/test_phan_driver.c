#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

int main (){
    int  fd = open("/dev/phan-driver", O_RDONLY);
    char ch;
    if (fd < 0) {
        perror("Failed to open the device");
        return 1;
    }
    printf("Reading from /dev/phan-driver:\n");
    while (read(fd, &ch, 1) == 1) {
        printf("%c", ch);
    }
    printf("\nDone.\n");
    close(fd);
    return 0;


    char buffer[128] = {0};

    // Write to the device
    write(fd, "Phan Testing!\n", 14);

    // Seek to beginning
    lseek(fd, 0, SEEK_SET);

    // Read it back
    int n = read(fd, buffer, sizeof(buffer));
    buffer[n] = '\0';

    printf("Read from device: %s", buffer);

    close(fd);
    return 0;
}
