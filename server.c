#include <fcntl.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sendfile.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define BUFFER_SIZE 4096
#define PORT 8080
#define ROOT_DOC "./public"

char *get_method(char *);
char *get_file_path(char *);
char *get_file_ext(char *);
void process_response(int, char *, char *, char *);
void send_response(int, char *, int, char *, char *);
void create_header(char *, int, char *, char *, long);
char *get_contnet_type(char *);

int main() {
    // create a listening socket
    int listening_sock_fd = socket(AF_INET, SOCK_STREAM, 0);  // listening socket file descriptor
    if (listening_sock_fd < 0) {
        perror("Socket failure\n");
        exit(EXIT_FAILURE);
    }

    // defining the address
    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = INADDR_ANY;  // all network interfaces

    int addr_len = sizeof(address);

    // bind the socket to the address
    int bind_status = bind(listening_sock_fd, (struct sockaddr *)&address, addr_len);
    if (bind_status < 0) {
        perror("Bind error\n");
        exit(EXIT_FAILURE);
    }

    // listen
    int listen_status = listen(listening_sock_fd, 5);
    if (listen_status < 0) {
        perror("Listening error\n");
        exit(EXIT_FAILURE);
    }

    printf("Server is listening in port: %d\n", PORT);

    while (1) {
        // create a connection socket
        int conn_sock_fd = accept(listening_sock_fd, (struct sockaddr *)&address, &addr_len);
        if (conn_sock_fd < 0) {
            perror("Accept error\n");
            // close(conn_sock_fd);
            continue;
        }

        // buffer to store the http request
        char request[BUFFER_SIZE] = {'\0'};

        int read_status = recv(conn_sock_fd, request, BUFFER_SIZE - 1, 0);
        if (read_status < 0) {
            perror("Error reading request\n");
            close(conn_sock_fd);
            continue;
        }
        request[BUFFER_SIZE - 1] = '\0';

        // printf("%s\n", request);

        char *method = get_method(request);
        char *file_path = get_file_path(request);
        char *file_ext = get_file_ext(request);

        process_response(conn_sock_fd, method, file_path, file_ext);
    }

    close(listening_sock_fd);
    return 0;
}

char *get_method(char *request) {
    char request_cp[BUFFER_SIZE];
    strcpy(request_cp, request);

    return strtok(request_cp, " ");
}

char *get_file_path(char *request) {
    char request_cp[BUFFER_SIZE];
    strcpy(request_cp, request);

    char *method_tok = strtok(request_cp, " ");
    char *fp_tok = strtok(NULL, " ");
    return fp_tok;
}

char *get_file_ext(char *request) {
    char request_cp[BUFFER_SIZE];
    strcpy(request_cp, request);

    char *method_tok = strtok(request_cp, " ");
    char *fp_tok = strtok(NULL, " ");

    char *dot_pos = strrchr(fp_tok, '.');
    return dot_pos;
}

void process_response(int sockfd, char *method_p, char *fp, char *fe) {
    if (method_p == NULL || fp == NULL) {
        // bad request
        send_response(sockfd, "./err/400.html", 400, "Bad Request", "text/html");
        return;
    }

    char method[16] = {'\0'};
    char file_ext[16] = {'\0'};
    char *file_path = (char *)malloc(strlen(ROOT_DOC) + strlen(fp) + 16);

    // copy the method
    strcpy(method, method_p);

    // copy the file path
    strcpy(file_path, ROOT_DOC);
    strcat(file_path, fp);

    if (fe == NULL) {
        strcpy(file_ext, ".html");
        strcat(file_path, "/index.html");
    } else {
        strcpy(file_ext, fe);
    }

    if (strcmp(method, "GET") != 0) {
        // method not allowed
        send_response(sockfd, "./err/405.html", 405, "Method Not Allowed", "text/html");
        return;
    }

    if (get_contnet_type(file_ext) == NULL) {
        // unsupported media type
        send_response(sockfd, "./err/415.html", 415, "Unsupported Media Type", "text/html");
        return;
    }

    send_response(sockfd, file_path, 200, "OK", get_contnet_type(file_ext));
}

void send_response(int sockfd, char *fp, int code, char *msg, char *ct) {  // ct -> content type
    char header[BUFFER_SIZE];
    int opened_fd;
    struct stat file_stat;

    int final_code = code;
    char final_msg[32];
    strcpy(final_msg, msg);

    opened_fd = open(fp, O_RDONLY);
    if (opened_fd < 0) {
        // file not found
        opened_fd = open("./err/404.html", O_RDONLY);

        final_code = 404;
        strcpy(final_msg, "Not Found");
    }

    fstat(opened_fd, &file_stat);
    create_header(header, final_code, final_msg, ct, file_stat.st_size);

    send(sockfd, header, strlen(header), 0);
    sendfile(sockfd, opened_fd, 0, file_stat.st_size);

    close(opened_fd);
    close(sockfd);
}

void create_header(char *buffer, int code, char *msg, char *content_type, long cl) {
    sprintf(buffer,
            "HTTP/1.1 %d %s\r\n"
            "Contnet-Type: %s\r\n"
            "Content-Length: %ld\r\n"
            "Connection: close\r\n"
            "\r\n",
            code, msg, content_type, cl);
}

char *get_contnet_type(char *ext) {
    if (strcmp(ext, ".html") == 0)
        return "text/html";
    if (strcmp(ext, ".css") == 0)
        return "text/css";
    if (strcmp(ext, ".js") == 0)
        return "application/javascript";
    if (strcmp(ext, ".png") == 0)
        return "image/png";
    if (strcmp(ext, ".jpeg") == 0)
        return "image/jpeg";
    if (strcmp(ext, ".jpg") == 0)
        return "image/jpg";
    if (strcmp(ext, ".mp4") == 0)
        return "video/mp4";
    if (strcmp(ext, ".webm") == 0)
        return "video/webm";
    if (strcmp(ext, ".ogg") == 0)
        return "video/ogg";
    if (strcmp(ext, ".avi") == 0)
        return "video/x-msvideo";
    if (strcmp(ext, ".mpeg") == 0)
        return "video/mpeg";
    return NULL;  // return NULL for unsupported content type
}