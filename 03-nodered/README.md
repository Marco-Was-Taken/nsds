# 03 — Node-RED

Materials, lecture notes, flow templates, labs, and evaluation flows for the **Node-RED** module of **NSDS (Politecnico di Milano)**.

## Structure

```text
03-nodered/
├── lectures/
│   ├── 1.1-Node-RED Basics.pdf
│   ├── 1.2-Node-RED Processing Nodes.pdf
│   ├── 1.3-Node-RED Data Sharing.pdf
│   ├── 2.1-Node-RED Networking UDP.pdf
│   └── 2.2-Node-RED Networking MQTT.pdf
├── notes/
│   ├── NodeRED_Lecture_Notes.md
│   ├── NodeRED_Lecture_Notes.pdf
│   ├── JS_String_Tokenization_Cheatsheet.md
│   └── JS_String_Tokenization_Cheatsheet.pdf
├── templates/                    # 5 lecture flow templates + UDP/MQTT Node.js test scripts
│   ├── README.md
│   ├── settings.js
│   ├── flows/
│   │   ├── 01_basics_and_async.json
│   │   ├── 02_function_nodes_patterns.json
│   │   ├── 03_data_sharing_files_and_context.json
│   │   ├── 04_udp_json_networking.json
│   │   ├── 05_mqtt_pubsub_and_qos.json
│   │   └── all_templates_combined.json
│   └── scripts/
│       ├── udp-test-client.js
│       └── mqtt-test-client.js
├── labs/
│   ├── lab1/                     # Node-RED Lab 1.pdf + flows.json (Lab1.1–Lab1.6)
│   └── lab2/                     # Node-RED Lab 2.pdf + flows.json + exercise8-0.json
└── evaluations/
    ├── practice-2024-2025/       # Practice flows (Exam2024, Exam2025, clean export)
    └── eval-2026/                # Evaluation Lab 2026 flows.json + settings.js + package.json
```

## Notes & Cheatsheets

- **Lecture Notes & Exam Playbook**: [`notes/NodeRED_Lecture_Notes.md`](./notes/NodeRED_Lecture_Notes.md) ([PDF](./notes/NodeRED_Lecture_Notes.pdf))
- **JS String Tokenization & Regex Cheatsheet**: [`notes/JS_String_Tokenization_Cheatsheet.md`](./notes/JS_String_Tokenization_Cheatsheet.md) ([PDF](./notes/JS_String_Tokenization_Cheatsheet.pdf))

## How to Inspect / Reuse Flows

Runtime databases (`*.sqlite`), credentials (`flows_cred.json`), backups, and `node_modules/` are excluded from the archive. To run any flow in a fresh Node-RED instance:

1. Install extra palette nodes listed in the workspace `package.json` (used by Lab 1/2 & exams):
   - `node-red-contrib-chatbot` (`^2.0.8`)
   - `node-red-node-openweathermap` (`~1.0.1`)
2. Import any `flows.json` via **Menu → Import** (`Ctrl + I`).
3. For MQTT flows, start a local broker (e.g. `mosquitto`) on `localhost:1883` and update credentials/tokens if a Telegram or OpenWeatherMap node is enabled.
