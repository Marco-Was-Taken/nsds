#!/usr/bin/env bash
set -euo pipefail

# ==============================================================================
# cooja-run.sh - Pre-compila il progetto Contiki-NG e avvia COOJA rapidamente
# ==============================================================================

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEFAULT_CONTIKI="$(cd "$SCRIPT_DIR/.." && pwd)/nsds-contiki-ng"

PROJ_DIR="."
CSC_FILE=""
TARGET="auto"
NO_BUILD=0
CLEAN_FIRST=0
NOGUI=0
NO_SIM=0
USE_ANT=0
SEED=""
CONTIKI_DIR=""
DRY_RUN=0

usage() {
  cat <<'EOF'
Uso: cooja-run.sh [opzioni] [file.csc]

Opzioni:
  -d, --dir <dir>         Directory del progetto (default: .)
  -c, --csc <file.csc>    File simulazione COOJA (default: auto-detect *.csc in dir)
  -t, --target <target>   Target build: auto | cooja | sky (default: auto da .csc)
      --no-build          Salta make prima di avviare COOJA
      --clean             Esegue make clean prima di compilare
      --nogui             Avvia COOJA headless (-nogui=<csc>)
      --no-sim            Avvia COOJA senza caricare simulazioni
      --seed <num>        Imposta -random-seed=<num> in COOJA
      --use-ant           Usa 'ant run' invece dell'avvio diretto Java
      --contiki <dir>     Directory Contiki-NG (default: auto ../nsds-contiki-ng)
      --dry-run           Stampa i comandi senza eseguirli
  -h, --help              Mostra questo messaggio

Esempi:
  ./cooja-run.sh -d ~/contiki-ng/contiki-ng-exam
  ./cooja-run.sh -c ~/contiki-ng/contiki-ng-practice/2023/rpl-udp-cooja.csc
  ./cooja-run.sh --no-sim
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
    -c|--csc)      CSC_FILE="${2:-}"; shift 2 ;;
    -t|--target)   TARGET="${2:-}"; shift 2 ;;
    --no-build)    NO_BUILD=1; shift ;;
    --clean)       CLEAN_FIRST=1; shift ;;
    --nogui)       NOGUI=1; shift ;;
    --no-sim)      NO_SIM=1; shift ;;
    --use-ant)     USE_ANT=1; shift ;;
    --seed)        SEED="${2:-}"; shift 2 ;;
    --contiki)     CONTIKI_DIR="${2:-}"; shift 2 ;;
    --dry-run)     DRY_RUN=1; shift ;;
    -h|--help)     usage; exit 0 ;;
    -*)            log_err "Opzione sconosciuta: $1"; usage; exit 1 ;;
    *)
      if [[ -z "$CSC_FILE" ]]; then
        CSC_FILE="$1"
        shift
      else
        log_err "Argomento inatteso: $1"
        usage
        exit 1
      fi
      ;;
  esac
done

case "$TARGET" in
  auto|cooja|sky) ;;
  *) log_err "Target non valido: $TARGET (usa auto, cooja o sky)"; exit 1 ;;
esac

if [[ -n "$SEED" && ! "$SEED" =~ ^[0-9]+$ ]]; then
  log_err "--seed deve essere un intero non negativo (ricevuto: $SEED)"
  exit 1
fi

# Risolvi Contiki-NG root
if [[ -z "$CONTIKI_DIR" ]]; then
  if [[ -n "${CONTIKI:-}" && -f "$CONTIKI/tools/cooja/build.xml" ]]; then
    CONTIKI_DIR="$CONTIKI"
  else
    CONTIKI_DIR="$DEFAULT_CONTIKI"
  fi
fi

if [[ ! -f "$CONTIKI_DIR/tools/cooja/build.xml" ]]; then
  log_err "COOJA build.xml non trovato in '$CONTIKI_DIR/tools/cooja'."
  log_err "Specifica il path con --contiki <dir>."
  exit 1
fi
CONTIKI_ABS="$(abs_path "$CONTIKI_DIR")"

if [[ ! -d "$PROJ_DIR" ]]; then
  log_err "Directory progetto non trovata: $PROJ_DIR"
  exit 1
fi
PROJ_ABS="$(abs_path "$PROJ_DIR")"

# Risolvi file .csc se non --no-sim
CSC_ABS=""
if [[ "$NO_SIM" -eq 0 ]]; then
  if [[ -n "$CSC_FILE" ]]; then
    if [[ -f "$CSC_FILE" ]]; then
      CSC_ABS="$(abs_path "$CSC_FILE")"
    elif [[ -f "$PROJ_ABS/$CSC_FILE" ]]; then
      CSC_ABS="$(abs_path "$PROJ_ABS/$CSC_FILE")"
    else
      log_err "File .csc non trovato: $CSC_FILE"
      exit 1
    fi
    if [[ "$PROJ_DIR" == "." ]]; then
      PROJ_ABS="$(dirname "$CSC_ABS")"
    fi
  else
    mapfile -t FOUND_CSCS < <(find "$PROJ_ABS" -maxdepth 1 -type f -name '*.csc' | sort)
    if [[ "${#FOUND_CSCS[@]}" -eq 0 ]]; then
      if [[ "$NOGUI" -eq 1 ]]; then
        log_err "Nessun file .csc trovato in '$PROJ_ABS' (obbligatorio in modalita' --nogui)."
        exit 1
      fi
      log_warn "Nessun file .csc trovato in '$PROJ_ABS': apro COOJA vuoto."
      log_warn "Crea una simulazione in COOJA (o con 'New & Open COOJA Sim') e salvala in questa cartella."
      NO_SIM=1
    elif [[ "${#FOUND_CSCS[@]}" -gt 1 ]]; then
      log_warn "Trovati piu' file .csc in '$PROJ_ABS', uso il primo: $(basename "${FOUND_CSCS[0]}")"
      for f in "${FOUND_CSCS[@]}"; do
        printf '  - %s\n' "$(basename "$f")" >&2
      done
      CSC_ABS="$(abs_path "${FOUND_CSCS[0]}")"
    else
      CSC_ABS="$(abs_path "${FOUND_CSCS[0]}")"
    fi
  fi
fi

# Rileva target build dal .csc se auto
BUILD_TARGET="$TARGET"
if [[ "$BUILD_TARGET" == "auto" ]]; then
  if [[ -n "$CSC_ABS" ]] && grep -qE 'SkyMoteType|TARGET=sky|\.sky</firmware>' "$CSC_ABS"; then
    BUILD_TARGET="sky"
  else
    BUILD_TARGET="cooja"
  fi
fi

# Assicura JAVA_HOME anche in shell SSH non-login (necessario per compilare Cooja motes via JNI)
if [[ -z "${JAVA_HOME:-}" ]] && command -v javac >/dev/null 2>&1; then
  export JAVA_HOME="$(dirname "$(dirname "$(readlink -f "$(command -v javac)")")")"
fi

# Workaround bug noto di VirtualBox vboxsf: GNU objcopy va in segfault (Error 139)
# modificando in-place file .a/.o sulla cartella condivisa /media/sf_* (causando
# "undefined symbol: log_printf" in COOJA). Il wrapper copia su /tmp (ext4), esegue
# il vero objcopy e ricopia il risultato.
if [[ "$PROJ_ABS" == /media/sf_* ]] && command -v objcopy >/dev/null 2>&1; then
  REAL_OBJCOPY="$(command -v objcopy)"
  WRAP_DIR="/tmp/cooja-vboxsf-bin"
  mkdir -p "$WRAP_DIR"
  cat > "$WRAP_DIR/objcopy" <<EOF
#!/usr/bin/env bash
set -euo pipefail
REAL_BIN="$REAL_OBJCOPY"
ARGS=("\$@")
LAST_IDX=\$((\${#ARGS[@]} - 1))
if [[ "\$LAST_IDX" -ge 0 ]]; then
  LAST_ARG="\${ARGS[\$LAST_IDX]}"
  if [[ -f "\$LAST_ARG" ]]; then
    ABS_ARG="\$(readlink -f "\$LAST_ARG" 2>/dev/null || printf '%s' "\$LAST_ARG")"
    if [[ "\$ABS_ARG" == /media/sf_* ]]; then
      TMP_F="\$(mktemp /tmp/cooja-objcopy.XXXXXX)"
      trap 'rm -f "\$TMP_F"' EXIT
      cp -f "\$LAST_ARG" "\$TMP_F"
      ARGS[\$LAST_IDX]="\$TMP_F"
      "\$REAL_BIN" "\${ARGS[@]}"
      cp -f "\$TMP_F" "\$LAST_ARG"
      exit 0
    fi
  fi
fi
exec "\$REAL_BIN" "\$@"
EOF
  chmod +x "$WRAP_DIR/objcopy"
  export PATH="$WRAP_DIR:$PATH"
fi

log_info "Contiki-NG : $CONTIKI_ABS"
log_info "Progetto   : $PROJ_ABS"
if [[ -n "$CSC_ABS" ]]; then
  log_info "Simulazione: $CSC_ABS"
else
  log_info "Simulazione: <vuota>"
fi
log_info "Target     : $BUILD_TARGET"

# Pre-compilazione:
# - TARGET=cooja viene compilato direttamente da COOJA (richiede LIBNAME/JNI interni)
# - TARGET=sky puo' essere pre-compilato con make -j prima di aprire COOJA
JOBS="$(nproc 2>/dev/null || echo 2)"
if [[ "$CLEAN_FIRST" -eq 1 && "$NO_SIM" -eq 0 ]]; then
  log_info "Pulizia artefatti $BUILD_TARGET in '$PROJ_ABS'..."
  if [[ "$DRY_RUN" -eq 1 ]]; then
    printf '[DRY-RUN] rm -rf "%s/obj_%s" "%s"/*.%s\n' "$PROJ_ABS" "$BUILD_TARGET" "$PROJ_ABS" "$BUILD_TARGET"
  else
    rm -rf "$PROJ_ABS/obj_$BUILD_TARGET" "$PROJ_ABS"/*."$BUILD_TARGET"
    if [[ "$BUILD_TARGET" == "sky" && -f "$PROJ_ABS/Makefile" ]]; then
      make -C "$PROJ_ABS" CONTIKI="$CONTIKI_ABS" TARGET=sky clean >/dev/null 2>&1 || true
    fi
  fi
fi

if [[ "$NO_BUILD" -eq 0 && "$NO_SIM" -eq 0 && "$BUILD_TARGET" == "sky" ]]; then
  if [[ ! -f "$PROJ_ABS/Makefile" ]]; then
    log_warn "Nessun Makefile trovato in '$PROJ_ABS': salto la pre-compilazione."
  elif ! command -v msp430-gcc >/dev/null 2>&1; then
    log_warn "msp430-gcc non trovato nel PATH: salto pre-compilazione per TARGET=sky."
  else
    log_info "Compilazione target sky (-j$JOBS)..."
    if [[ "$DRY_RUN" -eq 1 ]]; then
      printf '[DRY-RUN] make -C "%s" -j%s CONTIKI="%s" TARGET="sky"\n' \
        "$PROJ_ABS" "$JOBS" "$CONTIKI_ABS"
    else
      make -C "$PROJ_ABS" -j"$JOBS" CONTIKI="$CONTIKI_ABS" TARGET="sky"
    fi
  fi
fi

# Argomenti per org.contikios.cooja.Cooja
COOJA_ARGS=()
if [[ "$NO_SIM" -eq 0 ]]; then
  if [[ "$NOGUI" -eq 1 ]]; then
    COOJA_ARGS+=("-nogui=$CSC_ABS")
  else
    COOJA_ARGS+=("-quickstart=$CSC_ABS")
  fi
fi
COOJA_ARGS+=("-contiki=$CONTIKI_ABS")
if [[ -n "$SEED" ]]; then
  COOJA_ARGS+=("-random-seed=$SEED")
fi

if [[ "$NOGUI" -eq 0 ]]; then
  export DISPLAY="${DISPLAY:-:0}"
  log_info "DISPLAY=$DISPLAY"
fi

COOJA_DIR="$CONTIKI_ABS/tools/cooja"
COOJA_BUILD="$COOJA_DIR/build"
COOJA_CP=".:../lib/jdom.jar:../lib/log4j.jar:../lib/jsyntaxpane.jar:../lib/swingx-all-1.6.4.jar"

# Avvio rapido diretto Java (salta ant compile/jar su cartella condivisa: ~2-3s invece di ~25s)
if [[ "$USE_ANT" -eq 0 && -f "$COOJA_BUILD/org/contikios/cooja/Cooja.class" ]]; then
  if [[ "$DRY_RUN" -eq 1 ]]; then
    printf '[DRY-RUN] (cd "%s" && LD_LIBRARY_PATH=. java -mx512m -Duser.language=en -cp "%s" org.contikios.cooja.Cooja' \
      "$COOJA_BUILD" "$COOJA_CP"
    printf ' %q' "${COOJA_ARGS[@]}"
    printf ')\n'
    exit 0
  fi
  if ! command -v java >/dev/null 2>&1; then
    log_err "Comando 'java' non trovato nel PATH (esegui questo script nella VM del corso)."
    exit 1
  fi
  log_info "Avvio rapido COOJA (Java diretto)..."
  cd "$COOJA_BUILD"
  export LD_LIBRARY_PATH="."
  exec java -mx512m -Duser.language=en -cp "$COOJA_CP" org.contikios.cooja.Cooja "${COOJA_ARGS[@]}"
fi

# Fallback ad ant run se COOJA non e' ancora compilato o --use-ant
COOJA_ARGS_STR="${COOJA_ARGS[*]}"
if [[ "$DRY_RUN" -eq 1 ]]; then
  printf '[DRY-RUN] (cd "%s" && ant run -Dargs="%s")\n' "$COOJA_DIR" "$COOJA_ARGS_STR"
  exit 0
fi

if ! command -v ant >/dev/null 2>&1; then
  log_err "Comando 'ant' non trovato nel PATH (esegui questo script nella VM del corso)."
  exit 1
fi

log_info "Avvio COOJA tramite ant run..."
cd "$COOJA_DIR"
exec ant run -Dargs="$COOJA_ARGS_STR"
