
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <ctype.h> 

#define PORT 9002
#define SERVER_IP "136.115.202.240" 
#define BUFFER_SIZE 4096

void* receive_thread(void* arg);
void show_notification(const char* message);

int main(int argc, char* argv[]) {
    int client_socket;
    struct sockaddr_in server_addr;
    pthread_t tid;
    char buffer[BUFFER_SIZE];

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <username>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    const char* username = argv[1];

    client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket < 0) {
        perror("socket"); exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = inet_addr(SERVER_IP);

    if (connect(client_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect"); exit(EXIT_FAILURE);
    }

    if (write(client_socket, username, strlen(username)) < 0) {
        perror("write username"); exit(EXIT_FAILURE);
    }

    printf("Connected to chat as '%s'.\n", username);

    int* p_client_socket = malloc(sizeof(int));
    *p_client_socket = client_socket;
    
    if (pthread_create(&tid, NULL, receive_thread, p_client_socket) != 0) {
        perror("pthread_create"); exit(EXIT_FAILURE);
    }

    while (fgets(buffer, BUFFER_SIZE, stdin) != NULL) {
        if (write(client_socket, buffer, strlen(buffer)) < 0) {
            perror("write to server");
            break;
        }
    }

    close(client_socket);
    return 0;
}


void show_notification(const char* message) {
    char sanitized_msg[BUFFER_SIZE];
    char command[BUFFER_SIZE + 256]; 
    int j = 0;

   
    for (int i = 0; message[i] != '\0' && j < BUFFER_SIZE - 2; i++) {
        if (message[i] == '"') { 
            sanitized_msg[j++] = '\\';
            sanitized_msg[j++] = '"';
        } else if (isprint(message[i])) { 
            sanitized_msg[j++] = message[i];
        }
    }
    sanitized_msg[j] = '\0';
    
   
    snprintf(command, sizeof(command), 
             "osascript -e 'display notification \"%s\" with title \"New Chat Message\" sound name \"Submarine\"'", 
             sanitized_msg);
    
    
    system(command);
}



void* receive_thread(void* arg) {
    int client_socket = *(int*)arg;
    free(arg);
    char buffer[BUFFER_SIZE];
    ssize_t n;

    while ((n = read(client_socket, buffer, BUFFER_SIZE - 1)) > 0) {
        buffer[n] = '\0';
        
        
        printf("%s", buffer);
        fflush(stdout);
        
        show_notification(buffer);
    }

    if (n == 0) {
        printf("[Client] Server disconnected. Press Enter to exit.\n");
        fflush(stdout);
    } else {
        perror("read from server");
    }
    
    close(client_socket); 
    return NULL;
}