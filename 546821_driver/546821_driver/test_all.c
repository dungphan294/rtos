#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

#define SEVENSEG_DEVICE "/dev/seven_segment"
#define HELLO_DEVICE    "/dev/hello_dev"
#define BUZZER_DEVICE   "/dev/buzzer"
#define BUFFER_SIZE     100

void show_digit_on_sevenseg(char digit) {
    int fd = open(SEVENSEG_DEVICE, O_WRONLY);
    if (fd < 0) {
        perror("open " SEVENSEG_DEVICE);
        return;
    }

    if (write(fd, &digit, 1) != 1) {
        perror("write to " SEVENSEG_DEVICE);
    } else {
        printf(" → Displayed: %c\n", digit);
    }

    close(fd);
    sleep(1);
}

void test_sevenseg_basic() {
    printf("=== Testing %s (0–9) ===\n", SEVENSEG_DEVICE);
    for (char digit = '0'; digit <= '9'; digit++) {
        show_digit_on_sevenseg(digit);
    }
}

void test_hello_dev() {
    char input[BUFFER_SIZE];
    char read_buffer[BUFFER_SIZE];

    int fd = open(HELLO_DEVICE, O_RDWR);
    if (fd < 0) {
        perror("open " HELLO_DEVICE);
        return;
    }

    // Flush leftover newline from previous scanf (in menu)
    while (getchar() != '\n');  // Important fix

    printf("\nEnter text to write to %s: ", HELLO_DEVICE);
    if (!fgets(input, sizeof(input), stdin)) {
        perror("fgets");
        close(fd);
        return;
    }

    // Remove trailing newline if present
    size_t len = strcspn(input, "\n");
    input[len] = '\0';

    if (len == 0) {
        printf("No input provided.\n");
        close(fd);
        return;
    }

    if (write(fd, input, len) != (ssize_t)len) {
        perror("write to " HELLO_DEVICE);
        close(fd);
        return;
    }

    // Rewind to read back the content
    if (lseek(fd, 0, SEEK_SET) < 0) {
        perror("lseek");
        close(fd);
        return;
    }

    ssize_t bytes_read = read(fd, read_buffer, sizeof(read_buffer) - 1);
    if (bytes_read < 0) {
        perror("read from " HELLO_DEVICE);
        close(fd);
        return;
    }

    read_buffer[bytes_read] = '\0';  // null-terminate the result
    printf("Read from %s: '%s'\n", HELLO_DEVICE, read_buffer);
    close(fd);

    // Show digits on seven segment display
    printf("\n=== Showing digits from message on %s ===\n", SEVENSEG_DEVICE);
    for (int i = 0; i < bytes_read; i++) {
        if (read_buffer[i] >= '0' && read_buffer[i] <= '9') {
            show_digit_on_sevenseg(read_buffer[i]);
        }
    }
}

void test_buzzer() {
    int fd = open(BUZZER_DEVICE, O_WRONLY);
    if (fd < 0) {
        perror("open " BUZZER_DEVICE);
        return;
    }

    char command;
    while (1) {
        printf("\nEnter '1' to turn ON, '0' to turn OFF, 's' to play scale, or 'q' to quit: ");
        if (scanf(" %c", &command) != 1) {
            while (getchar() != '\n'); // flush stdin
            continue;
        }

        if (command == 'q')
            break;

        if (write(fd, &command, 1) < 0) {
            perror("write to " BUZZER_DEVICE);
        } else {
            printf("Buzzer command sent: %c\n", command);
        }
    }

    close(fd);
}

void menu() {
    int choice;

    while (1) {
        printf("\n=== DEVICE TEST MENU ===\n");
        printf("1. Test Buzzer\n");
        printf("2. Test Seven Segment (0–9)\n");
        printf("3. Test Hello Device\n");
        printf("4. Exit\n");
        printf("Enter choice: ");
        if (scanf("%d", &choice) != 1) {
            while (getchar() != '\n'); // flush stdin
            continue;
        }

        switch (choice) {
            case 1: test_buzzer(); break;
            case 2: test_sevenseg_basic(); break;
            case 3: test_hello_dev(); break;
            case 4: return;
            default: printf("Invalid option.\n");
        }
    }
}

int main() {
    menu();
    printf("Goodbye.\n");
    return 0;
}
