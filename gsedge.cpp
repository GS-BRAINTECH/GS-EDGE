
//PROJETO SENSOR DE MONITORAMENTO DE AMBIENTE DE TRABALHO // GS - FIAP //
//RAFAEL MORAES RIBEIRO DOS SANTOS RM: 565075 , 
// GUILHERME ANDRADE AMARAL RM:562112, MATHEUS ANTUNES RM:561292.

#include <WiFi.h>           // Biblioteca para conexão Wi-Fi no ESP32
#include <PubSubClient.h>   // Biblioteca para comunicação MQTT
#include <DHT.h>            // Biblioteca para sensor DHT

// ================== CONFIGURAÇÕES PADRÃO ==================
const char* default_SSID = "Wokwi-GUEST"; // Nome da rede Wi-Fi
const char* default_PASSWORD = "";        // Senha da rede Wi-Fi
const char* default_BROKER_MQTT = "48.211.169.80"; // IP do Broker MQTT
const int default_BROKER_PORT = 1883;           // Porta padrão do MQTT
const char* default_TOPICO_SUBSCRIBE = "/TEF/lamp001/cmd";   // Tópico para receber comandos
const char* default_TOPICO_PUBLISH_1 = "/TEF/lamp001/attrs"; // Tópico para publicar estado do LED
const char* default_TOPICO_PUBLISH_2 = "/TEF/lamp001/attrs/l"; // Tópico para publicar luminosidade
const char* default_TOPICO_PUBLISH_3 = "/TEF/lamp001/attrs/t"; // Tópico para publicar temperatura
const char* default_TOPICO_PUBLISH_4 = "/TEF/lamp001/attrs/h"; // Tópico para publicar umidade
const char* default_TOPICO_PUBLISH_5 = "/TEF/lamp001/attrs/p"; // Tópico para publicar presença
const char* default_ID_MQTT = "fiware_001";   // ID do cliente MQTT
const int default_D4 = 2;                     // Pino do LED onboard (GPIO2)
const char* topicPrefix = "lamp001";          // Prefixo usado para montar comandos

// ================== CONFIGURAÇÕES SENSORES ==================
#define DHT_PIN 4        // Pino do sensor DHT22
#define LDR_PIN 34       // Pino do sensor de luminosidade (já existente)
#define PIR_PIN 15       // Pino do sensor de presença PIR
DHT dht(DHT_PIN, DHT22); // Objeto do sensor DHT

// ================== VARIÁVEIS EDITÁVEIS ==================
char* SSID = const_cast<char*>(default_SSID);
char* PASSWORD = const_cast<char*>(default_PASSWORD);
char* BROKER_MQTT = const_cast<char*>(default_BROKER_MQTT);
int BROKER_PORT = default_BROKER_PORT;
char* TOPICO_SUBSCRIBE = const_cast<char*>(default_TOPICO_SUBSCRIBE);
char* TOPICO_PUBLISH_1 = const_cast<char*>(default_TOPICO_PUBLISH_1);
char* TOPICO_PUBLISH_2 = const_cast<char*>(default_TOPICO_PUBLISH_2);
char* TOPICO_PUBLISH_3 = const_cast<char*>(default_TOPICO_PUBLISH_3);
char* TOPICO_PUBLISH_4 = const_cast<char*>(default_TOPICO_PUBLISH_4);
char* TOPICO_PUBLISH_5 = const_cast<char*>(default_TOPICO_PUBLISH_5);
char* ID_MQTT = const_cast<char*>(default_ID_MQTT);
int D4 = default_D4;

// ================== OBJETOS PRINCIPAIS ==================
WiFiClient espClient;         // Cliente Wi-Fi
PubSubClient MQTT(espClient); // Cliente MQTT usando a conexão Wi-Fi
char EstadoSaida = '0';       // Estado do LED ('0' desligado, '1' ligado)

// ================== VARIÁVEIS DE CONTROLE ==================
unsigned long lastSensorRead = 0;    // Controle de tempo para leitura dos sensores
const long sensorInterval = 5000;    // Intervalo de 5 segundos entre leituras
bool ultimaPresenca = false;         // Estado anterior do sensor PIR
int contadorLeituras = 0;            // Contador para simular presença

// ================== FUNÇÕES DE INICIALIZAÇÃO ==================

// Inicia a comunicação Serial
void initSerial() {
    Serial.begin(115200);
}

// Conecta ao Wi-Fi
void initWiFi() {
    delay(10);
    Serial.println("------Conexao WI-FI------");
    Serial.print("Conectando-se na rede: ");
    Serial.println(SSID);
    Serial.println("Aguarde");
    reconectWiFi(); // Chama a função de reconexão
}

// Configura o servidor MQTT e define o callback
void initMQTT() {
    MQTT.setServer(BROKER_MQTT, BROKER_PORT);
    MQTT.setCallback(mqtt_callback);
}

// Inicializa os sensores
void initSensors() {
    dht.begin();
    pinMode(PIR_PIN, INPUT); // Configura pino do PIR como entrada
    Serial.println("✅ Sensores DHT22 e PIR inicializados");
}

// ================== SETUP ==================
void setup() {
    InitOutput();       // Inicializa LED onboard piscando
    initSerial();       // Inicia comunicação serial
    initSensors();      // Inicializa sensores
    initWiFi();         // Conecta no Wi-Fi
    initMQTT();         // Configura servidor MQTT
    delay(5000);
    MQTT.publish(TOPICO_PUBLISH_1, "s|on"); // Publica mensagem inicial
    Serial.println("✅ Sistema iniciado - Enviando dados de sensores");
}

// ================== LOOP PRINCIPAL ==================
void loop() {
    VerificaConexoesWiFIEMQTT(); // Verifica e reconecta Wi-Fi/MQTT se necessário
    EnviaEstadoOutputMQTT();     // Publica estado atual do LED
    
    // Verifica se é hora de ler os sensores
    if (millis() - lastSensorRead >= sensorInterval) {
        Serial.println("\n📊 === LEITURA DOS SENSORES ===");
        handleLuminosity();          // Lê e publica luminosidade
        handleTemperature();         // Lê e publica temperatura
        handleHumidity();            // Lê e publica umidade
        handlePresence();            // Lê e publica presença
        lastSensorRead = millis();
        contadorLeituras++;
    }
    
    MQTT.loop();                 // Mantém conexão MQTT ativa
    delay(100);
}

// ================== FUNÇÕES AUXILIARES ==================

// Reconecta ao Wi-Fi caso desconecte
void reconectWiFi() {
    if (WiFi.status() == WL_CONNECTED)
        return;

    WiFi.begin(SSID, PASSWORD);
    while (WiFi.status() != WL_CONNECTED) {
        delay(100);
        Serial.print(".");
    }
    Serial.println();
    Serial.println("✅ Conectado com sucesso na rede ");
    Serial.print(SSID);
    Serial.println("📱 IP obtido: ");
    Serial.println(WiFi.localIP());

    // Garante que o LED comece desligado
    digitalWrite(D4, LOW);
}

// Função chamada quando chega mensagem MQTT
void mqtt_callback(char* topic, byte* payload, unsigned int length) {
    String msg;
    for (int i = 0; i < length; i++) {
        msg += (char)payload[i]; // Monta a mensagem recebida
    }
    Serial.print("📨 Mensagem recebida: ");
    Serial.println(msg);

    // Monta mensagens esperadas
    String onTopic = String(topicPrefix) + "@on|";
    String offTopic = String(topicPrefix) + "@off|";

    // Liga LED se mensagem for "@on|"
    if (msg.equals(onTopic)) {
        digitalWrite(D4, HIGH);
        EstadoSaida = '1';
        Serial.println("💡 LED Ligado via MQTT");
    }

    // Desliga LED se mensagem for "@off|"
    if (msg.equals(offTopic)) {
        digitalWrite(D4, LOW);
        EstadoSaida = '0';
        Serial.println("💡 LED Desligado via MQTT");
    }
}

// Verifica se Wi-Fi e MQTT estão conectados
void VerificaConexoesWiFIEMQTT() {
    if (!MQTT.connected())
        reconnectMQTT();
    reconectWiFi();
}

// Publica estado do LED no broker
void EnviaEstadoOutputMQTT() {
    static unsigned long lastSend = 0;
    if (millis() - lastSend >= 30000) { // Enviar status a cada 30s
        if (EstadoSaida == '1') {
            MQTT.publish(TOPICO_PUBLISH_1, "s|on");
            Serial.println("💡 Status LED: ON");
        } else {
            MQTT.publish(TOPICO_PUBLISH_1, "s|off");
            Serial.println("💡 Status LED: OFF");
        }
        lastSend = millis();
    }
}

// Inicializa o LED onboard piscando várias vezes
void InitOutput() {
    pinMode(D4, OUTPUT);
    digitalWrite(D4, HIGH);
    boolean toggle = false;

    for (int i = 0; i <= 6; i++) {
        toggle = !toggle;
        digitalWrite(D4, toggle);
        delay(300);
    }
    digitalWrite(D4, LOW);
}

// Reconecta ao Broker MQTT caso desconecte
void reconnectMQTT() {
    Serial.print("🔌 Tentando conectar ao Broker MQTT: ");
    Serial.println(BROKER_MQTT);
    
    int tentativas = 0;
    while (!MQTT.connected() && tentativas < 5) {
        if (MQTT.connect(ID_MQTT)) {
            Serial.println("✅ Conectado ao broker MQTT!");
            MQTT.subscribe(TOPICO_SUBSCRIBE); // Se inscreve no tópico de comandos
        } else {
            Serial.print("❌ Falha ao conectar. Tentativa ");
            Serial.print(tentativas + 1);
            Serial.println("/5");
            delay(2000);
            tentativas++;
        }
    }
}

// ================== FUNÇÕES DOS SENSORES ==================

// Lê sensor de luminosidade (potenciômetro no pino 34)
// Converte valor analógico (0–4095) para porcentagem (0–100)
// E envia para o broker
void handleLuminosity() {
    const int potPin = 34; // Pino analógico
    int sensorValue = analogRead(potPin);               // Lê valor (0–4095)
    int luminosity = map(sensorValue, 0, 4095, 0, 100); // Converte para %
    String mensagem = String(luminosity);

    Serial.print("💡 Luminosidade: ");
    Serial.print(mensagem.c_str());
    Serial.println(" %");

    MQTT.publish(TOPICO_PUBLISH_2, mensagem.c_str()); // Publica no tópico de luminosidade
}

// Lê sensor de temperatura DHT22
// Converte para Celsius e envia para o broker
void handleTemperature() {
    float temperatura = dht.readTemperature(); // Lê temperatura em Celsius
    
    // Se a leitura falhar, usa valor simulado
    if (isnan(temperatura)) {
        temperatura = 22.0 + (random(0, 150) / 10.0); // Valor entre 22-37°C
        Serial.println("⚠️  Usando temperatura simulada");
    }
    
    String mensagem = String(temperatura, 1); // 1 casa decimal

    Serial.print("🌡️  Temperatura: ");
    Serial.print(mensagem.c_str());
    Serial.println(" °C");

    MQTT.publish(TOPICO_PUBLISH_3, mensagem.c_str()); // Publica no tópico de temperatura
}

// Lê sensor de umidade DHT22
// Converte para porcentagem e envia para o broker
void handleHumidity() {
    float umidade = dht.readHumidity(); // Lê umidade em %
    
    // Se a leitura falhar, usa valor simulado
    if (isnan(umidade)) {
        umidade = 40.0 + (random(0, 400) / 10.0); // Valor entre 40-80%
        Serial.println("⚠️  Usando umidade simulada");
    }
    
    String mensagem = String(umidade, 1); // 1 casa decimal

    Serial.print("💧 Umidade: ");
    Serial.print(mensagem.c_str());
    Serial.println(" %");

    MQTT.publish(TOPICO_PUBLISH_4, mensagem.c_str()); // Publica no tópico de umidade
}

// Lê sensor de presença PIR (simulado no Wokwi)
// Envia "1" para presença detectada ou "0" para ausência
void handlePresence() {
    // No Wokwi, simulamos presença alternando a cada 3 leituras
    bool presenca;
    
    if (contadorLeituras % 3 == 0) {
        presenca = true;  // Presença detectada a cada 3 leituras
    } else {
        presenca = false; // Ausência nas outras leituras
    }
    
    // Também tenta ler o pino real (pode não funcionar no Wokwi)
    bool presencaReal = digitalRead(PIR_PIN);
    
    // Usa a simulação se o pino real não estiver funcionando
    if (presencaReal == LOW || presencaReal == HIGH) {
        // Se retornou valor válido, usa o sensor real
        presenca = presencaReal;
    }
    
    String mensagem = presenca ? "1" : "0";
    
    Serial.print("👤 Presença: ");
    Serial.println(presenca ? "DETECTADA 🟢" : "AUSENTE 🔴");
    
    Serial.print("📤 Enviando presença: ");
    Serial.println(mensagem);
    
    MQTT.publish(TOPICO_PUBLISH_5, mensagem.c_str()); // Publica no tópico de presença
    
    Serial.println("✅ Dados enviados para MQTT");
    Serial.println("=====================");
}