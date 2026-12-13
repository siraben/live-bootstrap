#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "M2libc/bootstrappable.h"

/*
SPDX-FileCopyrightText: 2023 Richard Masters <grick23@gmail.com>
SPDX-License-Identifier: MIT

Simple Patch program.

This program is written in a subset of C called M2, which is from the
stage0-posix bootstrap project.

Example usage:
./simple-patch file_to_patch before_pattern_file after_pattern_file

*/

// function prototypes
void read_file_or_die(char *file_name, char **buffer, int *file_size);
void patch_buffer_or_die(char *patch_file_before_buffer, int patch_file_before_size,
                 char *before_pattern_buffer, int before_pattern_size,
                 char *after_pattern_buffer, int after_pattern_size,
                 char *patch_file_after_buffer);
void writestr_fd(int fd, char *str);
void file_error_or_die(char *message, char *file_name);
int memsame(char *search_buffer, int search_size,
            char *pattern_buffer, int pattern_size);


int main(int argc, char **argv) {
    char *patch_file_before_buffer;
    int patch_file_before_size;

    char *before_pattern_buffer;
    int before_pattern_size;

    char *after_pattern_buffer;
    int after_pattern_size;

    int patch_file_after_size;
    char *patch_file_after_buffer;

    int patch_file_fd;
    int patch_file_written;
    int num_bytes_written;

    if (argc != 4) {
        writestr_fd(2, "Usage: simple-patch file_to_patch before_pattern_file after_pattern_file\n");
        exit(1);
    }

    read_file_or_die(argv[1], &patch_file_before_buffer, &patch_file_before_size);
    read_file_or_die(argv[2], &before_pattern_buffer, &before_pattern_size);
    read_file_or_die(argv[3], &after_pattern_buffer, &after_pattern_size);

    if (0 == before_pattern_size) {
        file_error_or_die("Empty pattern file: ", argv[2]);
    }
    if (patch_file_before_size < before_pattern_size) {
        file_error_or_die("Pattern longer than file: ", argv[1]);
    }

    patch_file_after_size = patch_file_before_size - before_pattern_size + after_pattern_size;
    patch_file_after_buffer = calloc(patch_file_after_size + 1, sizeof(char));
    if (NULL == patch_file_after_buffer) {
        file_error_or_die("Could not allocate buffer for file: ", argv[1]);
    }

    patch_buffer_or_die(patch_file_before_buffer, patch_file_before_size,
                 before_pattern_buffer, before_pattern_size,
                 after_pattern_buffer, after_pattern_size,
                 patch_file_after_buffer);
    
    patch_file_fd = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0);
    if (patch_file_fd == -1) {
        file_error_or_die("Could not open file for writing: ", argv[1]);
    }
    patch_file_written = 0;
    while (patch_file_written < patch_file_after_size) {
        num_bytes_written = write(patch_file_fd, patch_file_after_buffer + patch_file_written, patch_file_after_size - patch_file_written);
        if (num_bytes_written < 1) {
            file_error_or_die("Could not write file: ", argv[1]);
        }
        patch_file_written = patch_file_written + num_bytes_written;
    }
    if (close(patch_file_fd) == -1) {
        file_error_or_die("Could not close file: ", argv[1]);
    }

    return EXIT_SUCCESS;
}


void read_file_or_die(char *file_name, char **buffer, int *file_size) {
    int file_fd;
    int num_bytes_read;
    int bytes_read;

    file_fd = open(file_name, O_RDONLY, 0);
    if (file_fd == -1) {
        file_error_or_die("Could not open file: ", file_name);
    }
    // determine file size
    *file_size = lseek(file_fd, 0, SEEK_END);
    if (*file_size == -1) {
        file_error_or_die("Could not determine file size: ", file_name);
    }
    // go back to beginning of file
    if (lseek(file_fd, 0, SEEK_SET) == -1) {
        file_error_or_die("Could not rewind file: ", file_name);
    }
    // alloc a buffer to read the entire file
    *buffer = calloc(*file_size + 1, sizeof(char));
    if (NULL == *buffer) {
        file_error_or_die("Could not allocate buffer for file: ", file_name);
    }

    // read the entire patch file
    bytes_read = 0;
    while (bytes_read < *file_size) {
        num_bytes_read = read(file_fd, *buffer + bytes_read, *file_size - bytes_read);
        if (num_bytes_read < 1) {
            file_error_or_die("Could not read file: ", file_name);
        }
        bytes_read = bytes_read + num_bytes_read;
    }
    close(file_fd);
}

void patch_buffer_or_die(char *patch_file_before_buffer, int patch_file_before_size,
                 char *before_pattern_buffer, int before_pattern_size,
                 char *after_pattern_buffer, int after_pattern_size,
                 char *patch_file_after_buffer) {

    char *pos = patch_file_before_buffer;
    int prefix_len = 0;

    // look for the pattern at every offset
    while (prefix_len < patch_file_before_size) {
        // if we find the pattern, replace it and return
        if (memsame(pos, patch_file_before_size - prefix_len, before_pattern_buffer, before_pattern_size)) {
           memcpy(patch_file_after_buffer, patch_file_before_buffer, prefix_len);
           memcpy(patch_file_after_buffer + prefix_len, after_pattern_buffer, after_pattern_size);
           memcpy(patch_file_after_buffer + prefix_len + after_pattern_size, 
                  patch_file_before_buffer + prefix_len + before_pattern_size, 
                  patch_file_before_size - (prefix_len + before_pattern_size));
           return;
        }
        pos = pos + 1;
        prefix_len = prefix_len + 1;
    }

    /* if we don't find the pattern, something is wrong, so exit with error */
    exit(1);
}

/*
    Write the string to the given file descriptor.
*/
void writestr_fd(int fd, char *str) {
    write(fd, str, strlen(str));
}

void file_error_or_die(char *message, char *file_name) {
    writestr_fd(2, message);
    writestr_fd(2, file_name);
    writestr_fd(2, "\n");
    exit(1);
}

/*
    Is the pattern located at the start of the search buffer
    (and not exceeding the length of the search buffer)?
*/

int memsame(char *search_buffer, int search_size,
            char *pattern_buffer, int pattern_size) {
    int check_offset = 0;

    if (pattern_size > search_size) {
        return FALSE;
    }
    while (check_offset < pattern_size) {
        if (search_buffer[check_offset] != pattern_buffer[check_offset]) {
             return FALSE;
        }
        check_offset = check_offset + 1;
    }
    return TRUE;
}
