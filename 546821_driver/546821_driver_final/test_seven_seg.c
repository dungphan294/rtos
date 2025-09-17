#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

int main() {
    int fd = open("/dev/sevenseg", O_WRONLY);
    if (fd < 0) {
        perror("Failed to open /dev/sevenseg");
        return 1;
    }

    char digit_str[] = "0123456789"; // Buffer to hold the digit string
    char *ptr = digit_str;
    while (*ptr != '\0') {
        write(fd, ptr, 1);
        ptr++;
        sleep(1); // Wait for a second before sending the next digit

    }
    

    close(fd);
    return 0;
}
