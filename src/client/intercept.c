#include "intercept.h"


#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#include "common/log.h"


//struct pentru asteptarea deciziei utilizatorului 

typedef struct Pending
{
    int id;
    MessageType kind;
    void *msg;          //HTTPRequest sau HTTPResponse
    Decision decision;
    struct Pending *next;
}Pending;



//tot ce e mai jos e partajat intre thread urile clientilor si cele de la cli 

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_cond = PTHREAD_COND_INITIALIZER;

static Pending *g_head = NULL;

static int g_next_id = 1;
static int g_enabled = 0;




//afisare mesaj 


static void print_headers(const HttpHeader *h, int count)
{
    for(int i=0; i<count;i++)
        printf(" %s: %s\n", h[i].name, h[i].value);
}

static void print_body(const char *body, size_t len)
{
    if(!body || len == 0)
    {
        printf(" [fara body]\n");
        return;
    }

    size_t shown;
    if(len > 1000)
        shown = 1000;
    else
        shown = len;

    printf("______ body (%zu octeti) ______\n", len);


    for(size_t i=0;i<shown;i++)
    {
        unsigned char c = (unsigned char)body[i];
        if((c >= 32 && c < 127) || c == '\n' || c == '\t')
            putchar(c);
        else
            putchar('.');
    }

    if (shown < len)
        printf("\n      (inca %zu octeti)", len-shown);
    printf("\n");
}



static void print_pending(const Pending *p)
{
    if(p -> kind == MSG_REQUEST)
    {
        const HttpRequest *r = p->msg;
        printf("#%d CERERE %s %s\n",p->id, r->method, r->url);
        print_headers(r->headers, r->header_count);
        print_body(r->body, r->body_len);
    }
    else
    {
        const HttpResponse *r = p ->msg;
        printf("#%d RASPUNS    %d %s\n", p->id, r->status_code, r->reason);
        print_headers(r->headers, r->header_count);
        print_body(r->body, r->body_len);
    }
}


static Decision wait_for_decision(MessageType kind, void *msg)
{
    pthread_mutex_lock(&g_lock);
    if(!g_enabled)
    {
        pthread_mutex_unlock(&g_lock);
        return DEC_FORWARD;
    }

    Pending *p = calloc(1, sizeof *p);
    if(!p)
    {
        pthread_mutex_unlock(&g_lock);
        return DEC_FORWARD;
    }

    p->id = g_next_id++;
    p->kind = kind;
    p->msg = msg;
    p->decision = DEC_PENDING;


    Pending **tail = &g_head;           //adaugam la sfarsit ul listei

    while(*tail)
        tail = &(*tail)->next;
    *tail = p;


    int id = p->id;
    pthread_mutex_unlock(&g_lock);
    log_line("[STop]  mesaj #%d oprit. Comenzi: list | show %d | forward %d | drop %d", id, id, id, id);
    pthread_mutex_lock(&g_lock);


    while(p->decision == DEC_PENDING)
        pthread_cond_wait(&g_cond, &g_lock);


    Decision d = p->decision;
    for(Pending ** pp = &g_head; *pp; pp = &(*pp)->next)         //scoatem din lista
    {
        if(*pp == p)
        {
            *pp = p->next;
            break;
        }
    }
    free(p);
    pthread_mutex_unlock(&g_lock);
    return d;
}


Decision intercept_request(HttpRequest *req)
{
    return wait_for_decision(MSG_REQUEST, req);
}


Decision intercept_response(HttpResponse *resp)
{ 
    return wait_for_decision(MSG_RESPONSE, resp);
}


//----------------------------------------------------------------------

void intercept_set_enabled(int on)
{
    pthread_mutex_lock(&g_lock);
    g_enabled = on;                         //opprire, dam drumul tuturor mesajelor oprite
    if(!on)
    {
        for(Pending *p = g_head; p; p = p->next)
            if(p->decision == DEC_PENDING)
                p->decision = DEC_FORWARD;
        pthread_cond_broadcast(&g_cond);    
    }
    pthread_mutex_unlock(&g_lock);
}


int intercept_is_enabled(void)
{
    pthread_mutex_lock(&g_lock);
    int v = g_enabled;
    pthread_mutex_unlock(&g_lock);
    return v;
}


void intercept_list(void)
{
    pthread_mutex_lock(&g_lock);
    int any = 0;
    for(Pending *p = g_head; p; p = p->next)
    {
        if(p -> decision != DEC_PENDING)
            continue;
        any = 1;
        if(p->kind == MSG_REQUEST)
        {
            const HttpRequest *r = p->msg;
            printf("   #%d CERERE %s %s\n", p->id, r->method, r->url);
        }
        else
        {
            const HttpResponse *r = p->msg;
            printf("   #%d RASPUND %d %s\n", p->id, r->status_code, r->reason);
        }
    }
    if(!any)
        printf("    (niciun mesaj in asteptare)\n");
    pthread_mutex_unlock(&g_lock);
}


int intercept_show(int id)
{
    pthread_mutex_lock(&g_lock);
    for(Pending *p = g_head; p; p = p->next)
    {
        if(p->id == id && p->decision == DEC_PENDING)
        {
            print_pending(p);
            pthread_mutex_unlock(&g_lock);
            return 0;
        }
    }
    pthread_mutex_unlock(&g_lock);
    return -1;
}



int intercept_decide(int id, Decision d)
{
    pthread_mutex_lock(&g_lock);
    for(Pending *p = g_head; p; p=p->next)
    {


        if(p->id == id && p->decision == DEC_PENDING)
        {
            p->decision = d;
            pthread_cond_broadcast(&g_cond);
            pthread_mutex_unlock(&g_lock);
            return 0;
        }
    }
    pthread_mutex_unlock(&g_lock);
    return -1;
}