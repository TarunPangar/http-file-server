#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdlib.h>
#include <regex.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <pthread.h>

#define PORT 8080
#define BUF_SIZE 2097152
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

void gen_http_response(const char *file_name, char *extension, char *response, int *response_len)
{
	char *mime_type = get_mime_type(extension);

	char *header = (char *) malloc(BUF_SIZE);
	snprintf(header, BUF_SIZE, 
			"HTTP/1.1 200 OK\r\n"
			"Content-Type: %s\r\n"
			"\r\n", mime_type);
	*response_len = 0;
	memcpy(response, header, strlen(header));
	*response_len = strlen(header);

	int file_fd = open(file_name, O_RDONLY);
	if (file_fd < 0) {
		snprintf(response, BUF_SIZE,
                 "HTTP/1.1 404 Not Found\r\n"
                 "Content-Type: text/plain\r\n"
                 "\r\n"
                 "404 Not Found");
        *response_len = strlen(response);
		printf("ERROR: File open failed\n");
    }
	int read_bytes;
	while ((read_bytes = read(file_fd, response + *response_len, BUF_SIZE - *response_len)) > 0) {
		*response_len += read_bytes;
	}
	free(header);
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
	int *client_fd = (int *)args;
	int bytes_read;
	char *buf = (char *) malloc(BUF_SIZE);
	
	bytes_read = read(*client_fd, buf, BUF_SIZE);
	if (bytes_read < 0) {
		printf("ERROR: read failed\n");
	}

	printf("Buffer is %s\n", buf);

	regex_t regex;
	regcomp(&regex, "^GET /([^ ?]*)", REG_EXTENDED);
	regmatch_t matches[2];

	if (regexec(&regex, buf, 2, matches, 0) == 0) {
		buf[matches[1].rm_eo] = '\0';
		const char *url_encoded_file_name = buf + matches[1].rm_so;
        const char *file_name = url_decode(url_encoded_file_name);
		printf("filename %s\n", file_name);

		char extension[10];
	   	strcpy(extension, get_file_extension(file_name));

		char *response = (char *) malloc(BUF_SIZE * 2);
		int response_len = 0;
		gen_http_response(file_name, extension, response, &response_len);
		printf("response %s\n", response);

		if (write(*client_fd, response, response_len) < 0) {
			printf("ERROR: write failed\n");
		}
		free(response);
	}
	free(buf);
	regfree(&regex);
}

int main()
{
	int serv_fd;
	struct sockaddr_in serv_addr;
	int opt = 1;

	printf("A simple HTTP server using TCP\n");

	serv_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (serv_fd < 0) {
		printf("ERROR: socket failed\n");
		return -1;
	}

	if (setsockopt(serv_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt))) {
        printf("ERROR: setsockopt failed");
        return -1;
    }

	serv_addr.sin_family = AF_INET;
	serv_addr.sin_addr.s_addr = INADDR_ANY;
	serv_addr.sin_port = htons(PORT);

	if (bind(serv_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
		printf("ERROR: bind failed\n");
		return -1;
	}

	if (listen(serv_fd, 5) < 0) {
		printf("ERROR: listen failed\n");
		return -1;
	}

	while (1) {
		int *client_fd = (int *) malloc(sizeof(int));
		struct sockaddr_in client_addr;
		socklen_t client_addr_len = sizeof(client_addr);

		if ((*client_fd = accept(serv_fd, (struct sockaddr *)&client_addr, &client_addr_len)) < 0) {
			printf("ERROR: accept failed\n");
		}

		pthread_t tid;
		int ret = pthread_create(&tid, NULL, handle_client, (void *)client_fd);
		if (ret != 0) {
        	printf("ERROR: Failed to create thread\n");
        	return -1;
    	}
		pthread_join(tid, NULL);
		close(*client_fd);
	}

	close(serv_fd);
	return 0;
}
