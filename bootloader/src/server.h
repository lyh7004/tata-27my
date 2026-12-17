#ifndef SERVER_H
#define SERVER_H

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __RENESAS__
int run_server_blocking(void);
#endif
void init_server_nonblocking();
int run_server_nonblocking(void);

#ifdef __cplusplus
}
#endif

#endif
