#include <Servo.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
#include <Password.h>

Servo servo;
LiquidCrystal_I2C lcd(0x27, 16, 2);

char newPasswordString[6]; //hold the new password
byte a = 5;

Password password = Password("0123"); //Enter your password
Password adm_password = Password("597673");

byte maxPasswordLength = 6;
byte currentPasswordLength = 0; 
const byte ROWS = 4; // Four rows
const byte COLS = 4; // Four columns

char keys[ROWS][COLS] = {
  {'D', 'C', 'B', 'A'},
  {'#', '9', '6', '3'},
  {'0', '8', '5', '2'},
  {'*', '7', '4', '1'},
};

byte rowPins[ROWS] = {2, 3, 4, 5};
byte colPins[COLS] = {6, 7, 8, 9};
int buzzer=11;

Keypad keypad = Keypad( makeKeymap(keys), rowPins, colPins, ROWS, COLS );

bool isAdmin=false;
bool change_window=false;

void setup() {
  Serial.begin(9600);
  servo.attach(10);
  servo.write(0);
  lcd.init();
  lcd.backlight();
  lcd.setCursor(3, 0);
  lcd.print("WELCOME TO");
  lcd.setCursor(0, 1);
  lcd.print("DOOR LOCK SYSTEM");
  delay(2000);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("BY TEAM 37");
  delay(2000);
  lcd.clear();
  pinMode(buzzer, OUTPUT);
}

void loop() {
  // Check for face detection signal
  if (Serial.available() > 0) {
    char command = Serial.read();
    if (command == 'O') {
      // Open door when face is detected
      digitalWrite(buzzer, HIGH);
      delay(2000);
      digitalWrite(buzzer, LOW);
      servo.write(100);
      delay(100);
      lcd.setCursor(0, 0);
      lcd.print("FACE DETECTED");
      lcd.setCursor(0, 1);
      delay(5000);
      servo.write(0);
      lcd.clear();
      a = 5;
    }
  }

  lcd.setCursor(1, 0);
  if(!isAdmin){
      lcd.print("ENTER PASSWORD");
      char key = keypad.getKey();
      if (key != NO_KEY) {
        delay(60);
        if (key == 'C') {
          resetPassword();
        } else if (key == '#') {
          lcd.clear();
            dooropen();
        }else if(key== 'A'){
          resetPassword();
            isAdmin=true;
        }
        else {
          processNumberKey(key);
        }
      }
  }else{
      if(change_window){
          lcd.setCursor(0, 0);
          lcd.print("NEW PASSWORD:");
          char key = keypad.getKey();
          if (key != NO_KEY) {
            delay(60);
            if (key == 'C') {
                lcd.clear();
                a = 5;
            } else if (key == '#') {
              resetPassword();
                password=Password(newPasswordString);
                lcd.setCursor(0, 0);
                lcd.print("CHANGED PASSWORD");
                delay(2000);
                lcd.clear();
                isAdmin=false;
                change_window=false;
            }
            else {
              processNewKey(key);
            }
          }
      }else{
          lcd.setCursor(0, 0);
          lcd.print("ENTER ADM PASSW:");
          char key = keypad.getKey();
          if (key != NO_KEY) {
            delay(60);
            if (key == 'C') {
              resetAdmPassword();
            } else if (key == '#') {
              lcd.clear();
                validadmin();
            }
            else {
              processAdmNumberKey(key);
            }
          }
      }
  }
}

void processNumberKey(char key) {
  lcd.setCursor(a, 1);
  lcd.print("*");
  a++;
  if (a == 11) {
    a = 5;
  }
  currentPasswordLength++;
  password.append(key);
  if (currentPasswordLength == maxPasswordLength) {
    lcd.clear();
    dooropen();
  }
}

void processNewKey(char key) {
    if(currentPasswordLength != maxPasswordLength){
        lcd.setCursor(a, 1);
        lcd.print(key);
        a++;
        if (a == 11) {
          a = 5;
        }
        newPasswordString[currentPasswordLength]=key;
        currentPasswordLength++;
    }
}

void processAdmNumberKey(char key) {
  lcd.setCursor(a, 1);
  lcd.print("*");
  a++;
  if (a == 11) {
    a = 5;
  }
  currentPasswordLength++;
  adm_password.append(key);
  if (currentPasswordLength == maxPasswordLength) {
    validadmin();
  }
}

void dooropen() {
  if (password.evaluate()) {
    digitalWrite(buzzer, HIGH);
    delay(2000);
    digitalWrite(buzzer, LOW);
    servo.write(100);
    delay(100);
    lcd.setCursor(0, 0);
    lcd.print("CORRECT PASSWORD");
    lcd.setCursor(0, 1);
    delay(5000);
    servo.write(0);
    lcd.clear();
    a = 5;
    
    // Send successful password entry with timestamp
    String timestamp = String(millis()); // milliseconds since start
    Serial.println("P1," + timestamp + ",Keypad_User");
  } else {
    digitalWrite(buzzer, HIGH);
    delay(500);
    digitalWrite(buzzer, LOW);
    delay(500);
    digitalWrite(buzzer, HIGH);
    delay(500);
    lcd.setCursor(0, 0);
    lcd.print("WRONG PASSWORD!");
    lcd.setCursor(0, 1);
    lcd.print("PLEASE TRY AGAIN");
    delay(2000);
    lcd.clear();
    a = 5;
    
    // Send failed password entry notification to Python
    String timestamp = String(millis()); // milliseconds since start
    Serial.println("P0," + timestamp + ",Unknown");
  }
  resetPassword();
}

void validadmin() {
  if (adm_password.evaluate()) {
    lcd.clear();
    digitalWrite(buzzer, HIGH);
    delay(500);
    digitalWrite(buzzer, LOW);
    delay(100);
    lcd.setCursor(1, 0);
    lcd.print("ACCESS GRANTED");
    delay(5000);
    lcd.clear();
    change_window=true;
    a = 5;
  } else {
     lcd.clear();
    digitalWrite(buzzer, HIGH);
    delay(500);
    digitalWrite(buzzer, LOW);
    delay(500);
    digitalWrite(buzzer, HIGH);
    delay(500);
    lcd.setCursor(3, 0);
    lcd.print("NO ACCESS");
    delay(1000);
    lcd.clear();
    change_window=false;
    isAdmin=false;
    a = 5;
  }
  resetAdmPassword();
}

void resetPassword() {
  password.reset();
  currentPasswordLength = 0;
  lcd.clear();
  a = 5;
}

void resetAdmPassword() {
  adm_password.reset();
  currentPasswordLength = 0;
  lcd.clear();
  a = 5;
}