# NSDS Contiki-NG

Questa cartella organizza il repository ufficiale del corso (`nsds-contiki-ng`), le slide delle lezioni, gli appunti d'esame, i template C pronti all'uso e i workspace dedicati a pratica ed Evaluation Lab per la parte di **Contiki-NG / IoT** del corso **Networked Software for Distributed Systems (NSDS)** al **Politecnico di Milano**.

---

## 📁 Struttura della Cartella

```text
contiki-ng/
├── README.md                                  # Questa guida (setup ambiente da Cheat Sheet v.0.7)
├── lectures/                                  # Slide ufficiali del corso (PDF 6.0–6.7)
│   ├── 6.0 - Contiki NG Cheat Sheet.pdf       # VM, VirtualBox, sorgenti, native, COOJA, Border Router, Mosquitto
│   ├── 6.1 - Introduction to IoT Software.pdf
│   ├── 6.2 - Contiki NG Protothreads.pdf
│   ├── 6.3 - Contiki NG COOJA.pdf
│   ├── 6.4 - Contiki NG Timers.pdf
│   ├── 6.5 - IoT Networking.pdf
│   ├── 6.6 - Contiki NG RPL.pdf
│   └── 6.7 - Contiki NG MQTT.pdf
├── notes/
│   └── ContikiNG_Lecture_Notes.md             # Appunti completi delle lezioni & cheatsheet d'esame
├── lab/                                       # Tracce & esami passati
│   ├── README.md
│   └── eval-24/                               # Evaluation Lab 2024 (Simple RPL Monitor)
├── contiki-ng-lab-template/                   # 4 template C riutilizzabili (Protothreads, Timers, RPL/UDP, MQTT)
│   ├── README.md
│   ├── 01_protothreads_events/
│   ├── 02_timers/
│   ├── 03_rpl_udp/
│   └── 04_mqtt_client/
├── contiki-ng-practice/                       # Temi d'esame passati (2022, 2023, 2024, 2025) + starter generico
├── contiki-ng-exam/                           # Workspace pulito pronto per l'Evaluation Lab
└── nsds-contiki-ng/                           # Fork privato del corso (bitbucket.org/neslabpolimi/nsds-contiki-ng) + submodules
```

---

## 🛠️ Setup Ambiente (Contiki-NG Cheat Sheet v.0.7)

> **Perché la VM 32-bit?** COOJA e MSPSim emulano in modo cycle-accurate le MCU MSP430 tramite JNI e la VM include la toolchain preconfigurata per hardware IoT reale e simulazione. **Non aggiornare la VM** (`apt upgrade` / `dist-upgrade`) per non rompere le dipendenze fissate dal corso.

### 1. Sorgenti Contiki-NG (già clonati sull'host!)
I sorgenti del fork privato del corso sono già stati clonati con line-ending Linux (`core.autocrlf=false`) e tutti i submodules (`tools/cooja`, `tools/cooja/mspsim`, `os/net/security/tinydtls`, ecc.) in:
- [`nsds-contiki-ng/`](./nsds-contiki-ng/) (`https://bitbucket.org/neslabpolimi/nsds-contiki-ng.git`)

### 2. VirtualBox, Extension Pack & VM (`Contiki-NG-NSDS`) — Stato Configurazione
- **Tutto installato, collegato e verificato**:
  - **VirtualBox `7.1.4`** + **Extension Pack `7.1.4`** (`Usable: true`).
  - **VM `Contiki-NG-NSDS`** importata da `tinyurl.com/ch54dpuf` (`Ubuntu 16.04 32-bit`, `2 CPU`, `2048 MB RAM`, rete `NAT`).
  - **Guest Additions `7.1.4`** installate (appunti bidirezionali e cartella condivisa attivi) — nel terminale Ubuntu si incolla con **`Ctrl + Shift + V`**.
  - **Cartella Condivisa** `contiki-ng` → `C:\Users\marco\Documents\GitHub\nsds\contiki-ng` montata in `/media/sf_contiki-ng` con link `~/contiki-ng` e utente `user` nel gruppo `vboxsf`.
  - **`openssh-server`** installato e configurato con chiave SSH (`~/.ssh/id_ed25519.pub`) e Port Forwarding `127.0.0.1:2222 → Guest :22` (accesso senza password da Windows).
  - **COOJA** compilato (`ant jar` completato con successo in `~/contiki-ng/nsds-contiki-ng/tools/cooja`) e **Mosquitto** attivo al boot (`:::1883`).
- **Credenziali VM**: **Username `user`**, **Password `user`**, **Sudo password `user`**.
- *(Opzionale per mote fisici USB, Slide 4)*: con VM spenta abilita USB 2.0 (`VBoxManage modifyvm "Contiki-NG-NSDS" --usbehci on`) e verifica che il Bluetooth non sia condiviso.

### 3. Nota rapida sull'uso quotidiano
- Se usi il terminale direttamente dentro la GUI della VM e non avevi ancora riavviato la VM dopo `usermod -aG vboxsf user`, riavvia una volta la VM (oppure usa SSH da Windows, dove `vboxsf` è già attivo!).
- Connessione SSH da PowerShell / VS Code:
  ```powershell
  .\contiki-ng\run-contiki.ps1 -Action ssh
  # oppure direttamente:
  ssh -p 2222 user@127.0.0.1
  ```

---

## ▶️ Workflow di Sviluppo & Test (Approccio Ibrido: Windows + WSL2 + VM)

### 0. Editing su Windows (sempre sincronizzato)
- Scrivi o modifichi il codice su Windows in [`contiki-ng-practice/`](./contiki-ng-practice/), [`contiki-ng-exam/`](./contiki-ng-exam/) o [`contiki-ng-lab-template/`](./contiki-ng-lab-template/) tramite VS Code / CLion (zero bisogno dell'editor dentro la VM).
- In VS Code seleziona in basso a destra la configurazione C/C++ **`Contiki-NG`** ([`.vscode/c_cpp_properties.json`](../.vscode/c_cpp_properties.json)) per abilitare l'IntelliSense su `contiki.h`, `rpl.h`, `mqtt.h`.
- Ogni salvataggio su Windows è visibile istantaneamente sia in **WSL2** (`/mnt/c/.../contiki-ng`) sia nella **VM** (`~/contiki-ng`).

### 1. Livello 1 — Test rapido `TARGET=native` in WSL2 (senza accendere la VM)
Ideale per verificare sintassi (`-Werror`), Protothreads, eventi e timer (`etimer` / `ctimer` / `rtimer`) in pochi secondi:
- **Da VS Code**: apri il file `.c` → `Ctrl+Shift+P → Tasks: Run Task` → **`Contiki-NG: Build & Run Current File (WSL2 native)`** (o `Build Current File Only` / `Clean Current Project`).
- **Da PowerShell** (usando [`run-contiki.ps1`](./run-contiki.ps1)):
  ```powershell
  .\contiki-ng\run-contiki.ps1 -Action run -Runner wsl -CFile .\contiki-ng\contiki-ng-practice\practice_node.c
  .\contiki-ng\run-contiki.ps1 -Action clean -Runner wsl -CFile .\contiki-ng\contiki-ng-practice\practice_node.c
  ```

### 2. Livello 2 — Simulazione Rete Wireless & RPL in COOJA (nella VM)
Quando devi testare più nodi, multi-hop, wireless o routing RPL/UDP:
1. **Avvia la VM e fai login (`user` / `user`)**:
   ```powershell
   .\contiki-ng\run-contiki.ps1 -Action vm-start
   ```
2. **Lancia COOJA nella finestra della VM** (o usa il task VS Code **`Contiki-NG: Launch COOJA in VM (SSH)`**):
   ```powershell
   .\contiki-ng\run-contiki.ps1 -Action cooja
   # equivalente manuale dentro la VM: cd ~/contiki-ng/nsds-contiki-ng/tools/cooja && ant run
   ```
3. **Dentro COOJA**:
   - *File → New simulation* (scegli modello radio, es. `UDGM: Distance Loss`, e `Random seed`).
   - *Motes → Add motes → Create new mote type → Cooja mote* (veloce) oppure *Sky mote* (emulazione MSP430 time-accurate con MSPSim).
   - Seleziona i `.c` dentro `~/contiki-ng/...` (es. `03_rpl_udp/udp_server_template.c` per il root e `udp_client_template.c` per i client) → **Compile** → **Create**.
   - Disponi i nodi in *Network*, premi **Start** e osserva i log in *Mote output* (puoi trascinare o spegnere nodi a runtime per testare cambi di parent RPL).
   - Salva sempre la simulazione con *File → Save simulation* (`.csc`) nella cartella del progetto.
4. *(Check opzionale via SSH)*: cross-compila per Sky (MSP430) o `native` dentro la VM con:
   ```powershell
   .\contiki-ng\run-contiki.ps1 -Action build -Runner vm -CFile .\contiki-ng\contiki-ng-exam\exam_node.c -Target sky
   ```

### 3. Livello 3 — Test End-to-End MQTT + RPL Border Router (COOJA + Mosquitto)
Mosquitto gira automaticamente al boot nella VM su `localhost:1883` e IPv6 `fd00::1:1883`:
1. In **COOJA** aggiungi:
   - Un **COOJA mote** con `~/contiki-ng/nsds-contiki-ng/examples/rpl-border-router/border-router.c`.
   - Uno o più **COOJA mote** con il tuo client MQTT (es. [`04_mqtt_client/mqtt_client_template.c`](./contiki-ng-lab-template/04_mqtt_client/mqtt_client_template.c)).
2. Sul mote Border Router: tasto destro → **Mote tools** → avvia **Serial Socket (SERVER)** (porta `60001`).
3. Imposta la velocità della simulazione al **100% (real time)** e premi **Start**.
4. Apri una shell SSH nella VM (`.\contiki-ng\run-contiki.ps1 -Action ssh`) e avvia il bridging verso `fd00::1/64`:
   ```bash
   cd ~/contiki-ng/nsds-contiki-ng/examples/rpl-border-router
   make TARGET=cooja connect-router-cooja
   ```
   *(Richiede password `sudo`: `user`.)*
5. In un secondo terminale SSH (`.\contiki-ng\run-contiki.ps1 -Action ssh`) debugga i topic con i client Mosquitto della VM (Slide 12–13):
   ```bash
   mosquitto_sub -h localhost -p 1883 -t '#' -v
   mosquitto_pub -h localhost -p 1883 -t 'iot/nsds/commands' -m 'ping'
   ```
   - *(Opzionale)* Per inoltrare i messaggi verso il broker pubblico `mqtt.neslab.it:3200`, aggiungi in `/etc/mosquitto/mosquitto.conf` e riavvia Mosquitto:
     ```text
     connection bridge-01
     address mqtt.neslab.it:3200
     topic # out 0
     topic # in 0
     ```

### 4. Pulizia, Consegna d'Esame e Spegnimento VM
- Prima di creare lo `.zip` di consegna (`contiking-groupXX.zip` con `README.md`, `.c`/`.h`/`Makefile` e `.csc`), rimuovi tutti i file compilati (`obj_*/`, `*.native`, `*.sky`, `*.cooja`, `COOJA.log`):
  ```powershell
  .\contiki-ng\run-contiki.ps1 -Action clean -Runner vm -CFile .\contiki-ng\contiki-ng-exam\exam_node.c -Target native
  .\contiki-ng\run-contiki.ps1 -Action clean -Runner vm -CFile .\contiki-ng\contiki-ng-exam\exam_node.c -Target sky
  ```
- Al termine della sessione di lavoro spegni la VM in modo pulito:
  ```powershell
  .\contiki-ng\run-contiki.ps1 -Action vm-stop
  ```

---

## 📚 Appunti & Template

- **Appunti Completi & Cheatsheet d'Esame**: [`notes/ContikiNG_Lecture_Notes.md`](./notes/ContikiNG_Lecture_Notes.md)
- **Guida al Ripasso & Analisi Tracce Passate (2022–2025)**: [`notes/ContikiNG_Exam_Review.md`](./notes/ContikiNG_Exam_Review.md)
- **Indice Template Pronti**: [`contiki-ng-lab-template/README.md`](./contiki-ng-lab-template/README.md)
- **Practice & Past Evaluation Lab**: [`lab/README.md`](./lab/README.md) e [`contiki-ng-practice/README.md`](./contiki-ng-practice/README.md)
- **Modulo d'Esame**: [`contiki-ng-exam/README.md`](./contiki-ng-exam/README.md)
