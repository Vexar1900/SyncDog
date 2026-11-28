#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <unistd.h>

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
	char name[256];
	int rv = recv(sock, name, sizeof(name), 0);
	char buffer[4096];
	FILE *file = fopen(name, "w");
	do {
		int rv = recv(sock, buffer, sizeof(buffer), 0);
		if(rv == -1) {
			perror("ERR recv failed");
			return 1;
		}
		fwrite(name, sizeof(char), 4096, file);
	}while(rv != 0);
	fclose(file);
}
