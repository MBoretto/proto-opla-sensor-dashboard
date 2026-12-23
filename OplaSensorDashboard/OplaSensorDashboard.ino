asm(".global _printf_float"); // enable %f in snprintf on SAMD newlib-nano
#include <Arduino_MKRIoTCarrier.h>
MKRIoTCarrier carrier;
#define C(r,g,b) (uint16_t)((((r)&0xF8)<<8)|(((g)&0xFC)<<3)|((b)>>3))
const uint16_t BG=ST77XX_BLACK, THEME[4]={C(255,120,40),C(255,210,40),C(60,200,255),C(170,90,255)};
const uint8_t LEDC[4][3]={{255,80,10},{255,190,0},{0,140,255},{150,40,255}};
const char* TITLES[4]={"Clima","Luce & Colore","Movimento","Panoramica"};
int page=0,rev=1,physRev=1,cr=0,cg=0,cb=0,ca=0,prox=0,gest=-1,bx=-1,by=-1;
bool carrierOk=false,paused=false; unsigned long lastSwitch=0,lastRead=0,lastLed=0,lastLog=0,gestT=0;
float T=0,H=0,P=0,VOC=-1,ax=0,ay=0,az=1,gx=0,gy=0,gz=0;

void centerText(const char* s,int y,uint8_t sz,uint16_t col){
  int16_t x1,y1; uint16_t w,h; carrier.display.setTextSize(sz); carrier.display.getTextBounds(s,0,0,&x1,&y1,&w,&h);
  carrier.display.setTextColor(col,BG); carrier.display.setCursor(120-w/2,y); carrier.display.print(s);
}
void field(int x,int y,uint8_t sz,uint16_t col,const char* s,int w){
  char b[24]; snprintf(b,24,"%-*s",w,s); carrier.display.setTextSize(sz);
  carrier.display.setTextColor(col,BG); carrier.display.setCursor(x,y); carrier.display.print(b);
}
void label(int x,int y,const char* s,uint16_t col){carrier.display.setTextSize(1);carrier.display.setTextColor(col,BG);carrier.display.setCursor(x,y);carrier.display.print(s);}
void bar(int x,int y,int w,int h,float f,uint16_t col){f=constrain(f,0.0f,1.0f);int fw=f*(w-2);
  carrier.display.drawRect(x,y,w,h,col);carrier.display.fillRect(x+1,y+1,fw,h-2,col);carrier.display.fillRect(x+1+fw,y+1,w-2-fw,h-2,BG);}
void setLeds(int p,float k){for(int i=0;i<5;i++)carrier.leds.setPixelColor(i,LEDC[p][0]*k,LEDC[p][1]*k,LEDC[p][2]*k);carrier.leds.show();}

void drawFrame(){
  carrier.display.fillScreen(BG);
  carrier.display.drawCircle(120,120,119,THEME[page]); carrier.display.drawCircle(120,120,117,THEME[page]);
  centerText(TITLES[page],22,2,THEME[page]);
  for(int i=0;i<4;i++){int x=102+i*12; if(i==page)carrier.display.fillCircle(x,222,4,THEME[page]); else carrier.display.drawCircle(x,222,3,C(90,90,110));}
  if(paused) centerText("PAUSA",208,1,C(200,200,200));
  uint16_t L=C(150,150,170);
  if(page==0){label(45,60,"Temperatura",L);label(45,103,"Umidita'",L);label(45,146,"Pressione",L);if(physRev==BOARD_REVISION_2)label(150,103,"VOC",L);}
  else if(page==1){label(150,60,"R",C(255,80,80));label(150,80,"G",C(80,255,80));label(150,100,"B",C(80,120,255));label(150,120,"Amb",L);label(40,150,"Prossimita'",L);label(40,180,"Gesto",L);}
  else if(page==2){carrier.display.drawCircle(80,120,50,C(60,60,80));carrier.display.drawCircle(80,120,15,C(60,60,80));
    carrier.display.drawFastHLine(30,120,100,C(40,40,60));carrier.display.drawFastVLine(80,70,100,C(40,40,60));label(140,62,"Acc (g)",L);label(140,128,"Gyro (dps)",L);bx=-1;}
  else if(page==3){const char* n[6]={"Temp","Umid","hPa","Luce","Prox","Tilt"};for(int i=0;i<6;i++)label(i%2?130:40,55+(i/2)*50,n[i],THEME[i%4]);}
}
void transition(int np){
  uint16_t col=THEME[np];
  for(int r=8;r<=170;r+=16){carrier.display.drawCircle(120,120,r,col);carrier.display.drawCircle(120,120,r-1,col);setLeds(np,(float)r/170.0f);delay(6);}
  for(int r=0;r<=170;r+=20){carrier.display.fillCircle(120,120,r,BG);delay(3);}
  page=np; drawFrame(); lastSwitch=millis(); Serial.print("DRAW_PAGE_"); Serial.println(page);
}
void readSensors(){
  if(carrierOk){
    T=carrier.Env.readTemperature(); H=carrier.Env.readHumidity(); P=carrier.Pressure.readPressure()*10.0f;
    if(rev==BOARD_REVISION_2) VOC=carrier.AirQuality.readVOC();
    if(carrier.IMUmodule.accelerationAvailable()) carrier.IMUmodule.readAcceleration(ax,ay,az);
    if(carrier.IMUmodule.gyroscopeAvailable()) carrier.IMUmodule.readGyroscope(gx,gy,gz);
  }
  if(carrier.Light.colorAvailable()) carrier.Light.readColor(cr,cg,cb,ca);
  if(carrier.Light.proximityAvailable()) prox=carrier.Light.readProximity();
}
void drawValues(){
  char s[24]; uint16_t W=ST77XX_WHITE;
  if(page==0){snprintf(s,24,"%.1f C",T);field(45,72,3,THEME[0],s,8);snprintf(s,24,"%.0f %%",H);field(45,115,3,C(80,180,255),s,5);
    snprintf(s,24,"%.1f hPa",P);field(45,158,2,W,s,11);
    if(physRev==BOARD_REVISION_2){snprintf(s,24,"%.2f",VOC);field(150,115,2,C(120,255,140),s,6);} else label(62,190,"(Rev1: nessun VOC)",C(90,90,110));}
  else if(page==1){int m=max(1,max(cr,max(cg,cb)));
    carrier.display.fillCircle(85,95,38,C(cr*255/m,cg*255/m,cb*255/m));carrier.display.drawCircle(85,95,40,W);
    snprintf(s,24,"%d",cr);field(170,60,1,W,s,6);snprintf(s,24,"%d",cg);field(170,80,1,W,s,6);snprintf(s,24,"%d",cb);field(170,100,1,W,s,6);snprintf(s,24,"%d",ca);field(175,120,1,W,s,6);
    bar(40,162,160,12,1.0f-prox/255.0f,THEME[1]);const char* g[4]={"DESTRA","SINISTRA","SU","GIU'"};
    field(80,180,2,W,(gest>=0&&millis()-gestT<2000)?g[gest]:"-",8);}
  else if(page==2){int nx=80+constrain(ax,-1.0f,1.0f)*42,ny=120+constrain(ay,-1.0f,1.0f)*42;
    if(nx!=bx||ny!=by){if(bx>=0){carrier.display.fillCircle(bx,by,9,BG);carrier.display.drawCircle(80,120,15,C(60,60,80));
      carrier.display.drawFastHLine(30,120,100,C(40,40,60));carrier.display.drawFastVLine(80,70,100,C(40,40,60));carrier.display.drawCircle(80,120,50,C(60,60,80));}
      carrier.display.fillCircle(nx,ny,8,THEME[2]);bx=nx;by=ny;}
    snprintf(s,24,"X%+.2f",ax);field(140,74,1,W,s,9);snprintf(s,24,"Y%+.2f",ay);field(140,86,1,W,s,9);snprintf(s,24,"Z%+.2f",az);field(140,98,1,W,s,9);
    snprintf(s,24,"X%+.0f",gx);field(140,140,1,W,s,9);snprintf(s,24,"Y%+.0f",gy);field(140,152,1,W,s,9);snprintf(s,24,"Z%+.0f",gz);field(140,164,1,W,s,9);}
  else if(page==3){float tilt=degrees(atan2(sqrt(ax*ax+ay*ay),az));
    snprintf(s,24,"%.1fC",T);field(40,67,2,W,s,7);snprintf(s,24,"%.0f%%",H);field(130,67,2,W,s,6);
    snprintf(s,24,"%.0f",P);field(40,117,2,W,s,6);snprintf(s,24,"%d",ca);field(130,117,2,W,s,6);
    snprintf(s,24,"%d",prox);field(40,167,2,W,s,5);snprintf(s,24,"%.0f",tilt);field(130,167,2,W,s,5);}
}
void setup(){
  Serial.begin(115200); delay(1500); Serial.println("BOOT");
  carrier.Buzzer.noSound(); pinMode(BUZZER,OUTPUT); digitalWrite(BUZZER,LOW);
  Wire.begin(); bool hasBME=false,hasHTS=false,hasLPS=false; Serial.print("I2C:");
  for(uint8_t a=1;a<127;a++){Wire.beginTransmission(a);if(Wire.endTransmission()==0){Serial.print(" 0x");Serial.print(a,HEX);
    if(a==0x76)hasBME=true; if(a==0x5F)hasHTS=true; if(a==0x5C)hasLPS=true;}} Serial.println();
  pinMode(AREF_PIN,INPUT_PULLUP); delay(5); Serial.print("AREF="); Serial.println(digitalRead(AREF_PIN));
  carrier.noCase(); carrierOk=carrier.begin(); rev=MKRIoTCarrier::getBoardRevision();
  physRev=hasBME?BOARD_REVISION_2:((hasHTS||hasLPS)?BOARD_REVISION_1:rev);
  Serial.print("OK="); Serial.print(carrierOk); Serial.print(" LIB_REV="); Serial.print(rev); Serial.print(" PHYS_REV="); Serial.println(physRev);
  carrier.Buzzer.noSound(); carrier.Relay1.close(); carrier.Relay2.close();
  if(physRev!=rev){
    Serial.println("REV_MISMATCH_FIX");
    int r1=physRev==BOARD_REVISION_2?mkr_iot_carrier_rev2::RELAY1:mkr_iot_carrier_rev1::RELAY1;
    int r2=physRev==BOARD_REVISION_2?mkr_iot_carrier_rev2::RELAY2:mkr_iot_carrier_rev1::RELAY2;
    int cs=physRev==BOARD_REVISION_2?mkr_iot_carrier_rev2::TFT_CS:mkr_iot_carrier_rev1::TFT_CS;
    int dc=physRev==BOARD_REVISION_2?mkr_iot_carrier_rev2::TFT_DC:mkr_iot_carrier_rev1::TFT_DC;
    pinMode(r1,OUTPUT); digitalWrite(r1,LOW); pinMode(r2,OUTPUT); digitalWrite(r2,LOW);
    carrier.display=Adafruit_ST7789(cs,dc,-1); carrier.display.init(240,240); carrier.display.setRotation(2);
  }
  if(physRev==BOARD_REVISION_2){pinMode(TFT_BACKLIGHT,OUTPUT); digitalWrite(TFT_BACKLIGHT,HIGH);}
  carrier.display.enableDisplay(true);
  carrier.display.fillScreen(BG); centerText("Opla",90,4,THEME[3]); centerText("Dashboard sensori",140,1,C(200,200,220));
  for(int i=0;i<5;i++){carrier.leds.setPixelColor(i,LEDC[i%4][0]/3,LEDC[i%4][1]/3,LEDC[i%4][2]/3);carrier.leds.show();delay(100);}
  readSensors(); delay(300); transition(0);
}
void loop(){
  carrier.Buttons.update();
  if(carrier.Buttons.onTouchDown(TOUCH0)||carrier.Buttons.onTouchDown(TOUCH1)) transition((page+3)%4);
  else if(carrier.Buttons.onTouchDown(TOUCH3)||carrier.Buttons.onTouchDown(TOUCH4)) transition((page+1)%4);
  else if(carrier.Buttons.onTouchDown(TOUCH2)){paused=!paused; if(paused)centerText("PAUSA",208,1,C(200,200,200)); else centerText("     ",208,1,BG); lastSwitch=millis();}
  if(carrier.Light.gestureAvailable()){gest=carrier.Light.readGesture(); gestT=millis(); if(gest==LEFT)transition((page+3)%4); else if(gest==RIGHT)transition((page+1)%4);}
  if(!paused&&millis()-lastSwitch>6000) transition((page+1)%4);
  if(millis()-lastRead>150){lastRead=millis(); readSensors(); drawValues();}
  if(millis()-lastLed>40){lastLed=millis(); float t=millis()/1000.0f;
    for(int i=0;i<5;i++){float k=0.08f+0.22f*(0.5f+0.5f*sin(t*3.0f-i*1.2f));carrier.leds.setPixelColor(i,LEDC[page][0]*k,LEDC[page][1]*k,LEDC[page][2]*k);} carrier.leds.show();}
  if(millis()-lastLog>1000){lastLog=millis();
    Serial.print("HB p=");Serial.print(page);Serial.print(" T=");Serial.print(T,1);Serial.print(" H=");Serial.print(H,0);
    Serial.print(" P=");Serial.print(P,1);Serial.print(" L=");Serial.print(ca);Serial.print(" pr=");Serial.print(prox);Serial.print(" ax=");Serial.println(ax,2);}
}
