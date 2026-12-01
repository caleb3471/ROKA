#include <SPI.h>
#include <Ethernet.h>
#include <String.h>


#define really 3

#if defined(WIZ550io_WITH_MACADDRESS) // Use assigned MAC address of WIZ550io
;
#else
byte mac[] = {0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED};
#endif  
IPAddress ip(192,22,6,101);

EthernetServer server(80);

void setup() {
   Serial.begin(9600);
  pinMode(really,OUTPUT);
   

  #if defined(WIZ550io_WITH_MACADDRESS)
    Ethernet.begin(ip);
  #else
    Ethernet.begin(mac, ip);
  #endif  

  server.begin();

  Serial.print("server is at ");
  Serial.println(Ethernet.localIP());

}

void loop() {
//클라이언트 인스턴트 생성
  EthernetClient client = server.available();
//클라이언트 없을시 return
  if(!client){
    return;
  }
//새로운 클라이언트 접속시
  Serial.println("새로운 클라이언트 등장");
    //클라이언트가 보내는 내용 수신
// 개행 문자 까지 첫줄 저장(GET정보)
  String mydata = client.readStringUntil('\n'); 
//GET정보에 falg값이 0일 경우 
  if(mydata.indexOf("flag=0") != -1) {
    digitalWrite(really, LOW);
  }
//GET정보에 falg값이 1일 경우 
  else if(mydata.indexOf("flag=1") != -1){
    digitalWrite(really, HIGH);
  }

//나머지 데이터 srtial write
  while(client.available()){
    Serial.write(client.read());  
  }

//html 본문 
  client.print(F("HTTP/1.1 200 OK\r\nContetnt-Type: text/html\r\n\r\n<!DOCTYPE HTML>\r\n"));
  client.print(F("<html><h1>CCTV POWER MANAGEMENT PAGE (south)</h1><br>"));
  client.print(F("<h1><a href=http://192.22.6.101?flag=1>off</a></h1>"));
  client.print(F("<h1><a href=http://192.22.6.101?flag=0>on</a></h1></html>"));
  

//클라이언트 종료
  client.stop();



}
