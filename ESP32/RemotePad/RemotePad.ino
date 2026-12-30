#include <WiFi.h>
#include <WebServer.h>
#include <esp_system.h>

// Set your own Wi-Fi password here before flashing.
const char* AP_NAME = "RemotePad";
const char* AP_PASSWORD = "RemotePad-4826";
// Optional Windows mobile hotspot credentials for faster screen streaming.
// Leave these blank to use USB preview and the RemotePad access point.
const char* STA_SSID = "";
const char* STA_PASSWORD = "";
WebServer server(80);
String token, serialLine;
String streamHost, streamKey;
String pcStats="null";
uint32_t lastStats=0;
int streamPort=0;
uint32_t lastHighReport=0;
bool sawPC = false;
uint32_t lastPC = 0;
// Two buffers for JPEG preview. Frames are not written to persistent storage.
const size_t MAX_FRAME = 12288;
uint8_t frames[2][MAX_FRAME];
size_t frameExpected=0, frameReceived=0, frameSize=0;
int frontFrame=0;
bool viewWanted=false, screenAllowed=false;
uint32_t lastView=0, frameStarted=0, lastFrame=0;

bool pcOnline() { return sawPC && (uint32_t)(millis() - lastPC) < 3500; }

void setView(bool enabled) {
  if(viewWanted!=enabled) {
    viewWanted=enabled;
    Serial.println(enabled ? "RP:VIEW:1" : "RP:VIEW:0");
  }
  if(!enabled) frameSize=0;
  else lastView=millis();
}

#include "web_page.h"


int bounded(String v, int limit) { long n=v.toInt(); return n < -limit ? -limit : n > limit ? limit : (int)n; }

void setup() {
  Serial.setRxBufferSize(8192);
  Serial.begin(115200);
  WiFi.mode(strlen(STA_SSID) ? WIFI_AP_STA : WIFI_AP);
  WiFi.setSleep(false);
  WiFi.softAP(AP_NAME, AP_PASSWORD, 1, false, 1);
  if(strlen(STA_SSID)) WiFi.begin(STA_SSID, STA_PASSWORD);
  char buf[17]; snprintf(buf,sizeof(buf),"%08lx%08lx",(unsigned long)esp_random(),(unsigned long)esp_random()); token=buf;
  server.on("/", HTTP_GET, [](){
    // Stream the page from flash without copying the entire page into RAM.
    const char* marker=strstr_P(PAGE,"__TOKEN__");
    if(!marker){server.send(500,"text/plain","Page unavailable");return;}
    size_t total=strlen_P(PAGE), before=marker-PAGE;
    server.setContentLength(total-9+token.length());
    server.sendHeader("Cache-Control","no-store");
    server.send(200,"text/html; charset=utf-8","");
    server.sendContent_P(PAGE,before);
    server.sendContent(token);
    server.sendContent_P(marker+9,total-before-9);
  });
  server.on("/health", HTTP_GET, [](){
    server.sendHeader("Cache-Control","no-store");
    String result="{\"pc\":";
    result+=pcOnline()?"true":"false";
    result+=",\"screen\":";
    result+=(pcOnline() && screenAllowed)?"true":"false";
    result+="}";
    server.send(200,"application/json",result);
  });
  server.on("/stats", HTTP_GET, [](){
    server.sendHeader("Cache-Control","no-store");
    String values=(uint32_t)(millis()-lastStats)<12000 ? pcStats : "null";
    server.send(200,"application/json","{\"values\":"+values+"}");
  });
  server.on("/streamcfg", HTTP_GET, [](){
    if(server.arg("token")!=token){server.send(403,"text/plain","Forbidden");return;}
    server.sendHeader("Cache-Control","no-store");
    if(!pcOnline() || !screenAllowed || !streamPort || WiFi.status()!=WL_CONNECTED) {
      server.send(200,"application/json","{\"fast\":false}");return;
    }
    String cfg="{\"fast\":true,\"host\":\""+streamHost+"\",\"port\":"+String(streamPort)+",\"key\":\""+streamKey+"\"}";
    server.send(200,"application/json",cfg);
  });
  server.on("/view", HTTP_POST, [](){
    if(server.arg("token")!=token){server.send(403,"text/plain","Forbidden");return;}
    bool on=server.arg("on")=="1";
    if(on&&(!pcOnline() || !screenAllowed)){server.send(503,"text/plain","Screen unavailable");return;}
    setView(on);server.send(200,"text/plain","OK");
  });
  server.on("/frame", HTTP_GET, [](){
    if(server.arg("token")!=token || !viewWanted){server.send(403,"text/plain","Forbidden");return;}
    lastView=millis();
    server.sendHeader("Cache-Control","no-store");
    if(!frameSize || (uint32_t)(millis()-lastFrame)>15000){server.send(204,"image/jpeg","");return;}
    server.setContentLength(frameSize);
    server.send(200,"image/jpeg","");
    server.sendContent((const char*)frames[frontFrame],frameSize);
  });
  server.on("/cmd", HTTP_POST, [](){
    if(server.arg("token")!=token){server.send(403,"text/plain","Forbidden");return;}
    if(!pcOnline()){server.send(503,"text/plain","PC offline");return;}
    String c=server.arg("c");
    if(c=="MOVE") Serial.printf("RP:MOVE:%d:%d\n",bounded(server.arg("dx"),160),bounded(server.arg("dy"),160));
    else if(c=="STATS") Serial.println("RP:STATS:GET");
    else if(c=="HSCROLL") Serial.printf("RP:HSCROLL:%d\n",bounded(server.arg("dx"),32));
    else if(c=="WINDOW") {
      String mode=server.arg("text");
      if(mode!="MAX" && mode!="MIN" && mode!="RESTORE" && mode!="LEFT" && mode!="RIGHT"){
        server.send(400,"text/plain","Bad window mode");return;
      }
      Serial.print("RP:WINDOW:");Serial.println(mode);
    }
    else if(c=="POINT") {
      String mode=server.arg("text");
      if(mode!="CLICK" && mode!="RIGHT" && mode!="DOWN" && mode!="MOVE" && mode!="UP"){
        server.send(400,"text/plain","Bad pointer mode");return;
      }
      Serial.printf("RP:POINT:%s:%d:%d\n",mode.c_str(),bounded(server.arg("dx"),10000),bounded(server.arg("dy"),10000));
    }
    else if(c=="APP") {
      String app=server.arg("text");
      bool custom=app.length()==4 && app.startsWith("APP") && app[3]>='1' && app[3]<='8';
      if(app!="NOTEPAD" && app!="CALC" && app!="EXPLORER" && app!="SETTINGS" && !custom){
        server.send(400,"text/plain","Bad app");return;
      }
      Serial.print("RP:APP:");Serial.println(app);
    }
    else if(c=="SCROLL") Serial.printf("RP:SCROLL:%d\n",bounded(server.arg("dx"),32));
    else if(c=="KBD") {
      String k=server.arg("text"); int m=bounded(server.arg("dx"),31);
      bool valid=k.length()>0 && k.length()<=20 && m>=0 && m<=15;
      for(size_t i=0;i<k.length() && valid;i++){char a=k[i];valid=(a>='A'&&a<='Z')||(a>='0'&&a<='9')||a=='_';}
      if(!valid){server.send(400,"text/plain","Bad key");return;}
      Serial.printf("RP:KBD:%d:%s\n",m,k.c_str());
    }
    else if(c=="TEXT" || c=="CLIP" || c=="PASTE") {
      String t=server.arg("text"); bool valid=t.length()>0 && t.length()<=320;
      for(size_t i=0;i<t.length() && valid;i++){char a=t[i];valid=(a>='A'&&a<='Z')||(a>='a'&&a<='z')||(a>='0'&&a<='9')||a=='+'||a=='/'||a=='=';}
      if(!valid){server.send(400,"text/plain","Bad text");return;}
      Serial.print(c=="TEXT" ? "RP:TEXT:" : c=="CLIP" ? "RP:CLIP:" : "RP:PASTE:");Serial.println(t);
    } else {
      const char* keys[]={"LEFT","RIGHT","DOUBLE","MIDDLE","HOLD","RELEASE","KEEPHOLD","ALT_TAB","WIN_D","WIN_E","CTRL_L","ESC","ENTER","TAB"};
      bool ok=false;for(const char* k:keys) if(c==k)ok=true;
      if(!ok){server.send(400,"text/plain","Bad command");return;}
      Serial.print("RP:KEY:");Serial.println(c);
    }
    server.send(200,"text/plain","OK");
  });
  server.begin();
}
void loop() {
  if(frameExpected && (uint32_t)(millis()-frameStarted)>8000) {
    frameExpected=frameReceived=0;serialLine="";
  }
  while(Serial.available()) {
    uint8_t c=Serial.read();
    if(frameExpected) {
      frames[1-frontFrame][frameReceived++]=c;
      if(frameReceived==frameExpected) {
        int back=1-frontFrame;
        if(viewWanted && frameReceived>=4 && frames[back][0]==0xff && frames[back][1]==0xd8 &&
           frames[back][frameReceived-2]==0xff && frames[back][frameReceived-1]==0xd9) {
          frontFrame=back;frameSize=frameReceived;lastFrame=millis();
        }
        frameExpected=frameReceived=0;
      }
    } else if(c=='\n') {
      serialLine.trim();
      if(serialLine=="RP:READY" || serialLine=="RP:READY:0" || serialLine=="RP:READY:1"){
        sawPC=true;lastPC=millis();screenAllowed=serialLine=="RP:READY:1";
      }
      else if(serialLine=="RP:STREAM:OFF"){streamPort=0;streamHost="";streamKey="";}
      else if(serialLine.startsWith("RP:STATS:")) {
        int cpu,ram,disk,bat; char extra;
        if(sscanf(serialLine.c_str()+9,"%d,%d,%d,%d%c",&cpu,&ram,&disk,&bat,&extra)==4 &&
           cpu>=-1 && cpu<=100 && ram>=0 && ram<=100 && disk>=0 && disk<=100 && bat>=-1 && bat<=100) {
          pcStats="["+String(cpu)+","+String(ram)+","+String(disk)+","+String(bat)+"]";lastStats=millis();
        }
      }
      else if(serialLine.startsWith("RP:STREAM:")) {
        String rest=serialLine.substring(10);
        int a=rest.indexOf(':'), b=rest.indexOf(':',a+1);
        if(a>0 && b>a) {
          String host=rest.substring(0,a), key=rest.substring(b+1);
          int port=rest.substring(a+1,b).toInt(); IPAddress ip;
          bool valid=ip.fromString(host) && port>0 && port<=65535 && key.length()>=32 && key.length()<=64;
          for(size_t i=0;i<key.length() && valid;i++) {
            char k=key[i]; valid=(k>='a'&&k<='z')||(k>='A'&&k<='Z')||(k>='0'&&k<='9')||k=='-'||k=='_';
          }
          if(valid){streamHost=host;streamPort=port;streamKey=key;}
        }
      }
      else if(serialLine.startsWith("RP:FRAME:")) {
        long n=serialLine.substring(9).toInt();
        if(n>0 && n<=(long)MAX_FRAME){frameExpected=n;frameReceived=0;frameStarted=millis();}
      }
      serialLine="";
    } else if(serialLine.length()<128) serialLine+=(char)c;
    else serialLine="";
  }
  if(viewWanted && ((uint32_t)(millis()-lastView)>12000 || !pcOnline() || !screenAllowed)) setView(false);
  if(WiFi.status()==WL_CONNECTED && (uint32_t)(millis()-lastHighReport)>10000) {
    lastHighReport=millis();Serial.print("RP:NET:");Serial.println(WiFi.localIP());
  }
  server.handleClient();delay(2);
}
