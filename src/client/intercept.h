#ifndef INCTERCEPT_H
#define INTERCEPT_H

#include "common/http.h"

typedef enum 
{
    DEC_PENDING = 0,
    DEC_FORWARD,
    DEC_DROP
}Decision;

typedef enum
{
    MSG_REQUEST = 0,
    MSG_RESPONDE
}MessageType;


/*apelate din thread urile de la clienti*/
/*daca interceptarea e pornita, thread ul asteapta pana cand este luata o decizie de catre utilizator, dacacc nu se face forward ca si caz default*/

Decision intercept_request(HttpRequest *req);
Decision intercept_response(HttpResponse *resp);

void intercept_set_enabled(int on);     //la oprire, mesajele in asteptare sunt trimise mai departe
int intercept_is_enabled(void);

void intercept_list(void);          //afiseaza mesajele in asteptare, cu id si tipul lor
int intercept_show(int id);         //afiseaza cod de eroare: 0 ok, -1 id inexistent
int intercept_decide(int id, Decision d);






#endif 