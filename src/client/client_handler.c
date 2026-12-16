#include "client_handler.h"

#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <pthread.h>




#include "client/request_parser.h"
#include "common/http.h"
#include "common/log.h"
#include "client/intercept.h"



#define MAX_CLIENTS 64
#define CLIENT_TIMEOUT 30 /*cat se asteapta date de la browser */



static pthread_mutex_t g_clients_lock = PTHREAD_MUTEX_INITIALIZER;
static int g_active_clients = 0;




static void send_response(int fd, HttpResponse *resp) {
    size_t n;
    char *out = http_serialize_response(resp, &n);
    if (out) {
        send_all(fd, out, n);
        free(out);
    }
}

static void send_error(int fd, int code, const char *reason, const char *msg) {
    HttpResponse *resp = calloc(1, sizeof *resp);
    if (!resp) return;
    response_make_error(resp, code, reason, msg);
    send_response(fd, resp);
    response_free(resp);
    free(resp);
}

/* SR5: GET, POST, PUT (+ HEAD si DELETE, care vin gratis). CONNECT (HTTPS) nu e implementat. */
static int method_allowed(const char *m) {
    static const char *ok[] = { "GET", "HEAD", "POST", "PUT", "DELETE", NULL };
    for (int i = 0; ok[i]; i++)
        if (strcasecmp(m, ok[i]) == 0) return 1;
    return 0;
}

static void handle_client(int fd) {

    set_timeouts(fd, CLIENT_TIMEOUT);

    HttpRequest  *req  = calloc(1, sizeof *req);
    HttpResponse *resp = calloc(1, sizeof *resp);
    if (!req || !resp) goto done;

    if (request_parse(fd, req) < 0) {
        send_error(fd, 400, "Bad Request", "Cerere HTTP invalida");
        goto done;
    }
    log_line("[REQ ] %s %s", req->method, req->url);

    if (!method_allowed(req->method)) {
        send_error(fd, 501, "Not Implemented", "Metoda nu este suportata de proxy");
        goto done;
    }

    /*if (upstream_fetch(req, resp) != UPSTREAM_OK) {
        send_error(fd, 502, "Bad Gateway", "Nu pot comunica cu serverul");
        goto done;
    }*/

    if(intercept_request(req) == DEC_DROP)
    {
        log_line("[DROP] cerere anulata: %s", req->url);
        send_error(fd, 403, "Forbidden", "Cererea a fost anulata de utilizator");
        goto done;
    }




    int rc = upstream_fetch(req, resp);
    if(rc != UPSTREAM_OK)
    {
        log_line("[ERR ] %s: cod upstream %d", req->host, rc);
        switch(rc)
        {
            case UPSTREAM_ERR_DNS:
                send_error(fd, 502, "BAD Gateway", "Nu gasesc serverul DNS"); 
                break;
            case UPSTREAM_ERR_CONNECT:
                send_error(fd, 502, "Bad Gateway", "Nu ma pot conecta la server");
                break;
            case UPSTREAM_ERR_TIMEOUT:
                send_error(fd, 504, "Gateway Timeout", "Serverul nu a raspuns la timp");
                break;
            default:
                send_error(fd, 502, "Bad gateway", "Eroare la comunicarea cu serverul");
                break;
        }
        goto done;
    }

    if(intercept_response(resp) == DEC_DROP)
    {
        log_line("[FROP] raspuns anulaat: %s", req -> url);
        send_error(fd, 403, "Forbi dden", "Raspunsul a fost anulat de utilizator");
        goto done;
    }

    send_response(fd, resp);
    log_line("[RESP] %d %s (%zu octeti)", resp->status_code, req->host, resp->body_len);

done:
    if (req)  request_free(req);
    if (resp) response_free(resp);
    free(req);
    free(resp);
    close(fd);
}


static void *client_thread(void *arg)
{
    int fd = *(int*)arg;
    free(arg);

    handle_client(fd);
    pthread_mutex_lock(&g_clients_lock);
    g_active_clients--;
    pthread_mutex_unlock(&g_clients_lock);
    return NULL;
}



int client_spawn(int fd)
{
    pthread_mutex_lock(&g_clients_lock);
    if(g_active_clients >= MAX_CLIENTS)
    {
        pthread_mutex_unlock(&g_clients_lock);
        send_error(fd, 503, "Service Unavailable", "Prea multi clienti simlutan");
        close(fd);
        return -1;
    }
    g_active_clients++;
    pthread_mutex_unlock(&g_clients_lock);

    int* arg = malloc(sizeof *arg);
    pthread_t t;
    if(!arg)
        goto fail;
    *arg = fd;
    if(pthread_create(&t, NULL, client_thread, arg) != 0)
    {
        free(arg);
        goto fail;
    }
    pthread_detach(t);
    return 0;




fail:
    pthread_mutex_lock(&g_clients_lock);
    g_active_clients--;
    pthread_mutex_unlock(&g_clients_lock);
    close(fd);
    return -1;
}


