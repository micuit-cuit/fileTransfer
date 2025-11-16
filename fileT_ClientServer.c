/* Standart librairies */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* System librairies */
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#define PORT 54321
#define VERSION "84"
char* getServerDiscovery(int sockfdUDP);
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ifaddrs.h>
#include <arpa/inet.h>
#include <netinet/in.h>
int sendFile(int sockfd, char* filename, char* server_ip, int sockfdTCP);
void serverTCPListen(int sockfdTCP, char* distenceFileName, long int distenceFileSize);
struct sockaddr_in addrCreate(char* ip, int port) {
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (strcmp(ip, "NULL") == 0) {
        addr.sin_addr.s_addr = INADDR_ANY;
    } else {
        inet_pton(AF_INET, ip, &addr.sin_addr);
    }
    return addr;
}

typedef struct {
    char ip[INET_ADDRSTRLEN];
    char netmask[INET_ADDRSTRLEN];
    char interface_name[256];
} network_info_t;

network_info_t* get_local_ip() {
    struct ifaddrs* ifaddr, * ifa;
    static network_info_t net_info; // static pour renvoyer la structure

    if (getifaddrs(&ifaddr) == -1) {
        perror("getifaddrs");
        return NULL;
    }

    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == NULL) continue;
        if (ifa->ifa_addr->sa_family == AF_INET) { // IPv4
            if (strcmp(ifa->ifa_name, "lo") == 0) continue; // ignore loopback

            struct sockaddr_in* sa = (struct sockaddr_in*)ifa->ifa_addr;
            inet_ntop(AF_INET, &(sa->sin_addr), net_info.ip, INET_ADDRSTRLEN);
            
            // Copier le nom de l'interface
            strncpy(net_info.interface_name, ifa->ifa_name, sizeof(net_info.interface_name) - 1);
            net_info.interface_name[sizeof(net_info.interface_name) - 1] = '\0';
            
            // Récupération du masque de sous-réseau
            if (ifa->ifa_netmask) {
                struct sockaddr_in* mask = (struct sockaddr_in*)ifa->ifa_netmask;
                inet_ntop(AF_INET, &(mask->sin_addr), net_info.netmask, INET_ADDRSTRLEN);
            } else {
                strcpy(net_info.netmask, "N/A");
            }
            
            
            freeifaddrs(ifaddr);
            return &net_info; // renvoie la structure
        }
    }

    freeifaddrs(ifaddr);
    return NULL; // aucune IP trouvée
}
int main(int argc, char* argv[])
{
    char server_ip[INET_ADDRSTRLEN];
    printf("Version %s\n", VERSION);
    network_info_t* net_info = get_local_ip();
    char ip[INET_ADDRSTRLEN];
    if (net_info) {
        printf("Local IP address: %s\n", net_info->ip);
        strncpy(ip, net_info->ip, INET_ADDRSTRLEN);
    } else {
        printf("No local IP address found.\n");
    }
    //determine l'adresse de broadcast
    char broadcast_ip[INET_ADDRSTRLEN];
    if (net_info) {
        struct in_addr ip_addr, netmask_addr, broadcast_addr;
        inet_pton(AF_INET, net_info->ip, &ip_addr);
        inet_pton(AF_INET, net_info->netmask, &netmask_addr);
        broadcast_addr.s_addr = ip_addr.s_addr | ~(netmask_addr.s_addr);
        inet_ntop(AF_INET, &broadcast_addr, broadcast_ip, INET_ADDRSTRLEN);
        printf("Using broadcast address: %s on interface %s\n", broadcast_ip, net_info->interface_name);
    }
    char* file = "";
    if (argc == 2)
    {
        file = argv[1];
    }
    if (file == "-h" || file == "--help")
    {
        printf("Usage: %s [file_to_send]\n", argv[0]);
        printf("If no file is specified, the program will only get the file server IP.\n");
        exit(EXIT_SUCCESS);
    }
    // open a socket on port
    int sockfdUDP = socket(AF_INET, SOCK_DGRAM, 0); // UDP
    if (sockfdUDP < 0)
    {
        perror("ERROR opening socket");
        exit(EXIT_FAILURE);
    }
    struct sockaddr_in serv_addr = addrCreate(broadcast_ip, PORT);
    printf("Broadcasting name: on port %d at broadcast address %s\n", PORT, broadcast_ip);
    
    socklen_t len = sizeof(serv_addr);
    int broadcastEnable = 1;
    if (setsockopt(sockfdUDP, SOL_SOCKET, SO_BROADCAST, &broadcastEnable, sizeof(broadcastEnable)) < 0) {
        perror("ERROR enabling broadcast");
        exit(EXIT_FAILURE);
    }
    struct sockaddr_in local_addr = addrCreate("NULL", PORT);

    if (bind(sockfdUDP, (struct sockaddr*)&local_addr, sizeof(local_addr)) < 0) {
        perror("ERROR on bind");
        exit(EXIT_FAILURE);
    }

    // send name to server
    char data[1024];
    snprintf(data, sizeof(data), "%s/%s/%s", ip, "b", VERSION);
    sendto(sockfdUDP, data, strlen(data), 0,
        (struct sockaddr*)&serv_addr, len);
    printf("Sent name: %s\n", ip);
    // receive response from server
    printf("Waiting for server response...\n");
    char* response = getServerDiscovery(sockfdUDP);
    char* ipReply = strtok(response, "/");
    char* modeReply = strtok(NULL, "/");
    char* versionReply = strtok(NULL, "/");
    if (strcmp(versionReply, VERSION) != 0) printf("WARNING: Version mismatch: server version %s, client version %s\n", versionReply, VERSION);
    printf("Received \"%s\" and my IP is \"%s\", %d\n", response, ip, strcmp(ipReply, ip) == 0);
    if (strcmp(ipReply, ip) == 0) {
        printf("No response from server, resending...\n");
        response = getServerDiscovery(sockfdUDP);
    }
    int lastReseve = 0;
    printf("Server response: %s\n", response);
    //reply to server with my ip
    ipReply = strtok(response, "/");
    modeReply = strtok(NULL, "/");
    versionReply = strtok(NULL, "/");
    char distenceFileName[256] = "";
    long int distenceFileSize = 0;
    if (strcmp(versionReply, VERSION) != 0) printf("WARNING: Version mismatch: server version %s, client version %s\n", versionReply, VERSION);
    printf("Parsed response: IP=%s, Data=%s, %d\n", ipReply, modeReply, strcmp(modeReply, "b"));
    if (strcmp(modeReply, "b") == 0)
    {
        printf("Replying to server with my IP...\n");
        struct sockaddr_in rep_addr = addrCreate(ipReply, PORT);
        char data2[1024];
        snprintf(data2, sizeof(data2), "%s/%s/%s", ip, "r", VERSION);
        sendto(sockfdUDP, data2, strlen(data2), 0,
            (struct sockaddr*)&rep_addr, len);
        printf("Sent my IP: %s\n", ip);
    }else if (strcmp(modeReply, "r") == 0) lastReseve = 1;

    struct sockaddr_in rep_addr = addrCreate(ipReply, PORT);
    char data2[1024];
    //if file is not null send 1 else 0
    printf("%s\n", file);
    if (strcmp(file, "") == 0)
        snprintf(data2, sizeof(data2), "f/null/0");
    else {
        // get file size
        FILE* f = fopen(file, "rb");
        if (f == NULL) {
            perror("ERROR opening file");
            exit(EXIT_FAILURE);
        }
        fseek(f, 0, SEEK_END);
        long fileSize = ftell(f);
        fclose(f);
        // get file name from path
        char* fileName = strrchr(file, '/');
        if (fileName == NULL)
            fileName = file;
        else
            fileName++; // Move past the '/'

        snprintf(data2, sizeof(data2), "f/%s/%ld", fileName, fileSize);
    }
        
    sendto(sockfdUDP, data2, strlen(data2), 0,
        (struct sockaddr*)&rep_addr, len);
    printf("Sent my file info: %s\n", data2);
    
    strncpy(server_ip, ipReply, INET_ADDRSTRLEN);
    for (int i = 0; i < 5; i++) {
        response = getServerDiscovery(sockfdUDP);
        printf("Server response: %s\n", response);
        
        char* firstArg = strtok(response, "/");
        if (strcmp(firstArg, "f") == 0) {
            break;
        }
        
        if (i == 4) {
            printf("Failed to receive 'f' response after 5 attempts. Stopping program.\n");
            exit(EXIT_FAILURE);
        }
        
        printf("Received '%s', retrying... (%d/5)\n", firstArg, i + 1);
    }
    strcpy(distenceFileName, strtok(NULL, "/"));// disosier le nom du fichier de la reponse
    distenceFileSize = atol(strtok(NULL, "/"));
    
    printf("✅ Server IP determined: %s\n", server_ip);
    printf("File to reseve: %s (%ld bytes)\n", distenceFileName, distenceFileSize);

    free(response);
    close(sockfdUDP);
    // Continue with TCP connection to server_ip and file transfer as needed
    int sockfdTCP = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfdTCP < 0)
    {
        perror("ERROR opening TCP socket");
        exit(EXIT_FAILURE);
    }
    // Determine role

    if (lastReseve == 0)
    {
        if (distenceFileSize != 0) {
            printf("---------server \n");
            serverTCPListen(sockfdTCP, distenceFileName, distenceFileSize);
        }
    }
    else {
        if (strcmp(file, "") != 0) {
            printf("---------client \n");  
            for (int i = 0; i < 5; i++) {
                if (sendFile(sockfdTCP, file, server_ip, sockfdTCP) == 0)break;else printf("Retrying to send file...\n");
            }
        }
    }
    printf("------------------------------------------------\n");
    if (lastReseve == 1)
    {
        if (distenceFileSize != 0) {
            printf("---------server2 \n");
            serverTCPListen(sockfdTCP, distenceFileName, distenceFileSize);
        }
    }
    else {
        if (strcmp(file, "") != 0) {
            printf("---------client2 \n");
            // send file
            for (int i = 0; i < 5; i++) {
                if (sendFile(sockfdTCP, file, server_ip, sockfdTCP) == 0)break;else printf("Retrying to send file...\n");
            }
        }
    }
}
void serverTCPListen(int sockfdTCP, char* distenceFileName, long int distenceFileSize)
{
    struct sockaddr_in serv_addrTCP = addrCreate("NULL", PORT);
    bind(sockfdTCP, (struct sockaddr*)&serv_addrTCP, sizeof(serv_addrTCP));
    listen(sockfdTCP, 1);
    printf("Waiting for incoming TCP connection...\n");
    int clientSock = accept(sockfdTCP, NULL, NULL);

    printf("Client connected, receiving file: %s (%ld bytes)\n", distenceFileName, distenceFileSize);
    int totalBytesReceived = 0;
    FILE* fp = fopen(distenceFileName, "wb");
    if (fp == NULL) {
        perror("ERROR opening file for writing");
        exit(EXIT_FAILURE);
    }
    char buffer[1024];
    while (totalBytesReceived < distenceFileSize) {
        int bytes = recv(clientSock, buffer, sizeof(buffer), 0);
        if (bytes <= 0) {
            perror("ERROR receiving file data");
            fclose(fp);
            close(clientSock);
            exit(EXIT_FAILURE);
        }
        fwrite(buffer, 1, bytes, fp);
        totalBytesReceived += bytes;
    }
    fclose(fp);
    printf("File received successfully: %s (%d bytes)\n", distenceFileName, totalBytesReceived);
    close(clientSock);
}
int sendFile(int sockfd, char* filename, char* server_ip, int sockfdTCP)
{
    usleep(500000);
    struct sockaddr_in serv_addrTCP = addrCreate(server_ip, PORT);
    if (connect(sockfdTCP, (struct sockaddr*)&serv_addrTCP, sizeof(serv_addrTCP)) < 0) {
        perror("ERROR connecting to server");
        return 1;
    }
    printf("Connected to server, sending file: %s\n", filename);
    FILE* fp = fopen(filename, "rb");
    if (fp == NULL)
    {
        perror("ERROR opening file");
        exit(EXIT_FAILURE);
    }
    char buffer[1024];
    size_t bytesRead;
    while ((bytesRead = fread(buffer, 1, sizeof(buffer), fp)) > 0)
    {
        send(sockfd, buffer, bytesRead, 0);
    }
    fclose(fp);
    close(sockfdTCP);
    return 0;
}


char* getServerDiscovery(int sockfdUDP)
{
    char buffer[1024];
    struct sockaddr_in sender_addr;
    socklen_t sender_len = sizeof(sender_addr);
    int n = recvfrom(sockfdUDP, buffer, sizeof(buffer) - 1, 0,
        (struct sockaddr*)&sender_addr, &sender_len);
    if (n < 0)
    {
        perror("ERROR receiving response");
        exit(EXIT_FAILURE);
    }
    buffer[n] = '\0';
    return strdup(buffer);
}