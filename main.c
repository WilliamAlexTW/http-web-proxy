// This file was created on 09/05/2025 by William Alexander Tang Wai.
// Some code from Project 1 was reused and modified.
// Some code from COMP30023 Practical 8 was used and modified.

#define _POSIX_C_SOURCE 200112L
#include <arpa/inet.h>
#include <netdb.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <time.h>

#include "core.h"

// This method creates a socket on a port_number passed to it.
// It then waits for a connection from a client, and will return the response the client is seeking.
// It does this by either returning a cached response, or connecting to the server the client wanted to connect to
// and sending the client's request to it.
// It then streams the response from the server to the client.
int main(int argc, char **argv) {
    // Flush stdout after each write such as by using fflush(3), or ensure that stdout is line buffered.
    // Set stdout to line buffered
    setvbuf(stdout, NULL, _IOLBF, 0);

    // Parse the arguments from the command line and open a file.
    int stages_2to5 = 0;
    char *port_number = parse_arguments(argc, argv, &stages_2to5);
    // char ip[INET_ADDRSTRLEN];

	// Create the listening TCP socket, listening to all interfaces (including IPv6)
	int sockfd = create_listening_socket(port_number);
    if (sockfd < 0) exit(EXIT_FAILURE);

    // Queue up to backlog=10 incoming requests
	if (listen(sockfd, BACKLOG) < 0) {
		perror("listen");
		exit(EXIT_FAILURE);
	}

    int client_sockfd = -1;
    int server_sockfd = -1;

    // Stages 2-5
    // Create the cache
    list_t *cache = make_empty_list();

    // Continue until the user manually kills the program using CTRL-C (SIGINT)
    while (1) {
        // Accept a connection from a client
        client_sockfd = accept_connection(sockfd);
        if (client_sockfd < 0) {
            handle_error(&client_sockfd, &server_sockfd, "accept", NULL);
            continue;
        }
        printf("Accepted\n");

        // Read request from client
        char request_buffer[REQUEST_BUFFER_SIZE+1];
        int request_size;
        if ((request_size = read_request(client_sockfd, request_buffer)) < 0) {
            handle_error(&client_sockfd, &server_sockfd, "read", NULL);
            continue;
        }

        // Log the last line of the header in the format: Request tail lastline.
        char last_line[REQUEST_BUFFER_SIZE];
        if (extract_last_line(request_buffer, last_line) < 0) {
            handle_error(&client_sockfd, &server_sockfd, "read", NULL);
            continue;
        }
        printf("Request tail %s\n", last_line);

        // Extract the host from the Host header
        char host[REQUEST_BUFFER_SIZE];
        if (extract_target(request_buffer, host, "Host:") == -1) {
            handle_error(&client_sockfd, &server_sockfd, NULL, "No Host header found.\n");
            continue;
        }

        // Extract request-URI from header
        // request-URI is the second value specified on the first line of the request (request-line),
        // separated by a single space from the GET and by a single space from the HTTP/1.1.
        char request_URI[REQUEST_BUFFER_SIZE];
        if (extract_target(request_buffer, request_URI, "GET") == -1) {
            handle_error(&client_sockfd, &server_sockfd, NULL, "Request-URI could not be extracted!\n");
            continue;
        }

        int is_cached = 0;
        int is_staled = 0;
        node_t *found_node = NULL;
        node_t *stale_node = NULL;
        if (stages_2to5 == 1) {
            // If the request is less than CACHE_REQUEST_SIZE
            if (request_size <= CACHE_REQUEST_SIZE) {
                // Check if the request is in the cache
                found_node = find_node(cache, request_buffer, request_size);
                if (found_node != NULL) {
                    int max_age = extract_max_age(found_node->response, found_node->response_size);
                    time_t now = time(NULL);
                    // Check if the cache entry is stale
                    if (max_age >= 0 && difftime(now, found_node->cached_time) > max_age) {
                        // Evict stale entry
                        printf("Stale entry for %s %s\n", host, request_URI);

                        // Mark as stale and treat as cache miss
                        is_staled = 1;
                        stale_node = found_node;
                        found_node = NULL;
                    } else {
                        is_cached = 1;
                    }
                }
                else {
                    // If the request is not in the cache, check if there is space in the cache.
                    if (is_full_list(cache) == 1) {
                        // If there is no space, find the LRU cached element.
                        node_t *evicted_node = get_foot(cache);

                        // Extract the host from the Host header
                        char evicted_host[REQUEST_BUFFER_SIZE];
                        if (extract_target(evicted_node->request, evicted_host, "Host:") == -1) {
                            handle_error(&client_sockfd, &server_sockfd, NULL, "No Host header found.\n");
                            continue;
                        }

                        char evicted_request_URI[REQUEST_BUFFER_SIZE];
                        if (extract_target(evicted_node->request, evicted_request_URI, "GET") == -1) {
                            handle_error(&client_sockfd, &server_sockfd, NULL, "Request-URI could not be extracted!\n");
                            continue;
                        }

                        // Then evict the LRU element.
                        cache = delete_node(cache, evicted_node);
                        evicted_node = NULL;

                        // Log serving request from cache
                        printf("Evicting %s %s from cache\n", evicted_host, evicted_request_URI);
                    }
                }
            }            
        }

        if (is_cached == 1) {
            // Log serving request from cache
            printf("Serving %s %s from cache\n", host, request_URI);

            // Then reply with the response that you sent the last time.
            if (write(client_sockfd, found_node->response, found_node->response_size) < 0) {
                handle_error(&client_sockfd, &server_sockfd, "write", NULL);
                continue;
            }

            // Remove this node and insert it back at head
            cache = move_node_to_head(cache, found_node);
            found_node = NULL;

            // Close sockets and continue
            if (client_sockfd >= 0) close(client_sockfd);
            continue;
        }

        // Log GETting host request-URI
        printf("GETting %s %s\n", host, request_URI);

        // Create a TCP connection to that host on port 80, checking both IPv4 and IPv6
        server_sockfd = connect_to_server(host);
        if (server_sockfd < 0) {
            handle_error(&client_sockfd, &server_sockfd, NULL, NULL);
            continue;
        }

        // Forward the unchanged request to that host
        if (write(server_sockfd, request_buffer, request_size) < 0) {
            handle_error(&client_sockfd, &server_sockfd, "socket", NULL);
            continue;
        }

        // For stages 2 to 5
        char cached_response[CACHE_RESPONSE_SIZE];
        int can_be_cached = -1;
        // Read response from server
        int header_length = -1;
        char response_buffer[RESPONSE_BUFFER_SIZE];
        int content_length = -1;
        int n = 0, total_bytes_read = 0;
        while ((n = read(server_sockfd, response_buffer, RESPONSE_BUFFER_SIZE - 1)) > 0) {
            response_buffer[n] = '\0';
            total_bytes_read += n;
            // Send (Stream) the response back to the client
            // There is no limit on the max size of the response, so do not need
            // to read the entire response into memory before sending it
            if (write(client_sockfd, response_buffer, n) < 0) {
                handle_error(&client_sockfd, &server_sockfd, "write", NULL);
                break;
            }

            if (stages_2to5 == 1) {
                if (total_bytes_read <= CACHE_RESPONSE_SIZE) {
                    // Store everything in a temporary variable
                    memcpy(cached_response + (total_bytes_read - n), response_buffer, n);
                    can_be_cached = 1;
                } else {
                    can_be_cached = 0;
                }
            }

            // Read the header length and content length if they have not already been read
            if (header_length < 0) {
                header_length = find_header_length(response_buffer);
                if (header_length < 0) {
                    // The end of the header could not be found, do nothing
                } else {
                    header_length += total_bytes_read - n;
                }
            }

            if (content_length < 0) {
                // Extract the content length from the response
                content_length = extract_content_length(response_buffer);
                if (content_length < 0) continue;
                printf("Response body length %d\n", content_length);
            }

            // If either one of those has not been read, then continue reading
            if ((header_length < 0) || (content_length < 0)) continue;
            
            if (total_bytes_read >= (content_length + header_length)) {
                // Everything has been sent to client
                break;
            }
        }

        if (n < 0) {
            handle_error(&client_sockfd, &server_sockfd, "read", NULL);
            continue;
        }

        if (stages_2to5 == 1) {
            if (request_size <= CACHE_REQUEST_SIZE && can_be_cached == 1) {
                if (extract_cache_control(cached_response, total_bytes_read)) {
                    printf("Not caching %s %s\n", host, request_URI);
                    if (is_staled && stale_node != NULL) {
                        cache = delete_node(cache, stale_node);
                        stale_node = NULL;
                        printf("Evicting %s %s from cache\n", host, request_URI);
                    }
                }
                else {
                    // Store the request buffer and the response buffer in cache
                    cache = insert_at_head(cache, request_buffer, cached_response, request_size, total_bytes_read);
                }
            } else {
                // Evict if does not fit criteria for caching then evict
                if (is_staled && stale_node != NULL) {
                    cache = delete_node(cache, stale_node);
                    stale_node = NULL;
                    printf("Evicting %s %s from cache\n", host, request_URI);
                }
            }
        }

        if (server_sockfd >= 0) {
            close(server_sockfd);
            server_sockfd = -1;
        }
        if (client_sockfd >= 0) {
            close(client_sockfd);
            client_sockfd = -1;
        }
    }

    free_list(cache);
    cache = NULL;

	close(sockfd);
	return 0;
}

/**
 * @brief Parse the arguments from the command line.
 *
 * This function finds the listen port number, and which stages to carry out.
 *
 * @param argc          The number of arguments.
 * @param argv          The arguments.
 * @param stages_2to5   The task number.
 * @return the port number of the listen port.
 */
char *parse_arguments(int argc, char **argv, int *stages_2to5) {
    char *port_number = NULL;

    // Loop through the arguments to find "-p", the port number should be located just after it.
    // If the optional argument "-c" is found, then stages 2-5 should be carried out.
    int i = 1;
    for (i=1; i<argc; i++) {
        if (strcmp(argv[i], PORT_ARG) == 0) {
            port_number = argv[i+1];
        } else if (strcmp(argv[i], CACHE_ARG) == 0) {
            *stages_2to5 = 1;
        }
    }

    return port_number;
}