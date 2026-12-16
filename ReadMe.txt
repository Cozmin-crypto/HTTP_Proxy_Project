Proiect PSO: HTTP Proxy în C
Scopul proiectului
Proiectul este un proxy HTTP făcut în C, care rulează pe Linux într-o mașină virtuală. Practic stă între browser și internet: ia cererea de la browser, mă lasă să mă uit la ea și să o modific, apoi o trimite mai departe la server. La fel se întâmplă și cu răspunsul care vine înapoi.
Trebuie să pot intercepta traficul HTTP, să editez headerele și conținutul și să am reguli de modificare a conținutului (filtre și schimbarea link-urilor).
Ce trebuie să facă aplicația
Cerintele:
Să asculte pe un port (de exemplu 8080), iar browserul să fie setat să îl folosească ca proxy.
Să primească cererile HTTP (GET, POST, PUT) și să le trimită mai departe către serverul potrivit.
Să poată opri o cerere sau un răspuns, ca să le pot vedea și modifica (headere și conținut) înainte să plece mai departe.
Să poată lucra cu mai mulți clienți în același timp.
Să aibă reguli automate de modificare, scrise într-un fișier: filtre de conținut (blocare sau înlocuire după domeniu, cuvinte cheie sau tip de conținut) și schimbarea link-urilor din paginile HTML.
Să țină un istoric al traficului, ca să îl pot consulta.

Cum funcționează
Browserul trimite cererile către proxy, iar proxy-ul le trimite mai departe către serverul real și întoarce răspunsul. Pe drum, mesajele trec prin câteva părți:
ascultătorul, care primește conexiunile de la browser
parserul HTTP, care citește linia de start, headerele și conținutul
interceptorul, unde mesajul poate fi oprit și modificat
motorul de reguli, care aplică filtrele și schimbarea link-urilor
partea care se conectează la server și trimite cererea
istoricul, unde se salvează tot traficul
Pentru fiecare client nou pornim un thread, iar listele folosite de mai multe threaduri, le protejam cu mutex.
Pași de lucru
P1: cerințele și această documentație
P2: proiectarea și un prototip mic, care doar trimite mai departe cererile GET
P3: evaluare intermediară
P4: parser HTTP complet și mai mulți clienți în paralel
P5: evaluare intermediară 2, cam jumătate din proiect gata
P6: interceptare și editare manuală, reguli de conținut, schimbarea link-urilor
P7: evaluare finală, cu demonstrație
Testare
Testarea se face în VM, pe site-uri HTTP
Folosesc curl -x http://127.0.0.1:8080 http://example.com și compar rezultatul cu cel fără proxy.
Setez proxy-ul în Firefox și deschid site-uri HTTP simple.
Încerc cereri greșite, un server care nu există și mai multe cereri curl în paralel.




Comenzi pentru testare:
0. Pregatirea surselor: 
    pkill proxy
    pkill -f test_server.py 
    make

Terminal 1: deschizi serverul de test cu python 
    python3 /tools/server_test.py 9000
Terminal 2: deschizi serverul proxy 
    ./proxy 8080
Terminal 3: (aici scrii comenzile pentru teste on, list, f, d. f si d au nevoie de id ul mesajului) 
    X="curl -s --noproxy '' -x http://127.0.0.1:8080"




1.   GET cu chunked         ->hello chunked world 
    $X http://127.0.0.1:9000/chunked 
            --serverul trimite pe bucati, iar proxy ul decodeaza si le lipeste 

2. POST (body in cerere)     -> POST got 10 bytes: salut=lume
    $X -d 'salut=lume' http://127.0.0.1:9000/echo
        ---proxy ul citeste si body ul cererii si il trimite server ului neschimbat

3. HEAD (fara body)       ->HTTP/1.1 200 OK, imediat 
    $X -I http://127.0.0.1:9000/
            --la HEAD serverul nu trimite body ul, iar proxy ul nu asteapta niciunul. Cererea e facuta sa ceara doar head ul mesajului 

4. PUT si DELETE            -> 200
    $X -X PUT -d abc http://127.0.0.1:9000/echo 
    $X -i -X DELETE http://127.0.0.1:9000/echo



5. EROARE 404 / 502 / 501 
    $X -i http://127.0.0.1:9000/nu_exista | head -1    ->404 (transmis)
    $X -i http://127.0.0.1:9999/ | head -1             ->502 (port inchis)
    $X -i -X PATCH http://127.0.0.1:9000/echo | head -1 -> 501 (metoda nesuportata)


6. THREADu ri  (5 cereri lente deodata )   -> output asteptat aprox 1 ms, nu 5s 
    time(for i in 1 2 3 4 5; do $X -o /dev/null 'http://127.0.0.1:9000/slow?sec=1' & done ; wait)
            ---fiecare client are propriul fir de executie => output ul precizat mai sus 




