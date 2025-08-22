#include <Arduino.h>
//CD small middle rail closer to enrty door
//AB outer long rail
//EF small middle rail closer to window
//M1 is closer to enrty door
//M2\x
//R1 is closer to entry door
//R2
//**********************CONTROL PINS**********************
const int startPin = 22;
const int stopPin = 23;
bool startButtonPressedVar = false;
bool stopButtonPressedVar = false;
bool xIsActive = false;
//**********************TRAFFIC LIGHTS RAILWAY SWITCHES**********************
const int greenR1 = 26;
const int redR1 = 27;
const int orangeR1 = 50;
const int greenR2 = 28;
const int redR2 = 29;
const int orangeR2 = 51;

const int xSemaphore = 52;

// Define constants for various states and colors
#define R1 0
#define R2 1
#define X_SEMAPHORE 2
#define RED 0
#define GREEN 1
#define ORANGE_UP 2
#define ORANGE_DOWN 3
#define ON 0
#define OFF 1

const int state1M1 = 30;
const int state2M1 = 31;
const int state1M2 = 32;
const int state2M2 = 33;

#define M1 0
#define M2 1
#define STATE1 0
#define STATE2 1

//**********************RAILWAY DRIVERS**********************
const int forwardsAB = 44;
const int backwardsAB = 45;
const int forwardsCD = 46;
const int backwardsCD = 47;
const int forwardsEF = 48;
const int backwardsEF = 49;

#define AB 0
#define CD 1
#define EF 2
#define FORWARDS 0
#define BACKWARDS 1
#define STOP 2

//**********************RAILWAY SENSORS**********************
const int distanceS1 = 36;
const int distanceS2 = 37;
const int distanceS3 = 38;

#define S1 0
#define S2 1
#define S3 2

void runTrain();
bool startButtonPressed();
bool stopButtonPressed();
void stopTrain();
void XHandler();
bool isTrainAtSensor(int sensor);
void turnRails(int rail, int direction);
void turnTrafficLight(int trafficLight, int color);
void turnRailWaySwitch(int switchNumber, int state);
void initState();
void TESTS();
void pinsSetup();

void setup() {

  Serial.begin(115200);
  Serial.println("Train Model");

  pinsSetup();

  initState();

}

void loop() {

  //TESTS();

  if (stopButtonPressed()) {
    stopTrain();
  }
  else if (startButtonPressed()) {
    runTrain();
  }

  if (xIsActive) {
    XHandler();
  }

}

void runTrain() {
  // Function to run the train through various stages
  //There are 8 stages in total
  //The train will not start the loop again if the stop button is pressed
  //if stop button is not pressed the train will start the loop again infinitely

  static int state = 0;
  static unsigned long lastMillis = 0;

  enum TRAIN_STATE_TYPE { START, 
                    STAGE1,
                    WAIT_FOR_TRAIN_TO_REACH_S3_A,
                    WAIT_FOR_RED_R1,
                    WAIT_FOR_TRAIN_TO_REACH_S1,
                    WAIT_FOR_GREEN,
                    WAIT_FOR_TRAIN_TO_REACH_S3_B,
                    WAIT_FOR_RED_R2,
                    WAIT_FOR_TRAIN_TO_REACH_S2,
                    LAST_STAGE
                  };
  switch ( state )
    {
        case START:
          //Pre-Initialize the train
          turnTrafficLight(R1,ORANGE_UP);
          Serial.println("Train reached START");
          turnRailWaySwitch(M1, STATE1);
          turnRailWaySwitch(M2, STATE1);
          lastMillis = millis();
          state++;
          break;
      case STAGE1:
        if (millis() - lastMillis > 1500) {
          turnTrafficLight(R1, GREEN);
          turnTrafficLight(X_SEMAPHORE, ON);

          turnRails(AB, BACKWARDS);
          turnRails(EF, BACKWARDS);

          state++;  // -> new state STAGE1_WAIT
        }
        break;

        case WAIT_FOR_TRAIN_TO_REACH_S3_A:
          if ( isTrainAtSensor(S3) ) {
            turnTrafficLight(X_SEMAPHORE,OFF);
            turnTrafficLight(R1,ORANGE_DOWN);
            Serial.println("Train reached WAIT_FOR_TRAIN_TO_REACH_S1");
            lastMillis = millis();
            state++;
          }
          break;
        case WAIT_FOR_RED_R1:
          if ( millis() - lastMillis > 2000 ) {
            turnTrafficLight(R1,RED);
            Serial.println("Train reached WAIT_FOR_TRAIN_TO_REACH_S1");
            state++;
          }
          break;
        case WAIT_FOR_TRAIN_TO_REACH_S1:
          if ( isTrainAtSensor(S1) ) {
            turnRails(AB,STOP);
            turnRails(EF,STOP);
            turnRailWaySwitch(M1,STATE2);
            turnRailWaySwitch(M2,STATE2);
            turnTrafficLight(R2,ORANGE_UP);
            Serial.println("Train reached WAIT_FOR_TRAIN_TO_REACH_S3_B");
            lastMillis = millis();
            state++;
          }
          break;
        case WAIT_FOR_GREEN:
          if ( millis() - lastMillis > 1500 ) {
            turnTrafficLight(R2,GREEN);
            turnRails(AB,FORWARDS);
            turnRails(CD,FORWARDS);
            Serial.println("Train reached WAIT_FOR_GREEN");
            state++;
          }
          break;
        case WAIT_FOR_TRAIN_TO_REACH_S3_B:
          if ( isTrainAtSensor(S3) ) {
            Serial.println("Train reached WAIT_FOR_TRAIN_TO_REACH_S2");
            turnTrafficLight(X_SEMAPHORE,ON);
            turnTrafficLight(R2,ORANGE_DOWN);
            lastMillis = millis();
            state++;
          }
          break;
        case WAIT_FOR_RED_R2:
          if ( millis() - lastMillis > 2000 ) {
            turnTrafficLight(R2,RED);
            Serial.println("Train reached WAIT_FOR_RED_R2");
            state++;
          }
          break;
        case WAIT_FOR_TRAIN_TO_REACH_S2:
          if ( isTrainAtSensor(S2) ) {
            turnTrafficLight(X_SEMAPHORE,OFF);
            turnRails(AB,STOP);
            turnRails(CD,STOP);
            Serial.println("Train reached last S2");
            if (!stopButtonPressedVar) {
              Serial.println("Starting new session");
              state = START;
            }
            else {
              Serial.println("Train reached LAST_STAGE");
              state++;
            }
          }
          break;
        case LAST_STAGE:
          startButtonPressedVar = false;
          state = START;
          break;
    }
}

bool startButtonPressed() {
// Function to check if the start button is pressed

  if (digitalRead(startPin) == LOW || startButtonPressedVar ) {
    if (!startButtonPressedVar) {
      Serial.println("Start button pressed");
      startButtonPressedVar = true;
      stopButtonPressedVar = false;
    }
    return true;
  }
  else {
    return false;
  }
}

bool stopButtonPressed() {
  const unsigned long HOLD = 1000;
  static unsigned long pressStart = 0;
  static bool wasLow = false;

  bool nowLow = (digitalRead(stopPin) == LOW);

  if (nowLow) {
    if (!wasLow) pressStart = millis();        // just went LOW
    wasLow = true;
    if (millis() - pressStart >= HOLD) {
      Serial.println("Stop button pressed");
      wasLow = false;                          // avoid retrigger
      return true;
    }
  } else {
    wasLow = false;                            // reset when released
  }
  return false;
}

void stopTrain() {
// Function to stop the train at the end of the session
  Serial.println("Train will stop at end of session");
  stopButtonPressedVar = true;

}

void XHandler() {
// Function to handle the X semaphore
//The X semaphore is turned on and off every 1 second

  static unsigned long lastMillis = millis();
  static bool xSemaphoreState = false;
  if (millis() - lastMillis > 1000) {
    if (xSemaphoreState) {
      digitalWrite(xSemaphore,HIGH);
      Serial.println("X Semaphore is OFF");
      xSemaphoreState = false;
    }
    else {
      digitalWrite(xSemaphore,LOW);
      Serial.println("X Semaphore is ON");
      xSemaphoreState = true;
    }
    lastMillis = millis();
  }
}

bool isTrainAtSensor(int sensor) {
// Function to check if the train is at a specific sensor
//There are 3 IR sensors, S1, S2 and S3
  int s1Input =  digitalRead(distanceS1);
  int s2Input =  digitalRead(distanceS2);
  int s3Input =  digitalRead(distanceS3);

  switch (sensor)
  {
  case S1:
    if (s1Input == LOW) {
      Serial.println("Train reached S1");
      return true;
    }
    else {
      return false;
    }
    break;
  case S2:
    if (s2Input == LOW) {
      Serial.println("Train reached S2");
      return true;
    }
    else {
      return false;
    }
    break;
  case S3:
    if (s3Input == LOW) {
      Serial.println("Train reached S3");
      return true;
    }
    else {
      return false;
    }
    break;
  default:
    break;
  }
  return false;
}

void turnRails(int rail, int direction) {
// Function to control the railway rails
//There are 3 rails, AB, CD and EF
//There are 3 directions for each rail, FORWARDS, BACKWARDS and STOP

  switch (rail)
  {
  case AB:
    if (direction == FORWARDS) {
      digitalWrite(forwardsAB, LOW);
      digitalWrite(backwardsAB, HIGH);
    }
    else if (direction == BACKWARDS) {
      digitalWrite(forwardsAB, HIGH);
      digitalWrite(backwardsAB, LOW);
    }
    else if (direction == STOP) {
      digitalWrite(forwardsAB, HIGH);
      digitalWrite(backwardsAB, HIGH);
    }
    break;
  case CD:
    if (direction == FORWARDS) {
      digitalWrite(forwardsCD, LOW);
      digitalWrite(backwardsCD, HIGH);
    }
    else if (direction == BACKWARDS) {
      digitalWrite(forwardsCD, HIGH);
      digitalWrite(backwardsCD, LOW);
    }
    else if (direction == STOP) {
      digitalWrite(forwardsCD, HIGH);
      digitalWrite(backwardsCD, HIGH);
    }
    break;
  case EF:
    if (direction == FORWARDS) {
      digitalWrite(forwardsEF, LOW);
      digitalWrite(backwardsEF, HIGH);
    }
    else if (direction == BACKWARDS) {
      digitalWrite(forwardsEF, HIGH);
      digitalWrite(backwardsEF, LOW);
    }
    else if (direction == STOP) {
      digitalWrite(forwardsEF, HIGH);
      digitalWrite(backwardsEF, HIGH);
    }
    break;
  default:
    break;
  }
}

void turnTrafficLight(int trafficLight, int color) {  
// Function to control the traffic lights
//There are 2 traffic lights, R1 and R2
//There are 4 colors for each traffic light, RED, GREEN, ORANGE
//ORANGE_UP and ORANGE_DOWN are used to turn on the orange light in the upward and downward direction respectively

  switch (trafficLight)
  {
  case R1:
    if (color == RED) {
      digitalWrite(redR1,LOW);
      digitalWrite(greenR1,HIGH);
      digitalWrite(orangeR1,HIGH);
    }
    else if (color == GREEN) {
      digitalWrite(redR1,HIGH);
      digitalWrite(orangeR1,HIGH);
      digitalWrite(greenR1,LOW);
    }
    else if (color == ORANGE_UP) {
      digitalWrite(redR1,LOW);
      digitalWrite(orangeR1,LOW);
      digitalWrite(greenR1,HIGH);
    }
    else if (color == ORANGE_DOWN) {
      digitalWrite(redR1,HIGH);
      digitalWrite(orangeR1,LOW);
      digitalWrite(greenR1,HIGH);
    }
    break;
  case R2:
    if (color == RED) {
      digitalWrite(redR2,LOW);
      digitalWrite(greenR2,HIGH);
      digitalWrite(orangeR2,HIGH);
    }
    else if (color == GREEN) {
      digitalWrite(redR2,HIGH);
      digitalWrite(greenR2,LOW);
      digitalWrite(orangeR2,HIGH);
    }
    else if (color == ORANGE_UP) {
      digitalWrite(redR2,LOW);
      digitalWrite(orangeR2,LOW);
      digitalWrite(greenR2,HIGH);
    }
    else if (color == ORANGE_DOWN) {
      digitalWrite(redR2,HIGH);
      digitalWrite(orangeR2,LOW);
      digitalWrite(greenR2,HIGH);
    }
    break;
  case X_SEMAPHORE:
    if (color == ON) {
      xIsActive = true;
    }
    else if (color == OFF) {
      xIsActive = false;
      digitalWrite(xSemaphore,HIGH);
    }
  default:
    break;
  }
}

void turnRailWaySwitch(int switchNumber, int state) {
// Function to control the railway switches
//There are 2 states for each railway switch, STATE1 and STATE2
  switch (switchNumber)
  {
    case M1:
      if (state == STATE1) {
        digitalWrite(state1M1,LOW);
        digitalWrite(state2M1,HIGH);
        delay(100);
        digitalWrite(state1M1,HIGH);
        digitalWrite(state2M1,LOW);
        delay(500);
        digitalWrite(state2M1,HIGH);
      }
      else if (state == STATE2) {
        digitalWrite(state1M1,HIGH);
        digitalWrite(state2M1,LOW);
        delay(100);
        digitalWrite(state2M1,HIGH);
        digitalWrite(state1M1,LOW);
        delay(500);
        digitalWrite(state1M1,HIGH);
      }
      break;
    case M2:
      if (state == STATE1) {
        digitalWrite(state1M2,LOW);
        digitalWrite(state2M2,HIGH);
        delay(100);
        digitalWrite(state1M2,HIGH);
        digitalWrite(state2M2,LOW);
        delay(500);
        digitalWrite(state2M2,HIGH);
      }
      else if (state == STATE2) {
        digitalWrite(state1M2,HIGH);
        digitalWrite(state2M2,LOW);
        delay(100);
        digitalWrite(state2M2,HIGH);
        digitalWrite(state1M2,LOW);
        delay(500);
        digitalWrite(state1M2,HIGH);
      }
      break;
    default:
      break;
  }
}

void initState() {

  turnTrafficLight(R1,RED);

  turnTrafficLight(R2,RED);

  turnRailWaySwitch(M1, STATE1);

  turnRailWaySwitch(M2, STATE1);

}

void TESTS() {
    //RAILWAY TESTS
    turnRails(EF,FORWARDS);

    delay(1000);

    turnRails(EF,STOP);

    delay(2000);

    turnRails(EF,BACKWARDS);

    delay(1000);

    turnRails(EF,STOP);

    delay(2000);

    //RAILWAY SWITCH TESTS
    // turnRailWaySwitch(M1,STATE1);

    // delay(2000);

    // turnRailWaySwitch(M1,STATE1);

    // delay(2000);

    // turnRailWaySwitch(M1,STATE2);

    // delay(2000);


    //TRAFFIC LIGHT TESTS
    // turnTrafficLight(R2,RED);

    // delay(2000);

    // turnTrafficLight(R2,ORANGE_UP);

    // delay(2000);

    // turnTrafficLight(R2,GREEN);

    // delay(2000);

    // turnTrafficLight(R2,ORANGE_DOWN);

    // delay(2000);


    // turnTrafficLight(R1,ORANGE_UP);

    // turnTrafficLight(R2,RED);

    // delay(2000);

    // turnTrafficLight(R2,GREEN);

    // delay(2000);

    //SENSOR TESTS


}

void pinsSetup() {

  pinMode(startPin,INPUT_PULLUP);
  pinMode(stopPin,INPUT_PULLUP);
  pinMode(distanceS1,INPUT_PULLUP);
  pinMode(distanceS2,INPUT_PULLUP);
  pinMode(distanceS3,INPUT_PULLUP);
  pinMode(forwardsAB,OUTPUT);
  pinMode(backwardsAB,OUTPUT);
  pinMode(forwardsCD,OUTPUT);
  pinMode(backwardsCD,OUTPUT);
  pinMode(forwardsEF,OUTPUT);
  pinMode(backwardsEF,OUTPUT);
  pinMode(redR1,OUTPUT);
  pinMode(greenR1,OUTPUT);
  pinMode(orangeR1,OUTPUT);
  pinMode(redR2,OUTPUT);
  pinMode(greenR2,OUTPUT);
  pinMode(orangeR2,OUTPUT);
  pinMode(xSemaphore,OUTPUT);
  pinMode(state1M1,OUTPUT);
  pinMode(state2M1,OUTPUT);
  pinMode(state1M2,OUTPUT);
  pinMode(state2M2,OUTPUT);


  digitalWrite(forwardsAB,HIGH);
  digitalWrite(backwardsAB,HIGH);
  digitalWrite(forwardsCD,HIGH);
  digitalWrite(backwardsCD,HIGH);
  digitalWrite(forwardsEF,HIGH);
  digitalWrite(backwardsEF,HIGH);
  digitalWrite(redR1,HIGH);
  digitalWrite(greenR1,HIGH);
  digitalWrite(orangeR1,HIGH);
  digitalWrite(redR2,HIGH);
  digitalWrite(greenR2,HIGH);
  digitalWrite(orangeR2,HIGH);
  digitalWrite(xSemaphore,HIGH);
  digitalWrite(state1M1,HIGH);
  digitalWrite(state2M1,HIGH);
  digitalWrite(state1M2,HIGH);
  digitalWrite(state2M2,HIGH);


}
