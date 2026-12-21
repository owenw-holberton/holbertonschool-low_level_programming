#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "main.h"

#define BUFFER_SIZE 1024
#define FILE_MODE (S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH)

/**
 * close_fd - closes a file descriptor, exits with code 100 on failure
 * @fd: file descriptor to close
 */
void close_fd(int fd)
{
	if (close(fd) == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't close fd %d\n", fd);
		exit(100);
	}
}

/**
 * read_error - reports a read failure and exits with code 98
 * @filename: name of the file that could not be read
 */
void read_error(const char *filename)
{
	dprintf(STDERR_FILENO, "Error: Can't read from file %s\n", filename);
	exit(98);
}

/**
 * write_error - reports a write failure and exits with code 99
 * @filename: name of the file that could not be written
 */
void write_error(const char *filename)
{
	dprintf(STDERR_FILENO, "Error: Can't write to %s\n", filename);
	exit(99);
}

/**
 * main - copies the content of a file to another file
 * @ac: number of arguments
 * @av: array of arguments
 *
 * Return: 0 on success, exits with 97, 98, 99 or 100 on failure
 */
int main(int ac, char **av)
{
	int fd_from, fd_to;
	ssize_t bytes_read;
	char buffer[BUFFER_SIZE];

	if (ac != 3)
	{
		dprintf(STDERR_FILENO, "Usage: cp file_from file_to\n");
		exit(97);
	}

	fd_from = open(av[1], O_RDONLY);
	if (fd_from == -1)
		read_error(av[1]);

	/* read before opening file_to, so it is untouched if reading fails */
	bytes_read = read(fd_from, buffer, BUFFER_SIZE);
	if (bytes_read == -1)
		read_error(av[1]);

	fd_to = open(av[2], O_WRONLY | O_CREAT | O_TRUNC, FILE_MODE);
	if (fd_to == -1)
		write_error(av[2]);

	while (bytes_read > 0)
	{
		if (write(fd_to, buffer, bytes_read) != bytes_read)
			write_error(av[2]);

		bytes_read = read(fd_from, buffer, BUFFER_SIZE);
		if (bytes_read == -1)
			read_error(av[1]);
	}

	close_fd(fd_from);
	close_fd(fd_to);
	return (0);
}
