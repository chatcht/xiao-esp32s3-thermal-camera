#include <Wire.h>
#include "esp_camera.h"
#include "base64.h"
esp_err_t cameraStatus;
void setupCamera(){
 Wire.begin(40,39,100000);
 camera_config_t c={};
 c.pin_pwdn=c.pin_reset=-1;
 c.pin_xclk=10;c.pin_sccb_sda=c.pin_sccb_scl=-1;c.sccb_i2c_port=0;
 c.pin_d0=15;c.pin_d1=17;c.pin_d2=18;c.pin_d3=16;
 c.pin_d4=14;c.pin_d5=12;c.pin_d6=11;c.pin_d7=48;
 c.pin_vsync=38;c.pin_href=47;c.pin_pclk=13;
 c.xclk_freq_hz=20000000;
 c.ledc_timer=LEDC_TIMER_0;c.ledc_channel=LEDC_CHANNEL_0;
 c.pixel_format=PIXFORMAT_JPEG;c.frame_size=FRAMESIZE_QVGA;
 c.jpeg_quality=13;c.fb_count=2;c.fb_location=CAMERA_FB_IN_PSRAM;
 c.grab_mode=CAMERA_GRAB_LATEST;
 cameraStatus=esp_camera_init(&c);
}
void sendCamera(){
 if(cameraStatus){Serial.printf("Camera init %x\n",cameraStatus);return;}
 auto fb=esp_camera_fb_get();
 if(!fb){Serial.println("No JPEG");return;}
 String b=base64::encode(fb->buf,fb->len);
 esp_camera_fb_return(fb);
 Serial.print("J:");Serial.println(b);
}
#include "MLX90641_API.h"
#include "MLX90641_I2C_Driver.h"
int MLX90641_I2CGeneralReset(){return -1;}
int MLX90641_I2CRead(uint8_t a,uint16_t r,uint16_t n,uint16_t *p){
 while(n){
  int m=min(32,(int)n);
  Wire1.beginTransmission(a); Wire1.write(r>>8);Wire1.write(r);
  if(Wire1.endTransmission(false)||Wire1.requestFrom(a,m*2)!=m*2)return -1;
  for(int i=0;i<m;i++){int h=Wire1.read();*p++=h*256+Wire1.read();}
  n-=m;r+=m;
 }
 return 0;
}
int MLX90641_I2CWrite(uint8_t a,uint16_t r,uint16_t v){
 Wire1.beginTransmission(a);Wire1.write(r>>8);Wire1.write(r);Wire1.write(v>>8);Wire1.write(v);
 return Wire1.endTransmission()?-1:0;
}
paramsMLX90641 cal;
uint16_t ee[832],raw[242];
float t[192];
void setup(){
 Serial.begin(115200);Wire1.begin(5,6,100000);delay(800);
 int e; do {delay(200);e=MLX90641_DumpEE(51,ee);} while(e==-1); Wire1.setClock(400000);
 int c=MLX90641_ExtractParameters(ee,&cal);
 if(e||c)while(true){Serial.printf("Calibration %d %d\n",e,c);delay(1000);}
 MLX90641_SetRefreshRate(51,4);
 setupCamera();
}
void loop(){
 int s=MLX90641_GetFrameData(51,raw);
 if(s<0){Serial.printf("Error %d\n",s);delay(100);return;}
 MLX90641_CalculateTo(raw,&cal,0.95,MLX90641_GetTa(raw,&cal)-8,t);
 if(cal.brokenPixel<192)MLX90641_BadPixelsCorrection(cal.brokenPixel,t);
 char line[2048];int n=0;
 for(int i=0;i<192;i++){
 if(!isfinite(t[i])||t[i]<-100||t[i]>500)return;
 n+=sprintf(line+n,"%.1f%c",t[i],i==191?'\n':',');
 }
 Serial.write((uint8_t*)line,n);
 sendCamera();
}
