#include <LiquidCrystal.h>

// LCD pin configuration (RS, E, D4, D5, D6, D7)
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// -------- Variables --------

// Logic state
int logicState = 0;          // 1 = high, 0 = low
int previousLogicState = 0;

// Count of logic changes
long changeOfLogic = 0;
long changeOfLogicRPM = 0;

// Thresholds
float VlogicLow = 2.2;       // volts
float VlogicHigh = 2.7;      // volts

// Hall sensor input
float Input = 0;

// Samples for Median Filter
float sample1 = 0;
float sample2 = 0;
float sample3 = 0;

// Average voltage
float Vaverage = 0;

// Motor rotation
int motorRotations = 0;
int motorRotationsRPM = 0;

// Timing for RPM
unsigned long lastRPMTime = 0;
float RPM = 0;
float lastRPM = 0;

// -------- Function Prototypes --------
void updateLogicState(float Vlow, float Vhigh, float Vavg);
void displayRPM();

void setup()
{
  lcd.begin(16, 2);
  Serial.begin(115200);

  lastRPMTime = millis();
}

void loop()
{
  // Read analog input
  int raw = analogRead(A0);

  // Convert to voltage (assuming 5V reference)
  Input = raw * (5.0 / 1023.0);

  // Shift samples
  sample1 = sample2;
  sample2 = sample3;
  sample3 = Input;

  // Filtered voltage
  Vaverage = medianFilter(sample1, sample2, sample3);

  // Logic detection
  updateLogicState(VlogicLow, VlogicHigh, Vaverage);

  // PRINT FOR TESTING
  Serial.print("V average: ");
  Serial.print(Vaverage);
  Serial.print("\n");

  // Determine logic level
  updateLogicState(VlogicLow, VlogicHigh, Vaverage);

  // Detect change of logic
  if(logicState != previousLogicState)
  {
    changeOfLogic++;
    changeOfLogicRPM++;
    previousLogicState = logicState;
  }

  // Calculate motor rotations
  motorRotations = changeOfLogic / 4.0;
  motorRotationsRPM = changeOfLogicRPM / 4.0;
  Serial.print("Motor Rotations: ");
  Serial.print(motorRotations);
  Serial.print("\n");

  // Display RPM
  displayRPM();
}

// Median Filter Funtion
float medianFilter(float a, float b, float c)
{
  if ((a >= b && a <= c) || (a >= c && a <= b))
    return a;

  if ((b >= a && b <= c) || (b >= c && b <= a))
    return b;

  return c;
}

// -------- Logic Function --------
void updateLogicState(float Vlow, float Vhigh, float Vavg)
{
  if(Vavg > Vhigh)
  {
    logicState = 1;
  }
  else if(Vavg < Vlow)
  {
    logicState = 0;
  }
}

// -------- RPM Display Function --------
void displayRPM()
{
  unsigned long currentTime = millis();
  float elapsedTime = (currentTime - lastRPMTime) / 1000.0;

  RPM = motorRotationsRPM * 60 / elapsedTime;

  if(elapsedTime >= 1.0)
  {
    lcd.clear();

    lcd.setCursor(0,0);
    lcd.print("REV:");
    lcd.print(motorRotations);

    lcd.setCursor(0,1);
    lcd.print("RPM:");
    lcd.print(RPM);

    // reset counters for next second
    changeOfLogicRPM = 0;
    motorRotationsRPM = 0;
    lastRPMTime = currentTime;
  
  }
}