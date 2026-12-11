#include "net_compat.h"
#include "fs_compat.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdlib.h>

#define HANDSHAKE "HELLOSYNCDOG"

int recv_all(socket_t sock, void *buffer, size_t size) {
	size_t received = 0;
	while(received < size) {
		size_t chunk = size - received;
		if(chunk > INT_MAX) {
			chunk = INT_MAX;
		}
		int rv = recv(sock, (char *)buffer + received, (int)chunk, 0);
		
		if(rv == 0) {
			printf("Connection closed\n");
			return -1;
		}else if(rv == SD_SOCKET_ERROR) {
			int error = sd_net_last_error();
			if(sd_net_interrupted(error)) {
				continue;
			}
			sd_net_report_error("ERR recv failed", error);
			return -1;
		}
		received += rv;
	}
	return 0;
}

int send_all(socket_t sock, const void *buffer, size_t size) {
	size_t sent = 0;
	while(sent < size) {
		size_t chunk = size - sent;
		if(chunk > INT_MAX) {
			chunk = INT_MAX;
		}
		int snd = send(sock, (const char*)buffer + sent, (int)chunk, 0);
		if(snd == SD_SOCKET_ERROR) {
			int error = sd_net_last_error();
			if(sd_net_interrupted(error)) {
				continue;
			}else {
				sd_net_report_error("ERR send failed", error);
				return -1;
			}
		}else if(snd == 0) {
			fprintf(stderr, "ERR connection made no progress\n");
			return -1;
		}
		sent += snd;
	}
	return 0;
}

int main() {
	int result = sd_net_init();
	if(result != 0) {
		sd_net_report_error("Network initialization failed", result);
		return 1;
	}
	atexit(sd_net_cleanup);
	socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
	if(sock == SD_INVALID_SOCKET) {
		int error = sd_net_last_error();
		sd_net_report_error("ERR socket failed", error);
		return 1;
	}
	struct sockaddr_in destiny = {0};
	destiny.sin_family = AF_INET;
	destiny.sin_port = htons(50600);
	char address[16];
	printf("Type server address\n");
	fgets(address, sizeof(address), stdin);
	address[strcspn(address, "\n")] = '\0';
	int in_pt = inet_pton(AF_INET, address, &destiny.sin_addr);
	if(in_pt != 1) {
		fprintf(stderr, "ERR not a valid address, did you type in correctly?");
		SD_CLOSE_SOCKET(sock);
		return 1;
	}
	int con = connect(sock, (struct sockaddr *)&destiny, sizeof(destiny));
	if(con == SD_SOCKET_ERROR) {
		int error = sd_net_last_error();
		sd_net_report_error("ERR connect failed", error);
		SD_CLOSE_SOCKET(sock);
		return 1;
	}
	static const char msg[] = HANDSHAKE;
	if(send_all(sock, msg, sizeof(msg) - 1) != 0) {
		perror("ERR handshake failed");
		SD_CLOSE_SOCKET(sock);
		return 1;
	}
	size_t count;
	if(recv_all(sock, &count, sizeof(count)) == -1) {
		perror("ERR incomplete count reception");
		SD_CLOSE_SOCKET(sock);
		return 1;
	}
	if(SD_MKDIR("SyncDogReceived", 0755) == -1) {
		if(errno == EEXIST) {
			//if(rmdir("SyncDogReceived") == -1) { does not remove directory with files and/or directories inside
			//	perror("ERR removing SyncDogReceived");
			//	SD_CLOSE_SOCKET(sock);
			//	return 1;
			//}
			//if(mkdir("SyncDogReceived", 0755) == -1) {
			//	perror("ERR creating SyncDogReceived");
			//	SD_CLOSE_SOCKET(sock);
			//	return 1;
			//}
		}else{
			perror("ERR creating SyncDogReceived");
			SD_CLOSE_SOCKET(sock);
			return 1;
		}
	}
	size_t dirSize;
	if(recv_all(sock, &dirSize, sizeof(dirSize)) == -1) {
		perror("ERR incomplete directory size reception");
		SD_CLOSE_SOCKET(sock);
		return 1;
	}
	printf("Files announced: %zu\n", count);
	printf("Total size announced: %zu\n", dirSize);
	char buffer[4096];
	for(size_t i = 0;i < count;i++) {
		char name[260];
		size_t received = 0;
		if(recv_all(sock, &name, sizeof(name)) == -1) {
			perror("ERR incomplete name reception");
			SD_CLOSE_SOCKET(sock);
			return 1;
		}
		name[sizeof(name) - 1] = '\0';
		char path[512];
		int result = snprintf(path, sizeof(path), "SyncDogReceived%c%s", SD_PATH_SEPARATOR, name);
		if(result < 0 || (size_t)result >= sizeof(path)) {
			fprintf(stderr, "ERR received path too long\n");
			SD_CLOSE_SOCKET(sock);
			return 1;
		}
		size_t size;
		if(recv_all(sock, &size, sizeof(size)) == -1) {
			perror("ERR incomplete size reception");
			SD_CLOSE_SOCKET(sock);
			return 1;
		}
		fprintf(stderr, "Attempting to create: [%s]\n", path);
		fflush(stderr);
		fprintf(stderr, "Filename bytes:");
		for(size_t j = 0;j < sizeof(name) && name[j] != '\0';j++) {
			fprintf(stderr, "%02X", (unsigned char)name[j]);
		}
		fprintf(stderr, "\n");
		FILE *file = fopen(path, "wb");
		if(file == NULL) {
			int error = errno;
			fprintf(stderr, "Failed filename: [%s]\n", name);
			fprintf(stderr, "Failed path: [%s]\n", path);
			errno = error;
			perror("ERR fopen failed");
			SD_CLOSE_SOCKET(sock);
			return 1;
		}
		printf("RX: %s | %zu bytes\n", name, size);
		while(received < size) {
			size_t remaining = size - received;
			size_t amount = sizeof(buffer);
			if(remaining < amount) {
				amount = remaining;
			}
			if(recv_all(sock, &buffer, amount) == -1) {
				fclose(file);
				return 1;
			}
			if(fwrite(buffer, 1, amount, file) != amount) {
				perror("ERR writing file");
				fclose(file);
				SD_CLOSE_SOCKET(sock);
				return 1;
			}
			received += amount;
		}
		printf("%s received\n", name);
		received = 0;
		fclose(file);
	}
	SD_CLOSE_SOCKET(sock);
	return 0;
}
