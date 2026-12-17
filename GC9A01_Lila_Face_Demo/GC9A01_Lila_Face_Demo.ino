#include <Adafruit_GC9A01A.h>
#include <Adafruit_GFX.h>
#include <SPI.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ArduinoOTA.h>
#include "OtaKey.h"
#include "LocalConfig.h"
Preferences prefs;
WebServer setupWeb(80);
WebServer controlWeb(81);
bool otaReady=false, otaBusy=false, apReady=false;
uint32_t wifiStarted=0;
String netSsid,netPass;
void startNetwork(){
  prefs.begin("lcdnet",false);
  netSsid=prefs.getString("ssid","");
  netPass=prefs.getString("pass","");
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("lilabot-lcd");
  WiFi.setAutoReconnect(true);
  if(netSsid.length())WiFi.begin(netSsid.c_str(),netPass.c_str());
  wifiStarted=millis();
}
void networkLoop(){
  if(WiFi.status()==WL_CONNECTED){
    if(!otaReady){
      if(apReady){setupWeb.stop();WiFi.softAPdisconnect(true);WiFi.mode(WIFI_STA);apReady=false;}
      ArduinoOTA.setHostname("lilabot-lcd");
      ArduinoOTA.setPassword(OTA_KEY);
      ArduinoOTA.onStart([](){otaBusy=true;});
      ArduinoOTA.onError([](ota_error_t){otaBusy=false;});
      ArduinoOTA.begin();
      configTime(0,0,"pool.ntp.org","time.google.com");
      Serial.print("IP: ");Serial.println(WiFi.localIP());
      otaReady=true;
    }
    ArduinoOTA.handle();
  }else{
    if(otaReady){ArduinoOTA.end();otaReady=false;otaBusy=false;wifiStarted=millis();}
    if(!apReady && millis()-wifiStarted>15000){
      WiFi.mode(WIFI_AP_STA);
      WiFi.softAP("LilaBot-LCD-Setup",SETUP_AP_KEY);
      setupWeb.on("/",HTTP_GET,[](){
        setupWeb.send(200,"text/html","<meta name=viewport content='width=device-width,initial-scale=1'><h2>LCD Wi-Fi setup</h2><form method=POST action=/save><label>SSID <input name=s required></label><p><label>Password <input name=p type=password required></label><p><button>Connect</button></form>");
      });
      setupWeb.on("/save",HTTP_POST,[](){
        String a=setupWeb.arg("s"),b=setupWeb.arg("p");
        if(!a.length()||a.length()>32||b.length()>63){setupWeb.send(400,"text/plain","Invalid credentials");return;}
        prefs.putString("ssid",a);prefs.putString("pass",b);
        setupWeb.send(200,"text/plain","Connecting. Rejoin your home Wi-Fi.");
        delay(250);ESP.restart();
      });
      setupWeb.begin();apReady=true;
      Serial.println("SETUP AP: LilaBot-LCD-Setup 192.168.4.1");
    }
    if(apReady)setupWeb.handleClient();
  }
}

#include <math.h>
#include <sys/time.h>
#include <time.h>
#include <stdlib.h>
Adafruit_GC9A01A display(&SPI,0,7,1);
GFXcanvas16 screen(240,240);
uint32_t shownAt=0;
constexpr int motionPin=5;
volatile bool motionEdge=false;
uint32_t lastMotion=0, lastWakeEdge=0, clockMinute=0;
bool clockMode=false;
String previousPrinterState="";
void IRAM_ATTR onMotion(){motionEdge=true;}

const uint16_t bg=0x0863;
uint32_t nextLook=0,nextBlink=1800,blinkStart=0,nextRoll=3200,rollStart=0;
float gx=0,gy=0,target=0;
bool oldFace=false, synced=false;
uint32_t lastSecond=0;
void label(const char* s,int x,int y,int size,uint16_t c){
  int16_t a,b;uint16_t w,h;
  screen.setTextSize(size);screen.getTextBounds(s,0,y,&a,&b,&w,&h);
  screen.setCursor(x-w/2,y);screen.setTextColor(c,bg);screen.print(s);
}
void serialClock(){
  static char buf[20];static int n=0;
  while(Serial.available()){
    char c=Serial.read();
    if(c=='\r')continue;
    if(c=='\n'){
      buf[n]=0;n=0;char* e;
      unsigned long v=strtoul(buf,&e,10);
      if(!*e && v>1700000000UL && v<4102444800UL){
        timeval tv={static_cast<time_t>(v),0};settimeofday(&tv,nullptr);
        synced=true;lastSecond=0;Serial.println("CLOCK OK");
      }
    }else if(n<19)buf[n++]=c;
  }
}
void clockBase(){
  screen.fillScreen(bg);screen.drawCircle(119,119,116,0x2948);
  screen.drawCircle(119,119,115,0x2948);
  label("ISTANBUL",120,43,2,0x9CF5);
  screen.drawFastHLine(32,120,176,0x2948);
  screen.drawFastVLine(120,135,43,0x2948);
  label("SICAKLIK",69,137,1,0xFD04);label("NEM",171,137,1,0x6DFF);
  label("24.6\xF8" "C",69,153,2,0xFD04);label("58%",171,153,3,0x6DFF);
  label("DEMO",120,202,1,0x9CF5);lastSecond=0;
}
uint32_t lastPoll=0;
void ring(float p,uint16_t color){
  screen.fillCircle(120,120,115,0x2948);
  screen.fillCircle(120,120,107,bg);
  p=constrain(p,0.0f,1.0f);
  if(p<=0)return;
  for(int y=-115;y<=115;y++){
    for(int x=-115;x<=115;x++){
      int r2=x*x+y*y;
      if(r2<=115*115 && r2>107*107){
        float a=atan2f((float)x,(float)-y);
        if(a<0)a+=6.283185307f;
        if(a<=p*6.283185307f)screen.drawPixel(120+x,120+y,color);
      }
    }
  }
}

const char* FW_VERSION="2.4.9-community";
String printerName="HI COMBO",printerIP=DEFAULT_PRINTER_IP;
uint16_t moonPort=7125,fluiddPort=4408;
String printerBase(uint16_t port){return "http://"+printerIP+":"+String(port);}
void loadPrinter(){printerName=prefs.getString("prName","HI COMBO");printerIP=prefs.getString("prIP",DEFAULT_PRINTER_IP);moonPort=prefs.getUShort("prMoon",7125);fluiddPort=prefs.getUShort("prFluidd",4408);}
bool parsePort(String s,uint16_t &v){if(!s.length()||s.length()>5)return false;for(unsigned i=0;i<s.length();i++)if(!isdigit(s[i]))return false;long n=s.toInt();if(n<1||n>65535)return false;v=n;return true;}
const uint16_t orange=0xFC43, mint=0x47F4, muted=0x9CF5, blue=0x6DFF, track=0x2948;
int page=0, restLevel=HIGH, rawLevel=HIGH, stableLevel=HIGH;
uint32_t rawSince=0, lastFrame=0, bootAt=0;
bool booting=true, online=false, cfsOK=false, cfsEmpty=false;
float progress=0,nozzle=0,bed=0,nt=0,bt=0,elapsed=0,displayProgress=0,velocity=0,flow=0,speedFactor=0,accel=0,maxVelocity=0,np=0,bp=0,hotFan=0,partFan=0,mcu=0,cfsTemp=0,cfsRH=0;
int layer=0,layers=0;
String state="unknown",activeSlot="",remainingSlot[4];
uint16_t spool[4]={0,0,0,0};
void txt(const char* s,int x,int y,int z,uint16_t c){screen.setTextSize(z);screen.setTextColor(c);screen.setCursor(x-(int)strlen(s)*6*z/2,y);screen.print(s);}
void flushScreen(){display.drawRGBBitmap(0,0,screen.getBuffer(),240,240);}
void splash(){
 screen.fillScreen(0x0863);
 uint16_t lilac=display.color565(181,138,255);
 screen.drawCircle(120,105,57,lilac);screen.drawCircle(120,105,56,lilac);
 screen.fillRoundRect(75,68,90,73,23,lilac);
 screen.fillRoundRect(91,85,17,24,7,0x0863);screen.fillRoundRect(132,85,17,24,7,0x0863);
 screen.drawLine(109,121,120,127,0x0863);screen.drawLine(120,127,131,121,0x0863);
 txt("LILABOT",120,174,3,0xFFFF);txt("PRINT MONITOR",120,206,1,lilac);
 flushScreen();
}
void bar(int x,int y,int w,float p,uint16_t c){screen.fillRoundRect(x,y,w,4,2,track);int n=int(w*constrain(p,0.0f,1.0f));if(n>0)screen.fillRect(x,y,n,4,c);}
void arc(int cx,int cy,int r,int thick,float p,uint16_t c){
 screen.fillCircle(cx,cy,r,track);screen.fillCircle(cx,cy,r-thick,bg);
 if(p<=0)return;
 for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++){int d=x*x+y*y;if(d<=r*r&&d>(r-thick)*(r-thick)){float a=atan2f(x,-y);if(a<0)a+=6.2831853f;if(a<=6.2831853f*p)screen.drawPixel(cx+x,cy+y,c);}}
}
void duration(char* b,size_t n,float sec){unsigned long m=(unsigned long)max(0.0f,sec)/60;snprintf(b,n,"%02lu:%02lu",m/60,m%60);}
struct Region {const char* name;float lat,lon;const char* tz;};
const Region regions[]={{"Tuzla",40.82,29.30,"Europe/Istanbul"},{"Pendik",40.88,29.25,"Europe/Istanbul"},{"Kartal",40.90,29.19,"Europe/Istanbul"},{"Maltepe",40.94,29.13,"Europe/Istanbul"},{"Kadikoy",40.99,29.03,"Europe/Istanbul"},{"Istanbul",41.01,28.97,"Europe/Istanbul"},{"Gebze",40.80,29.43,"Europe/Istanbul"},{"Bursa",40.19,29.06,"Europe/Istanbul"},{"Ankara",39.93,32.86,"Europe/Istanbul"},{"Izmir",38.42,27.14,"Europe/Istanbul"},{"Dusseldorf",51.23,6.77,"Europe/Berlin"},{"Breda",51.59,4.78,"Europe/Amsterdam"},{"Rotterdam",51.92,4.48,"Europe/Amsterdam"}};
constexpr int regionCount=sizeof(regions)/sizeof(regions[0]);
int regionIndex=0,utcOffset=10800,weatherCode=-1,weatherDay=1;
float outdoorTemp=0;
bool weatherOK=false;
uint32_t weatherTry=0,weatherAt=0;
int weatherHTTP=0;
String weatherError="Not fetched";
void fetchWeather(){
 uint32_t t=millis();if(WiFi.status()!=WL_CONNECTED||(weatherTry&&t-weatherTry<(weatherOK?900000UL:60000UL)))return;
 weatherTry=t;WiFiClient client;HTTPClient h;h.setConnectTimeout(5000);h.setTimeout(5000);h.useHTTP10(true);
 const Region &r=regions[regionIndex];String url="http://api.open-meteo.com/v1/forecast?latitude="+String(r.lat,4)+"&longitude="+String(r.lon,4)+"&current=temperature_2m,weather_code,is_day&timezone="+String(r.tz);
 weatherError="HTTP begin failed";
 if(h.begin(client,url)){weatherHTTP=h.GET();if(weatherHTTP==200){JsonDocument j;DeserializationError e=deserializeJson(j,h.getString());if(e){weatherError=String("JSON: ")+e.c_str();}else if(j["current"]["temperature_2m"].isNull()){weatherError="Missing temperature";}else{outdoorTemp=j["current"]["temperature_2m"].as<float>();weatherCode=j["current"]["weather_code"]|-1;weatherDay=j["current"]["is_day"]|1;utcOffset=j["utc_offset_seconds"]|10800;weatherOK=true;weatherAt=millis();weatherError="OK";}}else weatherError=weatherHTTP<0?HTTPClient::errorToString(weatherHTTP):String("HTTP ")+weatherHTTP;h.end();}
 Serial.printf("Weather HTTP=%d %s\n",weatherHTTP,weatherError.c_str());
}
void weatherIcon(int x,int y){
 if(weatherCode<0)return;
 if(weatherCode==0||weatherCode==1){
  if(weatherDay){screen.drawCircle(x,y,6,blue);for(int i=0;i<8;i++){float a=i*.785398f;screen.drawLine(x+int(9*cosf(a)),y+int(9*sinf(a)),x+int(12*cosf(a)),y+int(12*sinf(a)),blue);}}
  else{screen.fillCircle(x,y,9,blue);screen.fillCircle(x+4,y-4,8,bg);}if(weatherCode==0)return;
 }
 screen.drawCircle(x-6,y,5,blue);screen.drawCircle(x+1,y-4,7,blue);screen.drawCircle(x+8,y,5,blue);screen.fillRect(x-10,y-3,21,7,bg);screen.drawFastHLine(x-10,y+5,21,blue);
 if(weatherCode>=51){for(int i=-7;i<=7;i+=7){if(weatherCode>=71&&weatherCode<=77){screen.drawLine(x+i-2,y+8,x+i+2,y+12,blue);screen.drawLine(x+i+2,y+8,x+i-2,y+12,blue);}else screen.drawLine(x+i,y+8,x+i-2,y+13,blue);}}
 else if(weatherCode==45||weatherCode==48){screen.drawFastHLine(x-9,y+9,18,blue);screen.drawFastHLine(x-6,y+12,12,blue);}
}
void idleClock(){
 screen.fillScreen(bg);char b[32];time_t now=time(nullptr);tm local={};
 bool good=now>1700000000;if(good){now+=utcOffset;gmtime_r(&now,&local);}
 for(int i=0;i<60;i++){float a=i*0.104719755f;int r=i%5==0?96:100;screen.drawLine(120+int(107*sinf(a)),120-int(107*cosf(a)),120+int(r*sinf(a)),120-int(r*cosf(a)),i%5==0?orange:0xBDF7);}
 screen.drawCircle(120,120,88,track);
 if(good){bool filling=(local.tm_min%2)==0;int steps=local.tm_sec*12;for(int i=0;i<720;i++){if(filling?i<steps:i>=steps){float a=i*.00872664626f;screen.drawLine(120+int(roundf(109*sinf(a))),120-int(roundf(109*cosf(a))),120+int(roundf(117*sinf(a))),120-int(roundf(117*cosf(a))),orange);}}}
 txt("LILABOT",120,49,2,0x9E59);
 if(good)strftime(b,sizeof(b),"%A",&local);else strcpy(b,"SYNCING");for(char* p=b;*p;p++)*p=toupper((unsigned char)*p);txt(b,120,72,2,muted);
 if(good)strftime(b,sizeof(b),"%H:%M",&local);else strcpy(b,"--:--");txt(b,120,94,6,0xE77D);
  bool fresh=weatherOK&&millis()-weatherAt<3600000UL;int tx=fresh?102:120;if(fresh)snprintf(b,sizeof(b),"%.0f C",outdoorTemp);else strcpy(b,"-- C");txt(b,tx,145,2,orange);int dx=tx-int(strlen(b))*6+(int(strlen(b))-2)*12+5;screen.drawCircle(dx,148,3,orange);if(fresh)weatherIcon(151,151);
 screen.drawFastHLine(76,170,88,track);if(good)strftime(b,sizeof(b),"%d %b %Y",&local);else strcpy(b,"NTP");txt(b,120,182,2,0x9E59);
 txt(regions[regionIndex].name,120,205,1,muted);flushScreen();
}
int faceOverride=-1;
void face(uint32_t t){
 int mode=!online||state=="error"||state=="cancelled"||state=="paused"||cfsEmpty?3:state=="complete"?2:state=="printing"?1:0;
 if(faceOverride>=0)mode=faceOverride;
 uint16_t paper=mode==3?0xFF1B:mode==2?0xDF7C:mode==1?0xE77E:0xDF7D;
 uint16_t ink=mode==3?0xC127:mode==2?0x240B:mode==1?0x2AF0:0x2B6E;
 uint16_t accent=mode==3?0xF32E:mode==1?orange:0x9637;
 screen.fillScreen(paper);screen.drawCircle(120,120,111,accent);screen.drawCircle(120,120,110,accent);
 txt("LILABOT",120,32,2,ink);
 bool blink=t%4200<150;int shift=int(5*sinf(t/1300.0f));
 for(int x=77;x<=163;x+=86){
  if(mode==2){for(int i=-19;i<=19;i++)screen.fillCircle(x+i,107-int(20*(1-i*i/361.0f)),5,ink);}
  else if(mode==3){screen.fillRoundRect(x-21,102,42,26,10,ink);screen.drawLine(x-23,80+(x>120?17:0),x+23,80+(x<120?17:0),ink);for(int j=1;j<8;j++)screen.drawLine(x-23,80+j+(x>120?17:0),x+23,80+j+(x<120?17:0),ink);}
  else if(blink)screen.fillRoundRect(x-23,107,46,5,2,ink);
  else{screen.fillRoundRect(x-24,79,48,60,22,ink);screen.fillRoundRect(x-11+shift,88,15,23,7,0xFFFF);screen.fillCircle(x+10,120,5,accent);}
 }
 if(mode==2){screen.fillRoundRect(90,137,60,30,14,ink);screen.fillRoundRect(104,153,32,8,4,0xF535);}
 else for(int i=-20;i<=20;i++){int y=mode==3?151-int(12*(1-i*i/400.0f)):150+int(9*(1-i*i/400.0f));screen.fillCircle(120+i,y,3,ink);}
 screen.fillRoundRect(41,145,24,8,4,0xED55);screen.fillRoundRect(175,145,24,8,4,0xED55);
 txt(mode==3?"PRINTER ALERT":mode==2?"PRINT COMPLETE":mode==1?"PRINTING":"STANDING BY",120,190,1,ink);screen.fillCircle(120,210,3,accent);flushScreen();
}
void speedGauge(float p){
 p=constrain(p,0.0f,1.0f);
 for(int i=0;i<=270;i++){float a=(225+i)*0.01745329252f;int x=120+int(103*sinf(a)),y=120-int(103*cosf(a));screen.fillCircle(x,y,6,i<=270*p&&p>0?orange:track);}
}
float meshZ[9][9],meshMin=0,meshMax=0;
bool meshOK=false;
uint32_t meshAt=0;
void fetchMesh(){
 meshAt=millis();meshOK=false;if(WiFi.status()!=WL_CONNECTED)return;
 HTTPClient h;h.setConnectTimeout(600);h.setTimeout(1000);h.begin(printerBase(moonPort) + "/printer/objects/query?bed_mesh=probed_matrix");
 if(h.GET()==200){JsonDocument j;if(!deserializeJson(j,h.getStream())){JsonArray arr=j["result"]["status"]["bed_mesh"]["probed_matrix"].as<JsonArray>();if(arr.size()==9){bool good=true;float lo=1000,hi=-1000;for(int y=0;y<9;y++){if(arr[y].size()!=9){good=false;break;}for(int x=0;x<9;x++){if(!arr[y][x].is<float>()){good=false;break;}float z=arr[y][x].as<float>();meshZ[y][x]=z;lo=min(lo,z);hi=max(hi,z);}}if(good){meshMin=lo;meshMax=hi;meshOK=true;}}}}h.end();
}
void drawMesh(){
 if(!meshAt||millis()-meshAt>=30000)fetchMesh();
 screen.fillScreen(bg);screen.drawCircle(120,120,114,orange);screen.drawCircle(120,120,113,orange);txt("BED MESH",120,18,2,muted);txt("9 x 9 PROBE GRID",120,36,1,muted);
 if(!meshOK){txt("NO MESH DATA",120,110,2,orange);flushScreen();return;}
 for(int y=0;y<9;y++)for(int x=0;x<9;x++){float z=meshZ[y][x];uint16_t c=z<0?display.color565(40,115+int(70*constrain((z+.076f)/.076f,0.0f,1.0f)),220):z<.08f?0x5634:z<.16f?0xA64C:z<.24f?0xF62A:z<.30f?0xF446:0xE287;screen.fillRoundRect(53+x*15,48+(8-y)*15,14,14,1,c);}
 txt("Y",36,110,1,blue);txt("FRONT / X",120,184,1,muted);txt("TOTAL DEVIATION",120,195,1,muted);char b[24];snprintf(b,sizeof(b),"%.3f mm",meshMax-meshMin);txt(b,120,207,2,orange);flushScreen();
}
void drawPage(){
 if(booting)return;if(clockMode){idleClock();return;}if(page==5){face(millis());return;}if(page==6){drawMesh();return;}
 screen.fillScreen(bg);char b[48];
 if(!online){txt("OFFLINE",120,100,3,orange);txt("Retrying...",120,145,2,muted);flushScreen();return;}
 if(page==0){
 ring(progress,display.color565(255,136,31));label(printerName.c_str(),120,25,printerName.length()<=15?2:1,muted);
  snprintf(b,sizeof(b),"%d%%",int(progress*100));label(b,120,53,6,mint);
  label(state=="printing"||state=="complete"?"completed":state.c_str(),120,105,2,mint);
  screen.drawFastHLine(35,130,170,0x2948);
  label("NOZZLE",70,137,1,0xFD04);label("BED",170,137,1,0x6DFF);
  snprintf(b,sizeof(b),"%.0f\xF8",nozzle);label(b,70,149,3,0xFD04);
  snprintf(b,sizeof(b),"%.1f\xF8",bed);label(b,170,149,3,0x6DFF);
  screen.fillRoundRect(43,174,54,4,2,0x2948);
  screen.fillRoundRect(143,174,54,4,2,0x2948);
  int nw=nt>0?int(54*constrain(nozzle/nt,0.0f,1.0f)):0;
  int bw=bt>0?int(54*constrain(bed/bt,0.0f,1.0f)):0;
  if(nw>0)screen.fillRect(43,174,nw,4,0xFD04);
  if(bw>0)screen.fillRect(143,174,bw,4,0x6DFF);
  snprintf(b,sizeof(b),"SET %.0f\xF8",nt);label(b,70,182,1,muted);
  snprintf(b,sizeof(b),"SET %.0f\xF8",bt);label(b,170,182,1,muted);
  label("LAYER",120,194,1,muted);
  if(layers>0)snprintf(b,sizeof(b),"%d/%d",layer,layers);else snprintf(b,sizeof(b),"--/--");
  label(b,120,206,2,muted);
 }else if(page==1){
 ring(progress,orange);txt("PRINT TIME",120,30,2,muted);txt("ELAPSED",120,65,1,muted);duration(b,sizeof(b),elapsed);txt(b,120,82,4,mint);
 screen.drawFastHLine(35,120,170,track);txt("REMAINING EST.",120,137,1,muted);
 float rem=state=="complete"?0:displayProgress>0.01f&&displayProgress<=1?elapsed*(1-displayProgress)/displayProgress:-1;
 if(rem<0)strcpy(b,"--:--");else duration(b,sizeof(b),rem);txt(b,120,155,4,orange);
 time_t now=time(nullptr);if(now>1700000000&&rem>=0&&(state=="printing"||state=="complete")){now+=utcOffset+(time_t)rem;tm local;gmtime_r(&now,&local);strftime(b,sizeof(b),"FINISH %H:%M",&local);}else strcpy(b,"FINISH --:--");txt(b,120,199,1,muted);
 }else if(page==2){
 screen.drawCircle(120,120,111,orange);screen.drawCircle(120,120,110,orange);txt("CFS MONITOR",120,28,2,muted);
 if(!cfsOK){txt("NOT CONNECTED",120,111,2,orange);}else{
 snprintf(b,sizeof(b),"%.0f\xF8",cfsTemp);txt(b,70,54,3,0xFD04);snprintf(b,sizeof(b),"%.0f%%",cfsRH);txt(b,170,54,3,blue);
 txt("TEMP",70,84,1,muted);txt("HUMIDITY",170,84,1,muted);
 for(int i=0;i<4;i++){int x=48+48*i;char a[2]={(char)('A'+i),0};char* end=nullptr;long raw=strtol(remainingSlot[i].c_str(),&end,10);bool valid=end!=remainingSlot[i].c_str()&&*end==0;int pct=valid?constrain(raw,0L,100L):0;
 screen.fillCircle(x,130,18,track);screen.fillCircle(x,130,9,bg);
 uint16_t filamentColor=spool[i]?spool[i]:0x7BEF;
 for(int k=0;k<pct*36/10;k++){float q=k*.01745329252f;screen.drawLine(x+int(10*sinf(q)),130-int(10*cosf(q)),x+int(18*sinf(q)),130-int(18*cosf(q)),filamentColor);}
 screen.fillCircle(x,130,4,filamentColor);screen.drawCircle(x,130,20,activeSlot==a?orange:muted);txt(a,x,155,2,muted);
 char pb[8];if(valid)snprintf(pb,sizeof(pb),"%d%%",pct);else strcpy(pb,"--");txt(pb,x,175,1,valid&&pct<=10?0xF986:mint);}
 snprintf(b,sizeof(b),"ACTIVE: %s",activeSlot.c_str());txt(b,120,199,2,orange);
 }
 }else if(page==3){
 speedGauge(maxVelocity>0?velocity/maxVelocity:0);txt("LIVE SPEED",120,57,2,muted);snprintf(b,sizeof(b),"%.0f",velocity);txt(b,120,81,6,orange);txt("mm/s",120,131,2,muted);
 snprintf(b,sizeof(b),"FLOW %.0f%%",flow*100);txt(b,120,154,2,blue);snprintf(b,sizeof(b),"SPEED %.0f%%",speedFactor*100);txt(b,120,175,2,mint);snprintf(b,sizeof(b),"ACCEL %.0f",accel);txt(b,120,199,1,muted);
 }else{
 screen.drawCircle(120,120,112,track);screen.drawCircle(120,120,111,track);txt("SYSTEM HEALTH",120,30,2,muted);float v[]={np,bp,hotFan,partFan};uint16_t c[]={0xFD04,blue,mint,0xA51D};const char* names[]={"NOZZLE","BED","HOTEND","FAN0"};
 for(int i=0;i<4;i++){int x=70+100*(i%2),y=79+79*(i/2);arc(x,y,26,5,v[i],c[i]);snprintf(b,sizeof(b),"%.0f%%",v[i]*100);txt(b,x,y-7,2,c[i]);txt(names[i],x,y+31,1,muted);}
 snprintf(b,sizeof(b),"MCU %.1f C",mcu);txt(b,120,211,1,muted);
 }
 flushScreen();
}
void pollPrinter(){
 bool ok=false;
 if(WiFi.status()==WL_CONNECTED){
 HTTPClient h;h.setConnectTimeout(600);h.setTimeout(1100);
 h.begin(printerBase(moonPort) + "/printer/objects/query?print_stats=state,print_duration&display_status=progress&extruder=temperature,target,power&heater_bed=temperature,target,power&virtual_sdcard=layer,layer_count,progress&gcode_move=speed_factor,extrude_factor&motion_report=live_velocity&toolhead=max_velocity,max_accel&heater_fan%20hotend_fan=speed&output_pin%20fan0=value&temperature_sensor%20mcu_temp=temperature&box=T1,filament_useup");
 if(h.GET()==200){JsonDocument doc;if(!deserializeJson(doc,h.getStream())){
 auto a=doc["result"]["status"];if(!a["print_stats"]["state"].isNull()){
 String next=a["print_stats"]["state"]|"unknown";if(next=="printing"&&previousPrinterState!="printing"){clockMode=false;page=0;lastMotion=millis();}else if(previousPrinterState.length()&&next!=previousPrinterState&&(next=="complete"||next=="error"||next=="paused")){if(clockMode){clockMode=false;page=0;}lastMotion=millis();}
 previousPrinterState=next;state=next;progress=constrain(a["virtual_sdcard"]["progress"]|0.0f,0.0f,1.0f);displayProgress=a["display_status"]["progress"]|0.0f;
 elapsed=a["print_stats"]["print_duration"]|0.0f;nozzle=a["extruder"]["temperature"]|0.0f;nt=a["extruder"]["target"]|0.0f;np=a["extruder"]["power"]|0.0f;
 bed=a["heater_bed"]["temperature"]|0.0f;bt=a["heater_bed"]["target"]|0.0f;bp=a["heater_bed"]["power"]|0.0f;
 layer=a["virtual_sdcard"]["layer"]|0;layers=a["virtual_sdcard"]["layer_count"]|0;
 flow=a["gcode_move"]["extrude_factor"]|0.0f;speedFactor=a["gcode_move"]["speed_factor"]|0.0f;velocity=a["motion_report"]["live_velocity"]|0.0f;maxVelocity=a["toolhead"]["max_velocity"]|0.0f;accel=a["toolhead"]["max_accel"]|0.0f;
 hotFan=a["heater_fan hotend_fan"]["speed"]|0.0f;partFan=a["output_pin fan0"]["value"]|0.0f;mcu=a["temperature_sensor mcu_temp"]["temperature"]|0.0f;
 auto cf=a["box"]["T1"];cfsOK=String(cf["state"]|"None")=="connect";cfsEmpty=(a["box"]["filament_useup"]|0)!=0;
 if(cfsOK){cfsTemp=String(cf["temperature"]|"0").toFloat();cfsRH=String(cf["dry_and_humidity"]|"0").toFloat();activeSlot=cf["filament"]|"-";
 for(int i=0;i<4;i++){remainingSlot[i]=cf["remain_len"][i]|"-";String cs=cf["color_value"][i]|"0000000";unsigned long rgb=strtoul(cs.c_str(),nullptr,16)&0xFFFFFF;spool[i]=display.color565(rgb>>16,rgb>>8,rgb);}}
 ok=true;
 }}}
 h.end();
 }
 online=ok; if(!ok)cfsOK=false;
}
bool webReady=false, pinned=false; uint32_t flashUntil=0;
void controlLoop(){
 if(WiFi.status()!=WL_CONNECTED){if(webReady){controlWeb.stop();webReady=false;}return;}
 if(!webReady){
 controlWeb.on("/",HTTP_GET,[](){
 String html=R"HTML(<!doctype html><html><meta name="viewport" content="width=device-width,initial-scale=1"><title>Print Monitor</title><style>*{box-sizing:border-box}body{background:radial-gradient(ellipse at 70% 0,#292044 0,transparent 360px),#10101a;color:#f1effa;font:16px system-ui;margin:20px auto;max-width:650px;padding:0 16px}h1{font-size:clamp(22px,5vw,30px);margin:0}h2{font-size:18px}header{display:flex;align-items:center;gap:12px;margin-bottom:12px}.brand{font-size:32px;color:#b78aff}#online{margin-left:auto;border:1px solid #48415f;border-radius:12px;padding:8px;font-size:12px;white-space:nowrap}button{width:100%;padding:13px;margin:5px 0;background:#1c1b2a;color:#f1effa;border:1px solid #49435e;border-radius:14px;text-align:left;font:inherit;cursor:pointer}#pages button{display:flex;align-items:center;gap:15px;min-height:94px;padding:8px 12px;background:linear-gradient(115deg,#181823,#222033)}#pages button.active{border-color:#bc91ff;box-shadow:inset 0 0 15px #8051bd55,0 0 9px #8051bd55;background:#302445}#pages svg{width:80px;height:80px;flex:0 0 80px;border-radius:50%;border:1px solid #655d77}#pages strong{display:block;font-size:18px}#pages small{display:block;font-size:12px;margin-top:4px}#pages .arrow{margin-left:auto;font-size:24px;color:#c7bce1}#pin{display:flex;align-items:center;justify-content:space-between}#pin:after{content:"";width:44px;height:24px;border-radius:20px;background:radial-gradient(circle at 12px 12px,#ddd 9px,transparent 10px),#49465b}#pin[aria-pressed=true]:after{background:radial-gradient(circle at 32px 12px,#fff 9px,transparent 10px),#9265df}small,pre{color:#c3bad9}pre{white-space:pre-wrap;font-size:13px}input,select{display:block;width:100%;padding:10px;margin:4px 0 12px;background:#1c1b2a;color:#eee;border:1px solid #49435e;border-radius:8px}a{color:#c4a0ff}summary{cursor:pointer;padding:14px;background:#242035;border:1px solid #49435e;border-radius:12px;font-weight:600}details{margin:14px 0}#printerForm{padding:12px 2px}.portrow{display:flex;align-items:center;gap:10px;margin-bottom:12px}.portrow input{flex:0 0 85px;min-width:0;margin:4px 0}.portrow a{font-size:13px;overflow-wrap:anywhere}.portrow a:not([href]){color:#75858c;pointer-events:none}#status{font-size:13px;color:#c3bad9;margin:8px 0}@media(max-width:360px){#pages svg{width:64px;height:64px;flex-basis:64px}#pages button{gap:9px}#pages strong{font-size:16px}}#pages .faceCard{display:flex;align-items:center;gap:10px;min-height:94px;padding:8px 12px;margin:5px 0;background:linear-gradient(115deg,#181823,#222033);border:1px solid #49435e;border-radius:14px}#pages .faceCard.active{border-color:#bc91ff;box-shadow:inset 0 0 15px #8051bd55,0 0 9px #8051bd55;background:#302445}#pages .faceCard .faceMain{display:flex;align-items:center;gap:10px;flex:1;min-width:0;width:auto;min-height:0;margin:0;padding:0;border:0;background:none;box-shadow:none}#pages .faceCard .faceMain svg{width:72px;height:72px;flex:0 0 72px}#pages .moods{display:flex;align-items:center;gap:4px;flex-shrink:0}#pages .moods button{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:2px;width:39px;min-height:0;padding:3px 1px;margin:0;background:#171522;border:1px solid #49435e;border-radius:9px;font-size:9px}#pages .moods svg{width:29px;height:29px;flex:0 0 29px;border:0}#pages .moods button[aria-pressed=true]{border-color:#c59aff;background:#49345f;box-shadow:0 0 6px #a77aff88}#pages .moods .auto{height:29px;display:grid;place-items:center;font-size:17px;color:#c5a5ff}@media(max-width:480px){#pages .faceCard{flex-wrap:wrap;gap:6px}#pages .faceCard .faceMain{flex:1 1 100px}#pages .faceCard .faceMain svg{width:46px;height:46px;flex-basis:46px}#pages .faceCard .faceMain small{display:none}#pages .moods{gap:2px}#pages .moods button{width:31px}#pages .moods svg{width:25px;height:25px;flex-basis:25px}}@media(max-width:340px){#pages .moods{margin-left:auto}}</style><header><span class="brand">&#9787;</span><div><h1>LilaBot Print Monitor</h1><small>Display Control</small></div><span id="online">ESP32 / Connecting</span></header><small id="printerTitle">LILABOT / V2.4.9-community</small><p id="status"></p><button id="pin" aria-pressed="false">Pin screen</button><div id="pages"></div><details open><summary>Device Diagnostics</summary><pre id="diag"></pre></details><h2>Bulundugun bolge</h2><select id="region" style="width:100%;padding:12px;background:#192b35;color:#dceeea;border-radius:8px"></select><small id="weatherInfo"></small><button id="weatherRefresh">Refresh Weather</button><details style="margin:16px 0"><summary>Printer Settings</summary><form id="printerForm"><label>Printer Name<input name="name" maxlength="30" required></label><label>Printer IP<input name="ip" required></label><label>Moonraker Port<span class="portrow"><input name="moon" type="number" min="1" max="65535" required><a id="link_moon" target="_blank" rel="noopener noreferrer"></a></span></label><label>Fluidd Port<span class="portrow"><input name="fluidd" type="number" min="1" max="65535" required><a id="link_fluidd" target="_blank" rel="noopener noreferrer"></a></span></label><button type="button" id="detectPrinter">Detect Name / Test Connection</button><button type="submit">Save Settings</button><a id="fluiddLink" target="_blank" rel="noopener">Open Fluidd</a><p id="printerResult"></p></form></details><script>
let names=['Print Monitor','Print Time','CFS Monitor','Performance','System Health','LilaBot','Midnight Orbit','Flash Screen','Bed Mesh'],root=document.getElementById('pages'),pinned=false;
async function cmd(path){try{let r=await fetch(path,{method:'POST'});if(!r.ok)throw Error();await refresh()}catch(e){document.getElementById('status').textContent='Connection error'}}
const descriptions=['Print progress with live nozzle and bed temps','Elapsed and remaining print time','Multi-spool status and filament slots','Live print speed and performance metrics','Heaters, fans and MCU temperature','Friendly animated LilaBot face','Clock with orbital ring and weather','High-contrast startup logo','9 x 9 bed leveling mesh'];
const txt=(x,y,t,size=10,c='#c5f5f6')=>'<text x="'+x+'" y="'+y+'" text-anchor="middle" fill="'+c+'" font-size="'+size+'" font-family="monospace">'+t+'</text>';
const ring=(r,c,w=3)=>'<circle cx="60" cy="60" r="'+r+'" fill="none" stroke="'+c+'" stroke-width="'+w+'"/>';
const dot=(x,y,r,c)=>'<circle cx="'+x+'" cy="'+y+'" r="'+r+'" fill="'+c+'"/>';
const arc=(c)=>'<path d="M 17 77 A 46 46 0 1 1 103 77" fill="none" stroke="'+c+'" stroke-width="7" stroke-linecap="round"/>';
function preview(i){let a='<svg viewBox="0 0 120 120" aria-hidden="true"><circle cx="60" cy="60" r="59" fill="#080e18"/>';switch(i){
case 0:a+=ring(52,'#ff921f',5)+txt(60,28,'HI COMBO',10)+txt(60,55,'68%',26,'#50e5e5')+txt(60,68,'Printing',9)+txt(35,85,'NOZZLE',8,'#ffd345')+txt(85,85,'BED',8)+txt(35,98,'225 C',12,'#ffd345')+txt(85,98,'60 C',12);break;
case 1:a+=ring(52,'#ff921f')+txt(60,26,'PRINT TIME')+txt(60,43,'ELAPSED',8)+txt(60,60,'02:14',19)+txt(60,77,'REMAINING',8)+txt(60,96,'01:05',19,'#ffd345');break;
case 2:a+=ring(52,'#ff921f')+txt(60,28,'CFS MONITOR')+txt(35,49,'26 C',14,'#ffd345')+txt(83,49,'40%',14)+['#37dcd4','#f7c744','#db62be','#7ed947'].map((c,j)=>dot(24+j*24,72,10,c)+dot(24+j*24,72,4,'#18202a')+txt(24+j*24,91,'ABCD'[j],9)).join('')+txt(60,104,'ACTIVE: A',8);break;
case 3:a+=arc('#258dd9')+txt(60,27,'LIVE SPEED')+txt(60,65,'320',26,'#ffd345')+txt(60,78,'mm/s',9)+txt(60,94,'FLOW 100%',10);break;
case 4:a+=txt(60,21,'SYSTEM HEALTH',9)+[[38,43,'NOZZLE'],[82,43,'BED'],[38,78,'HOTEND'],[82,78,'FAN']].map(([x,y,n],j)=>'<circle cx="'+x+'" cy="'+y+'" r="14" fill="none" stroke="'+(j%2?'#30cbe8':'#e9c64e')+'"/>'+txt(x,y+3,'0%',10)+txt(x,y+21,n,6)).join('')+txt(60,109,'MCU 32.8 C',8);break;
case 5:a+='<circle cx="60" cy="60" r="58" fill="#c7f5e7"/><path d="M30 52 Q39 34 48 52 M72 52 Q81 34 90 52" stroke="#147a55" stroke-width="5" fill="none" stroke-linecap="round"/><rect x="50" y="63" width="20" height="10" rx="5" fill="#147a55"/><path d="M23 66h10m54 0h10" stroke="#ef89ad" stroke-width="4" stroke-linecap="round"/>'+txt(60,25,'LILABOT',10,'#193b4c')+txt(60,94,'PRINT COMPLETE',8,'#193b4c');break;
case 6:a+=ring(53,'#273144',4)+'<path d="M 14 35 A 53 53 0 0 1 70 8" stroke="#ffad42" stroke-width="4" fill="none"/>'+txt(60,30,'LILABOT')+txt(60,59,'10:24',23)+txt(60,76,'2 C',11,'#ffad42')+txt(60,91,'15 Dec 2026',9)+txt(60,103,'Tuzla',8);break;
case 7:a+='<circle cx="60" cy="48" r="29" fill="#b58aff"/><rect x="44" y="37" width="8" height="12" rx="3" fill="#080e18"/><rect x="68" y="37" width="8" height="12" rx="3" fill="#080e18"/><path d="M53 56 Q60 63 67 56" stroke="#080e18" fill="none" stroke-width="2"/>'+txt(60,91,'LILABOT',13,'#ffffff');break;
case 8:a+=ring(53,'#ff921f')+txt(60,24,'BED MESH')+txt(60,34,'9 x 9 PROBE GRID',7);for(let y=0;y<9;y++)for(let x=0;x<9;x++){let h=190-160*Math.abs(x-4)/4+12*Math.sin(y);a+='<rect x="'+(29+x*7)+'" y="'+(40+y*6)+'" width="6.5" height="5.5" fill="hsl('+h+',85%,48%)"/>'}a+=txt(60,105,'0.430 mm',11,'#ffd345');break;}return a+'</svg>'}
const moods=[[-1,'Auto'],[0,'Idle'],[1,'Print'],[2,'Happy'],[3,'Alert']];
function moodIcon(m){if(m===-1)return '<span class="auto">&#8635;</span>';let bg=['#dbefea','#e5eff6','#d9f4d9','#ffe1e1'][m],ink=['#28666c','#2865a1','#187b55','#b52639'][m],eyes=m===2?'<path d="M21 45 Q32 24 43 45 M57 45 Q68 24 79 45" fill="none" stroke="'+ink+'" stroke-width="8" stroke-linecap="round"/>':m===3?'<path d="M20 29 L43 39 M57 39 L80 29" stroke="'+ink+'" stroke-width="7"/><rect x="22" y="43" width="21" height="13" rx="5" fill="'+ink+'"/><rect x="57" y="43" width="21" height="13" rx="5" fill="'+ink+'"/>':'<rect x="21" y="27" width="23" height="34" rx="11" fill="'+ink+'"/><rect x="56" y="27" width="23" height="34" rx="11" fill="'+ink+'"/><circle cx="29" cy="37" r="4" fill="white"/><circle cx="64" cy="37" r="4" fill="white"/>';let mouth=m===2?'<rect x="36" y="66" width="28" height="15" rx="7" fill="'+ink+'"/>':'<path d="M36 72 Q50 '+(m===3?'54':'87')+' 64 72" stroke="'+ink+'" stroke-width="5" fill="none" stroke-linecap="round"/>';return '<svg viewBox="0 0 100 100" aria-hidden="true"><circle cx="50" cy="50" r="49" fill="'+bg+'"/>'+eyes+mouth+'</svg>'}
names.forEach((n,i)=>{let b=document.createElement('button');b.innerHTML=preview(i)+'<span><strong>'+n+'</strong><small>'+descriptions[i]+'</small></span><span class="arrow">&#8250;</span>';b.onclick=()=>cmd('/page?n='+i);if(i!==5){root.append(b);return}let card=document.createElement('div');card.className='faceCard';b.className='faceMain';b.querySelector('.arrow').remove();card.append(b);let group=document.createElement('div');group.className='moods';group.setAttribute('aria-label','LilaBot face selection');moods.forEach(([m,label])=>{let k=document.createElement('button');k.type='button';k.dataset.mood=m;k.title=label;k.setAttribute('aria-label',label+' face');k.setAttribute('aria-pressed','false');k.innerHTML=moodIcon(m)+'<span>'+label+'</span>';k.onclick=()=>cmd('/face?n='+m);group.append(k)});card.append(group);root.append(card)});
document.getElementById('pin').onclick=()=>cmd('/pin?n='+(pinned?0:1));
async function refresh(){try{let r=await fetch('/status',{cache:'no-store'}),s=await r.json();pinned=s.pinned;document.getElementById("printerTitle").textContent=s.printerName+" / LILABOT / "+s.version;if(!settingsLoaded){pf.elements.name.value=s.printerName;pf.elements.ip.value=s.printerIP;pf.elements.moon.value=s.moonPort;pf.elements.fluidd.value=s.fluiddPort;document.getElementById("fluiddLink").href="http://"+s.printerIP+":"+s.fluiddPort;settingsLoaded=true;updatePortLinks();}document.getElementById("region").value=s.region;document.getElementById("weatherInfo").textContent=(s.weatherOK?s.outdoorTemp+" C / ":"")+s.weatherError+" (HTTP "+s.weatherHTTP+")";document.getElementById('status').textContent=s.booting?'Starting...':s.online?s.state+' / '+s.progress+'%':'Printer offline';[...root.children].forEach((b,i)=>b.classList.toggle('active',s.page===i));document.querySelectorAll('[data-mood]').forEach(b=>b.setAttribute('aria-pressed',String(Number(b.dataset.mood)===s.faceOverride)));document.getElementById('pin').setAttribute('aria-pressed',String(pinned));document.getElementById('online').textContent='ESP32 / Online';document.getElementById('online').style.color='#7ee7ad';document.getElementById('diag').textContent='Free RAM: '+s.heap+' B\nMin RAM: '+s.minheap+' B\nLargest block: '+s.block+' B\nWi-Fi: '+s.rssi+' dBm\nUptime: '+s.uptime+' s'}catch(e){document.getElementById('online').textContent='ESP32 / Offline';document.getElementById('online').style.color='#ff9a9a';document.getElementById('status').textContent='Monitor offline'}}
const pf=document.getElementById('printerForm'),pr=document.getElementById('printerResult');let settingsLoaded=false;
function updatePortLinks(){
 const ip=pf.elements.ip.value.trim(),valid=/^\d{1,3}(\.\d{1,3}){3}$/.test(ip)&&ip.split('.').every(x=>Number(x)<=255);
 for(const k of ['moon','fluidd']){const a=document.getElementById('link_'+k),p=pf.elements[k].value;const ok=valid&&/^\d{1,5}$/.test(p)&&Number(p)>0&&Number(p)<=65535;a.textContent=ok?ip+':'+p:'Invalid address';if(ok)a.href='http://'+ip+':'+p+(k==='moon'?'/printer/info':'/');else a.removeAttribute('href');}
}
pf.addEventListener('input',updatePortLinks);
async function printerRequest(path){let r=await fetch(path,{method:'POST',body:new URLSearchParams(new FormData(pf))});let j=await r.json();if(!r.ok)throw Error(j.error||'Request failed');return j}
document.getElementById('detectPrinter').onclick=async()=>{try{pr.textContent='Testing...';let j=await printerRequest('/printer-test');pf.elements.name.value=j.hostname;pr.textContent='Connected: '+j.hostname+' / '+j.state}catch(e){pr.textContent=e.message}};
pf.onsubmit=async e=>{e.preventDefault();try{await printerRequest('/printer-settings');settingsLoaded=false;await refresh();pr.textContent='Saved'}catch(e){pr.textContent=e.message}};
let regions=['Tuzla','Pendik','Kartal','Maltepe','Kadikoy','Istanbul','Gebze','Bursa','Ankara','Izmir','Dusseldorf','Breda','Rotterdam'];let regionSelect=document.getElementById('region');regions.forEach((n,i)=>{let o=document.createElement('option');o.value=i;o.textContent=n;regionSelect.append(o)});regionSelect.onchange=()=>cmd('/region?n='+regionSelect.value);
document.getElementById("weatherRefresh").onclick=()=>cmd("/weather-refresh");refresh();setInterval(refresh,2000);
</script></html>)HTML";
 controlWeb.send(200,"text/html",html);
 });
 controlWeb.on("/status",HTTP_GET,[](){JsonDocument j;j["version"]=FW_VERSION;j["printerName"]=printerName;j["printerIP"]=printerIP;j["moonPort"]=moonPort;j["fluiddPort"]=fluiddPort;j["region"]=regionIndex;j["weatherOK"]=weatherOK;j["weatherHTTP"]=weatherHTTP;j["weatherError"]=weatherError;j["outdoorTemp"]=outdoorTemp;j["utcOffset"]=utcOffset;j["page"]=flashUntil?7:clockMode?6:page==6?8:page;j["online"]=online;j["state"]=state;j["progress"]=int(progress*100);j["booting"]=booting;j["pinned"]=pinned;j["faceOverride"]=faceOverride;j["heap"]=ESP.getFreeHeap();j["minheap"]=ESP.getMinFreeHeap();j["block"]=ESP.getMaxAllocHeap();j["rssi"]=WiFi.RSSI();j["uptime"]=millis()/1000;String b;serializeJson(j,b);controlWeb.sendHeader("Cache-Control","no-store");controlWeb.send(200,"application/json",b);});
 controlWeb.on("/page",HTTP_POST,[](){if(booting||otaBusy){controlWeb.send(503,"text/plain","Busy");return;}String a=controlWeb.arg("n");if(a.length()!=1||a[0]<'0'||a[0]>'8'){controlWeb.send(400,"text/plain","Invalid page");return;}int n=a.toInt();if(n==7){flashUntil=millis()+10000;splash();controlWeb.send(200,"text/plain","OK");return;}flashUntil=0;clockMode=n==6;if(n<6)page=n;else if(n==8)page=6;lastMotion=millis();lastFrame=0;drawPage();controlWeb.send(200,"text/plain","OK");});
 controlWeb.on("/face",HTTP_POST,[](){if(booting||otaBusy){controlWeb.send(503,"text/plain","Busy");return;}String a=controlWeb.arg("n");if(a!="-1"&&a!="0"&&a!="1"&&a!="2"&&a!="3"){controlWeb.send(400,"text/plain","Invalid face");return;}faceOverride=a.toInt();flashUntil=0;clockMode=false;page=5;lastMotion=millis();lastFrame=0;drawPage();controlWeb.send(200,"text/plain","OK");});
 controlWeb.on("/pin",HTTP_POST,[](){String a=controlWeb.arg("n");if(a!="0"&&a!="1"){controlWeb.send(400,"text/plain","Invalid value");return;}pinned=a=="1";lastMotion=millis();controlWeb.send(200,"text/plain","OK");});
 controlWeb.on("/region",HTTP_POST,[](){String a=controlWeb.arg("n");if(a.length()==0||a.length()>2){controlWeb.send(400,"text/plain","Invalid region");return;}for(unsigned i=0;i<a.length();i++)if(!isdigit(a[i])){controlWeb.send(400,"text/plain","Invalid region");return;}int n=a.toInt();if(n<0||n>=regionCount){controlWeb.send(400,"text/plain","Invalid region");return;}regionIndex=n;prefs.putInt("region",n);weatherOK=false;weatherTry=0;utcOffset=n<10?10800:3600;controlWeb.send(200,"text/plain","OK");});
 controlWeb.on("/weather-refresh",HTTP_POST,[](){weatherTry=0;controlWeb.send(200,"text/plain","OK");});
 controlWeb.on("/printer-test",HTTP_POST,[](){IPAddress ip;uint16_t port;JsonDocument j;int rc=400;if(ip.fromString(controlWeb.arg("ip"))&&parsePort(controlWeb.arg("moon"),port)){HTTPClient h;h.setConnectTimeout(1500);h.setTimeout(2500);h.useHTTP10(true);if(h.begin("http://"+ip.toString()+":"+String(port)+"/printer/info")&&h.GET()==200){JsonDocument info;if(!deserializeJson(info,h.getString())&&!info["result"]["hostname"].isNull()){j["hostname"]=info["result"]["hostname"];j["state"]=info["result"]["state"];rc=200;}}h.end();if(rc!=200){rc=502;j["error"]="Moonraker unavailable";}}else j["error"]="Invalid IP or port";String b;serializeJson(j,b);controlWeb.send(rc,"application/json",b);});
 controlWeb.on("/printer-settings",HTTP_POST,[](){IPAddress ip;uint16_t m,f;String n=controlWeb.arg("name");n.trim();bool valid=n.length()>0&&n.length()<=30;for(unsigned i=0;i<n.length();i++)if(n[i]<32||n[i]>126)valid=false;if(!valid||!ip.fromString(controlWeb.arg("ip"))||!parsePort(controlWeb.arg("moon"),m)||!parsePort(controlWeb.arg("fluidd"),f)){controlWeb.send(400,"application/json","{\"error\":\"Invalid name, IPv4 or port\"}");return;}printerName=n;printerIP=ip.toString();moonPort=m;fluiddPort=f;prefs.putString("prName",n);prefs.putString("prIP",printerIP);prefs.putUShort("prMoon",m);prefs.putUShort("prFluidd",f);meshOK=false;meshAt=0;online=false;lastPoll=0;controlWeb.send(200,"application/json","{\"ok\":true}");});
 controlWeb.begin();webReady=true;
 }
 controlWeb.handleClient();
}
void setup(){
 Serial.begin(115200);Serial.println(FW_VERSION);SPI.begin(4,-1,6,7);display.begin(24000000);screen.setTextWrap(false);screen.cp437(true);
 pinMode(motionPin,INPUT_PULLUP);restLevel=rawLevel=stableLevel=digitalRead(motionPin);rawSince=millis();
 splash();bootAt=millis();lastMotion=bootAt;startNetwork();loadPrinter();regionIndex=constrain(prefs.getInt("region",0),0,regionCount-1);utcOffset=regionIndex<10?10800:3600;
}
void loop(){
 networkLoop();if(otaBusy){delay(1);return;}controlLoop();uint32_t t=millis();if(flashUntil){if((int32_t)(t-flashUntil)<0){delay(10);return;}flashUntil=0;lastMotion=t;drawPage();}
 int raw=digitalRead(motionPin);if(raw!=rawLevel){rawLevel=raw;rawSince=t;}
 if(raw!=stableLevel&&t-rawSince>=65){stableLevel=raw;if(!booting&&stableLevel!=restLevel&&t-lastWakeEdge>=350){lastWakeEdge=t;lastMotion=t;if(clockMode){clockMode=false;page=0;}else {page=(page+1)%7;}drawPage();}}
 if(booting){if(t-bootAt<10000){delay(10);return;}booting=false;lastMotion=t;lastPoll=t;pollPrinter();drawPage();return;}
 fetchWeather();t=millis();
 if(!pinned&&!clockMode&&t-lastMotion>=60000){clockMode=true;lastFrame=0;drawPage();}
 if(t-lastPoll>=3000){lastPoll=t;pollPrinter();if(!clockMode&&page!=5)drawPage();}
 if((clockMode||page==5)&&t-lastFrame>=(clockMode?1000:150)){lastFrame=t;drawPage();}
 delay(10);
}
