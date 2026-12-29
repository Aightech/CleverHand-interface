#ifndef SIM_WIFI_H
#define SIM_WIFI_H
#include <Arduino.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#define WL_CONNECTED 3
struct SimWiFi
{
    void begin(const char *, const char *) {}
    void setSleep(bool) {}
    int status() { return WL_CONNECTED; }
    String macAddress() { return "00:00:00:00:00:01"; }
};
extern SimWiFi WiFi;

class WiFiClient // a real TCP socket
{
    int m_fd = -1;

    public:
    void setTimeout(long) {}
    void setNoDelay(bool) {}
    int connect(const char *ip, int port)
    {
        stop();
        m_fd = socket(AF_INET, SOCK_STREAM, 0);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_port = htons(port);
        inet_pton(AF_INET, ip, &a.sin_addr);
        if(::connect(m_fd, (sockaddr *)&a, sizeof(a)) != 0)
            stop();
        int one = 1;
        if(m_fd >= 0)
            setsockopt(m_fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
        return m_fd >= 0;
    }
    bool connected()
    {
        char c;
        return m_fd >= 0 && recv(m_fd, &c, 1, MSG_PEEK | MSG_DONTWAIT) != 0;
    }
    int available()
    {
        int n = 0;
        if(m_fd >= 0)
            ioctl(m_fd, FIONREAD, &n);
        return n;
    }
    size_t readBytes(char *buffer, size_t size)
    {
        timeval tv{1, 0}; // the sketches use a 1 s timeout
        setsockopt(m_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        ssize_t n = recv(m_fd, buffer, size, MSG_WAITALL);
        return n < 0 ? 0 : n;
    }
    size_t write(const uint8_t *buffer, size_t size)
    {
        ssize_t n = send(m_fd, buffer, size, MSG_NOSIGNAL);
        return n < 0 ? 0 : n;
    }
    void stop()
    {
        if(m_fd >= 0)
            close(m_fd);
        m_fd = -1;
    }
};
#endif
