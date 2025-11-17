
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <fcntl.h>

#define PORT 9002
#define MAX_CLIENTS 32
#define BUFFER_SIZE 4096
#define NAME_LEN 32

typedef struct {
    int socket;
    char name[NAME_LEN];
} client_t;

static client_t *clients[MAX_CLIENTS];
static int client_count = 0;
static pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;

static int log_fd;
static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;


void* handle_client(void* arg);
void broadcast_message(const char* message, int sender_socket);
void add_client(client_t *client);
void remove_client(int socket);
void log_message(const char* message);
void signal_handler(int sig);
void daemonize();
void send_private_message(const char* message, int sender_socket, const char* target_name);
void send_online_list(int client_socket);

int main() {
    int server_socket, client_socket;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    pthread_t tid;

    log_fd = open("chat.log", O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (log_fd < 0) {
        perror("open log file"); exit(EXIT_FAILURE);
    }
    log_message("[Server] Starting up...\n");

    signal(SIGTERM, signal_handler);
    signal(SIGINT, SIG_IGN); 
    signal(SIGPIPE, SIG_IGN); 
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind"); exit(EXIT_FAILURE);
    }
    if (listen(server_socket, 5) < 0) {
        perror("listen"); exit(EXIT_FAILURE);
    }

    daemonize();

    while (1) {
        client_socket = accept(server_socket, (struct sockaddr*)&client_addr, &client_len);
        if (client_socket < 0) {
            perror("accept"); continue;
        }
        
        char username[NAME_LEN];
        ssize_t n = read(client_socket, username, NAME_LEN - 1);
        if (n <= 0) {
            close(client_socket);
            continue;
        }
        username[n] = '\0';
        username[strcspn(username, "\r\n")] = 0; 

        client_t *new_client = (client_t *)malloc(sizeof(client_t));
        new_client->socket = client_socket;
        strncpy(new_client->name, username, NAME_LEN);
        
        add_client(new_client); 

        if (pthread_create(&tid, NULL, handle_client, new_client) != 0) {
            perror("pthread_create");
            remove_client(new_client->socket); 
            close(client_socket);
        }
        
        pthread_detach(tid);
    }
    return 0; 
}

void* handle_client(void* arg) {
    client_t *client = (client_t *)arg;
    int client_socket = client->socket;
    char* username = client->name;

    char buffer[BUFFER_SIZE];
    char message[BUFFER_SIZE];
    ssize_t n;

    snprintf(message, BUFFER_SIZE, "[Server] %s has joined the chat.\n", username);
    broadcast_message(message, -1);
    log_message(message);

    while ((n = read(client_socket, buffer, BUFFER_SIZE - 1)) > 0) {
        buffer[n] = '\0';
        buffer[strcspn(buffer, "\r\n")] = 0;
        
  
        if (strcmp(buffer, "/online") == 0) {
            log_message(message);
            send_online_list(client_socket);
        }
        else if (strncmp(buffer, "/whisper ", 9) == 0) {
            char target_name[NAME_LEN];
            char whisper_msg[BUFFER_SIZE];
            
            if (sscanf(buffer, "/whisper %31s %[^\n]", target_name, whisper_msg) >= 2) {
                snprintf(message, BUFFER_SIZE, "[Whisper from %s] %s\n", username, whisper_msg);
                send_private_message(message, client_socket, target_name);
            } else {
                const char* usage = "[Server] Usage: /whisper <name> <message>\n";
                write(client_socket, usage, strlen(usage));
            }
        } else {
            snprintf(message, BUFFER_SIZE, "[%s] %s\n", username, buffer);
            log_message(message);
            broadcast_message(message, client_socket);
        }
    }

    remove_client(client_socket);
    snprintf(message, BUFFER_SIZE, "[Server] %s has left the chat.\n", username);
    log_message(message);
    broadcast_message(message, -1);
    close(client_socket);
    free(client);
    return NULL;
}


void send_online_list(int client_socket) {
    char list_buffer[BUFFER_SIZE] = "[Server] Online users:\n"; // Start of the message

    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < client_count; i++) {
       
        strncat(list_buffer, " - ", BUFFER_SIZE - strlen(list_buffer) - 1);
        strncat(list_buffer, clients[i]->name, BUFFER_SIZE - strlen(list_buffer) - 1);
        strncat(list_buffer, "\n", BUFFER_SIZE - strlen(list_buffer) - 1);
    }
    pthread_mutex_unlock(&clients_mutex);

    
    if (write(client_socket, list_buffer, strlen(list_buffer)) < 0) {
        perror("write (online list)");
    }
}


void send_private_message(const char* message, int sender_socket, const char* target_name) {
    int found = 0;
    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < client_count; i++) {
        if (strcmp(clients[i]->name, target_name) == 0) {
            if (write(clients[i]->socket, message, strlen(message)) < 0) {
                perror("write (private)");
            }
            found = 1;
            break;
        }
    }
    pthread_mutex_unlock(&clients_mutex);

    if (!found) {
        const char* not_found = "[Server] User not found.\n";
        write(sender_socket, not_found, strlen(not_found));
    }
}

void broadcast_message(const char* message, int sender_socket) {
    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < client_count; i++) {
        if (clients[i]->socket != sender_socket) {
            if (write(clients[i]->socket, message, strlen(message)) < 0) {
                perror("write (broadcast)");
            }
        }
    }
    pthread_mutex_unlock(&clients_mutex);
}

void add_client(client_t *client) {
    pthread_mutex_lock(&clients_mutex);
    if (client_count < MAX_CLIENTS) {
        clients[client_count++] = client;
    } else {
        write(client->socket, "Server full.\n", 13);
        close(client->socket);
        free(client);
    }
    pthread_mutex_unlock(&clients_mutex);
}

void remove_client(int socket) {
    pthread_mutex_lock(&clients_mutex);
    for (int i = 0; i < client_count; i++) {
        if (clients[i]->socket == socket) {
            free(clients[i]);
            clients[i] = clients[client_count - 1];
            client_count--;
            break;
        }
    }
    pthread_mutex_unlock(&clients_mutex);
}

void log_message(const char* message) {
    pthread_mutex_lock(&log_mutex);
    if (write(log_fd, message, strlen(message)) < 0) {
        perror("write to log");
    }
    pthread_mutex_unlock(&log_mutex);
}

void signal_handler(int sig) {
    if (sig == SIGTERM) { 
        const char* shutdown_msg = "[Server] Shutting down...\n";
        log_message(shutdown_msg);
        broadcast_message(shutdown_msg, -1);
        close(log_fd);
        exit(EXIT_SUCCESS);
    }
}

void daemonize() {
    pid_t pid = fork();
    if (pid < 0) { exit(EXIT_FAILURE); } 
    if (pid > 0) { 
        printf("[Server] Daemonized. PID: %d.\n", pid);
        exit(EXIT_SUCCESS); 
    }
    if (setsid() < 0) { exit(EXIT_FAILURE); } 
    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);
}