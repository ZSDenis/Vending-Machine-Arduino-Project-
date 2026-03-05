#include <Servo.h> 
#include <Wire.h>  
#include <LiquidCrystal_I2C.h> 


const int pinCoinAcc=18; 
                      


const int pinServo[4]={32,33,34,35};
const int pinKeypad[4]={53,52,51,50};
const int pinSenzorIR[4]={40,41,42,43}; 

const int pinPiezo=A0; 
const int pinReleu=6; 
const int pinBuzzer=8; 

// Variabile globale
float productPrice[4]={1.5 , 1 , 2 , 1.5};

int impulsCount=0; 
unsigned long lastInterruptTime=0; 
unsigned long lastPulseTime=0;
float balance=0.0; 
float valoareImpuls=0.5; 
int pragSensibilitate=50; 
const unsigned long timpDezactivat=20000; 
unsigned long oprit=0;
Servo motor[4];
LiquidCrystal_I2C lcd(0x27,20,4);

bool antifurtActiv(){
  return millis()>=oprit;
}
void dezactiveazaAntifurt(unsigned long ms){
  oprit=millis()+ms;
}


void incomingImpuls(){
  unsigned long interruptTime=millis();
  if(interruptTime-lastInterruptTime>100){
    impulsCount++;
  }
  lastInterruptTime=interruptTime;
  lastPulseTime=millis();
}

void updateLCDDisplay(){
  lcd.clear();
  lcd.setCursor(3,0);lcd.print("BINE ATI VENIT");
  lcd.setCursor(0,1);lcd.print("DOAR MONEDE DE 0.5");
  lcd.setCursor(0,2);lcd.print("Selectati produsul");
  lcd.setCursor(0,3);lcd.print("CREDIT: ");
  lcd.print(balance);lcd.print(" RON");
}

void pornesteAlarma(){
  digitalWrite(pinReleu,LOW);
  for(int i=0;i<10;i++){
    tone(pinBuzzer,4000);
    delay(500);
    tone(pinBuzzer,3000);
    delay(500);
  }
  digitalWrite(pinReleu,HIGH);
  noTone(pinBuzzer);
  digitalWrite(pinBuzzer,LOW);
  delay(700);
}

void livreazaProdus(int i){
  motor[i].write(180);
  delay(300);
  unsigned long timerStart=millis();
  while(digitalRead(pinSenzorIR[i])!=LOW){
    if(millis()-timerStart>3000){
      Serial.println("EROARE: Motor blocat sau Senzor defect!");
      motor[i].write(90);
      return;
    }
  }
  while(digitalRead(pinSenzorIR[i])==LOW){
  }
  motor[i].write(90);
}

void setup(){
  Serial.begin(9600); 
  pinMode(pinCoinAcc,INPUT); 
  attachInterrupt(digitalPinToInterrupt(pinCoinAcc),incomingImpuls,FALLING);

  
  for(int i=0;i<4;i++){
   
    motor[i].attach(pinServo[i]);
    motor[i].write(90); 
    pinMode(pinKeypad[i],INPUT_PULLUP);
    pinMode(pinSenzorIR[i],INPUT);
  }

  pinMode(pinReleu,OUTPUT);
  pinMode(pinBuzzer,OUTPUT);
  digitalWrite(pinReleu,HIGH);
  digitalWrite(pinBuzzer,HIGH);
  lcd.init();
  lcd.backlight();
  updateLCDDisplay();
  Serial.println("Sistem pornit.");
}
void loop(){
if(impulsCount>0&&(millis()-lastPulseTime>500)){
  float baniAdaugati=impulsCount*valoareImpuls;
  balance=balance+baniAdaugati;
  lcd.setCursor(8,3);
  lcd.print(balance);lcd.print(" RON ");
  impulsCount=0;
}

for(int i=0;i<4;i++){
  if(digitalRead(pinKeypad[i])==LOW){
    if(balance>=productPrice[i]){
      dezactiveazaAntifurt(timpDezactivat);
      lcd.clear();
      lcd.setCursor(2,1);lcd.print("SE LIVREAZA...");
      lcd.setCursor(4,2);lcd.print("PRODUSUL ");lcd.print(i+1);
      balance=balance-productPrice[i];
      livreazaProdus(i);
      delay(1000);
      lcd.clear();
      lcd.setCursor(3,1);lcd.print("PRODUS LIVRAT");
      lcd.setCursor(3,2);lcd.print("VA MULTUMIM !");
      delay(2000);
      updateLCDDisplay();
    }else{
      lcd.clear();
      lcd.setCursor(0,0);lcd.print("FONDURI INSUFICIENTE");
      lcd.setCursor(0,1);lcd.print("Pret: ");lcd.print(productPrice[i]);lcd.print(" RON");                  
      lcd.setCursor(0,2);lcd.print("Aveti doar: ");lcd.print(balance);
      delay(2000);
      updateLCDDisplay();
    }
    while(digitalRead(pinKeypad[i])==LOW);
    delay(100);
  }
}

int valoareVibratie=analogRead(pinPiezo);
if(antifurtActiv()&&valoareVibratie>=pragSensibilitate){
  Serial.println("Sistem Antifurt");
  lcd.clear();
  lcd.setCursor(2,1);lcd.print("ALARMA!");
  pornesteAlarma();
  updateLCDDisplay();
}
;
}
