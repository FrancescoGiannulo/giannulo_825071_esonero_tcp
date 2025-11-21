/*
 * protocol.h
 *
 * Server header file
 * Definitions, constants and function prototypes for the server
 */

#ifndef PROTOCOL_H_
#define PROTOCOL_H_

#include <stdbool.h>
#include <stddef.h>

// Shared application parameters
#define SERVER_PORT 56700    // Server port (default from assignment)
#define BUFFER_SIZE 512      // Buffer size for messages
#define QUEUE_SIZE 5         // Size of pending connections queue
#define CITY_NAME_LEN 64     // Max city name length per protocol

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

// Function prototypes
// Add here the signatures of the functions implemented by students

/*
 * Example function to implement:
 * int handle_client(int client_socket);
 */

void errorhandler(const char *errorMessage, int sock);
void print_usage(const char *program_name);
int parse_arguments(int argc, char *argv[], unsigned short *port);
float get_temperature(void);
float get_humidity(void);
float get_wind(void);
float get_pressure(void);
static int send_all(int s, const char* buf, int len);
static int recv_all(int s, void* buf, int len);
static bool is_valid_request_type(char type);
static bool is_supported_city(const char *city);
static void normalize_city(const char *input, char *output, size_t len);
static float generate_value_for_type(char type);
static int handle_client(int client_socket, const char *client_ip);

#endif /* PROTOCOL_H_ */
