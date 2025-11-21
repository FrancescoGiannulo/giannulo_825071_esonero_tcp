/*
 * protocol.h client side
 *
 * Client header file
 * Definitions, constants and function prototypes for the client
 */

#ifndef PROTOCOL_H_
#define PROTOCOL_H_

// Shared application parameters
#define SERVER_PORT 56700    // Server port (default from assignment)
#define BUFFER_SIZE 512      // Buffer size for messages
#define CITY_NAME_LEN 64     // Max city name length per protocol
#define SERVER_ADDR_LEN 64   // Max server address length (IPv4/hostname)

// Response status codes
#define STATUS_SUCCESS 0
#define STATUS_CITY_NOT_FOUND 1
#define STATUS_INVALID_REQUEST 2

// Protocol structures
typedef struct {
	char type;
	char city[CITY_NAME_LEN];
} weather_request_t;

typedef struct {
	unsigned int status;
	char type;
	float value;
} weather_response_t;

typedef struct {
	char server_address[SERVER_ADDR_LEN];
	unsigned short server_port;
	weather_request_t request;
} client_config_t;

// Function prototypes
// Add here the signatures of the functions implemented by students

/*
 * Example function to implement:
 * int connect_to_server(const char* server_address);
 */

void errorhandler(const char *errorMessage, int sock);
void print_usage(const char *program_name);
int parse_request_argument(const char *arg, weather_request_t *request);
int parse_arguments(int argc, char *argv[], client_config_t *config);
int recv_line(int s, char* buf, int maxlen);
int send_all(int s, const char* buf, int len);
int receive_response(int s, weather_response_t *response);

#endif /* PROTOCOL_H_ */


