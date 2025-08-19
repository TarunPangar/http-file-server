#ifndef __HTTP_RESPONSE_STATUS_H__ 
#define __HTTP_RESPONSE_STATUS_H__ 

void send_400(int fd);
void send_403(int fd);
void send_404(int fd);
void send_405(int fd);

#endif
