#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>

#define DEVICE "/dev/hello_dev" // Path to the character device
#define BUFFER_SIZE 100 // Size of the device buffer
int main() {
    char buffer[BUFFER_SIZE] = {0};
    char input[BUFFER_SIZE/4];

    int fd = open(DEVICE, O_RDWR);
    if (fd < 0) {
        perror("open");
        return 1;
    }

    printf("Type something to write to the device: ");
    if (!fgets(input, sizeof(input), stdin)) {
        perror("fgets");
        close(fd);
        return 1;
    }

    size_t len = strlen(input);
    if (input[len - 1] == '\n') input[len - 1] = '\0';  // remove newline

    ssize_t written = write(fd, input, strlen(input));
    if (written < 0) {
        perror("write");
        close(fd);
        return 1;
    }

    lseek(fd, 0, SEEK_SET); // rewind the file descriptor to read what was written

    ssize_t read_bytes = read(fd, buffer, sizeof(buffer));
    if (read_bytes < 0) {
        perror("read");
    } else {
        printf("Read from device: '%.*s'\n", (int)read_bytes, buffer);
    }

    close(fd);
    return 0;
}
