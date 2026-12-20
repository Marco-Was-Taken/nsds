#!/usr/bin/env bash
set -euo pipefail

# Generate a ready-to-open COOJA simulation (.csc) for Contiki-NG labs & exams.
# Auto-detects .c files in the project directory when -s / -c are not specified.
# Supports star (1 server + N clients), 2-level multi-hop tree, and MQTT + Border Router.

DIR="."
OUT=""
TOPO="star"         # star | tree | mqtt
MOTE_TYPE="cooja"   # cooja | sky
NUM_CLIENTS=2
SERVER_SRC=""
CLIENT_SRC=""
SERVER_EXPLICIT=0
CLIENT_EXPLICIT=0
TX_RANGE="50.0"
RATIO="1.0"
SPEED="2.0"
SEED="123456"
TITLE=""

EEPROM_ZERO="AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA=="

usage() {
  cat <<'EOF'
Usage: cooja-new-sim.sh [options]

Options:
  -d, --dir DIR         Project directory (default: .)
  -o, --out FILE        Output .csc filename (default: rpl-udp-cooja.csc, or mqtt-border-cooja.csc for mqtt)
  -t, --topo TYPE       Topology: star | tree | mqtt (default: star)
  -m, --mote TYPE       Mote type: cooja | sky (default: cooja)
  -n, --clients N       Number of client motes (default: 2)
  -s, --server FILE     Server .c file relative to project dir (default: auto-detect)
  -c, --client FILE     Client .c file relative to project dir (default: auto-detect)
  -r, --ratio R         UDGM success_ratio_tx/rx 0.0..1.0 (default: 1.0)
      --range M         UDGM transmitting range in meters (default: 50.0)
      --speed S         Speed limit (e.g. 1.0, 2.0, or none) (default: 2.0, or 1.0 for mqtt)
      --seed S          Random seed (default: 123456)
      --title TEXT      Simulation title
  -h, --help            Show this help

Examples:
  cooja-new-sim.sh -d ~/contiki-ng/contiki-ng-exam
  cooja-new-sim.sh -d . -t tree -n 4
  cooja-new-sim.sh -d . -t star -n 2 -r 0.8 -o rpl-udp-loss-cooja.csc
  cooja-new-sim.sh -d . -t mqtt -n 2
  cooja-new-sim.sh -d . -m sky -n 1
EOF
}

SPEED_EXPLICIT=0
while [ $# -gt 0 ]; do
  case "$1" in
    -d|--dir) DIR="$2"; shift 2 ;;
    -o|--out) OUT="$2"; shift 2 ;;
    -t|--topo) TOPO="$2"; shift 2 ;;
    -m|--mote) MOTE_TYPE="$2"; shift 2 ;;
    -n|--clients) NUM_CLIENTS="$2"; shift 2 ;;
    -s|--server) SERVER_SRC="$2"; SERVER_EXPLICIT=1; shift 2 ;;
    -c|--client) CLIENT_SRC="$2"; CLIENT_EXPLICIT=1; shift 2 ;;
    -r|--ratio) RATIO="$2"; shift 2 ;;
    --range) TX_RANGE="$2"; shift 2 ;;
    --speed) SPEED="$2"; SPEED_EXPLICIT=1; shift 2 ;;
    --seed) SEED="$2"; shift 2 ;;
    --title) TITLE="$2"; shift 2 ;;
    -h|--help) usage; exit 0 ;;
    *) echo "Unknown option: $1" >&2; usage; exit 1 ;;
  esac
done

case "$TOPO" in
  star|tree|mqtt) ;;
  *) echo "Error: --topo must be star, tree, or mqtt" >&2; exit 1 ;;
esac

case "$MOTE_TYPE" in
  cooja|sky) ;;
  *) echo "Error: --mote must be cooja or sky" >&2; exit 1 ;;
esac

mkdir -p "$DIR"

# Auto-detect .c source files in project directory
C_FILES=()
while IFS= read -r f; do
  [ -n "$f" ] && C_FILES+=("$(basename "$f")")
done < <(find "$DIR" -maxdepth 1 -type f -name '*.c' ! -name 'symbols.c' | sort)

find_matching_c() {
  local pattern="$1"
  local exclude="${2:-}"
  for f in "${C_FILES[@]}"; do
    [ -n "$exclude" ] && [ "$f" = "$exclude" ] && continue
    if [[ "$f" == $pattern ]]; then
      printf '%s\n' "$f"
      return 0
    fi
  done
  return 1
}

if [ "$TOPO" = "mqtt" ]; then
  if [ "$CLIENT_EXPLICIT" -eq 0 ]; then
    CLIENT_SRC="$(find_matching_c '*mqtt*.c' || find_matching_c '*client*.c' || find_matching_c '*.c' 'border-router.c' || echo 'mqtt-client.c')"
  fi
  [ -z "$SERVER_SRC" ] && SERVER_SRC="border-router.c"
else
  if [ "$SERVER_EXPLICIT" -eq 0 ]; then
    SERVER_SRC="$(find_matching_c 'udp-server.c' || find_matching_c '*server*.c' || find_matching_c '*sink*.c' || find_matching_c '*root*.c' || find_matching_c '*.c' || echo 'udp-server.c')"
  fi
  if [ "$CLIENT_EXPLICIT" -eq 0 ]; then
    CLIENT_SRC="$(find_matching_c 'udp-client.c' || find_matching_c '*client*.c' || find_matching_c '*sensor*.c' || find_matching_c '*node*.c' || find_matching_c '*.c' "$SERVER_SRC" || echo "$SERVER_SRC")"
  fi
fi

if [ -z "$OUT" ]; then
  if [ "$TOPO" = "mqtt" ]; then
    OUT="mqtt-border-${MOTE_TYPE}.csc"
  elif [ "$MOTE_TYPE" = "sky" ]; then
    OUT="sim-sky.csc"
  else
    OUT="rpl-udp-cooja.csc"
  fi
fi

if [ "$TOPO" = "mqtt" ] && [ "$SPEED_EXPLICIT" -eq 0 ]; then
  SPEED="1.0"
fi

if [ -z "$TITLE" ]; then
  TITLE="Contiki-NG ($TOPO / $MOTE_TYPE)"
fi

OUT_PATH="${DIR%/}/$OUT"
INTERF_RANGE="$(awk -v r="$TX_RANGE" 'BEGIN { printf "%.1f", r * 2.0 }')"

write_cooja_motetype() {
  local id="$1"
  local desc="$2"
  local src="$3"
  local cmd="$4"
  cat <<EOF
    <motetype>
      org.contikios.cooja.contikimote.ContikiMoteType
      <identifier>${id}</identifier>
      <description>${desc}</description>
      <source>${src}</source>
      <commands>${cmd}</commands>
      <moteinterface>org.contikios.cooja.interfaces.Position</moteinterface>
      <moteinterface>org.contikios.cooja.interfaces.Battery</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiVib</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiMoteID</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiRS232</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiBeeper</moteinterface>
      <moteinterface>org.contikios.cooja.interfaces.RimeAddress</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiIPAddress</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiRadio</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiButton</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiPIR</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiClock</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiLED</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiCFS</moteinterface>
      <moteinterface>org.contikios.cooja.contikimote.interfaces.ContikiEEPROM</moteinterface>
      <moteinterface>org.contikios.cooja.interfaces.Mote2MoteRelations</moteinterface>
      <moteinterface>org.contikios.cooja.interfaces.MoteAttributes</moteinterface>
      <symbols>false</symbols>
    </motetype>
EOF
}

write_sky_motetype() {
  local id="$1"
  local desc="$2"
  local src="$3"
  local base="${3##*/}"
  base="${base%.c}"
  cat <<EOF
    <motetype>
      org.contikios.cooja.mspmote.SkyMoteType
      <identifier>${id}</identifier>
      <description>${desc}</description>
      <source EXPORT="discard">${src}</source>
      <commands EXPORT="discard">make ${base}.sky TARGET=sky</commands>
      <firmware EXPORT="copy">[CONFIG_DIR]/${base}.sky</firmware>
      <moteinterface>org.contikios.cooja.interfaces.Position</moteinterface>
      <moteinterface>org.contikios.cooja.interfaces.RimeAddress</moteinterface>
      <moteinterface>org.contikios.cooja.interfaces.IPAddress</moteinterface>
      <moteinterface>org.contikios.cooja.interfaces.Mote2MoteRelations</moteinterface>
      <moteinterface>org.contikios.cooja.interfaces.MoteAttributes</moteinterface>
      <moteinterface>org.contikios.cooja.mspmote.interfaces.MspClock</moteinterface>
      <moteinterface>org.contikios.cooja.mspmote.interfaces.MspMoteID</moteinterface>
      <moteinterface>org.contikios.cooja.mspmote.interfaces.SkyButton</moteinterface>
      <moteinterface>org.contikios.cooja.mspmote.interfaces.SkyFlash</moteinterface>
      <moteinterface>org.contikios.cooja.mspmote.interfaces.SkyCoffeeFilesystem</moteinterface>
      <moteinterface>org.contikios.cooja.mspmote.interfaces.Msp802154Radio</moteinterface>
      <moteinterface>org.contikios.cooja.mspmote.interfaces.MspSerial</moteinterface>
      <moteinterface>org.contikios.cooja.mspmote.interfaces.SkyLED</moteinterface>
      <moteinterface>org.contikios.cooja.mspmote.interfaces.MspDebugOutput</moteinterface>
      <moteinterface>org.contikios.cooja.mspmote.interfaces.SkyTemperature</moteinterface>
    </motetype>
EOF
}

write_mote() {
  local mid="$1"
  local mtype="$2"
  local x="$3"
  local y="$4"
  if [ "$MOTE_TYPE" = "sky" ]; then
    cat <<EOF
    <mote>
      <breakpoints />
      <interface_config>
        org.contikios.cooja.interfaces.Position
        <x>${x}</x>
        <y>${y}</y>
        <z>0.0</z>
      </interface_config>
      <interface_config>
        org.contikios.cooja.mspmote.interfaces.MspClock
        <deviation>1.0</deviation>
      </interface_config>
      <interface_config>
        org.contikios.cooja.mspmote.interfaces.MspMoteID
        <id>${mid}</id>
      </interface_config>
      <motetype_identifier>${mtype}</motetype_identifier>
    </mote>
EOF
  else
    cat <<EOF
    <mote>
      <interface_config>
        org.contikios.cooja.interfaces.Position
        <x>${x}</x>
        <y>${y}</y>
        <z>0.0</z>
      </interface_config>
      <interface_config>
        org.contikios.cooja.contikimote.interfaces.ContikiMoteID
        <id>${mid}</id>
      </interface_config>
      <interface_config>
        org.contikios.cooja.contikimote.interfaces.ContikiRadio
        <bitrate>250.0</bitrate>
      </interface_config>
      <interface_config>
        org.contikios.cooja.contikimote.interfaces.ContikiEEPROM
        <eeprom>${EEPROM_ZERO}</eeprom>
      </interface_config>
      <motetype_identifier>${mtype}</motetype_identifier>
    </mote>
EOF
  fi
}

SINGLE_TYPE=0
if [ "$TOPO" != "mqtt" ] && [ "$SERVER_SRC" = "$CLIENT_SRC" ]; then
  SINGLE_TYPE=1
fi

{
  cat <<EOF
<?xml version="1.0" encoding="UTF-8"?>
<simconf>
  <project EXPORT="discard">[APPS_DIR]/mrm</project>
  <project EXPORT="discard">[APPS_DIR]/mspsim</project>
  <project EXPORT="discard">[APPS_DIR]/avrora</project>
  <project EXPORT="discard">[APPS_DIR]/serial_socket</project>
  <project EXPORT="discard">[APPS_DIR]/powertracker</project>
  <simulation>
    <title>${TITLE}</title>
EOF
  if [ "$SPEED" != "none" ]; then
    echo "    <speedlimit>${SPEED}</speedlimit>"
  fi
  cat <<EOF
    <randomseed>${SEED}</randomseed>
    <motedelay_us>1000000</motedelay_us>
    <radiomedium>
      org.contikios.cooja.radiomediums.UDGM
      <transmitting_range>${TX_RANGE}</transmitting_range>
      <interference_range>${INTERF_RANGE}</interference_range>
      <success_ratio_tx>${RATIO}</success_ratio_tx>
      <success_ratio_rx>${RATIO}</success_ratio_rx>
    </radiomedium>
    <events>
      <logoutput>40000</logoutput>
    </events>
EOF

  srv_base="${SERVER_SRC%.c}"
  cli_base="${CLIENT_SRC%.c}"

  if [ "$TOPO" = "mqtt" ]; then
    write_cooja_motetype "mtype_srv" "rpl-border-router" \
      "[CONTIKI_DIR]/examples/rpl-border-router/border-router.c" \
      "make border-router.cooja TARGET=cooja"
    if [ "$MOTE_TYPE" = "sky" ]; then
      write_sky_motetype "mtype_cli" "MQTT Client (${cli_base})" "[CONFIG_DIR]/${CLIENT_SRC}"
    else
      write_cooja_motetype "mtype_cli" "MQTT Client (${cli_base})" \
        "[CONFIG_DIR]/${CLIENT_SRC}" \
        "make ${cli_base}.cooja TARGET=cooja"
    fi
  elif [ "$SINGLE_TYPE" -eq 1 ]; then
    if [ "$MOTE_TYPE" = "sky" ]; then
      write_sky_motetype "mtype_srv" "Node (${srv_base})" "[CONFIG_DIR]/${SERVER_SRC}"
    else
      write_cooja_motetype "mtype_srv" "Node (${srv_base})" \
        "[CONFIG_DIR]/${SERVER_SRC}" \
        "make ${srv_base}.cooja TARGET=cooja"
    fi
  else
    if [ "$MOTE_TYPE" = "sky" ]; then
      write_sky_motetype "mtype_srv" "Server (${srv_base})" "[CONFIG_DIR]/${SERVER_SRC}"
      if [ "$NUM_CLIENTS" -gt 0 ]; then
        write_sky_motetype "mtype_cli" "Client (${cli_base})" "[CONFIG_DIR]/${CLIENT_SRC}"
      fi
    else
      write_cooja_motetype "mtype_srv" "Server (${srv_base})" \
        "[CONFIG_DIR]/${SERVER_SRC}" \
        "make ${srv_base}.cooja TARGET=cooja"
      if [ "$NUM_CLIENTS" -gt 0 ]; then
        write_cooja_motetype "mtype_cli" "Client (${cli_base})" \
          "[CONFIG_DIR]/${CLIENT_SRC}" \
          "make ${cli_base}.cooja TARGET=cooja"
      fi
    fi
  fi

  # Root / Server / Border Router mote (ID 1)
  if [ "$TOPO" = "mqtt" ]; then
    write_mote 1 "mtype_srv" "50.0" "50.0"
  else
    write_mote 1 "mtype_srv" "50.0" "20.0"
  fi

  CLIENT_MTYPE="mtype_cli"
  [ "$SINGLE_TYPE" -eq 1 ] && CLIENT_MTYPE="mtype_srv"

  # Client motes (ID 2 .. NUM_CLIENTS+1)
  for ((i = 1; i <= NUM_CLIENTS; i++)); do
    mid=$((i + 1))
    if [ "$TOPO" = "mqtt" ]; then
      coords="$(awk -v idx="$i" -v n="$NUM_CLIENTS" -v r="$TX_RANGE" 'BEGIN {
        pi = 3.14159265358979;
        rad = r * 0.6;
        angle = (2 * pi * (idx - 1)) / n;
        printf "%.1f %.1f", 50.0 + rad * cos(angle), 50.0 + rad * sin(angle);
      }')"
    elif [ "$TOPO" = "tree" ]; then
      coords="$(awk -v idx="$i" -v r="$TX_RANGE" 'BEGIN {
        if (idx == 1)      printf "%.1f %.1f", 50.0 - r * 0.50, 20.0 + r * 0.70;
        else if (idx == 2) printf "%.1f %.1f", 50.0 + r * 0.50, 20.0 + r * 0.70;
        else {
          side = (idx % 2 == 1) ? -1 : 1;
          slot = int((idx - 3) / 2);
          dx = (slot % 2 == 0) ? -10.0 : 10.0;
          if (slot >= 2) dx = (slot - 1) * 15.0;
          printf "%.1f %.1f", 50.0 + side * (r * 0.50) + dx, 20.0 + r * 1.40;
        }
      }')"
    else
      coords="$(awk -v idx="$i" -v n="$NUM_CLIENTS" -v r="$TX_RANGE" 'BEGIN {
        pi = 3.14159265358979;
        rad = r * 0.65;
        if (n == 1) angle = pi / 2;
        else if (n == 2) angle = (idx == 1) ? (2.2) : (0.94);
        else angle = 0.35 + ((pi - 0.70) * (idx - 1)) / (n - 1);
        printf "%.1f %.1f", 50.0 + rad * cos(angle), 20.0 + rad * sin(angle);
      }')"
    fi
    cx="${coords% *}"
    cy="${coords#* }"
    write_mote "$mid" "$CLIENT_MTYPE" "$cx" "$cy"
  done

  cat <<EOF
  </simulation>
  <plugin>
    org.contikios.cooja.plugins.SimControl
    <width>280</width>
    <z>0</z>
    <height>160</height>
    <location_x>400</location_x>
    <location_y>0</location_y>
  </plugin>
  <plugin>
    org.contikios.cooja.plugins.Visualizer
    <plugin_config>
      <moterelations>true</moterelations>
      <skin>org.contikios.cooja.plugins.skins.IDVisualizerSkin</skin>
      <skin>org.contikios.cooja.plugins.skins.GridVisualizerSkin</skin>
      <skin>org.contikios.cooja.plugins.skins.TrafficVisualizerSkin</skin>
      <skin>org.contikios.cooja.plugins.skins.UDGMVisualizerSkin</skin>
      <viewport>3.0 0.0 0.0 3.0 20.0 10.0</viewport>
    </plugin_config>
    <width>400</width>
    <z>2</z>
    <height>400</height>
    <location_x>1</location_x>
    <location_y>1</location_y>
  </plugin>
  <plugin>
    org.contikios.cooja.plugins.LogListener
    <plugin_config>
      <filter />
      <formatted_time />
      <coloring />
    </plugin_config>
    <width>975</width>
    <z>1</z>
    <height>569</height>
    <location_x>400</location_x>
    <location_y>160</location_y>
  </plugin>
  <plugin>
    org.contikios.cooja.plugins.TimeLine
    <plugin_config>
EOF
  for ((m = 0; m <= NUM_CLIENTS; m++)); do
    echo "      <mote>${m}</mote>"
  done
  cat <<EOF
      <showRadioRXTX />
      <showRadioHW />
      <showLEDs />
      <zoomfactor>500.0</zoomfactor>
    </plugin_config>
    <width>1375</width>
    <z>4</z>
    <height>166</height>
    <location_x>0</location_x>
    <location_y>687</location_y>
  </plugin>
  <plugin>
    org.contikios.cooja.plugins.Notes
    <plugin_config>
      <notes>${TITLE} | server=${SERVER_SRC} | client=${CLIENT_SRC} | clients=${NUM_CLIENTS} | ratio=${RATIO}</notes>
      <decorations>true</decorations>
    </plugin_config>
    <width>695</width>
    <z>3</z>
    <height>160</height>
    <location_x>680</location_x>
    <location_y>0</location_y>
  </plugin>
EOF
  if [ "$TOPO" = "mqtt" ]; then
    cat <<EOF
  <plugin>
    org.contikios.cooja.serialsocket.SerialSocketServer
    <mote_arg>0</mote_arg>
    <plugin_config>
      <port>60001</port>
      <bound>true</bound>
    </plugin_config>
    <width>362</width>
    <z>1</z>
    <height>116</height>
    <location_x>43</location_x>
    <location_y>429</location_y>
  </plugin>
EOF
  fi
  echo "</simconf>"
} > "$OUT_PATH"

echo "[OK] Generated $OUT_PATH (topo=$TOPO, mote=$MOTE_TYPE, server=$SERVER_SRC, client=$CLIENT_SRC, clients=$NUM_CLIENTS, ratio=$RATIO)"
