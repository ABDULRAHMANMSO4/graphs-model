#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define PORT 8080
#define BUFFER_SIZE 4096

/* Replace or populate this array from a fetched CSV/JSON file or official API */
static const char *HTML_PAGE =
    "<!DOCTYPE html>\n"
    "<html lang=\"en\">\n"
    "<head>\n"
    "  <meta charset=\"UTF-8\">\n"
    "  <title>Historical Record Graph</title>\n"
    "  <script src=\"https://cdn.jsdelivr.net/npm/chart.js\"></script>\n"
    "  <style>\n"
    "    body { font-family: sans-serif; max-width: 800px; margin: 40px auto; padding: 0 16px; }\n"
    "  </style>\n"
    "</head>\n"
    "<body>\n"
    "  <h2>Historical Record Data</h2>\n"
    "  <canvas id=\"historyChart\" height=\"120\"></canvas>\n"
    "  <script>\n"
    "    const ctx = document.getElementById('historyChart').getContext('2d');\n"
    "    new Chart(ctx, {\n"
    "      type: 'line',\n"
    "      data: {\n"
    "        labels: ['2021', '2022', '2023', '2024', '2025'],\n"
    "        datasets: [{\n"
    "          label: 'Recorded Value',\n"
    "          data: [120, 135, 128, 149, 162],\n"
    "          borderColor: '#1d4ed8',\n"
    "          backgroundColor: 'rgba(29, 78, 216, 0.15)',\n"
    "          fill: true,\n"
    "          tension: 0.25\n"
    "        }]\n"
    "      },\n"
    "      options: {\n"
    "        responsive: true,\n"
    "        scales: { y: { beginAtZero: false } }\n"
    "      }\n"
    "    });\n"
    "  </script>\n"
    "</body>\n"
    "</html>\n";

int main(void) {
    int server_fd, client_fd;
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);
    char buffer[BUFFER_SIZE];

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket failed");
        return EXIT_FAILURE;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        close(server_fd);
        return EXIT_FAILURE;
    }

    if (listen(server_fd, 10) < 0) {
        perror("listen failed");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("Server running at http://localhost:%d\n", PORT);

    while (1) {
        client_fd = accept(server_fd, (struct sockaddr *)&address, &addrlen);
        if (client_fd < 0) {
            perror("accept failed");
            continue;
        }

        ssize_t bytes_read = read(client_fd, buffer, BUFFER_SIZE - 1);
        if (bytes_read > 0) {
            buffer[bytes_read] = '\0';

            char header[256];
            snprintf(header, sizeof(header),
                     "HTTP/1.1 200 OK\r\n"
                     "Content-Type: text/html; charset=UTF-8\r\n"
                     "Content-Length: %zu\r\n"
                     "Connection: close\r\n\r\n",
                     strlen(HTML_PAGE));

            write(client_fd, header, strlen(header));
            write(client_fd, HTML_PAGE, strlen(HTML_PAGE));
        }

        close(client_fd);
    }

    close(server_fd);
    return EXIT_FAILURE;
}
