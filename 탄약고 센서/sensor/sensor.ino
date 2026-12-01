#include <SPI.h>
#include <Ethernet.h>

byte mac[] = {
  0xAA, 0xAA, 0xAA, 0x00, 0x00, 0x01
};

IPAddress sensorIp(192, 22, 202, 150);
IPAddress indicatorIp(192, 22, 202, 151);

EthernetClient client;

const uint16_t SERVER_PORT = 5000;

const byte DOOR1 = 2;
const byte DOOR2 = 3;
const byte DOOR3 = 5;
const byte DOOR4 = 6;

bool doorState[4];
bool lastSentState[4];

unsigned long lastReconnectAttempt = 0;

unsigned long lastHeartbeat = 0;


void setup() {
  Serial.begin(115200);

  pinMode(DOOR1, INPUT_PULLUP);
  pinMode(DOOR2, INPUT_PULLUP);
  pinMode(DOOR3, INPUT_PULLUP);
  pinMode(DOOR4, INPUT_PULLUP);

  // SD 카드 SPI 해제
  pinMode(4, OUTPUT);
  digitalWrite(4, HIGH);

  // Ethernet Shield CS 핀 명시
  Ethernet.init(10);

  Serial.print("Code sensorIp : ");
  Serial.println(sensorIp);

  delay(1000);

  Ethernet.begin(mac, sensorIp);

  delay(1000);

  Serial.print("Ethernet localIP : ");
  Serial.println(Ethernet.localIP());

  Serial.print("Hardware : ");

  switch (Ethernet.hardwareStatus()) {

    case EthernetW5100:
      Serial.println("W5100");
      break;

    case EthernetW5200:
      Serial.println("W5200");
      break;

    case EthernetW5500:
      Serial.println("W5500");
      break;

    default:
      Serial.println("NOT FOUND");
      break;
  }

  for (int i = 0; i < 4; i++) {
    lastSentState[i] = !readDoor(i);
  }

}

void loop() {
maintainConnection();
readAllDoors();
if (stateChanged()) {

    sendDoorState();

    copyCurrentState();
  }
  
if (millis() - lastHeartbeat >= 5000) {

  lastHeartbeat = millis();

  if (client.connected()) {

    sendDoorState();

    client.println("PING");
  }
}

 while (client.available()) {

    String message = client.readStringUntil('\n');

    message.trim();

    Serial.print("SERVER : ");
    Serial.println(message);
  }
}

bool readDoor(int index) {

  byte pin;

  switch (index) {

    case 0:
      pin = DOOR1;
      break;

    case 1:
      pin = DOOR2;
      break;

    case 2:
      pin = DOOR3;
      break;

    case 3:
      pin = DOOR4;
      break;

    default:
      return false;
  }


  /*
     PC817 기준

     LOW
     = 문 닫힘
     = 정상

     HIGH
     = 문 열림 또는 센서선 단선
     = 경보
  */

  return digitalRead(pin) == HIGH;
}

void readAllDoors() {

  for (int i = 0; i < 4; i++) {

    doorState[i] = readDoor(i);
  }
}

bool stateChanged() {

  for (int i = 0; i < 4; i++) {

    if (doorState[i] != lastSentState[i]) {

      return true;
    }
  }

  return false;
}

void copyCurrentState() {

  for (int i = 0; i < 4; i++) {

    lastSentState[i] = doorState[i];
  }
}

void sendDoorState() {

  if (!client.connected()) {

    return;
  }


  client.print("STATE,");

  client.print(doorState[0] ? 1 : 0);
  client.print(",");

  client.print(doorState[1] ? 1 : 0);
  client.print(",");

  client.print(doorState[2] ? 1 : 0);
  client.print(",");

  client.println(doorState[3] ? 1 : 0);


  Serial.print("SEND : STATE,");

  Serial.print(doorState[0]);
  Serial.print(",");

  Serial.print(doorState[1]);
  Serial.print(",");

  Serial.print(doorState[2]);
  Serial.print(",");

  Serial.println(doorState[3]);
}

void maintainConnection() {

  if (client.connected()) {

    return;
  }


  client.stop();


  if (millis() - lastReconnectAttempt < 3000) {

    return;
  }


  lastReconnectAttempt = millis();


  Serial.print("Connecting to ");

  Serial.print(indicatorIp);

  Serial.print(":");

  Serial.println(SERVER_PORT);


  if (client.connect(indicatorIp, SERVER_PORT)) {

    Serial.println("TCP CONNECTED");

    // 연결되는 순간 현재 상태 전송
    readAllDoors();

    sendDoorState();

    copyCurrentState();

  } else {

    Serial.println("TCP CONNECTION FAILED");
  }
}
