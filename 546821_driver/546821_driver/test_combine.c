#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

#define SEVENSEG_DEVICE "/dev/seven_segment"
#define HELLO_DEVICE    "/dev/hello_dev"
#define BUFFER_SIZE     100

void show_digit_on_sevenseg(char digit) {
    int fd = open(SEVENSEG_DEVICE, O_WRONLY);
    if (fd < 0) {
        perror("open /dev/seven_segment");
        return;
    }

    if (write(fd, &digit, 1) != 1) {
        perror("write to seven_segment");
    } else {
        printf(" → Displayed: %c\n", digit);
    }

    close(fd);
    sleep(1);
}

void test_sevenseg_basic() {
    printf("=== Testing /dev/seven_segment (0–9) ===\n");
    for (char digit = '0'; digit <= '9'; digit++) {
        show_digit_on_sevenseg(digit);
    }
}

void test_hello_dev() {
    char input[BUFFER_SIZE];
    char read_buffer[BUFFER_SIZE] = {0};

    int fd = open(HELLO_DEVICE, O_RDWR);
    if (fd < 0) {
        perror("open /dev/hello_dev");
        return;
    }

    printf("\nEnter text to write to /dev/hello_dev: ");
    if (!fgets(input, sizeof(input), stdin)) {
        perror("fgets");
        close(fd);
        return;
    }

    size_t len = strlen(input);
    if (len > 0 && input[len - 1] == '\n') input[len - 1] = '\0';

    if (write(fd, input, strlen(input)) < 0) {
        perror("write");
        close(fd);
        return;
    }

    lseek(fd, 0, SEEK_SET);  // Reset file offset

    ssize_t bytes_read = read(fd, read_buffer, sizeof(read_buffer) - 1);
    if (bytes_read < 0) {
        perror("read");
        close(fd);
        return;
    }

    read_buffer[bytes_read] = '\0';
    printf("Read from /dev/hello_dev: '%s'\n", read_buffer);
    close(fd);

    printf("\n=== Showing digits from message on /dev/seven_segment ===\n");
    for (int i = 0; i < bytes_read; i++) {
        if (read_buffer[i] >= '0' && read_buffer[i] <= '9') {
            show_digit_on_sevenseg(read_buffer[i]);
        }
    }
}

int main() {
    printf("=== DEVICE TEST TOOL ===\n");

    test_sevenseg_basic();
    test_hello_dev();

    printf("\n=== DONE ===\n");
    return 0;
}
