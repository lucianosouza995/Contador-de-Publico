#include <Arduino.h>
#include <UIPEthernet.h>
// Removemos as bibliotecas de LCD, pois não temos acesso direto a ele

// --- CONFIGURAÇÃO DE REDE ---
byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
IPAddress ip(172, 17, 77, 99); 
EthernetServer server(80);

// Pinos dos Sensores
const int pinosSensores[] = {2, 3, 4, 5};
long contadorGeral = 0;
unsigned long ultimoTrigger = 0;
const int delayDebounce = 800; 

void setup() {
  // Iniciamos a Serial. O AT89S52 (Chip Grande) vai escutar isso.
  // A velocidade padrão para esses chips antigos geralmente é 9600.
  Serial.begin(9600);
  
  // NÃO vamos enviar mensagens de texto longas no setup para não sujar o LCD
  // Serial.println("Iniciando..."); // Comentado de propósito

  // Inicialização de Rede
  Ethernet.begin(mac, ip);
  server.begin();
  
  // Feedback visual via Serial (Talvez apareça no LCD "Rede OK" se der sorte)
  Serial.println(F("Rede OK")); 

  // Configura Sensores
  for(int i=0; i<4; i++) pinMode(pinosSensores[i], INPUT_PULLUP);
}

void loop() {
  // Lógica de Contagem
  for(int i=0; i<4; i++) {
    if(digitalRead(pinosSensores[i]) == LOW) { 
      if(millis() - ultimoTrigger > delayDebounce) {
        contadorGeral++;
        ultimoTrigger = millis();
        
        // --- A MÁGICA ACONTECE AQUI ---
        // Enviamos o número pela Serial. 
        // O fio TX do Nano leva isso para o Chip Grande, que deve por no LCD.
        Serial.println(contadorGeral);
      }
    }
  }

  // Servidor Web (Mantido igual, pois funciona!)
  EthernetClient client = server.available();
  if (client) {
    boolean currentLineIsBlank = true;
    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        if (c == '\n' && currentLineIsBlank) {
          client.println(F("HTTP/1.1 200 OK"));
          client.println(F("Content-Type: text/html"));
          client.println();
          client.print(F("<h1>Neo CP 3001</h1><h1>Contagem: "));
          client.print(contadorGeral);
          client.print(F("</h1>"));
          break;
        }
        if (c == '\n') currentLineIsBlank = true;
        else if (c != '\r') currentLineIsBlank = false;
      }
    }
    delay(1);
    client.stop();
  }
}