#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>

#include "client_ops.h"

#define PORT 8080

int main()
{
	int serv_fd;
	struct sockaddr_in serv_addr;
	int opt = 1;

	printf("-------A simple HTTP server using TCP-------\n\n");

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
			close(*client_fd);
			free(client_fd);
			continue;
    	}
		pthread_detach(tid);
	}

	close(serv_fd);
	return 0;
}
