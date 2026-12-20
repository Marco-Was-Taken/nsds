#!/usr/bin/env bash
set -euo pipefail

# ==============================================================================
# cooja-mqtt-setup.sh - Helper per Border Router SLIP (60001) e Mosquitto (1883)
# ==============================================================================

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEFAULT_CONTIKI="$(cd "$SCRIPT_DIR/.." && pwd)/nsds-contiki-ng"

ACTION="connect"
PORT=60001
MQTT_PORT=1883
SUB_TOPIC="#"
PUB_TOPIC=""
PUB_MSG=""
WAIT_SECS=30
BRIDGE_HOST="mqtt.neslab.it:3200"
YES=0
CONTIKI_DIR=""
DRY_RUN=0

usage() {
  cat <<'EOF'
Uso: cooja-mqtt-setup.sh [azione / opzioni]

Azioni (mutualmente esclusive; default: connect):
      --status              Verifica porte 60001 (SerialSocketServer), 1883 (Mosquitto) e tun0
      --connect             Attende porta 60001, avvia mosquitto se fermo e lancia connect-router-cooja
      --sub [topic]         Avvia mosquitto_sub su localhost:1883 (default topic: '#')
      --pub <topic> <msg>   Pubblica un messaggio di test su localhost:1883
      --bridge              Configura il bridge Mosquitto verso mqtt.neslab.it:3200

Opzioni:
  -p, --port <num>          Porta SerialSocketServer COOJA (default: 60001)
  -w, --wait <sec>          Attesa massima porta SerialSocketServer prima di connettersi (default: 30)
      --contiki <dir>       Directory Contiki-NG (default: auto ../nsds-contiki-ng)
  -y, --yes                 Non chiedere conferma per --bridge
      --dry-run             Stampa i comandi senza eseguirli
  -h, --help                Mostra questo messaggio

Workflow tipico esame MQTT:
  1. Avvia la simulazione in COOJA (Serial Socket Server attivo su 60001)
  2. Terminale 1: ./cooja-mqtt-setup.sh
  3. Terminale 2: ./cooja-mqtt-setup.sh --sub '#'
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

is_port_listening() {
  local port="$1"
  if command -v ss >/dev/null 2>&1; then
    ss -ltn 2>/dev/null | grep -qE "[:.]${port}[[:space:]]"
  elif command -v netstat >/dev/null 2>&1; then
    netstat -ltn 2>/dev/null | grep -qE "[:.]${port}[[:space:]]"
  else
    return 1
  fi
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --status|status)    ACTION="status"; shift ;;
    --connect|connect)  ACTION="connect"; shift ;;
    --sub|sub)
      ACTION="sub"
      if [[ $# -ge 2 && "${2:0:1}" != "-" ]]; then
        SUB_TOPIC="$2"
        shift 2
      else
        shift
      fi
      ;;
    --pub|pub)
      ACTION="pub"
      PUB_TOPIC="${2:-}"
      PUB_MSG="${3:-}"
      if [[ -z "$PUB_TOPIC" || $# -lt 3 ]]; then
        log_err "--pub richiede <topic> <msg>"
        exit 1
      fi
      shift 3
      ;;
    --bridge|bridge)    ACTION="bridge"; shift ;;
    -p|--port)          PORT="${2:-}"; shift 2 ;;
    -w|--wait)          WAIT_SECS="${2:-}"; shift 2 ;;
    --contiki)          CONTIKI_DIR="${2:-}"; shift 2 ;;
    -y|--yes)           YES=1; shift ;;
    --dry-run)          DRY_RUN=1; shift ;;
    -h|--help)          usage; exit 0 ;;
    *)                  log_err "Opzione sconosciuta: $1"; usage; exit 1 ;;
  esac
done

if [[ ! "$PORT" =~ ^[0-9]+$ || ! "$WAIT_SECS" =~ ^[0-9]+$ ]]; then
  log_err "--port e --wait devono essere numeri interi positivi"
  exit 1
fi

if [[ -z "$CONTIKI_DIR" ]]; then
  if [[ -n "${CONTIKI:-}" && -d "$CONTIKI/examples/rpl-border-router" ]]; then
    CONTIKI_DIR="$CONTIKI"
  else
    CONTIKI_DIR="$DEFAULT_CONTIKI"
  fi
fi

print_status() {
  if is_port_listening "$PORT"; then
    log_info "SerialSocketServer COOJA (porta $PORT): IN ASCOLTO"
  else
    log_warn "SerialSocketServer COOJA (porta $PORT): NON attivo (avvia la simulazione in COOJA)"
  fi

  if is_port_listening "$MQTT_PORT"; then
    log_info "Mosquitto broker (porta $MQTT_PORT): IN ASCOLTO"
  else
    log_warn "Mosquitto broker (porta $MQTT_PORT): NON attivo"
  fi

  if command -v ip >/dev/null 2>&1 && ip link show tun0 >/dev/null 2>&1; then
    local tun_addrs
    tun_addrs="$(ip -6 addr show dev tun0 2>/dev/null | awk '/inet6/ {print $2}' | tr '\n' ' ')"
    log_info "Interfaccia tun0: ATTIVA (${tun_addrs:-nessun IPv6})"
  else
    log_warn "Interfaccia tun0: NON presente"
  fi
}

ensure_mosquitto() {
  if is_port_listening "$MQTT_PORT"; then
    log_info "Mosquitto gia' attivo sulla porta $MQTT_PORT."
    return 0
  fi

  log_info "Mosquitto non in ascolto su $MQTT_PORT, provo ad avviarlo..."
  if [[ "$DRY_RUN" -eq 1 ]]; then
    printf '[DRY-RUN] sudo service mosquitto start\n'
    return 0
  fi

  if command -v service >/dev/null 2>&1; then
    sudo service mosquitto start
  elif command -v mosquitto >/dev/null 2>&1; then
    log_warn "Comando 'service' non trovato; avvio mosquitto -d."
    mosquitto -d
  else
    log_err "Mosquitto non installato o non avviabile."
    return 1
  fi
}

case "$ACTION" in
  status)
    print_status
    ;;

  sub)
    if [[ "$DRY_RUN" -eq 1 ]]; then
      printf '[DRY-RUN] mosquitto_sub -h localhost -p %d -t "%s" -v\n' "$MQTT_PORT" "$SUB_TOPIC"
      exit 0
    fi
    if ! command -v mosquitto_sub >/dev/null 2>&1; then
      log_err "mosquitto_sub non trovato (installa mosquitto-clients o esegui nella VM)."
      exit 1
    fi
    ensure_mosquitto || true
    log_info "Sottoscrizione a '$SUB_TOPIC' su localhost:$MQTT_PORT (Ctrl+C per uscire)..."
    exec mosquitto_sub -h localhost -p "$MQTT_PORT" -t "$SUB_TOPIC" -v
    ;;

  pub)
    if [[ "$DRY_RUN" -eq 1 ]]; then
      printf '[DRY-RUN] mosquitto_pub -h localhost -p %d -t "%s" -m "%s"\n' "$MQTT_PORT" "$PUB_TOPIC" "$PUB_MSG"
      exit 0
    fi
    if ! command -v mosquitto_pub >/dev/null 2>&1; then
      log_err "mosquitto_pub non trovato."
      exit 1
    fi
    ensure_mosquitto || true
    exec mosquitto_pub -h localhost -p "$MQTT_PORT" -t "$PUB_TOPIC" -m "$PUB_MSG"
    ;;

  bridge)
    CONF="/etc/mosquitto/mosquitto.conf"
    if [[ -f "$CONF" ]] && grep -q "$BRIDGE_HOST" "$CONF" 2>/dev/null; then
      log_info "Bridge verso $BRIDGE_HOST gia' presente in $CONF."
      exit 0
    fi

    BRIDGE_CFG=$(cat <<EOF

# NSDS COOJA MQTT Bridge
connection nsds-bridge
address $BRIDGE_HOST
topic # both 0
EOF
)
    log_info "Configurazione da aggiungere a $CONF:$BRIDGE_CFG"
    if [[ "$DRY_RUN" -eq 1 ]]; then
      printf '[DRY-RUN] sudo tee -a "%s" <<< ... && sudo service mosquitto restart\n' "$CONF"
      exit 0
    fi
    if [[ "$YES" -eq 0 ]]; then
      read -r -p "Vuoi modificare $CONF e riavviare mosquitto? [y/N] " REPLY
      if [[ ! "$REPLY" =~ ^[Yy]$ ]]; then
        log_info "Operazione annullata."
        exit 0
      fi
    fi
    printf '%s\n' "$BRIDGE_CFG" | sudo tee -a "$CONF" >/dev/null
    sudo service mosquitto restart
    log_info "Bridge configurato e mosquitto riavviato."
    ;;

  connect)
    if [[ ! -d "$CONTIKI_DIR/examples/rpl-border-router" ]]; then
      log_err "Directory rpl-border-router non trovata in '$CONTIKI_DIR/examples/rpl-border-router'."
      log_err "Specifica Contiki-NG con --contiki <dir>."
      exit 1
    fi
    CONTIKI_ABS="$(abs_path "$CONTIKI_DIR")"

    ensure_mosquitto || true

    if [[ "$DRY_RUN" -eq 0 ]]; then
      ELAPSED=0
      while ! is_port_listening "$PORT"; do
        if [[ "$ELAPSED" -eq 0 ]]; then
          log_info "In attesa di COOJA SerialSocketServer sulla porta $PORT (premi 'Start' in COOJA, timeout ${WAIT_SECS}s)..."
        fi
        if [[ "$ELAPSED" -ge "$WAIT_SECS" ]]; then
          log_err "Timeout (${WAIT_SECS}s): nessuna simulazione in ascolto su porta $PORT."
          log_err "Verifica di aver avviato COOJA con una simulazione con SerialSocketServer (porta $PORT)."
          exit 1
        fi
        sleep 1
        ELAPSED=$((ELAPSED + 1))
      done
      log_info "Porta $PORT rilevata! Avvio bridge SLIP (potrebbe chiedere password sudo 'user')..."
    fi

    cd "$CONTIKI_ABS/examples/rpl-border-router"
    if [[ "$PORT" -eq 60001 ]]; then
      if [[ "$DRY_RUN" -eq 1 ]]; then
        printf '[DRY-RUN] (cd "%s/examples/rpl-border-router" && make TARGET=cooja connect-router-cooja)\n' "$CONTIKI_ABS"
        exit 0
      fi
      exec make TARGET=cooja connect-router-cooja
    else
      if [[ "$DRY_RUN" -eq 1 ]]; then
        printf '[DRY-RUN] make -C "%s/tools/serial-io" tunslip6 && sudo "%s/tools/serial-io/tunslip6" -a 127.0.0.1 -p %d fd00::1/64\n' \
          "$CONTIKI_ABS" "$CONTIKI_ABS" "$PORT"
        exit 0
      fi
      make -C "$CONTIKI_ABS/tools/serial-io" tunslip6
      exec sudo "$CONTIKI_ABS/tools/serial-io/tunslip6" -a 127.0.0.1 -p "$PORT" fd00::1/64
    fi
    ;;
esac
