#include<stdio.h>
#include<string.h>
#include<winsock2.h>
#include<windows.h>

static SOCKET server = INVALID_SOCKET;
static volatile LONG running = 1;

static BOOL WINAPI console_handler(DWORD evento)
{
    if (evento == CTRL_C_EVENT || evento == CTRL_BREAK_EVENT)
    {
        InterlockedExchange(&running, 0);
        closesocket(server);
        return TRUE;
    }
    return FALSE;
}

int main(int argc, char** argv)
{
    WSADATA wsaData;
    int err = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if(err != 0){
        printf("Falha no WSAStartup %d\n", err);
        return err;
    }
    struct sockaddr_in server_info;
    server_info.sin_family = AF_INET;
    server_info.sin_port = htons(8080);
    server_info.sin_addr.s_addr = INADDR_ANY;
    server = socket(AF_INET, SOCK_STREAM, 0);

    if (server == INVALID_SOCKET) {
        fprintf(stderr, "Erro ao criar o socket: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    struct sockaddr_in client_info = {0};
    int namelen = sizeof(client_info);

    if (bind(server, (struct sockaddr*)&server_info, sizeof(server_info)) == SOCKET_ERROR
           || listen(server, 2)  == SOCKET_ERROR)
    {
        fprintf(stderr, "Erro no bind/listen: %d\n", WSAGetLastError());
        closesocket(server);
        WSACleanup();
        return 1;
    }
    SetConsoleCtrlHandler(console_handler, TRUE);

    while (running) {
        printf("Aguardando conexao...\n");
        int client = accept(server, (struct sockaddr*)&client_info, &namelen);

        if (client == INVALID_SOCKET)   break;
        printf("Conexao OK\n");

        char msg[1024];
        int n = recv(client, msg, sizeof(msg) - 1, 0);
        msg[n] = '\0';
        char header[256] = { 0 };

        if (n > 0) {
            char* p_substr = NULL;
            if ((p_substr = strstr(msg, "GET / ")) != NULL ||
                (p_substr = strstr(msg, "GET /index.html")) != NULL)
            {
                printf("Cliente requisitou : %s\n", p_substr);

                size_t tamanho_html = 0;
                char corpo[4096] = { 0 };
                int tam_corpo = 0;
                FILE* fHtml = fopen("./index.html", "r");

                if (fHtml == NULL) {
                    perror("erro ao abrir arquivo html");
                }
                else {
                    fseek(fHtml, 0, SEEK_END);
                    tamanho_html = ftell(fHtml);
                    rewind(fHtml);
                    int tam_header = snprintf(header, sizeof(header),
                        "HTTP/1.1 200 OK\r\n"
                        "Content-Type: text/html\r\n"
                        "Content-Length: %zu\r\n"
                        "Connection: close\r\n\r\n", (tamanho_html > 0) ? tamanho_html : 0);
                    send(client, header, tam_header, 0);

                    while (fread(corpo, 1, sizeof(corpo) - 1, fHtml) > 0) {
                        send(client, corpo, (int)strlen(corpo), 0);
                    }
                }

                if (fHtml != NULL)
                    fclose(fHtml);
            }
        }
        else if (n == 0) {
            printf("Cliente desconectou\n");
        }
        else {
            printf("Erro no recv: %d\n", WSAGetLastError());
        }
        
        closesocket(client);
    }

    closesocket(server);
    WSACleanup();
    return 0;
}
