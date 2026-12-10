#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

#ifdef _WIN32

#include <winsock2.h>
#include <ws2tcpip.h>

#else

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#endif

#define HANDSHAKE "HELLOSYNCDOG"

typedef int socket_t;

int recv_all(socket_t sock, void *buffer, size_t size) {
	size_t received = 0;
	while(received < size) {
		size_t remaining = size - received;
		int rv = recv(sock, (char *)buffer + received, remaining, 0);
		
		if(rv == 0) {
			printf("Connection closed\n");
			return -1;
		}else if(rv == -1) {
			if(errno == EINTR) {
				continue;
			}else {
				perror("ERR recv failed\n");
				return -1;
			}
		}
		received += rv;
	}
	return 0;
}

int send_all(socket_t sock, const void *buffer, size_t size) {
	size_t sent = 0;
	while(sent < size) {
		size_t remaining = size - sent;
		int snd = send(sock, (const char*)buffer + sent, remaining, 0);
		if(snd == -1) {
			if(errno == EINTR) {
				continue;
			}else {
				perror("ERR send failed");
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
	int sock = socket(AF_INET, SOCK_STREAM, 0);
	if(sock == -1) {
		perror("ERR socket failed");
		close(sock);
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
		close(sock);
		return 1;
	}
	int con = connect(sock, (struct sockaddr *)&destiny, sizeof(destiny));
	if(con == -1) {
		perror("ERR connect failed");
		close(sock);
		return 1;
	}
	static const char msg[] = HANDSHAKE;
	if(send_all(sock, msg, sizeof(msg) - 1) != 0) {
		perror("ERR handshake failed");
		close(sock);
		return 1;
	}
	size_t count;
	if(recv_all(sock, &count, sizeof(count)) == -1) {
		perror("ERR incomplete count reception");
		close(sock);
		return 1;
	}
	if(mkdir("SyncDogReceived", 0755) == -1) {
		if(errno == EEXIST) {
			//if(rmdir("SyncDogReceived") == -1) { does not remove directory with files and/or directories inside
			//	perror("ERR removing SyncDogReceived");
			//	close(sock);
			//	return 1;
			//}
			//if(mkdir("SyncDogReceived", 0755) == -1) {
			//	perror("ERR creating SyncDogReceived");
			//	close(sock);
			//	return 1;
			//}
		}else{
			perror("ERR creating SyncDogReceived");
			close(sock);
			return 1;
		}
	}
	size_t dirSize;
	if(recv_all(sock, &dirSize, sizeof(dirSize)) == -1) {
		perror("ERR incomplete directory size reception");
		close(sock);
		return 1;
	}
	char buffer[4096];
	for(size_t i = 0;i < count;i++) {
		char path[512] = "SyncDogReceived/";
		char name[256];
		size_t received = 0;
		if(recv_all(sock, &name, sizeof(name)) == -1) {
			perror("ERR incomplete name reception");
			close(sock);
			return 1;
		}	
		name[255] = '\0';
		size_t size;
		if(recv_all(sock, &size, sizeof(size)) == -1) {
			perror("ERR incomplete size reception");
			close(sock);
			return 1;
		}
		strcat(path, name);
		FILE *file = fopen(path, "wb");
		if(file == NULL) {
			perror("ERR while opening file");
			return 1;
		}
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
			if(fwrite(buffer, sizeof(char), amount, file) == 0) {
				printf("Check directory size, if size is not equal to %zu then repeat the process\n", dirSize);
			}
			received += amount;
		}
		printf("%s received\n", name);
		received = 0;
		fclose(file);
	}
	close(sock);
	return 0;
}
