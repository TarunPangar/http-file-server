#include <stdio.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

static void send_simple_response(int fd, int code, const char *reason)
{
    char body[256];
    int body_len = snprintf(body, sizeof(body),
        "<html><head><title>%d %s</title></head>"
        "<body><h1>%d %s</h1></body></html>\r\n",
        code, reason, code, reason);

    char header[512];
    int header_len = snprintf(header, sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: text/html\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n\r\n",
        code, reason, body_len);

    // Send headers and body
    write(fd, header, header_len);
    write(fd, body, body_len);
}

void send_400(int fd)
{
	send_simple_response(fd, 400, "Bad Request");
}

void send_403(int fd)
{
	send_simple_response(fd, 403, "Bad Request");
}

void send_404(int fd)
{
	send_simple_response(fd, 404, "Bad Request");
}

void send_405(int fd)
{
	send_simple_response(fd, 405, "Bad Request");
}
