__The Game__ rappresenta la simulazione di una partita di calcetto tra due squadre. Le squadre vengono create dai rispettivi capitani e sono composte da 5 giocatori ciascuna, incluso il capitano stesso, che partecipa attivamente al gioco.
Oltre ai giocatori, è presente un arbitro virtuale che ha il compito di gestire il flusso della partita: avvia l’incontro, ne regola la durata e decreta la conclusione. Al termine della simulazione, l’arbitro genera un report finale salvato nel file `match.log`, che contiene tutte le principali statistiche della partita, come falli, infortuni, goal e altri eventi significativi.
_____________________________________________
# Struttura del progetto
- **server/** : Contiene il codice sorgente del server scritto in C.
    Il server gestisce la logica della partita, la sincronizzazione tra i thread e la comunicazione con i client tramite socket TCP.
    Include file principali come:
    - *server.c* -> gestione connessioni e thread
    - *game.c* / *game.h* -> logica della partita
    - *log.c* / *log.h* -> sistema di logging su file
- **client/** : Contiene il codice sorgente del client scritto in C.
    Il client si connette al server tramite socket TCP e permette all’utente di:
    - creare una squadra `CAPTAIN A / CAPTAIN B`
    - unirsi a una squadra `JOIN A / JOIN B`
    - interagire con il capitano per l’accettazione
- **docker-compose.yml** : File di Docker che avvia i servizi del sistema.
    Definisce due container:
    - *server* -> espone la porta 5000
    - *client* -> si connette al server
- **logs/** : Directory che contiene i file di log generati durante l’esecuzione della partita.
    Il file principale è:
    - *match.log* -> traccia eventi di gioco (goal, falli, infortuni, ecc.) 
- Makefile : Permette la compilazione del codice C sia lato server che client.
_____________________________________________
# Descrizione generale
Il progetto implementa un sistema distribuito client-server per la simulazione di una partita di calcio.
Il server gestisce più client contemporaneamente tramite thread POSIX, sincronizzando l’accesso alle risorse condivise con mutex.
Ogni client rappresenta un giocatore e può:
- creare una squadra come capitano
- richiedere di entrare in una squadra
- partecipare alla simulazione della partita
Il server coordina:
- creazione delle squadre
- accettazione dei giocatori da parte dei capitani
- simulazione degli eventi di gioco
- gestione del tempo della partita
_____________________________________________
# Architettura
Il sistema segue il modello Client-Server con comunicazione tramite socket TCP:
- Il server apre una socket sulla porta 5000 e rimane in ascolto
- Ogni client si connette e invia un comando iniziale (es. "JOIN A") 
- Per ogni client viene creato un thread dedicato
- Un thread separato (referee) gestisce il tempo della partita
_____________________________________________
# Funzionamento del sistema
1.	Avvio del server
    - Il server inizializza la partita (init_match) e crea il thread arbitro
2.	Connessione client
    - Il client si connette e invia un comando: `CAPTAIN A/B` o `JOIN A/B`
3.	Gestione squadre
	- Il primo client diventa capitano
	- I successivi devono essere accettati dal capitano
	- Ogni squadra può avere massimo 5 giocatori
4.	Avvio partita
    - Quando entrambe le squadre sono complete, la partita inizia
5.	Simulazione
    I thread dei giocatori simulano eventi casuali:
    - dribbling
	- tiri
	- falli
	- infortuni
6.	Logging
    - Tutti gli eventi vengono salvati nel file `match.log` con timestamp di gioco 
7.	Fine partita
    - Il server calcola il risultato finale e invia l’esito ai client
_____________________________________________
# Esecuzione del progetto
Con Docker
Avviare il sistema con: 
- `docker compose build`
- `docker compose up server`
Questi comandi:
- costruiscono le immagini
- avviano il server
- rendono disponibile il servizio sulla porta 5000
Avvio client
Eseguire un client passando il comando desiderato:
`docker compose run -rm client ./client "COMANDO"`
dove *COMANDO* è uno tra:
`CAPTAIN A`
`CAPTAIN B`
`JOIN A`
`JOIN B`
Se si vuole seguire l'andamento del match senza aspettare la fine dello stesso, si può eseguire il comando: `tail -f logs/match.log` 
_____________________________________________
# Note
    - Il sistema utilizza mutex per evitare race condition tra thread
    - Il logging è thread-safe grazie a un mutex dedicato 
    - Il numero massimo di giocatori è 10 (5 per squadra)

