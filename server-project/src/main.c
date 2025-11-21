/*
 * main.c
 *
 * TCP Server - Template for Computer Networks assignment
 *
 * This file contains the boilerplate code for a TCP server
 * portable across Windows, Linux and macOS.
 */

#if defined WIN32
#include <winsock.h>
#else
#include <string.h>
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
#include <stdbool.h>
#include <ctype.h>
#include <time.h>
#include <string.h>
#include "protocol.h"

#define NO_ERROR 0

void clearwinsock() {
#if defined WIN32
	WSACleanup();
#endif
}

int main(int argc, char *argv[]) {

	unsigned short listen_port = SERVER_PORT;
	if (parse_arguments(argc, argv, &listen_port) != 0) {
		return 1;
	}

	srand((unsigned int)time(NULL));

#if defined WIN32
	// Initialize Winsock
	WSADATA wsa_data;
	int result = WSAStartup(MAKEWORD(2,2), &wsa_data);
	if (result != NO_ERROR) {
		printf("Error at WSAStartup()\n");
		return 0;
	}
#endif


	int srv=socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
	if(srv<0){
		errorhandler("Errore nella creazione della socket di ascolto", -1);
	}

	//Nel casodi interruzione recente, riutilizza la stessa socket chiusa poco prima
	//di dewfault il so la mette in attesa per un po di minuti prima di eliminarla
	int opt=1;
	(void)setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

	struct sockaddr_in sad;
	memset(&sad, 0, sizeof(sad));
	sad.sin_family=AF_INET;
	sad.sin_addr.s_addr=htonl(INADDR_ANY);
	sad.sin_port=htons(listen_port);

	if(bind(srv, (struct sockaddr*)&sad, sizeof(sad))<0){
		errorhandler("Errore nel processo di binding.\n", srv);
	}

	if(listen(srv, QUEUE_SIZE)<0){
		errorhandler("Errore nell'impostazione del socket su listen.\n", srv);
	}

	printf("Server in ascolto sulla porta %d\n", listen_port);


	for(;;){
		struct sockaddr_in cad;
		socklen_t cad_len=sizeof(cad);

		int cli=accept(srv, (struct sockaddr*)&cad, &cad_len);
		if(cli<0){
			perror("Errore nel processo di accettazione del client.\n");
			close(cli);
			break;
		}

		const char *client_ip = inet_ntoa(cad.sin_addr);
		printf("Gestisco cliente %s\n", client_ip ? client_ip : "sconosciuto");

		if (handle_client(cli, client_ip ? client_ip : "sconosciuto") != 0) {
			fprintf(stderr, "Errore nella gestione del client %s\n", client_ip ? client_ip : "sconosciuto");
		}

		closesocket(cli);
	}


	printf("Server terminated.\n");

	closesocket(srv);
	clearwinsock();
	return 0;
} // main end

static int send_all(int s, const char* buf, int len){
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

static int recv_all(int s, void* buf, int len){
	int tot = 0;
	char *ptr = (char*)buf;
	while(tot < len){
		int n = recv(s, ptr + tot, len - tot, 0);
		if(n<=0){
			return -1;
		}
		tot += n;
	}
	return 0;
}

void errorhandler(const char *errorMessage, int socket) {
	perror(errorMessage);
	if (socket >= 0) {
		closesocket(socket);
	}
	clearwinsock();
	exit(1);
}

void print_usage(const char *program_name) {
	fprintf(stderr, "Uso: %s [-p port]\n", program_name);
	fprintf(stderr, "  -p port : Imposta la porta di ascolto (default %d)\n", SERVER_PORT);
}

int parse_arguments(int argc, char *argv[], unsigned short *port) {
	if (port == NULL) {
		return -1;
	}

	*port = SERVER_PORT;

	for (int i = 1; i < argc; ++i) {
		if (strcmp(argv[i], "-p") == 0) {
			if (i + 1 >= argc) {
				fprintf(stderr, "L'opzione -p richiede un valore.\n");
				print_usage(argv[0]);
				return -1;
			}
			char *endptr = NULL;
			const char *port_arg = argv[++i];
			long value = strtol(port_arg, &endptr, 10);
			if (endptr == port_arg || *endptr != '\0' || value <= 0 || value > 65535) {
				fprintf(stderr, "Porta non valida: %s\n", port_arg);
				print_usage(argv[0]);
				return -1;
			}
			*port = (unsigned short)value;
		} else {
			fprintf(stderr, "Opzione sconosciuta: %s\n", argv[i]);
			print_usage(argv[0]);
			return -1;
		}
	}

	return 0;
}

float get_temperature(void) {
	const float min = -10.0f;
	const float max = 40.0f;
	return min + ((float)rand() / (float)RAND_MAX) * (max - min);
}

float get_humidity(void) {
	const float min = 20.0f;
	const float max = 100.0f;
	return min + ((float)rand() / (float)RAND_MAX) * (max - min);
}

float get_wind(void) {
	const float min = 0.0f;
	const float max = 100.0f;
	return min + ((float)rand() / (float)RAND_MAX) * (max - min);
}

float get_pressure(void) {
	const float min = 950.0f;
	const float max = 1050.0f;
	return min + ((float)rand() / (float)RAND_MAX) * (max - min);
}

static bool is_valid_request_type(char type) {
	return type == 't' || type == 'h' || type == 'w' || type == 'p';
}

static void normalize_city(const char *input, char *output, size_t len) {
	if (len == 0) return;
	size_t i = 0;
	for (; i < len - 1 && input[i] != '\0'; ++i) {
		output[i] = (char)tolower((unsigned char)input[i]);
	}
	output[i] = '\0';
}

static bool is_supported_city(const char *city) {
	static const char *cities[] = {
		"bari", "roma", "milano", "napoli", "torino",
		"palermo", "genova", "bologna", "firenze", "venezia"
	};
	char normalized[CITY_NAME_LEN];
	normalize_city(city, normalized, sizeof(normalized));
	for (size_t i = 0; i < sizeof(cities)/sizeof(cities[0]); ++i) {
		if (strcmp(normalized, cities[i]) == 0) {
			return true;
		}
	}
	return false;
}

static float generate_value_for_type(char type) {
	switch(type) {
		case 't': return get_temperature();
		case 'h': return get_humidity();
		case 'w': return get_wind();
		case 'p': return get_pressure();
		default: return 0.0f;
	}
}

static int handle_client(int client_socket, const char *client_ip) {
	const char* greet="Connessione avvenuta con successo.\n";
	if(send_all(client_socket, greet, (int)strlen(greet))!=0){
		perror("Errore nell'invio del greeting.\n");
		return -1;
	}

	weather_request_t request;
	if (recv_all(client_socket, &request, sizeof(request)) != 0) {
		perror("Errore nella ricezione della richiesta.\n");
		return -1;
	}
	request.city[CITY_NAME_LEN - 1] = '\0';

	printf("Richiesta '%c %s' dal client ip %s\n", request.type, request.city, client_ip);

	unsigned int status = STATUS_SUCCESS;
	weather_response_t response;
	memset(&response, 0, sizeof(response));

	if (!is_valid_request_type(request.type)) {
		status = STATUS_INVALID_REQUEST;
	} else if (!is_supported_city(request.city)) {
		status = STATUS_CITY_NOT_FOUND;
	} else {
		response.type = request.type;
		response.value = generate_value_for_type(request.type);
	}

	response.status = htonl(status);
	if (status != STATUS_SUCCESS) {
		response.type = '\0';
		response.value = 0.0f;
	}

	if (send_all(client_socket, (const char*)&response, sizeof(response)) != 0) {
		perror("Errore nell'invio della risposta.\n");
		return -1;
	}

	return 0;
}
