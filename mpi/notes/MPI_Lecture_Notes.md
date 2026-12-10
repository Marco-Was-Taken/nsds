# Message Passing Interface (MPI) — Appunti Completi delle Lezioni & Cheatsheet d'Esame (NSDS)

> Basato sulle slide ufficiali del Prof. Alessandro Margara (Politecnico di Milano):
> - [`MPI_01_overview.pdf`](../lectures/MPI_01_overview.pdf) — Storia, Motivazioni, HPC vs Big Data, SPMD, Architettura, `mpicc`/`mpirun`, Communicator & Rank
> - [`MPI_02_point_to_point.pdf`](../lectures/MPI_02_point_to_point.pdf) — Comunicazione Point-to-Point, Datatype, Blocking vs Non-Blocking, Sync vs Async, Ordinamento, Deadlock, `MPI_Probe` & Esercizi 1–4
> - [`MPI_03_collective.pdf`](../lectures/MPI_03_collective.pdf) — Comunicazione Collettiva (`Barrier`, `Bcast`, `Reduce`, `Allreduce`, `Scatter`, `Gather`, `Gatherv`), Gruppi/Communicator & Esercizi 5–6

---

## 1. Tabella Decisionale Rapida: Quale Primitiva MPI Usare?

| Scenario / Requisito | Primitiva MPI | Template Pronto |
| :--- | :--- | :--- |
| Scoprire rank, numero di processi, nome host, misurare tempo | `MPI_Init`, `MPI_Comm_size`, `MPI_Comm_rank`, `MPI_Get_processor_name`, `MPI_Wtime` | [`01_hello_mpi.c`](../mpi-lab-template/src/01_hello_mpi.c) |
| Invio/ricezione 1-a-1 (es. ping-pong tra due processi) | `MPI_Send` / `MPI_Recv` (+ `MPI_Status`) | [`02_p2p_ping_pong.c`](../mpi-lab-template/src/02_p2p_ping_pong.c) |
| Token passing su anello (P0 → P1 → ... → P0) | `MPI_Send` / `MPI_Recv` con `(rank + 1) % size` e `(rank - 1 + size) % size` | [`03_p2p_ring_token.c`](../mpi-lab-template/src/03_p2p_ring_token.c) |
| Scambio bidirezionale / shift su anello **senza deadlock** | `MPI_Isend` + `MPI_Irecv` + `MPI_Waitall` **oppure** `MPI_Sendrecv` | [`04_deadlock_and_fixes.c`](../mpi-lab-template/src/04_deadlock_and_fixes.c) |
| Ricevere un messaggio di **lunghezza ignota** | `MPI_Probe` + `MPI_Get_count` + `malloc` + `MPI_Recv` | [`05_dynamic_probe.c`](../mpi-lab-template/src/05_dynamic_probe.c) |
| Sincronizzare tutti i processi | `MPI_Barrier(comm)` | [`06_collective_bcast_reduce.c`](../mpi-lab-template/src/06_collective_bcast_reduce.c) |
| Inviare lo **stesso dato** dal root a tutti | `MPI_Bcast` | [`06_collective_bcast_reduce.c`](../mpi-lab-template/src/06_collective_bcast_reduce.c) |
| Aggregare (somma, min, max, prod, max+rank) sul root o su tutti | `MPI_Reduce` / `MPI_Allreduce` (`MPI_SUM`, `MPI_MAX`, `MPI_MAXLOC`, ...) | [`06_collective_bcast_reduce.c`](../mpi-lab-template/src/06_collective_bcast_reduce.c) |
| Distribuire **blocchi uguali** di un array e raccogliere risultati uguali | `MPI_Scatter` → calcolo locale → `MPI_Gather` (o `MPI_Reduce`) | [`07_scatter_gather_average.c`](../mpi-lab-template/src/07_scatter_gather_average.c) |
| Raccogliere array di **lunghezza variabile** da ogni processo (es. filtro) | `MPI_Gather` (conteggi) → calcolo `displs` → `MPI_Gatherv` | [`08_filter_gatherv.c`](../mpi-lab-template/src/08_filter_gatherv.c) |
| Creare sotto-gruppi / sotto-communicator per collettive parziali | `MPI_Comm_split` oppure `MPI_Comm_group` + `MPI_Group_incl` + `MPI_Comm_create` | [`09_communicators_split.c`](../mpi-lab-template/src/09_communicators_split.c) |
| Inviare `struct` C o definire operatori di riduzione personalizzati | `MPI_Type_create_struct` + `MPI_Type_commit` / `MPI_Op_create` | [`10_custom_datatypes_and_ops.c`](../mpi-lab-template/src/10_custom_datatypes_and_ops.c) |

---

## 2. Lezione 1 — Overview, HPC vs Big Data & Ambiente MPI (`MPI_01_overview.pdf`)

### 2.1 Cos'è MPI
- **MPI (Message Passing Interface)** è uno **standard / specifica** per scenari di **High-Performance Distributed Computing (HPC)**:
  - Standardizza **solo l'API**, non l'implementazione.
  - Implementazioni diffuse: **OpenMPI**, **MPICH**, MS-MPI, Intel MPI.
  - Target principale: **C / C++** (e Fortran), *perché vicini al livello hardware* per massimizzare le prestazioni.
  - Obiettivi di design: **generale/flessibile**, **facile da usare**, **portabile**, **efficiente**.
- **Storia**: anni '80–primi '90 senza standard → 1992 Workshop on Standards for Message Passing in a Distributed Memory Environment → **1994: MPI 1.0** → ... → **2021: MPI 4.0**.

### 2.2 Casi d'Uso: Compute-Intensive vs Data-Intensive
- MPI nasce per task **compute-intensive** (elaborazione di dati che risiedono dentro il programma/memoria), tipicamente **simulazioni scientifiche**:
  - Molecular modeling (es. drug discovery).
  - Computational fluid dynamics (es. climate modeling).
  - Agent-based simulation (es. dinamiche di popolazione).
- È fondamentalmente diverso dai task **data-intensive** (target di Apache Kafka, Apache Spark, database distribuiti).

### 2.3 Confronto: Big Data Platforms vs HPC / MPI

| Aspetto | Big Data Platforms (Spark, Kafka, ...) | HPC / MPI |
| :--- | :--- | :--- |
| **Parallelismo, sincronizzazione, comunicazione** | **Impliciti** (gestiti dal framework) | **Espliciti** (scritti dal programmatore) |
| **Primitive** | Alto livello, specializzate (dati relazionali, grafi, stream) | Basso livello, generali (`send`/`recv`, barrier, collettive) |
| **Focus** | Facilità d'uso, prototipazione rapida | **Prestazioni**, librerie a lenta evoluzione |
| **Uso delle risorse** | Minimizzare l'uso (*overcommit*, task dinamici) | Massimizzare l'uso (*no overcommit*, task statici) |
| **Fault-tolerance** | **Integrata** (es. lineage, replicazione) | **Assente** (si assume che il sistema sia affidabile) |
| **Hardware** | Eterogeneo (gestione *stragglers*) | Omogeneo (computazione sincrona) |
| **Modello di esecuzione** | Sovrapposizione tra computazione e comunicazione | **Bulk Synchronous** (tipicamente su stessa macchina/cluster HPC) |

### 2.4 Astrazione SPMD, Struttura di un Programma & Comandi
- **SPMD (Single Program, Multiple Processes)**: lo sviluppatore scrive un **unico programma** eseguito in parallelo da $P$ processi indipendenti (memoria distribuita, niente memoria condivisa).
- Ogni processo ha un identificatore intero chiamato **rank** ($0, 1, \dots, P-1$) all'interno di un **communicator**.
  - **`MPI_COMM_WORLD`** è il communicator predefinito che include tutti i processi MPI.
  - Il comportamento viene differenziato con `if (rank == 0) { ... } else { ... }`.
- **Formato generale delle chiamate**: `rc = MPI_Xxxxx(param, ...);` dove `rc == MPI_SUCCESS` in caso di successo.

```c
#include <mpi.h>
#include <stdio.h>

int main(int argc, char *argv[]) {
    int rank, size;
    MPI_Init(&argc, &argv);                       // 1. Inizializza ambiente MPI
    MPI_Comm_size(MPI_COMM_WORLD, &size);         // Totale processi nel communicator
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);         // Rank del processo corrente [0..size-1]

    char name[MPI_MAX_PROCESSOR_NAME];
    int name_len;
    MPI_Get_processor_name(name, &name_len);      // Nome nodo (implementation-dependent)

    printf("Hello, MPI! I am process %d out of %d on %s\n", rank, size, name);

    MPI_Finalize();                               // 2. Termina ambiente MPI
    return 0;
}
```

- **Compilazione ed esecuzione (OpenMPI / MPICH)**:
  ```bash
  mpicc -Wall -Wextra -O2 -o hello hello.c
  mpirun -np 4 ./hello
  # Su più host (richiede SSH con chiave pubblica, stessa versione MPI e stesso eseguibile nello stesso path):
  mpirun -np 4 -H host1,host2 ./hello
  # In OpenMPI se -np supera il numero di core fisici disponibili:
  mpirun --oversubscribe -np 8 ./hello
  ```

---

## 3. Lezione 2 — Comunicazione Point-to-Point (`MPI_02_point_to_point.pdf`)

### 3.1 Firme di `MPI_Send` e `MPI_Recv`
```c
int MPI_Send(
    const void *data,       // puntatore al buffer di invio
    int count,              // numero di ELEMENTI (NON byte!)
    MPI_Datatype datatype,  // tipo MPI degli elementi
    int destination,        // rank del destinatario nel communicator
    int tag,                // intero >= 0 per distinguere tipi di messaggi
    MPI_Comm communicator
);

int MPI_Recv(
    void *data,             // puntatore al buffer di ricezione (abbastanza grande!)
    int count,              // numero MASSIMO di elementi ricevibili
    MPI_Datatype datatype,  // tipo MPI atteso
    int source,             // rank mittente oppure MPI_ANY_SOURCE
    int tag,                // tag atteso oppure MPI_ANY_TAG
    MPI_Comm communicator,
    MPI_Status *status      // metadati (MPI_SOURCE, MPI_TAG) oppure MPI_STATUS_IGNORE
);
```

### 3.2 MPI Datatypes Elementari (per Portabilità)

| MPI Datatype | Equivalente C | MPI Datatype | Equivalente C |
| :--- | :--- | :--- | :--- |
| `MPI_CHAR` | `char` | `MPI_UNSIGNED_CHAR` | `unsigned char` |
| `MPI_SHORT` | `short int` | `MPI_UNSIGNED_SHORT` | `unsigned short int` |
| `MPI_INT` | `int` | `MPI_UNSIGNED` | `unsigned int` |
| `MPI_LONG` | `long int` | `MPI_UNSIGNED_LONG` | `unsigned long int` |
| `MPI_LONG_LONG` | `long long int` | `MPI_UNSIGNED_LONG_LONG` | `unsigned long long int` |
| `MPI_FLOAT` | `float` | `MPI_DOUBLE` | `double` |
| `MPI_LONG_DOUBLE` | `long double` | `MPI_BYTE` | raw byte (`char`) |

Per `MPI_MAXLOC` / `MPI_MINLOC`: `MPI_2INT`, `MPI_FLOAT_INT`, `MPI_DOUBLE_INT`, `MPI_LONG_INT`.
È inoltre possibile creare datatype strutturati (`MPI_Type_contiguous`, `MPI_Type_vector`, `MPI_Type_create_struct` + `MPI_Type_commit` + `MPI_Type_free`).

### 3.3 Semantica: Blocking vs Non-Blocking, Sync vs Async

- **Blocking Send**: ritorna solo quando è **sicuro riutilizzare/modificare il buffer applicativo** di invio.
  - **ATTENZIONE**: NON garantisce che il destinatario abbia già ricevuto i dati! I dati potrebbero essere stati copiati in un **buffer di sistema** (asincrono / eager).
  - Un blocking send può essere **sincrono** (`MPI_Ssend`: aspetta conferma handshake che il receiver abbia postato la `Recv`) oppure **asincrono/standard** (`MPI_Send`: può bufferizzare per messaggi piccoli oppure bloccare come `Ssend` per messaggi grandi!).
- **Blocking Receive (`MPI_Recv`)**: ritorna solo quando i dati sono effettivamente arrivati nel buffer applicativo e pronti all'uso.
- **Non-Blocking (`MPI_Isend`, `MPI_Irecv`)**: ritornano **immediatamente** restituendo un `MPI_Request`, consentendo di sovrapporre computazione e comunicazione.
  - **Regola d'oro**: è **non sicuro** modificare il buffer di `Isend` o leggere il buffer di `Irecv` prima di aver completato l'operazione con `MPI_Wait` / `MPI_Waitall`.

| Primitiva | Semantica |
| :--- | :--- |
| `MPI_Send` | Blocking (può bufferizzare o bloccare), asincrono |
| `MPI_Isend` | Non-blocking, asincrono (usa `MPI_Request`) |
| `MPI_Ssend` | Blocking, **sincrono** (aspetta che il receiver avvii la ricezione) |
| `MPI_Recv` | Blocking |
| `MPI_Irecv` | Non-blocking (usa `MPI_Request`) |
| `MPI_Sendrecv` | Invia un messaggio e posta una receive bloccante prima di bloccare (**deadlock-free**) |
| `MPI_Wait` / `MPI_Waitall` | Attende il completamento di una o tutte le operazioni non-blocking |

### 3.4 Ordinamento (FIFO)
- MPI garantisce **ordine FIFO** tra una stessa coppia *(mittente S, destinatario R)* sullo stesso communicator/tag: se S invia `M1` poi `M2` a R, R riceverà `M1` prima di `M2`.
- Se un receiver posta due receive `R1` e `R2` che fanno match sullo stesso messaggio, `R1` riceve prima di `R2`.
- **Limite**: queste garanzie valgono **solo per chiamate dallo stesso thread** (mescolare MPI e multi-threading è complesso e raramente usato).

### 3.5 Deadlock & Come Evitarli (Domanda Classicissima!)
1. **Deadlock simmetrico (2 processi o anello)**:
   ```c
   // SBAGLIATO / UNSAFE!
   // Con MPI_Ssend: DEADLOCK CERTO.
   // Con MPI_Send: UNSAFE (funziona per array piccoli nel buffer di sistema, va in deadlock per array grandi!)
   MPI_Ssend(a, 10, MPI_INT, (rank + 1) % np, 1, MPI_COMM_WORLD);
   MPI_Recv(b, 10, MPI_INT, (rank - 1 + np) % np, 1, MPI_COMM_WORLD, &status);
   ```
2. **Deadlock da tag invertiti**:
   - Rank 0 fa `MPI_Ssend(tag=1)` poi `MPI_Ssend(tag=2)`.
   - Rank 1 fa `MPI_Recv(tag=2)` poi `MPI_Recv(tag=1)` → **Deadlock!**
3. **Tre soluzioni sicure e portabili**:
   - **Alternare l'ordine** (es. rank pari: `Send` → `Recv`; rank dispari: `Recv` → `Send`; oppure rank 0 inizia con `Send` e gli altri con `Recv` nel token ring).
   - **Non-blocking**: postare tutte le `MPI_Irecv` e `MPI_Isend`, fare eventuale lavoro locale, poi **`MPI_Waitall(n, reqs, stats)`** (vedi [`04_deadlock_and_fixes.c`](../mpi-lab-template/src/04_deadlock_and_fixes.c)).
   - **`MPI_Sendrecv`**: sostituisce la coppia Send + Recv in una chiamata atomica deadlock-free.

### 3.6 Ricezione Dinamica (Lunghezza Ignota)
Due strategie possibili:
1. **Due messaggi**: il mittente invia prima un `int` con la dimensione, poi il payload; il ricevente alloca il buffer con `malloc` e riceve il payload.
2. **`MPI_Probe` + `MPI_Get_count`** (un solo messaggio — vedi [`05_dynamic_probe.c`](../mpi-lab-template/src/05_dynamic_probe.c)):
   ```c
   MPI_Status status;
   int count;
   MPI_Probe(MPI_ANY_SOURCE, TAG, MPI_COMM_WORLD, &status);   // ispeziona senza estrarre
   MPI_Get_count(&status, MPI_INT, &count);                   // ricava il numero di elementi
   int *buf = malloc((size_t)count * sizeof(int));
   MPI_Recv(buf, count, MPI_INT, status.MPI_SOURCE, status.MPI_TAG,
            MPI_COMM_WORLD, MPI_STATUS_IGNORE);               // usa source & tag esatti dello status!
   ```
   > **Attenzione**: dopo `MPI_Probe(MPI_ANY_SOURCE, ...)`, passa **sempre** `status.MPI_SOURCE` e `status.MPI_TAG` alla `MPI_Recv`, altrimenti potresti estrarre un messaggio diverso arrivato nel frattempo!

---

## 4. Lezione 3 — Comunicazione Collettiva & Communicator (`MPI_03_collective.pdf`)

> **REGOLA FONDAMENTALE DELLE COLLETTIVE**: **TUTTI** i processi appartenenti al communicator devono invocare la primitiva collettiva (nello stesso ordine, con lo stesso `root` e tipi compatibili). Se anche un solo processo salta una collettiva (es. dentro un `if (rank == 0)`), il programma va in **DEADLOCK**!

### 4.1 Sincronizzazione: `MPI_Barrier`
```c
MPI_Barrier(MPI_COMM_WORLD);
```
Nessun processo può proseguire finché tutti i processi del communicator non hanno raggiunto la barriera.

### 4.2 Broadcast: `MPI_Bcast`
```c
MPI_Bcast(void *data, int count, MPI_Datatype datatype, int root, MPI_Comm comm);
```
- Chiamata sia dal `root` (che legge `data` e lo invia) sia dai receiver (che ricevono e riempiono `data`).

### 4.3 Reduce & Allreduce: `MPI_Reduce` / `MPI_Allreduce`
```c
MPI_Reduce(const void *send_data, void *recv_data, int count,
           MPI_Datatype datatype, MPI_Op op, int root, MPI_Comm comm);

MPI_Allreduce(const void *send_data, void *recv_data, int count,
              MPI_Datatype datatype, MPI_Op op, MPI_Comm comm);
```
- Riduce **elemento per elemento** (`count` elementi per processo → `count` elementi ridotti in `recv_data`).
- `MPI_Reduce` scrive `recv_data` **solo sul root** (sugli altri rank può essere `NULL`); `MPI_Allreduce` scrive il risultato **su tutti i processi**.
- **Operatori predefiniti**:
  - Aritmetici: `MPI_SUM`, `MPI_PROD`, `MPI_MAX`, `MPI_MIN`
  - Logici: `MPI_LAND`, `MPI_LOR`
  - Bitwise: `MPI_BAND`, `MPI_BOR`
  - Valore + Rank proprietario: `MPI_MAXLOC`, `MPI_MINLOC` (richiedono una coppia `{val, rank}`, es. `MPI_DOUBLE_INT` o `MPI_2INT`)
  - Custom: `MPI_Op_create(fn, commute, &op)` + `MPI_Op_free(&op)`.

### 4.4 Scatter & Gather (`MPI_Scatter`, `MPI_Gather`, `MPI_Scatterv`, `MPI_Gatherv`)
```c
MPI_Scatter(const void *send_data, int send_count, MPI_Datatype send_type,
            void *recv_data, int recv_count, MPI_Datatype recv_type,
            int root, MPI_Comm comm);

MPI_Gather(const void *send_data, int send_count, MPI_Datatype send_type,
           void *recv_data, int recv_count, MPI_Datatype recv_type,
           int root, MPI_Comm comm);
```
- **TRAPPOLA CLASSICISSIMA SU `send_count` / `recv_count`**:
  - In `MPI_Scatter`: `send_count` è il numero di elementi inviati **A OGNI SINGOLO PROCESSO** (di solito uguale a `recv_count`), **NON** la dimensione totale dell'array `send_data` (`N / size`, non `N`)!
  - In `MPI_Gather`: `recv_count` è il numero di elementi ricevuti **DA OGNI SINGOLO PROCESSO** (di solito uguale a `send_count`), **NON** la dimensione totale di `recv_data`!
- **Varianti a dimensione variabile (`MPI_Scatterv` / `MPI_Gatherv`)** — indispensabili quando $N$ non è divisibile per $P$ o quando ogni processo filtra un numero diverso di risultati (Exercise 6):
  ```c
  // Pattern 2-step per Gatherv (vedi 08_filter_gatherv.c):
  MPI_Gather(&local_count, 1, MPI_INT, recv_counts, 1, MPI_INT, 0, MPI_COMM_WORLD);
  if (rank == 0) {
      int offset = 0;
      for (int i = 0; i < size; i++) {
          displs[i] = offset;
          offset += recv_counts[i];
      }
      all_results = malloc((size_t)offset * sizeof(int));
  }
  MPI_Gatherv(local_buf, local_count, MPI_INT,
              all_results, recv_counts, displs, MPI_INT,
              0, MPI_COMM_WORLD);
  ```

### 4.5 Gruppi e Communicator Personalizzati
Permettono di restringere lo scope delle comunicazioni (specialmente collettive!) a sottoinsiemi di processi:
1. **Modo più semplice — `MPI_Comm_split`** (collettiva su `comm`):
   ```c
   MPI_Comm sub_comm;
   // Processi con lo stesso 'color' entrano nello stesso sub_comm, ordinati per 'key'.
   // Passa color = MPI_UNDEFINED per escludere un processo (riceverà MPI_COMM_NULL).
   MPI_Comm_split(MPI_COMM_WORLD, color, world_rank, &sub_comm);
   if (sub_comm != MPI_COMM_NULL) {
       // ... collettive solo dentro sub_comm ...
       MPI_Comm_free(&sub_comm);
   }
   ```
2. **Modo esplicito — `MPI_Comm_group` + `MPI_Group_incl` + `MPI_Comm_create`**:
   - Estrai il gruppo base con `MPI_Comm_group(MPI_COMM_WORLD, &world_group)`.
   - Crea un sotto-gruppo con `MPI_Group_incl(world_group, n, ranks_array, &sub_group)`.
   - Crea il communicator con `MPI_Comm_create(MPI_COMM_WORLD, sub_group, &sub_comm)` (i processi esclusi ricevono `MPI_COMM_NULL`).
   - Libera sempre `MPI_Comm_free` (solo se `!= MPI_COMM_NULL`) e `MPI_Group_free`.

---

## 5. Checklist Anti-Bug & Trappole d'Esame MPI (C)

1. **Modulo negativo in C**: `(rank - 1) % size` vale `-1` quando `rank == 0`! Usa **sempre** `(rank - 1 + size) % size`.
2. **Deadlock con `MPI_Send` su buffer grandi**: mai scrivere `Send` seguito da `Recv` su tutti i processi; usa `MPI_Isend`/`MPI_Irecv` + `MPI_Waitall`, oppure `MPI_Sendrecv`, oppure rompe la simmetria (pari/dispari o rank 0).
3. **Collettive dentro `if (rank == ...)`**: **MAI** chiamare `MPI_Bcast`, `MPI_Barrier`, `MPI_Reduce`, `MPI_Scatter`, `MPI_Gather`, `MPI_Comm_split` solo su un sottoinsieme di rank del communicator → deadlock immediato.
4. **`send_count` / `recv_count` in Scatter/Gather**: è sempre il conteggio **per singolo processo**, mai il totale.
5. **Aliasing dei buffer nelle collettive**: in `MPI_Reduce(buf, buf, ...)` o `MPI_Allreduce(buf, buf, ...)` non passare lo stesso puntatore sia come `sendbuf` sia come `recvbuf`! Usa due variabili separate (oppure `MPI_IN_PLACE` se espressamente supportato).
6. **Non toccare buffer di `Isend`/`Irecv` prima di `MPI_Wait`/`MPI_Waitall`**: causa race condition / dati corrotti.
7. **Seed `srand()` diverso per rank**: se chiami `srand(time(NULL))`, tutti i processi partiti nello stesso secondo genereranno **gli stessi numeri casuali**! Usa `srand((unsigned int)(time(NULL) + rank * 7919))`.
8. **Output buffering (`stdout`)**: l'ordine delle `printf` tra processi diversi è non deterministico; termina sempre le `printf` con `\n` (o chiama `fflush(stdout)` prima di una `MPI_Barrier` se vuoi separare le fasi).
9. **Memory management**: ricorda che solo `rank == 0` alloca `full_array` / `recv_counts` / `displs` se non servono agli altri; inizializzali a `NULL` sugli altri rank così `free(ptr)` è sempre sicuro.
10. **Non chiamare funzioni MPI prima di `MPI_Init` o dopo `MPI_Finalize`** (e non chiamare `MPI_Init` due volte).
