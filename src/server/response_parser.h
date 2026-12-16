#ifndef RESPONSE_PARSER_H
#define RESPONSE_PARSER_H

#include "common/http.h"

/* Citeste un raspuns HTTP de pe r: linie de status, headere, body.
   req_method e metoda cererii (la HEAD nu exista body).
   Body-ul chunked sau citit pana la inchidere e decodat, iar headerele sunt
   corectate (Content-Length in loc de Transfer-Encoding).
   Returneaza 0 daca e ok, -1 daca raspunsul e invalid sau s-a intrerupt. */
int response_parse(Reader *r, const char *req_method, HttpResponse *resp);

#endif
