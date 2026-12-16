#ifndef CLIENT_HANDLER_H
#define CLIENT_HANDLER_H

/* Trateaza un client: citeste cererea, o trimite la server, intoarce raspunsul.
   Inchide socketul la final. */
//void handle_client(int fd);



/* Porneste un thread nou care trateaza clientul de pe socketul fd
   (citeste cererea, o trimite la server, intoarce raspunsul, inchide socketul).
   Daca sunt prea multi clienti simultan, raspunde 503 si inchide.
   Returneaza 0 daca thread-ul a pornit, -1 altfel. */
int client_spawn(int fd);



#endif
