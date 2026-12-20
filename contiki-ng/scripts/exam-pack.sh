#!/usr/bin/env bash
set -euo pipefail

# ==============================================================================
# exam-pack.sh - Verifica, pulisce e crea l'archivio piatto per l'esame NSDS
# ==============================================================================

PROJ_DIR="."
GROUP_NUM=""
OUT_FILE=""
CLEAN_ONLY=0
STRICT=0
SKIP_CLEAN=0

usage() {
  cat <<'EOF'
Uso: exam-pack.sh [opzioni]

Opzioni:
  -d, --dir <dir>         Directory del progetto d'esame (default: .)
  -g, --group <XX>        Numero gruppo per contiking-groupXX.zip (es. 07)
  -o, --output <file>     Path custom dello zip di output
      --clean-only        Pulisce solo binari/build senza generare lo zip
      --skip-clean        Salta make clean e rimozione build
      --strict            Fallisce su qualsiasi warning (README, path assoluti .csc)
  -h, --help              Mostra questo messaggio

Cosa fa:
  1. Controlla README.md (placeholder XX / Student e conteggio parole <= 200)
  2. Controlla i file .csc affinche' usino [CONFIG_DIR]/ e non path assoluti
  3. Rimuove binari, obj_*, build/, *.native, *.cooja, *.sky, log COOJA
  4. Crea contiking-groupXX.zip piatto (senza sottocartelle), escludendo PDF/zip/script

Esempio:
  ./exam-pack.sh -d ~/contiki-ng/contiki-ng-exam -g 12
EOF
}

log_info() { printf '[INFO] %s\n' "$*"; }
log_warn() { printf '[WARN] %s\n' "$*" >&2; }
log_err()  { printf '[ERR]  %s\n' "$*" >&2; }

abs_path() {
  local p="$1"
  if command -v readlink >/dev/null 2>&1; then
    readlink -f "$p"
  else
    printf '%s/%s\n' "$(cd "$(dirname "$p")" && pwd)" "$(basename "$p")"
  fi
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    -d|--dir)      PROJ_DIR="${2:-}"; shift 2 ;;
    -g|--group)    GROUP_NUM="${2:-}"; shift 2 ;;
    -o|--output)   OUT_FILE="${2:-}"; shift 2 ;;
    --clean-only)  CLEAN_ONLY=1; shift ;;
    --skip-clean)  SKIP_CLEAN=1; shift ;;
    --strict)      STRICT=1; shift ;;
    -h|--help)     usage; exit 0 ;;
    *)             log_err "Opzione sconosciuta: $1"; usage; exit 1 ;;
  esac
done

if [[ ! -d "$PROJ_DIR" ]]; then
  log_err "Directory non trovata: $PROJ_DIR"
  exit 1
fi
PROJ_ABS="$(abs_path "$PROJ_DIR")"

WARNINGS=0
warn_check() {
  log_warn "$1"
  WARNINGS=$((WARNINGS + 1))
}

# 1. Estrai numero gruppo da README.md se non passato
if [[ -z "$GROUP_NUM" && -f "$PROJ_ABS/README.md" ]]; then
  DETECTED_GROUP="$(sed -nE 's/.*[Gg][Rr][Oo][Uu][Pp][[:space:]:#-]*([0-9]+).*/\1/p' "$PROJ_ABS/README.md" | head -n 1 || true)"
  if [[ -n "$DETECTED_GROUP" ]]; then
    GROUP_NUM="$DETECTED_GROUP"
    log_info "Numero gruppo rilevato da README.md: $GROUP_NUM"
  fi
fi

if [[ "$CLEAN_ONLY" -eq 0 && -z "$OUT_FILE" ]]; then
  if [[ -z "$GROUP_NUM" ]]; then
    log_err "Numero gruppo mancante: passa -g <XX> oppure compilalo in README.md."
    exit 1
  fi
  if [[ "$GROUP_NUM" =~ ^[0-9]$ ]]; then
    GROUP_NUM="0$GROUP_NUM"
  fi
  OUT_FILE="$PROJ_ABS/contiking-group${GROUP_NUM}.zip"
elif [[ -n "$OUT_FILE" && "${OUT_FILE:0:1}" != "/" ]]; then
  OUT_FILE="$PWD/$OUT_FILE"
fi

# 2. Validazione README.md
if [[ ! -f "$PROJ_ABS/README.md" ]]; then
  warn_check "README.md mancante in '$PROJ_ABS' (obbligatorio per la consegna)."
else
  if grep -qiE '\bGroup[[:space:]]+XX\b|\bStudent[[:space:]]+[123]\b|\[.*\.\.\.\]' "$PROJ_ABS/README.md"; then
    warn_check "README.md contiene ancora placeholder (es. 'Group XX', 'Student 1')."
  fi
  WORD_COUNT="$(wc -w < "$PROJ_ABS/README.md" | tr -d ' ')"
  log_info "README.md presente ($WORD_COUNT parole totali)."
  if [[ "$WORD_COUNT" -gt 220 ]]; then
    warn_check "README.md ha $WORD_COUNT parole (verifica che la descrizione resti <= 200 parole)."
  fi
fi

# 3. Validazione file .csc (path relativi [CONFIG_DIR] / [CONTIKI_DIR])
mapfile -t CSC_FILES < <(find "$PROJ_ABS" -maxdepth 1 -type f -name '*.csc' | sort)
if [[ "${#CSC_FILES[@]}" -eq 0 ]]; then
  warn_check "Nessun file .csc trovato in '$PROJ_ABS'."
else
  for csc in "${CSC_FILES[@]}"; do
    BAD_LINES="$(grep -nE '(/home/|/Users/|/mnt/|[A-Za-z]:\\)' "$csc" || true)"
    if [[ -n "$BAD_LINES" ]]; then
      warn_check "Path assoluto trovato in $(basename "$csc") (usa [CONFIG_DIR]/ o [CONTIKI_DIR]/):"
      printf '%s\n' "$BAD_LINES" >&2
    else
      log_info "Verifica .csc OK: $(basename "$csc")"
    fi
  done
fi

if [[ "$STRICT" -eq 1 && "$WARNINGS" -gt 0 ]]; then
  log_err "Modalita' --strict: $WARNINGS warning rilevati, annullo."
  exit 1
fi

# 4. Pulizia artefatti di build
if [[ "$SKIP_CLEAN" -eq 0 ]]; then
  log_info "Pulizia binari e artefatti in '$PROJ_ABS'..."
  if [[ -f "$PROJ_ABS/Makefile" ]]; then
    for tgt in native cooja sky; do
      make -C "$PROJ_ABS" TARGET="$tgt" clean >/dev/null 2>&1 || true
    done
  fi
  rm -rf "$PROJ_ABS"/obj_* "$PROJ_ABS"/build
  rm -f "$PROJ_ABS"/*.native "$PROJ_ABS"/*.cooja "$PROJ_ABS"/*.sky \
        "$PROJ_ABS"/*.map "$PROJ_ABS"/*.a "$PROJ_ABS"/*.o "$PROJ_ABS"/*.d \
        "$PROJ_ABS"/*.elf "$PROJ_ABS"/*.hex "$PROJ_ABS"/*.ihex \
        "$PROJ_ABS"/symbols.c "$PROJ_ABS"/symbols.h \
        "$PROJ_ABS"/COOJA.log "$PROJ_ABS"/COOJA.testlog
  log_info "Pulizia completata."
fi

if [[ "$CLEAN_ONLY" -eq 1 ]]; then
  exit 0
fi

# 5. Raccolta file per lo zip piatto (solo livello root di PROJ_ABS, esclusi pdf/zip/script/guida)
FILES_TO_PACK=()
while IFS= read -r -d '' f; do
  base="$(basename "$f")"
  case "$base" in
    *.pdf|*.PDF|*.zip|*.ZIP|*.sh|PRACTICE_GUIDE.md|.DS_Store|Thumbs.db|.git*)
      continue
      ;;
  esac
  FILES_TO_PACK+=("$f")
done < <(find "$PROJ_ABS" -maxdepth 1 -type f -print0 | sort -z)

if [[ "${#FILES_TO_PACK[@]}" -eq 0 ]]; then
  log_err "Nessun file da includere nello zip in '$PROJ_ABS'."
  exit 1
fi

rm -f "$OUT_FILE"

if command -v zip >/dev/null 2>&1; then
  zip -j "$OUT_FILE" "${FILES_TO_PACK[@]}" >/dev/null
elif command -v python3 >/dev/null 2>&1; then
  log_warn "Comando 'zip' non trovato: uso python3 zipfile come fallback."
  python3 - "$OUT_FILE" "${FILES_TO_PACK[@]}" <<'PY'
import os, sys, zipfile
out_path = sys.argv[1]
files = sys.argv[2:]
with zipfile.ZipFile(out_path, "w", compression=zipfile.ZIP_DEFLATED) as zf:
    for p in files:
        zf.write(p, arcname=os.path.basename(p))
PY
else
  log_err "Ne' 'zip' ne' 'python3' sono disponibili per creare l'archivio."
  exit 1
fi

log_info "Archivio creato: $OUT_FILE"
log_info "Contenuto archivio (struttura piatta verificata):"
if command -v unzip >/dev/null 2>&1; then
  unzip -l "$OUT_FILE"
elif command -v python3 >/dev/null 2>&1; then
  python3 -m zipfile -l "$OUT_FILE"
fi

if [[ "$WARNINGS" -gt 0 ]]; then
  log_warn "Completato con $WARNINGS warning: controllali prima della consegna."
fi
