#include <stdio.h>
#include <stdlib.h>
#include <regex.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>
#include <errno.h>
#include <sys/sendfile.h>

#include "http_response_status.h"

#define SIZE_32KB 32768
#define TOTAL_MIME_TYPES 4

char all_mime_types[TOTAL_MIME_TYPES][2][50] = {
    {"txt",  "text/plain"},
    {"html", "text/html"},
    {"jpeg", "image/jpeg"},
    {"png",  "image/png"},
};

char *get_mime_type(char *extension)
{
    for (int i = 0; i < TOTAL_MIME_TYPES; i++) {
        if ((strcmp(extension, all_mime_types[i][0])) == 0) {
            printf("mime type: %s\n", all_mime_types[i][1]);
            return all_mime_types[i][1];
        }
    }
    return "text/plain";
}

char *get_file_extension(const char *file_name) {
    char *dot = strrchr(file_name, '.');
    return (dot && *(dot+1)) ? dot+1 : "";
}

char *url_decode(const char *src) {
    size_t src_len = strlen(src);
    char *decoded = malloc(src_len + 1);
    size_t decoded_len = 0;

    for (size_t i = 0; i < src_len; i++) {
        if (src[i] == '%' && i + 2 < src_len) {
            int hex_val;
            sscanf(src + i + 1, "%2x", &hex_val);
            decoded[decoded_len++] = hex_val;
            i += 2;
        } else {
            decoded[decoded_len++] = src[i];
        }
    }

    decoded[decoded_len] = '\0';
    return decoded;
}

void *handle_client(void *args)
{
    int client_fd = *((int *)args);
	free(args);

	char header[SIZE_32KB];
	ssize_t used = 0;

	// Read client request into header
	while (1) {
		ssize_t n = read(client_fd, header, SIZE_32KB - used);
		if (n < 0) goto done;
		used += n;
		if (used >= 4 && memmem(header, used, "\r\n\r\n", 4)) break;
		if (used == SIZE_32KB) { send_400(client_fd); goto done; }
	}

	// Parse header for method, url and version
	char method[8], url[2048], version[16];
	if (sscanf(header, "%7s %2047s %15s", method, url, version) != 3) { send_400(client_fd); goto done; }
	printf("Method = %s\nurl = %s\nversion = %s\n", method, url, version);

	bool is_head = strcmp(method, "HEAD") == 0;
    if (!is_head && strcmp(method, "GET") != 0) { send_405(client_fd); goto done; }

	// Get file nam and its extension
	const char *file_name = url_decode(url);
	if (file_name[0] == '/') 
		file_name++;
	char extension[10];
    strcpy(extension, get_file_extension(file_name));

	// open requested file name
	int fd = open(file_name, O_RDONLY | O_NOFOLLOW);
    if (fd < 0) { send_404(client_fd); goto done; }

	struct stat st;
    if (fstat(fd, &st) < 0 || !S_ISREG(st.st_mode)) { close(fd); send_403(client_fd); goto done; }

	// Send Header to client
	char *mime_type = get_mime_type(extension);
	int hlen = snprintf(header, SIZE_32KB,
			"HTTP/1.1 200 OK\r\n"
			"Content-Length: %lld\r\n"
			"Content-Type: %s\r\n"
			"Connection: keep-alive\r\n\r\n",
			(long long)st.st_size, mime_type);
	printf("Header = %s\n", header);
    write(client_fd, header, hlen);

	// Send body to client
	if (!is_head) {
	   off_t off = 0;
        while (off < st.st_size) {
            ssize_t s = sendfile(client_fd, fd, &off, st.st_size - off);
            if (s <= 0) { if (errno == EINTR) continue; break; }
        }
    }
    close(fd);

	// TODO: for keep-alive, loop back to read next request with idle timeout

done:
    close(client_fd);
    return NULL;
}
