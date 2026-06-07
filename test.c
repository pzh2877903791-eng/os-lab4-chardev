#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define DEVICE_PATH "/dev/mychardev"
#define BUFFER_SIZE 1024

int main(void)
{
    int fd;
    char write_buffer[] = "hello kernel, this is user program";
    char read_buffer[BUFFER_SIZE];
    ssize_t write_ret;
    ssize_t read_ret;

    memset(read_buffer, 0, sizeof(read_buffer));

    fd = open(DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        perror("open device failed");
        return EXIT_FAILURE;
    }

    printf("Device opened successfully: %s\n", DEVICE_PATH);

    write_ret = write(fd, write_buffer, strlen(write_buffer));
    if (write_ret < 0) {
        perror("write device failed");
        close(fd);
        return EXIT_FAILURE;
    }

    printf("Write to device: %s\n", write_buffer);
    printf("Write bytes: %zd\n", write_ret);

    lseek(fd, 0, SEEK_SET);

    read_ret = read(fd, read_buffer, sizeof(read_buffer) - 1);
    if (read_ret < 0) {
        perror("read device failed");
        close(fd);
        return EXIT_FAILURE;
    }

    read_buffer[read_ret] = '\0';

    printf("Read from device: %s\n", read_buffer);
    printf("Read bytes: %zd\n", read_ret);

    close(fd);

    printf("Device closed successfully\n");

    return EXIT_SUCCESS;
}
