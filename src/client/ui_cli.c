#include "ui_cli.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#include "client/intercept.h"
#include "common/log.h"


static void print_help(void)
{
    printf("Comenzi:\n"
            "   on/off      porneste / opreste interceptarea\n"
            "   list      mesajele oprite, in astepare\n"
            " show id     afiseaza un mesaj oprit\n"
            "forweard id      trimite mesajul mai departe (f <id>\n)"
            "drop id    anuleaza mesajul     (d <id>)\n"


            "status     starea interceptarii\n"
            "help      acest mesaj\n");
}


static void *cli_thread(void *arg)
{
    (void) arg;
    char line[256];
    print_help();


    while(fgets(line, sizeof line, stdin))
    {
        line[strcspn(line, "\r\n")] = '\0';
        char cmd[32] = "";
        int id = 0;
        int n = sscanf(line, "%31s %d", cmd, &id);
        if(n < 1)
        {
            continue;
        }

        if(strcmp(cmd, "help") == 0)
        {
            print_help();
        }
        else if(strcmp(cmd, "on") == 0)
        {
            intercept_set_enabled(1);
            log_line("[STop]  interceptarea pornita");
        }
        else if(strcmp(cmd, "off") == 0)
        {
            intercept_set_enabled(0);
            log_line("[STop]  interceptarea oprita");
        }
        else if(strcmp(cmd, "status") == 0)
        {
            printf("interceptare: %s\n", intercept_is_enabled() ? "pornita" : "oprta");
        }
        else if(strcmp(cmd, "list") == 0)
        {
            intercept_list();
        }
        else if(strcmp(cmd, "show") == 0 && n == 2)
        {
            if(intercept_show(id) < 0)
                printf("mesajul #%d nu exista\n", id);
        }
        else if((strcmp(cmd, "forward") == 0 || strcmp(cmd, "f") == 0) && n == 2)
        {
            if(intercept_decide(id, DEC_FORWARD) < 0)
                printf("mesajul #%d nu existaoprit", id);
        }
        else if((strcmp(cmd, "drop") == 0 || strcmp(cmd, "d") == 0) && n == 2)
        {
            if(intercept_decide(id, DEC_DROP) < 0)
                printf("mesajul #%d nu exista sau nu e oprit", id);
            else
                printf("comanda necunoscuta (scrie help)\n");
        }
    }
    return NULL;
}



int ui_cli_start(void)
{
    pthread_t t;
    if(pthread_create(&t, NULL, cli_thread, NULL) != 0)
    {
        perror("pthread_create");
        return -1;
    }
    pthread_detach(t);
    return 0;
}
