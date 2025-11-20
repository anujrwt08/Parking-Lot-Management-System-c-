#include <iostream>
#include <string>
#include <thread>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstring>

#ifdef _WIN32
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
typedef SOCKET socket_t;
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <arpa/inet.h>
typedef int socket_t;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
#endif

static std::string get_mime_type(const std::string &path) {
    if (path.find(".html") != std::string::npos) return "text/html";
    if (path.find(".css") != std::string::npos) return "text/css";
    if (path.find(".js") != std::string::npos) return "application/javascript";
    if (path.find(".json") != std::string::npos) return "application/json";
    if (path.find(".png") != std::string::npos) return "image/png";
    if (path.find(".jpg") != std::string::npos || path.find(".jpeg") != std::string::npos) return "image/jpeg";
    if (path.find(".svg") != std::string::npos) return "image/svg+xml";
    return "application/octet-stream";
}

static std::string read_file(const std::string &path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return std::string();
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static void send_all(socket_t sock, const std::string &data) {
#ifdef _WIN32
    int total = 0;
    int len = (int)data.size();
    const char *buf = data.c_str();
    while (total < len) {
        int sent = send(sock, buf + total, len - total, 0);
        if (sent == SOCKET_ERROR) break;
        total += sent;
    }
#else
    ssize_t total = 0;
    ssize_t len = data.size();
    const char *buf = data.c_str();
    while (total < len) {
        ssize_t sent = write(sock, buf + total, len - total);
        if (sent <= 0) break;
        total += sent;
    }
#endif
}

static void handle_client(socket_t client) {
    const int BUF_SIZE = 8192;
    std::vector<char> buffer(BUF_SIZE + 1);

#ifdef _WIN32
    int received = recv(client, buffer.data(), BUF_SIZE, 0);
#else
    ssize_t received = recv(client, buffer.data(), BUF_SIZE, 0);
#endif
    if (received <= 0) {
#ifdef _WIN32
        closesocket(client);
#else
        close(client);
#endif
        return;
    }
    buffer[received] = '\0';
    std::string request(buffer.data());

    std::istringstream reqs(request);
    std::string request_line;
    std::getline(reqs, request_line);
    if (request_line.size() == 0) return;
    std::istringstream rl(request_line);
    std::string method, path, version;
    rl >> method >> path >> version;

    // Read headers to find Content-Length for POST
    std::string header;
    size_t content_length = 0;
    while (std::getline(reqs, header) && header != "\r" && header.size() > 0) {
        std::string h = header;
        std::transform(h.begin(), h.end(), h.begin(), ::tolower);
        if (h.find("content-length:") != std::string::npos) {
            auto pos = header.find(':');
            if (pos != std::string::npos) {
                std::string val = header.substr(pos + 1);
                content_length = std::stoul(val);
            }
        }
    }

    std::string body;
    if (content_length) {
        // Find start of body in the original request string
        auto pos = request.find("\r\n\r\n");
        if (pos != std::string::npos) {
            body = request.substr(pos + 4);
            // If not all body received in first recv, try to recv the remainder (simple approach)
            while (body.size() < content_length) {
#ifdef _WIN32
                int r = recv(client, buffer.data(), BUF_SIZE, 0);
#else
                ssize_t r = recv(client, buffer.data(), BUF_SIZE, 0);
#endif
                if (r <= 0) break;
                body.append(buffer.data(), r);
            }
        }
    }

    // Basic routing
    if (method == "GET") {
        std::string file_path = path;
        if (file_path == "/") file_path = "/index.html";
        // strip leading '/'
        if (!file_path.empty() && file_path[0] == '/') file_path.erase(0,1);

        std::string content = read_file(file_path);
        if (content.empty()) {
            std::string resp = "HTTP/1.1 404 Not Found\r\nContent-Length: 13\r\nContent-Type: text/plain\r\n\r\n404 Not Found";
            send_all(client, resp);
        } else {
            std::string mime = get_mime_type(file_path);
            std::ostringstream resp;
            resp << "HTTP/1.1 200 OK\r\n";
            resp << "Content-Type: " << mime << "\r\n";
            resp << "Content-Length: " << content.size() << "\r\n";
            resp << "Connection: close\r\n\r\n";
            std::string header_str = resp.str();
            send_all(client, header_str);
            // send body (may be binary)
            send_all(client, content);
        }
    } else if (method == "POST") {
        if (path == "/api/echo") {
            std::string response_body = body;
            std::ostringstream resp;
            resp << "HTTP/1.1 200 OK\r\n";
            resp << "Content-Type: application/json\r\n";
            resp << "Content-Length: " << response_body.size() << "\r\n";
            resp << "Connection: close\r\n\r\n";
            resp << response_body;
            send_all(client, resp.str());
        } else {
            std::string resp = "HTTP/1.1 404 Not Found\r\nContent-Length: 13\r\nContent-Type: text/plain\r\n\r\n404 Not Found";
            send_all(client, resp);
        }
    } else {
        std::string resp = "HTTP/1.1 405 Method Not Allowed\r\nContent-Length: 18\r\nContent-Type: text/plain\r\n\r\n405 Method Not Allowed";
        send_all(client, resp);
    }

#ifdef _WIN32
    closesocket(client);
#else
    close(client);
#endif
}

int main(int argc, char *argv[]) {
    int port = 8080;
    if (argc >= 2) port = std::stoi(argv[1]);

#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2,2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed\n";
        return 1;
    }
#endif

    socket_t listen_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_sock == INVALID_SOCKET) {
        std::cerr << "Failed to create socket\n";
        return 1;
    }

    int opt = 1;
#ifdef _WIN32
    setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
#else
    setsockopt(listen_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    if (bind(listen_sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "Bind failed on port " << port << "\n";
#ifdef _WIN32
        closesocket(listen_sock);
        WSACleanup();
#else
        close(listen_sock);
#endif
        return 1;
    }

    if (listen(listen_sock, 10) == SOCKET_ERROR) {
        std::cerr << "Listen failed\n";
#ifdef _WIN32
        closesocket(listen_sock);
        WSACleanup();
#else
        close(listen_sock);
#endif
        return 1;
    }

    std::cout << "Server running on port " << port << ". Serving files from current directory." << std::endl;

    while (true) {
        sockaddr_in client_addr;
#ifdef _WIN32
        int client_len = sizeof(client_addr);
        SOCKET client = accept(listen_sock, (sockaddr*)&client_addr, &client_len);
        if (client == INVALID_SOCKET) continue;
#else
        socklen_t client_len = sizeof(client_addr);
        int client = accept(listen_sock, (sockaddr*)&client_addr, &client_len);
        if (client < 0) continue;
#endif
        // Handle client sequentially to avoid relying on <thread> support
        // on toolchains that lack std::thread (simpler for local dev).
        handle_client(client);
    }

#ifdef _WIN32
    closesocket(listen_sock);
    WSACleanup();
#else
    close(listen_sock);
#endif
    return 0;
}
