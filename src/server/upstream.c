#include "upstream.h"

#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "common/http.h"
#include "server/response_parser.h"

/* ---- din pasul "conexiune": se conecteaza la host:port ---- */
int upstream_connect(const char *host, int port) {
    char portstr[16];
    snprintf(portstr, sizeof portstr, "%d", port);

    /* transforma numele (example.com) in adrese IP */
    struct addrinfo hints, *res = NULL;
    memset(&hints, 0, sizeof hints);
    hints.ai_family   = AF_UNSPEC;      /* IPv4 sau IPv6 */
    hints.ai_socktype = SOCK_STREAM;    /* TCP */
    if (getaddrinfo(host, portstr, &hints, &res) != 0) return -1;

    /* incearca pe rand fiecare adresa pana reuseste una */
    int fd = -1;
    for (struct addrinfo *p = res; p; p = p->ai_next) {
        fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (fd < 0) continue;
        if (connect(fd, p->ai_addr, p->ai_addrlen) == 0) break;
        close(fd);
        fd = -1;
    }
    freeaddrinfo(res);
    return fd;
}

/* ---- Etapa 2: trimite cererea la server si citeste raspunsul cu parserul corect ----
   Cererea se trimite cu Connection: close. Raspunsul e citit de response_parse, care
   intelege Content-Length si chunked si nu asteapta body la HEAD, 204 sau 304. */
int upstream_fetch(HttpRequest *req, HttpResponse *resp) {
    int fd = upstream_connect(req->host, req->port);
    if (fd < 0) return UPSTREAM_ERR_CONNECT;

    size_t n;
    char *msg = http_serialize_request(req, &n);
    if (!msg) { close(fd); return UPSTREAM_ERR; }
    int rc = send_all(fd, msg, n);
    free(msg);
    if (rc < 0) { close(fd); return UPSTREAM_ERR; }

    Reader r;
    reader_init(&r, fd);
    rc = response_parse(&r, req->method, resp);
    close(fd);
    return (rc < 0) ? UPSTREAM_ERR : UPSTREAM_OK;
}
