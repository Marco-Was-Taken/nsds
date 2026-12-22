# Tokenizzazione di Stringhe, Parsing & Regex in JavaScript — Cheatsheet d'Esame (Node-RED / NSDS)

Guida operativa autonoma pensata per consultazione rapida nei laboratori ed esami **Node-RED / Telegram Bot (NSDS)**, focalizzata su come pulire, spezzare, validare ed estrarre dati da stringhe in JavaScript senza cadere nelle trappole più comuni.

> **Regola fondamentale di JavaScript**: tutte le stringhe sono **immutabili**. Nessun metodo modifica mai la stringa originale; ogni metodo restituisce una **nuova stringa**, un **array**, un **booleano** o un **numero**.

---

## 1. Matrice Decisionale: Quale Approccio Usare?

| Tipo di Input (Esempio) | Approccio Consigliato | Risultato |
| :--- | :--- | :--- |
| Frase naturale con punteggiatura / apostrofi (`"What's the wind in Milan?"`) | `raw.toLowerCase().match(/[a-z0-9]+/g) \|\| []` | `["what", "s", "the", "wind", "in", "milan"]` |
| Frase naturale preservando **maiuscole** (`"My name is Luca!"`) | `raw.match(/[A-Za-z0-9]+/g) \|\| []` | `["My", "name", "is", "Luca"]` |
| Testo italiano con **accenti** (`"Città: Forlì, 12°C"`) | `raw.match(/[\p{L}\p{N}]+/gu) \|\| []` | `["Città", "Forlì", "12"]` |
| Comando posizionale con **città multi-parola** (`"QUERY New York US"`) | `raw.trim().split(/\s+/)` + `.slice(1, -1).join(" ")` | `cmd="query"`, `city="New York"`, `country="US"` |
| Pattern fisso con estrazione diretta (`"My name is Luca!"`) | `raw.match(/^my\s+name\s+is\s+([A-Za-zÀ-ÿ0-9\s]+?)[!?.]*$/i)` | `match[1] = "Luca"` |
| Riga CSV / delimitatori fissi (`"  Mario , Rossi , 25 "`) | `line.split(",").map(s => s.trim())` | `["Mario", "Rossi", "25"]` |
| File di testo letto con `file in` (righe `\n` / `\r\n`) | `content.split(/\r?\n/).map(l => l.trim()).filter(Boolean)` | `["Luca", "Marco", "Anna"]` |
| Espressioni / Mini-Lexer con tipo del token (`"x + 12 * 3"`) | Loop con `regex.exec(input)` | `[{type:"WORD", value:"x"}, {type:"OPERATOR", value:"+"}, ...]` |

---

## 2. Sicurezza dell'Input & Pre-processing (Step 0 Obbligatorio)

### 2.1 Proteggersi da Input Non-Stringa (Telegram / Node-RED)
Su Telegram un utente può inviare **sticker, foto, audio o posizioni**: in quei casi `msg.payload.content` è `undefined`, `null`, un oggetto o un `Buffer`. Chiamare `.toLowerCase()` o `.trim()` senza controllo fa crashare il nodo `function` con `TypeError`.

```js
// Sempre come prima riga del nodo function!
const raw = typeof msg.payload?.content === "string" ? msg.payload.content : "";
```

### 2.2 Metodi di Pulizia e Normalizzazione

| Metodo | Cosa fa | Esempio |
| :--- | :--- | :--- |
| `.trim()` | Rimuove spazi, tab e newline all'inizio e alla fine | `"  ciao \n".trim()` → `"ciao"` |
| `.trimStart()` / `.trimEnd()` | Rimuove spazi solo a sinistra o solo a destra | `"  ciao  ".trimEnd()` → `"  ciao"` |
| `.toLowerCase()` / `.toUpperCase()` | Uniforma maiuscole/minuscole (essenziale per confronti) | `"Milano".toLowerCase()` → `"milano"` |
| `.replace(pattern, repl)` | Sostituisce la **prima** occorrenza (o **tutte** con `/g`) | `"a-b-c".replace(/-/g, " ")` → `"a b c"` |
| `.replaceAll(sub, repl)` | Sostituisce **tutte** le occorrenze di una sottostringa | `"1,2,3".replaceAll(",", ".")` → `"1.2.3"` |
| `.replace(/\s+/g, " ")` | Collassa spazi multipli, tab e newline in un singolo spazio | `"a   b\t\nc".replace(/\s+/g, " ")` → `"a b c"` |
| `.replace(/[’‘]/g, "'")` | Normalizza apostrofi curvi tipici di iOS/Telegram | `"What’s".replace(/[’‘]/g, "'")` → `"What's"` |

---

## 3. I 4 Approcci di Tokenizzazione (In Dettaglio)

### Approccio 1 — `.trim().split(/\s+/)` (Delimitatori & Posizioni)
Ideale quando il comando ha una **struttura posizionale nota** (es. `COMANDO arg1 arg2 ...`) e vuoi mantenere le maiuscole originali (es. nomi di città/persone).

```js
const raw = "   QUERY   New   York   US  ";
const trimmed = raw.trim();
const tokens = trimmed ? trimmed.split(/\s+/) : [];
// tokens = ["QUERY", "New", "York", "US"]

const command = (tokens[0] || "").toLowerCase(); // "query"
const city    = tokens.slice(1, -1).join(" ");   // "New York"
const country = tokens[tokens.length - 1];       // "US"
```

- **Perché `trimmed ? trimmed.split(/\s+/) : []`?** Perché `"".split(/\s+/)` restituisce `[""]` (array di lunghezza **1**, non `0`!).
- **Perché `/\s+/` e non `" "`?** Perché `"a   b".split(" ")` produce `["a", "", "", "b"]`, mentre `/\s+/` collassa qualsiasi sequenza di spazi, tab o newline.
- **Limite**: la punteggiatura resta attaccata alle parole (`"Luca!"` resta `"Luca!"`, `"Milan?"` resta `"Milan?"`).

---

### Approccio 2 — `.match()` con Regex (Tokenizzazione Pulita)
Ideale per **linguaggio naturale** o testi sporchi con punteggiatura (`?`, `!`, `,`, `.`, `'`, `’`, `#`): estrae solo ciò che corrisponde al pattern, scartando tutto il resto.

```js
// A) Parole e numeri ASCII in minuscolo (standard per parser Telegram)
const raw = "What's the wind forecast in Milan in 2 days?!";
const tokens = raw.toLowerCase().match(/[a-z0-9]+/g) || [];
// ["what", "s", "the", "wind", "forecast", "in", "milan", "in", "2", "days"]

// B) Preservare maiuscole/minuscole (es. per estrarre nomi propri puliti)
const greeting = "My name is Luca!";
const tokensCase = greeting.match(/[A-Za-z0-9]+/g) || [];
// ["My", "name", "is", "Luca"]  -> il "!" finale è già sparito!

// C) Supporto completo lettere accentate italiane / Unicode (flag 'u')
const testoIT = "Temperatura a Forlì: 14°C!";
const tokensIT = testoIT.match(/[\p{L}\p{N}]+/gu) || [];
// ["Temperatura", "a", "Forlì", "14", "C"]

// D) Tenere ANCHE i simboli di punteggiatura come token separati
const prezzo = "Prezzo: 42 euro! (sconto 10%)";
const tokensFull = prezzo.match(/\w+|[^\s\w]/g) || [];
// ["Prezzo", ":", "42", "euro", "!", "(", "sconto", "10", "%", ")"]
```

**Anatomia di `raw.toLowerCase().match(/[a-z0-9]+/g) || []`:**
1. `raw.toLowerCase()` → converte tutto in minuscolo, così `[a-z]` copre ogni lettera.
2. `[a-z0-9]` → *character set*: accetta una lettera `a–z` oppure una cifra `0–9`.
3. `+` → quantificatore "1 o più": raggruppa caratteri consecutivi in un'unica parola/numero.
4. `g` → flag *global*: restituisce **tutti** i token della stringa, non solo il primo.
5. `|| []` → **rete di sicurezza obbligatoria**: se la stringa non contiene match (es. `""` o `"😀😀"`), `.match()` ritorna **`null`**, non `[]`!

---

### Approccio 3 — Estrazione Strutturata con Gruppi di Cattura `(...)`
Quando la frase ha uno schema preciso e vuoi estrarre uno o più campi direttamente (senza dover ricostruire indici a mano), usa `.match()` **senza** flag `g` oppure `.matchAll()` **con** flag `g`:

```js
// A) Singolo match con gruppi di cattura (SENZA /g)
const msgText = "  My name is Gian Luca!  ";
const m = msgText.trim().match(/^my\s+name\s+is\s+([A-Za-zÀ-ÿ0-9\s]+?)[!?.]*$/i);
if (m) {
    const fullName = m[1].trim(); // "Gian Luca" (m[0] è l'intero match, m[1] il 1° gruppo)
}

// B) Estrarre anno, mese, giorno da una data ISO
const d = "2026-11-22 12:00:00".match(/(\d{4})-(\d{2})-(\d{2})/);
// d[1] = "2026", d[2] = "11", d[3] = "22"

// C) Tutti i match CON i rispettivi gruppi di cattura (.matchAll richiede /g!)
const pairs = "temp=21.5 hum=60 pm10=18";
for (const match of pairs.matchAll(/(\w+)=([\d.]+)/g)) {
    // match[1] = chiave ("temp"), match[2] = valore ("21.5")
}
```

---

### Approccio 4 — Mini-Lexer Tipizzato (`regex.exec()` in Loop)
Quando serve classificare ogni token per **tipo** (`NUMBER`, `WORD`, `OPERATOR`):

```js
function tokenize(input) {
    const regex = /\s*(?:(\d+(?:\.\d+)?)|([a-zA-Z]+)|([+\-*/()]))\s*/g;
    const tokens = [];
    let match;

    while ((match = regex.exec(input)) !== null) {
        if (match[1])      tokens.push({ type: "NUMBER",   value: Number(match[1]) });
        else if (match[2]) tokens.push({ type: "WORD",     value: match[2] });
        else if (match[3]) tokens.push({ type: "OPERATOR", value: match[3] });
    }
    return tokens;
}
// tokenize("x + 12.5 * 3")
// -> [{type:"WORD", value:"x"}, {type:"OPERATOR", value:"+"}, {type:"NUMBER", value:12.5}, ...]
```

---

## 4. Ricerca, Slicing & Iterazione sui Token

### 4.1 Ricerca e Slicing su Stringhe
- **Controlli booleani**: `.includes(sub)`, `.startsWith(prefix)`, `.endsWith(suffix)`
- **Posizione**: `.indexOf(sub)` (primo indice, o `-1` se assente), `.lastIndexOf(sub)`
- **Slicing** — preferisci **`.slice(start, end)`** a `.substring(start, end)` perché supporta gli indici negativi e non inverte silenziosamente i parametri:
  ```js
  const s = "2026-11-22T18:30:00Z";
  s.slice(0, 10);  // "2026-11-22" (solo la data ISO)
  s.slice(11, 16); // "18:30"
  s.slice(-1);     // "Z" (ultimo carattere)
  ```
- **Attenzione al taglio a indice fisso (es. `substring(11)`)**:
  - `"My name is Luca!".substring(11)` → `"Luca!"` (lascia il `!` finale; inoltre se l'utente scrive due spazi `"My name is  Luca"` o `"my name is Luca"`, `.startsWith("My name is")` fallisce o lascia spazi!).
  - Meglio abbinare sempre `.trim()` o usare regex / tokenizzazione.

### 4.2 Cercare e Iterare nell'Array di Token
```js
const tokens = ["what", "s", "the", "wind", "in", "milan"];

// 1. Verifica presenza (più pulito di un ciclo manuale)
const hasMilan = tokens.includes("milan") || tokens.includes("milano");

// 2. Verifica se almeno un token soddisfa una lista/condizione
const hasWind = tokens.some(t => ["wind", "vento", "breeze"].includes(t));

// 3. Trova il primo numero presente nei token
const numTok = tokens.find(t => /^\d+$/.test(t));

// 4. Iterazione corretta sui VALORI: usare sempre "for ... of" (MAI "for ... in"!)
for (const tok of tokens) {
    // tok è "what", "s", "the", ...
}
```

---

## 5. Prontuario Rapido Regex in JavaScript

### 5.1 Creazione e Flag
```js
const fissa    = /\d+/g;                               // Sintassi letterale (consigliata)
const dinamica = new RegExp("\\b" + city + "\\b", "i"); // Costruttore: raddoppiare i backslash!
```

| Flag | Nome | Comportamento |
| :--- | :--- | :--- |
| `g` | Global | Trova **tutte** le occorrenze, non si ferma alla prima |
| `i` | Ignore case | Case-insensitive (`a` = `A`) |
| `m` | Multiline | `^` e `$` matchano inizio/fine di **ogni riga** |
| `u` | Unicode | Abilita `\p{L}` (tutte le lettere accentate), `\p{N}` (cifre) ed emoji |

### 5.2 Sintassi Essenziale

| Categoria | Pattern | Significato | Esempio |
| :--- | :--- | :--- | :--- |
| **Classi** | `\d` / `\D` | Cifra `0–9` / Non cifra | `/\d+/` → `"42"` |
| | `\w` / `\W` | Lettera ASCII, cifra o `_` / Tutto il resto | `/\w+/g` |
| | `\s` / `\S` | Spazio, tab, newline / Non spazio | `.split(/\s+/)` |
| | `.` | Qualsiasi carattere tranne `\n` (`\.` = punto letterale) | `/\d+\.\d+/` → `"3.14"` |
| **Quantificatori** | `+` / `*` / `?` | `1+` volte / `0+` volte / `0` o `1` volta (opzionale) | `/colou?r/` |
| | `{n}` / `{min,max}` | Esattamente `n` / tra `min` e `max` volte | `/\d{4}/` → `"2026"` |
| | `+?` / `*?` | Quantificatore **non-greedy** (prende il minimo possibile) | `/(.+?)[!.]?$/` |
| **Ancore** | `^` / `$` | Inizio stringa / Fine stringa | `/^report$/i` |
| | `\b` | Confine di parola (*word boundary*) | `/\brome\b/i` (non matcha `"chrome"`) |
| **Set & Gruppi** | `[abc]` / `[^abc]` | Uno tra `a,b,c` / Qualsiasi **tranne** `a,b,c` | `/[^0-9]+/g` |
| | `(abc)` / `(?:abc)` | Gruppo di cattura / Non catturante | `/(\d+)-(\d+)/` |
| | `a\|b` | Alternativa `a` OPPURE `b` | `/milan\|milano/i` |

> **Regole d'oro sulle parentesi quadre `[...]`**:
> - `[...]` rappresenta sempre **un singolo carattere** (per più caratteri aggiungi `+`, `*`, `{n}`).
> - `^` nega il set **solo se è il primo carattere** (`[^0-9]`); altrove (`[a^b]`) è il carattere letterale `^`.
> - Dentro `[...]`, simboli come `.`, `?`, `!`, `+`, `*` perdono il significato speciale e vengono cercati letteralmente. Per il trattino `-` letterale, mettilo in fondo: `[a-z-]`.

### 5.3 I 4 Metodi Principali con Regex
```js
const s = "Ordine #1042: 85 euro";

/\d+/.test(s);                  // true              (controllo booleano)
s.match(/\d+/g);                // ["1042", "85"]    (array di tutti i match, o null)
s.replace(/\d+/g, "XXX");       // "Ordine #XXX: XXX euro"
"a, b; c".split(/[,;]\s*/);     // ["a", "b", "c"]   (split su più delimitatori)
```

---

## 6. Conversione dei Token (Numeri, CSV, File di Log, JSON)

### 6.1 Da Stringa a Numero
| Metodo | Comportamento | Esempio | Trappola |
| :--- | :--- | :--- | :--- |
| `Number(str)` | Converte l'**intera** stringa; caratteri extra → `NaN` | `Number("42")` → `42` \| `Number("42px")` → `NaN` | **`Number("") === 0`** e **`Number("  ") === 0`**! |
| `parseInt(str, 10)` | Legge un intero dall'inizio e ignora il resto | `parseInt("42px", 10)` → `42` | Specificare sempre la base `10`! |
| `parseFloat(str)` | Legge un decimale dall'inizio (punto `.`) | `parseFloat("3.14C")` → `3.14` | Non accetta la virgola `"3,14"` (fare `.replace(",", ".")`) |

```js
// Validazione numerica sicura di un token
function toNumberOrNull(str) {
    if (typeof str !== "string" || str.trim() === "") return null;
    const n = Number(str.trim());
    return Number.isNaN(n) ? null : n; // MAI scrivere n === NaN (è sempre false!)
}
```

### 6.2 Righe di File, CSV, `chiave=valore` e JSON
```js
// 1) Righe di un file letto con "file in" (compatibile Windows \r\n e Linux \n)
const lines = content.split(/\r?\n/).map(l => l.trim()).filter(Boolean);

// 2) Riga CSV con spazi sporchi
const [nome, cognome, etaStr] = "  Mario , Rossi , 25 ".split(",").map(s => s.trim());
const eta = Number(etaStr);

// 3) Coppie chiave=valore (es. "city=Milan&days=2&unit=C")
const params = Object.fromEntries(
    query.split("&").filter(Boolean).map(pair => pair.split("=").map(s => s.trim()))
);

// 4) JSON sempre protetto da try...catch
try {
    const obj = JSON.parse(rawJson);
} catch (err) {
    node.error("JSON non valido: " + err.message, msg);
    return null;
}
```

---

## 7. Ricettario Pronto per Esami Node-RED (Copy-Paste)

### Pattern A — Frasi Naturali con Sinonimi e Ordine Libero (Weather & Wind Bot)
```js
const raw = typeof msg.payload?.content === "string" ? msg.payload.content : "";
const tokens = raw.toLowerCase().match(/[a-z0-9]+/g) || [];

let city = null;
if (tokens.includes("milan") || tokens.includes("milano")) city = "Milano";
else if (tokens.includes("rome") || tokens.includes("roma")) city = "Rome";

// Controllare "wind" PRIMA di "forecast" (altrimenti "wind forecast" finisce in weather!)
let queryType = null;
if (tokens.includes("wind")) queryType = "wind";
else if (tokens.includes("weather") || tokens.includes("forecast")) queryType = "weather";

let days = -1;
if (tokens.includes("tomorrow") || tokens.includes("one") || tokens.includes("1")) days = 1;
else if (tokens.includes("two") || tokens.includes("2")) days = 2;

if (!city || !queryType || days === -1) return [null, null, msg]; // fallback
```

### Pattern B — Comandi Strutturati con Argomenti Multi-Parola (`QUERY New York US` / `TRACK` / `REPORT`)
```js
const raw = typeof msg.payload?.content === "string" ? msg.payload.content.trim() : "";
const tokens = raw ? raw.split(/\s+/) : [];
const command = (tokens[0] || "").toLowerCase();

const isQueryOrTrack = tokens.length >= 3 && ["query", "track"].includes(command);
const isReport       = tokens.length === 1 && command === "report";

if (!isQueryOrTrack && !isReport) {
    msg.payload.message = "I don't get what you're asking...";
    return [null, msg];
}

// Preserva maiuscole e nomi composti ("New York", "Reggio Emilia", "San Francisco")
const city    = tokens.slice(1, -1).join(" ");
const country = tokens[tokens.length - 1];
```

### Pattern C — Estrazione Nome Utente Pulito (`"My name is Luca!"` → `"Luca"`)
```js
const raw = typeof msg.payload?.content === "string" ? msg.payload.content.trim() : "";
const tokens = raw.match(/[A-Za-z0-9]+/g) || [];

if (
    tokens.length === 4 &&
    tokens[0].toLowerCase() === "my" &&
    tokens[1].toLowerCase() === "name" &&
    tokens[2].toLowerCase() === "is"
) {
    const userName = tokens[3]; // "Luca" (maiuscola preservata, "!" rimosso)
    // ...
}
```
*(Per supportare anche nomi composti come `"My name is Gian Luca!"`, usa il regex dell'Approccio 3: `raw.match(/^my\s+name\s+is\s+([A-Za-zÀ-ÿ0-9\s]+?)[!?.]*$/i)`.)*

### Pattern D — Deduplicazione Case-Insensitive da File di Log
```js
const content = (!msg.error && typeof msg.payload === "string") ? msg.payload : "";
const existing = content.split(/\r?\n/).map(l => l.trim().toLowerCase()).filter(Boolean);
const candidate = String(msg.userName || "").trim();

if (candidate && !existing.includes(candidate.toLowerCase())) {
    return { topic: msg.topic, payload: candidate }; // nuovo -> scrivi su file
}
return null; // già presente -> ignora
```

---

## 8. Top 10 Trappole d'Esame sulla Tokenizzazione in JS

| # | Errore / Sintomo | Causa | Soluzione Corretta |
| :--- | :--- | :--- | :--- |
| 1 | `TypeError: Cannot read properties of null` su `.match()` | `.match(...)` restituisce **`null`** se non trova nulla | Aggiungi sempre **`\|\| []`** |
| 2 | Il ciclo `for` stampa `"0"`, `"1"`, `"2"` invece delle parole | Hai scritto `for (let tok in tokens)` | Usa **`for (const tok of tokens)`** oppure `tokens.includes(...)` |
| 3 | `.trim()` non divide la frase in parole | `.trim()` ritorna una **stringa**, non un array | Combina con `.split(/\s+/)` o `.match(...)` |
| 4 | Elementi `""` nell'array su input vuoto o spazi doppi | `"".split(/\s+/)` → `[""]` e `"a  b".split(" ")` → `["a","","b"]` | `raw.trim() ? raw.trim().split(/\s+/) : []` |
| 5 | `"QUERY New York US"` viene rifiutata | Controllo rigido `tokens.length === 3` | Usa `tokens.length >= 3`, `city = tokens.slice(1, -1).join(" ")`, `country = tokens.at(-1)` |
| 6 | `"Hello luca!"` tutto minuscolo | Hai fatto `raw.toLowerCase()` **prima** di estrarre il nome | Estrai preservando il case (`raw.match(/[A-Za-z0-9]+/g)`) e fai `.toLowerCase()` solo sui confronti |
| 7 | `"Hello Luca!!"` con doppio punto esclamativo | `msg.payload.content.substring(11)` non rimuove la punteggiatura finale | Usa regex `match(/^my\s+name\s+is\s+(.+?)[!?.]*$/i)` o `match(/[A-Za-z0-9]+/g)` |
| 8 | `"wind forecast"` classificata come `weather` | Controllato `tokens.includes("forecast")` prima di `"wind"` | Controlla sempre i termini **più specifici** (`"wind"`) prima di quelli generici (`"forecast"`) |
| 9 | `Number("")` passa la validazione come `0` | In JS `Number("") === 0` e `Number("   ") === 0` (non `NaN`!) | Controlla `str.trim() !== ""` prima di `Number(str)` e verifica con `Number.isNaN(n)` |
| 10 | Crash quando su Telegram arriva uno sticker o una foto | `msg.payload.content` non è una stringa | Inizia sempre con `const raw = typeof msg.payload?.content === "string" ? msg.payload.content : "";` |
