# GS - EDGE COMPUTING AND COMPUTER SYSTEMS

# 🚀 Projeto Sistema de Monitoramento de Ambiente de Trabalho - Grupo BrainTech

Este projeto faz parte da disciplina **GS - Edge Computing and Computer Systems**.  
O objetivo é integrar o **ESP32** com o **FIWARE** via **MQTT**, controlando um LED onboard e publicando leituras de luminosidade, umidade e temperatura em tempo real.

---

## 👥 Autores

- Rafael Moraes Ribeiro dos Santos – RM: 565075   
- Guilherme Andrade Amaral – RM: 562112   
- Matheus Antunes – RM: 561292  

---

## ⚙️ Funcionalidades

- Conexão do **ESP32** ao Wi-Fi e ao **broker MQTT**.
- Controle remoto do **LED onboard (GPIO2)** via tópicos MQTT:
  - `lamp001@on|` → Liga LED  
  - `lamp001@off|` → Desliga LED
- Publicação do estado atual do LED em:
  - `/TEF/lamp001/attrs`
- Leitura de **luminosidade** **temperatura**, **umidade** e **presença** (potenciômetro no pino 34) e envio para:
  - `/TEF/lamp001/attrs/luminosity`
   `/TEF/lamp001/attrs/temperature`
    `/TEF/lamp001/attrs/humidity`
     `/TEF/lamp001/attrs/presence`

---

## 🛠️ Tecnologias utilizadas

- **ESP32**
- **Arduino IDE**
- **MQTT (PubSubClient)**
- **WiFi**
- **FIWARE Orion Context Broker**


---

## 🔌 Conexões

- **LED onboard**: GPIO2 (já no ESP32)  
- **Sensor de luminosidade**: Potenciômetro → GPIO34 (entrada analógica)  
- **Sensores LDR, PIR, DHT22**

---

## 📡 Tópicos MQTT

- **Subscribe (comandos)** → `/TEF/lamp001/cmd`  
- **Publish (estado do LED)** → `/TEF/lamp001/attrs`  
- **Publish (luminosidade)** → `/TEF/lamp001/attrs/l`  

---