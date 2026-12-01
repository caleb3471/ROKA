#include <SPI.h>
#include <Ethernet.h>

byte mac[] = {
  0xAA, 0xAA, 0xAA, 0x00, 0x00, 0x02
};

IPAddress localIP(192, 22, 202, 151);
EthernetServer server(5000);
EthernetClient client;

char receiveBuffer[32];
byte bufferIndex = 0;
bool doorState[4];

const byte LED1 = 2;
const byte LED2 = 3;
const byte LED3 = 5;
const byte LED4 = 6;

const byte BELL = 7;

void setup() {
  Serial.begin(115200);


  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);
  pinMode(LED4, OUTPUT);

  pinMode(BELL, OUTPUT);


  // 최초 모든 출력 OFF
  digitalWrite(LED1, LOW);
  digitalWrite(LED2, LOW);
  digitalWrite(LED3, LOW);
  digitalWrite(LED4, LOW);

  digitalWrite(BELL, LOW);


  // SD 비활성화
  pinMode(4, OUTPUT);
  digitalWrite(4, HIGH);


  // Ethernet 초기화
  Ethernet.begin(mac, localIP);


  // TCP 서버 시작
  server.begin();


  Serial.print("Server IP : ");
  Serial.println(Ethernet.localIP());

  Serial.println("TCP Server Started");

}

void loop() {
    EthernetClient newClient = server.available();


  if (newClient) {

    // 현재 Client로 사용
    client = newClient;
  }

    while (client && client.available()) {

    // 한 글자씩 읽기
    char c = client.read();


    // 줄바꿈을 만나면
    if (c == '\n') {

      // 문자열 마지막 표시
      receiveBuffer[bufferIndex] = '\0';


      // 메시지 처리
      processMessage(receiveBuffer);


      // 다음 메시지를 위해 초기화
      bufferIndex = 0;
    }

    else {

      // 버퍼 크기를 넘지 않을 때만 저장
      if (bufferIndex < sizeof(receiveBuffer) - 1) {

        receiveBuffer[bufferIndex] = c;

        bufferIndex++;
      }
    }
  }
}

void processMessage(char *message) {

  Serial.print("RX : ");
  Serial.println(message);


  int d1, d2, d3, d4;


  // STATE,0,1,0,0 형식을 분석
  int result = sscanf(
    message,
    "STATE,%d,%d,%d,%d",
    &d1,
    &d2,
    &d3,
    &d4
  );


  // 정확하게 4개의 값을 읽었다면
  if (result == 4) {

    doorState[0] = d1;
    doorState[1] = d2;
    doorState[2] = d3;
    doorState[3] = d4;


    updateOutputs();


    client.println("ACK");
  }
}

void updateOutputs() {

  digitalWrite(
    LED1,
    doorState[0] ? HIGH : LOW
  );


  digitalWrite(
    LED2,
    doorState[1] ? HIGH : LOW
  );


  digitalWrite(
    LED3,
    doorState[2] ? HIGH : LOW
  );


  digitalWrite(
    LED4,
    doorState[3] ? HIGH : LOW
  );


  // 한 개라도 문이 열려 있으면 true
  bool alarm =
    doorState[0] ||
    doorState[1] ||
    doorState[2] ||
    doorState[3];


  // 비상벨 제어
  digitalWrite(
    BELL,
    alarm ? HIGH : LOW
  );
}