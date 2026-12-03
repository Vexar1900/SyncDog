#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

int main() {
	int sock = socket(AF_INET, SOCK_STREAM, 0);
	if(sock == -1) {
		perror("ERR socket failed");
		close(sock);
		return 1;
	}
	struct sockaddr_in destiny;
	destiny.sin_family = AF_INET;
	destiny.sin_port = htons(50600);
	char address[16];
	printf("Type server address\n");
	fgets(address, sizeof(address), stdin);
	address[strcspn(address, "\n")] = '\0';
	int in_pt = inet_pton(AF_INET, address, &destiny.sin_addr);
	if(in_pt == 0) {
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
	char msg[14] = "HELLOSYNCDOG";
	int sd = send(sock, msg, strlen(msg), 0);
	if(sd == -1) {
		perror("ERR send failed");
		return 1;
	}
	size_t count;
	int countrv = recv(sock, &count, sizeof(count), MSG_WAITALL);
	if(countrv != sizeof(count)) {
		perror("ERR incomplete count reception");
		close(sock);
		return 1;
	}
	char buffer[4096];
	if(mkdir("SyncDogReceived", 0755) == -1) {
		perror("ERR creating SyncDogReceived");
		close(sock);
		return 1;
	}
	for(size_t i = 0;i < count;i++) {
		char path[512] = "SyncDogReceived/";
		char name[256];
		size_t received = 0;
		int namerv = recv(sock, name, sizeof(name), MSG_WAITALL);
		if(namerv != sizeof(name)) {
			perror("ERR incomplete name reception");
			close(sock);
			return 1;
		}
		name[255] = '\0';
		size_t size;
		int sizerv = recv(sock, &size, sizeof(size), MSG_WAITALL);
		if(sizerv != sizeof(size)) {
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
		int rv;
		while(received < size) {
			size_t remaining = size - received;
			size_t amount = sizeof(buffer);
			if(remaining < amount) {
				amount = remaining;
			}
			rv = recv(sock, buffer, amount, 0);
			if(rv == 0) {
				printf("Connection closed\n");
				fclose(file);
				return 1;
			}
			if(rv == -1) {
				perror("ERR recv failed");
				fclose(file);
				return 1;
			}
			fwrite(buffer, sizeof(char), rv, file);
			received += rv;
		}
		printf("%s received\n", name);
		received = 0;
		fclose(file);
	}
	return 0;
}
