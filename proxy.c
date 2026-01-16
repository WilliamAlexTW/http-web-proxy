// This file was created on 09/05/2025 by William Alexander Tang Wai.
// Some code from COMP30023 Practical 8 was used and modified.

// memmem was referenced from this link:
// https://stackoverflow.com/questions/2188914/c-searching-for-a-string-in-a-file

#define _POSIX_C_SOURCE 200112L
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <netdb.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <ctype.h>
#include "core.h"

// Create the socket of the proxy that will listen to all connections the clients are
// trying to make to it
int create_listening_socket(char *service) {
	int re, s, sockfd;
	struct addrinfo hints, *res;

	// Create address we're going to listen on (with given port number)
	memset(&hints, 0, sizeof hints);
	hints.ai_family = AF_INET6;     // IPv4 and IPv6
	hints.ai_socktype = SOCK_STREAM; // Connection-mode byte streams
	hints.ai_flags = AI_PASSIVE;     // for bind, listen, accept
	// node (NULL means any interface), service (port), hints, res
	s = getaddrinfo(NULL, service, &hints, &res);
	if (s != 0) {
		fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(s));
		return -1;
	}

	// Create socket
	sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
	if (sockfd < 0) {
		perror("socket");
		return -1;
	}

    // Allow IPv4 on IPv6 socket    
    // int no = 0;
    // if (setsockopt(sockfd, IPPROTO_IPV6, IPV6_V6ONLY, &no, sizeof(int)) < 0) {
	// 	perror("setsockopt");
	// 	return -1;
	// }

	// Reuse port if possible
	re = 1;
	if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &re, sizeof(int)) < 0) {
		perror("setsockopt");
		return -1;
	}
    
	// Bind address to the socket
	if (bind(sockfd, res->ai_addr, res->ai_addrlen) < 0) {
		perror("bind");
		return -1;
	}
	freeaddrinfo(res);

	return sockfd;
}

/**
 * @brief Accept a connection made by a client.
 *
 * This function blocks until a connection is ready to be accepted.
 * It then returns the new sockt file descriptor for communication.
 *
 * @param sockfd the listening socket.
 * @return the new socket fd for communication.
 */
int accept_connection(int sockfd) {
    struct sockaddr_in client_addr;
	socklen_t client_addr_size = sizeof client_addr;
    return accept(sockfd, (struct sockaddr*)&client_addr, &client_addr_size);
}

// Handle an error by printing the appropriate error message, and closing the client and server sockets
void handle_error(int *client_sockfd, int *server_sockfd, char *perror_msg, char *fprintf_msg) {
    if (perror_msg) perror(perror_msg);
    if (fprintf_msg) fprintf(stderr, "%s\n", fprintf_msg);
    if (*client_sockfd >= 0) {
        close(*client_sockfd);
        *client_sockfd = -1;
    }
    if (*server_sockfd >= 0) {
        close(*server_sockfd);
        *server_sockfd = -1;
    }
}

// Read the request from the client until the end of the header is found
int read_request(int sockfd, char *buffer) {
    int n = 0, total_read = 0;
    char temp_buffer[REQUEST_BUFFER_SIZE];
    while ((n = read(sockfd, temp_buffer, REQUEST_BUFFER_SIZE)) > 0) {
        total_read += n;
        memcpy(buffer + (total_read - n), temp_buffer, n);

        if (find_header_length(buffer) > 0) {
            // The complete request has been read
            break;
        }
    }

    if (n < 0) {
        // There was an error while reading
        return -1;
    } else {
        buffer[total_read] = '\0';
    }

    return total_read;
}

// Extract the last line of the header and store it in last_line
int extract_last_line(char *buffer, char *last_line) {
    // Find the second last \r of the header (So the first \r in \r\n\r\n)
    int end_of_header = find_header_length(buffer) - 4;
    if (end_of_header < 0) {
        return -1;
    }

    char header_copy[REQUEST_BUFFER_SIZE];
    strcpy(header_copy, buffer);
    // Set the first \r to \0
    header_copy[end_of_header] = '\0';

    // Find the last new line in the copy
    char *header_last_line = strrchr(header_copy, '\n');
    if (header_last_line == NULL) {
        return -1;
    }
    // The start of the last_line is one character after the last newline
    header_last_line++;
    
    strcpy(last_line, header_last_line);
    return 0;
}

// Extract the target_str from the buffer into the target
int extract_target(char *buffer, char *target, char *target_str) {
    // All header names are case-insensitive.
    // They are followed immediately by a single colon and a single space.
    char *target_line = NULL;
    for (int i=0; i<strlen(buffer); i++) {
        if (strncasecmp(&buffer[i], target_str, strlen(target_str)) == 0) {
            target_line = &buffer[i];
        }
    }

    if (target_line != NULL) {
        // Move pointer to the character after the target_str
        target_line += strlen(target_str);

        // Skip any spaces or tabs
        while (*target_line == ' ' || *target_line == '\t') target_line++;

        // Copy the target
        sscanf(target_line, "%s", target);
        return 0;
    } else {
        return -1;
    }
}

// Try to connect to the server and return the socket to it
int connect_to_server(char *host) {
    int sockfd, s;
	struct addrinfo hints, *servinfo, *rp;

	// Create address
	memset(&hints, 0, sizeof hints);
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;

    // Remove the square brackets
    char host_without_brackets[REQUEST_BUFFER_SIZE];
    strcpy(host_without_brackets, host);
    int host_length = strlen(host);
    if (host_length >= 2 && host[0] == '[' && host[host_length - 1] == ']') {
        strncpy(host_without_brackets, host + 1, host_length - 2);
        host_without_brackets[host_length - 2] = '\0';
    }

	// Get addrinfo of server. From man page:
	// The getaddrinfo() function combines the functionality provided by the
	// gethostbyname(3) and getservbyname(3) functions into a single interface
	s = getaddrinfo(host_without_brackets, PORT_80, &hints, &servinfo);
	if (s != 0) {
		fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(s));
		return -1;
	}

	// Connect to first valid result
	// Why are there multiple results? see man page (search 'several reasons')
	// How to search? enter /, then text to search for, press n/N to navigate
	for (rp = servinfo; rp != NULL; rp = rp->ai_next) {
		sockfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
		if (sockfd == -1) continue;
        
        // If server does not send an ack within the timeout, then check the next socket
        struct timeval timeout;
        timeout.tv_sec = 3;
        timeout.tv_usec = 0;
        setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

		if (connect(sockfd, rp->ai_addr, rp->ai_addrlen) != -1) {
            // success
			break;
        }

        close(sockfd);
	}

	if (rp == NULL) {
		fprintf(stderr, "failed to connect to server\n");
		return -1;
	}
	freeaddrinfo(servinfo);

    return sockfd;
}

// Find the end of the header denoted by \r\n\r\n
// Return the end position of the header if found, else return -1
int find_header_length(char *buffer) {
    char *body_start = strstr(buffer, "\r\n\r\n");
    if (body_start == NULL) {
        return -1;
    }
    return body_start - buffer + 4;
}

// Extract the content length from the header of the response
// If found, return the content length, else return -1
int extract_content_length(char *buffer) {
    int content_length = -1;
    char *content_length_line = NULL;
    char *content_length_header = "content-length:";

    for (int i=0; i<strlen(buffer); i++) {
        if (strncasecmp(&buffer[i], content_length_header, strlen(content_length_header)) == 0) {
            content_length_line = &buffer[i];
        }
    }
    if (content_length_line != NULL) {
        // Move pointer to the character after the content-length
        content_length_line += strlen(content_length_header);

        // Skip any spaces or tabs
        while (*content_length_line == ' ' || *content_length_line == '\t') content_length_line++;

        // Copy the content length
        sscanf(content_length_line, "%d", &content_length);
    }

    return content_length;
}

// Extrace cache control header
// Return 1 if there are word match the forbidden, else return 0 to allow caching
int extract_cache_control(char *response, int response_size) {
    char *cache_control_header = "cache-control:";
    char *forbidden[] = {
        "no-store", "no-cache", "private", "max-age=0",
        "must-revalidate", "proxy-revalidate"
    };

    char *line = NULL;
    // Find header end
    char *headers_end = memmem(response, response_size, "\r\n\r\n", strlen("\r\n\r\n"));
    if (!headers_end) {
        // No headers end found, allow caching
        return 0;
    }

    int headers_length = headers_end - response;
    int header_len = strlen(cache_control_header);

    if (headers_length < header_len) return 0;
    // Compare where the cache control header appears
    for (int i = 0; i <= headers_length - header_len; i++) {
        if (strncasecmp(&response[i], cache_control_header, header_len) == 0) {
            line = &response[i];
            break;  // first occurrence
        }
    }
    // Move pointer to the character after cache control header
    if (line != NULL) {
        line += header_len;
        // Skip space and tabs
        while (*line == ' ' || *line == '\t') line++;
        // Find the end
        char *end = strstr(line, "\r\n");
        if (!end) {
            end = strchr(line, '\n');
        }
        if (!end) {
            end = line + strlen(line);
        }

        char saved_char = *end;
        *end = '\0';
        // tokenise extracted line
        char *token = strtok(line, ",");
        while (token != NULL) {
            while (*token == ' ' || *token == '\t') token++;

            for (char *p = token; *p; ++p) *p = tolower(*p);
            // Compare if the line have the sub string of not allowed caching
            for (int i = 0; i < sizeof(forbidden) / sizeof(forbidden[0]); i++) {
                if (strstr(token, forbidden[i]) != NULL) {
                    // Restore before returning
                    *end = saved_char;
                    return 1;
                }
            }

            token = strtok(NULL, ",");
        }

        *end = saved_char;
    }

    return 0;
}

// Extract the max_age from the max_age field from the cache-control header
// Return the max age if found, else return -1
int extract_max_age(char *response, int response_size) {
    char *cache_control_line = NULL;
    char *cache_control_str = "Cache-Control:";
    if (response_size < strlen(cache_control_str)) return -1;
    for (int i=0; i<=(response_size - strlen(cache_control_str)); i++) {
        if (strncasecmp(&response[i], cache_control_str, strlen(cache_control_str)) == 0) {
            cache_control_line = &response[i];
        }
    }
    if (!cache_control_line) return -1;

    int remaining_size = response_size - (cache_control_line - response);
    char *max_age_line = NULL;
    char *max_age_str = "max-age=";
    if (remaining_size < strlen(max_age_str)) return -1;
    for (int i=0; i<(remaining_size - strlen(max_age_str)); i++) {
        if (strncasecmp(&cache_control_line[i], max_age_str, strlen(max_age_str)) == 0) {
            max_age_line = &cache_control_line[i];
        }
    }
    if (!max_age_line) return -1;
    
    int max_age = -1;
    // Move pointer to the character after max-age=
    max_age_line += strlen(max_age_str);
    // Copy the max_age
    sscanf(max_age_line, "%d", &max_age);
    return max_age;
}