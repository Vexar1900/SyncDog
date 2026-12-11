#ifndef SYNCDOG_NET_COMPAT_H
#define SYNCDOG_NET_COMPAT_H

#include <stdio.h>

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <winsock2.h>
#include <ws2tcpip.h>

typedef SOCKET socket_t;
typedef int socket_len_t;

#define SD_INVALID_SOCKET INVALID_SOCKET
#define SD_SOCKET_ERROR SOCKET_ERROR
#define SD_CLOSE_SOCKET(s) closesocket(s)

static inline int sd_net_init(void) {
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data);
}

static inline void sd_net_cleanup(void) {
    WSACleanup();
}

static inline int sd_net_last_error(void) {
    return WSAGetLastError();
}

static inline int sd_net_interrupted(int error) {
    return error == WSAEINTR;
}

static inline void sd_net_report_error(const char *operation, int error) {
    fprintf(stderr, "%s: Winsock error %d\n", operation, error);
}

#else

#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

typedef int socket_t;
typedef socklen_t socket_len_t;

#define SD_INVALID_SOCKET (-1)
#define SD_SOCKET_ERROR (-1)
#define SD_CLOSE_SOCKET(s) close(s)

static inline int sd_net_init(void) {
    return 0;
}

static inline void sd_net_cleanup(void) {
}

static inline int sd_net_last_error(void) {
    return errno;
}

static inline int sd_net_interrupted(int error) {
    return error == EINTR;
}

static inline void sd_net_report_error(const char *operation, int error) {
    errno = error;
    perror(operation);
}

#endif

#endif
