/*
 * main.c client side
 *
 * TCP Client - Template for Computer Networks assignment
 *
 * This file contains the boilerplate code for a TCP client
 * portable across Windows, Linux and macOS.
 */

#if defined WIN32
#include <winsock.h>
#else
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netdb.h>
#define closesocket close
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include "protocol.h"

#define NO_ERROR 0
#define BUFFERSIZE 512

void clearwinsock() {
#if defined WIN32
	WSACleanup();
#endif
}

int main(int argc, char *argv[]) {

	client_config_t config;
	if (parse_arguments(argc, argv, &config) != 0) {
		return 1;
	}

#if defined WIN32
	// Initialize Winsock
	WSADATA wsa_data;
	int result = WSAStartup(MAKEWORD(2,2), &wsa_data);
	if (result != NO_ERROR) {
		printf("Error at WSAStartup()\n");
		return 1;
	}
#endif

	int c_socket;

	c_socket= socket (PF_INET, SOCK_STREAM, IPPROTO_TCP);
	if(c_socket<0){
		perror("Error nella creazione della socket.\n");
		clearwinsock();
		return 1;
	}

	struct sockaddr_in sad;
	memset(&sad, 0, sizeof(sad));
	sad.sin_family=AF_INET;
	sad.sin_addr.s_addr=inet_addr(config.server_address);
	sad.sin_port=htons(config.server_port);

	if(connect(c_socket, (struct sockaddr*)&sad, sizeof(sad))<0){
		errorhandler("Errore in fase di connessione al server.\n", c_socket);
	}

	// Ricevi greeting del server
	char buf[BUFFERSIZE];
	int ng=recv_line(c_socket, buf, BUFFERSIZE);
	if(ng<=0){
		errorhandler("Errore nella ricezione del greeting server.\n", c_socket);
	}

	weather_request_t request=config.request;
	if(send_all(c_socket, (const char *)&request, sizeof(request)) != 0){
		errorhandler("Errore nell'invio del dato strutturato.\n", c_socket);
	}

	weather_response_t response;
	if(receive_response(c_socket, &response) != 0){
		errorhandler("Errore nella ricezione della risposta dal server.\n", c_socket);
	}

	if(response.status==STATUS_CITY_NOT_FOUND){
		printf("Ricevuto risultato dal server ip %s. Città non disponibile\n", config.server_address);
	} else if(response.status==STATUS_INVALID_REQUEST){
		printf("Ricevuto risultato dal server ip %s. Richiesta non valida\n", config.server_address);
	} else if(response.status==STATUS_SUCCESS){
		if (response.type != request.type) {
			fprintf(stderr, "Risposta non valida dal server: tipo inatteso '%c'.\n", response.type);
			close(c_socket);
			clearwinsock();
			return 1;
		}
		printf("Ricevuto risultato dal server ip %s. %s: ", config.server_address, request.city);
		switch(response.type){
			case 't':{
				printf("Temperatura = %.1f°C\n", response.value);
				break;
			}
			case 'h':{
				int humidity = (int)lroundf(response.value);
				printf("Umidità = %d%%\n", humidity);
				break;
			}
			case 'w':{
				int wind = (int)lroundf(response.value);
				printf("Vento = %d km/h\n", wind);
				break;
			}
			case 'p':{
				int pressure = (int)lroundf(response.value);
				printf("Pressione = %d hPa\n", pressure);
				break;
			}
			default:{
				fprintf(stderr, "Risposta non valida dal server: tipo sconosciuto '%c'.\n", response.type);
				close(c_socket);
				clearwinsock();
				return 1;
			}
		}
	} else {
		fprintf(stderr, "Risposta non valida dal server: status %u.\n", response.status);
		close(c_socket);
		clearwinsock();
		return 1;
	}

	printf("Client terminated.\n");
	close(c_socket);
	clearwinsock();
	return 0;
} // main end

void errorhandler(const char *errorMessage, int socket) {
	perror(errorMessage);
	if (socket >= 0) {
		close(socket);
	}
	clearwinsock();
	exit(1);
}

void print_usage(const char *program_name) {
	fprintf(stderr, "Uso: %s [-s server] [-p port] -r \"type city\"\n", program_name);
	fprintf(stderr, "  type: t (temperatura), h (umidita'), w (vento), p (pressione)\n");
}

int parse_request_argument(const char *arg, weather_request_t *request) {
	if (arg == NULL || request == NULL) {
		return -1;
	}

	while (isspace((unsigned char)*arg)) {
		++arg;
	}
	if (*arg == '\0') {
		return -1;
	}

	char type = (char)tolower((unsigned char)*arg++);
	if (type != 't' && type != 'h' && type != 'w' && type != 'p') {
		return -1;
	}

	while (isspace((unsigned char)*arg)) {
		++arg;
	}
	if (*arg == '\0') {
		return -1;
	}

	size_t len = strlen(arg);
	while (len > 0 && isspace((unsigned char)arg[len - 1])) {
		--len;
	}
	if (len == 0 || len >= CITY_NAME_LEN) {
		return -1;
	}

	request->type = type;
	memcpy(request->city, arg, len);
	request->city[len] = '\0';
	return 0;
}

int parse_arguments(int argc, char *argv[], client_config_t *config) {
	if (config == NULL) {
		return -1;
	}

	strncpy(config->server_address, "127.0.0.1", sizeof(config->server_address));
	config->server_address[sizeof(config->server_address) - 1] = '\0';
	config->server_port = SERVER_PORT;
	memset(&config->request, 0, sizeof(config->request));

	int request_ready = 0;

	for (int i = 1; i < argc; ++i) {
		if (strcmp(argv[i], "-s") == 0) {
			if (i + 1 >= argc) {
				fprintf(stderr, "L'opzione -s richiede un indirizzo server.\n");
				print_usage(argv[0]);
				return -1;
			}
			const char *address = argv[++i];
			size_t len = strlen(address);
			if (len == 0 || len >= sizeof(config->server_address)) {
				fprintf(stderr, "Indirizzo server non valido.\n");
				print_usage(argv[0]);
				return -1;
			}
			strncpy(config->server_address, address, sizeof(config->server_address));
			config->server_address[sizeof(config->server_address) - 1] = '\0';
		} else if (strcmp(argv[i], "-p") == 0) {
			if (i + 1 >= argc) {
				fprintf(stderr, "L'opzione -p richiede il numero di porta.\n");
				print_usage(argv[0]);
				return -1;
			}
			char *endptr = NULL;
			const char *port_arg = argv[++i];
			long port_value = strtol(port_arg, &endptr, 10);
			if (endptr == port_arg || *endptr != '\0' || port_value <= 0 || port_value > 65535) {
				fprintf(stderr, "Porta non valida: %s\n", port_arg);
				print_usage(argv[0]);
				return -1;
			}
			config->server_port = (unsigned short)port_value;
		} else if (strcmp(argv[i], "-r") == 0) {
			if (i + 1 >= argc) {
				fprintf(stderr, "L'opzione -r richiede una richiesta nel formato \"type city\".\n");
				print_usage(argv[0]);
				return -1;
			}
			if (parse_request_argument(argv[++i], &config->request) != 0) {
				fprintf(stderr, "Richiesta non valida. Usa il formato \"type city\" con type tra t/h/w/p.\n");
				print_usage(argv[0]);
				return -1;
			}
			request_ready = 1;
		} else {
			fprintf(stderr, "Opzione sconosciuta: %s\n", argv[i]);
			print_usage(argv[0]);
			return -1;
		}
	}

	if (!request_ready) {
		fprintf(stderr, "L'opzione -r \"type city\" è obbligatoria.\n");
		print_usage(argv[0]);
		return -1;
	}

	return 0;
}

int recv_line(int s, char* buf, int maxlen){
	int tot=0;
	while(tot<maxlen-1){
		char c;
		int n=recv(s, &c, 1, 0);
		if(n==0) { if(tot==0) return 0; break; }
		if(n<0) return -1;
		buf[tot++]=c;
		if(c=='\n') break;
	}
	buf[tot]='\0';
	return tot;
}

int send_all(int s, const char* buf, int len){
	int tot=0;
	while(tot<len){
		int n=send(s, buf+tot, len-tot, 0);
		if(n<=0){
			return -1;
		}
		tot+=n;
	}
	return 0;
}

int receive_response(int s, weather_response_t *response){
	if(response == NULL){
		return -1;
	}

	unsigned char *ptr = (unsigned char*)response;
	size_t remaining = sizeof(*response);
	size_t offset = 0;

	memset(response, 0, sizeof(*response));

	while(remaining > 0){
		int n = recv(s, (char*)ptr + offset, remaining, 0);
		if(n <= 0){
			return -1;
		}
		offset += (size_t)n;
		remaining -= (size_t)n;
	}

	response->status = ntohl(response->status);
	return 0;
}

