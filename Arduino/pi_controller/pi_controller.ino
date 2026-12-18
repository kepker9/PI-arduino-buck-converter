/*
 * Buck Converter - Experimental Testing with terminal monitoring, overvoltage protection, and open-loop testing
 * Reference voltage: 3 V
 * PWM frequency: 31.37 kHz
 * Sampling frequency: 2 kHz
 */

const int PWM_PIN = 9;
const int ADC_PIN = A0;

const float TARGET_VOLTAGE = 3.0;
const float KI_DIGITAL = 0.005;

const float MAX_DUTY = 0.50;
const float MAX_VOLTAGE = 3.6;
const float OPEN_LOOP_DUTY = 1.0 / 3.0;

const unsigned long TS_US = 500;

float outputVoltage = 0.0;
float referenceVoltage = 0.0;
float dutyCycle = 0.0;
float error = 0.0;

bool running = false;
bool closedLoop = true;
bool fault = false;

unsigned long lastSample = 0;
unsigned long lastPrint = 0;


void setup() {
    Serial.begin(115200);

    pinMode(PWM_PIN, OUTPUT);
    digitalWrite(PWM_PIN, LOW);

    // Configure 31.37 kHz PWM
    TCCR1A = 0;
    TCCR1B = 0;
    OCR1A = 0;

    TCCR1A = (1 << COM1A1) | (1 << WGM10);
    TCCR1B = (1 << CS10);

    Serial.println("Time_ms,Voltage,Duty_percent,ClosedLoop,Fault");
}


void loop() {

    // Serial commands
    if (Serial.available()) {
        char command = Serial.read();

        if (command == 's' && !fault) {
            running = true;
        }

        if (command == 'x') {
            running = false;
            dutyCycle = 0.0;
            referenceVoltage = 0.0;
            setPWM(0.0);
        }

        if (command == 'o' && !running) {
            closedLoop = false;
        }

        if (command == 'c' && !running) {
            closedLoop = true;
        }
    }

    // Sampling period: 500 us
    unsigned long now = micros();

    if (now - lastSample < TS_US) {
        return;
    }

    lastSample = now;

    // Measure output voltage
    outputVoltage = analogRead(ADC_PIN) * 5.0 * 3.0 / 1023.0;

    // Overvoltage protection
    if (outputVoltage > MAX_VOLTAGE) {
        fault = true;
        running = false;
    }

    if (running && !fault) {

        // Soft startup
        referenceVoltage = min(TARGET_VOLTAGE, referenceVoltage + 0.005);

        if (closedLoop) {

            // Calculate error
            error = referenceVoltage - outputVoltage;

            // Discrete PI controller
            dutyCycle += KI_DIGITAL * error;

        } else {

            // Gradually reach fixed open-loop duty cycle
            dutyCycle = OPEN_LOOP_DUTY *
                        referenceVoltage / TARGET_VOLTAGE;
        }

        // Duty cycle saturation
        dutyCycle = constrain(dutyCycle, 0.0, MAX_DUTY);

        // Update PWM signal
        setPWM(dutyCycle);

    } else {
        dutyCycle = 0.0;
        referenceVoltage = 0.0;
        setPWM(0.0);
    }

    // Serial monitoring at 20 Hz
    if (millis() - lastPrint >= 50 &&
        Serial.availableForWrite() >= 48) {

        lastPrint = millis();

        Serial.print(millis());
        Serial.print(",");
        Serial.print(outputVoltage, 3);
        Serial.print(",");
        Serial.print(dutyCycle * 100.0, 2);
        Serial.print(",");
        Serial.print(closedLoop);
        Serial.print(",");
        Serial.println(fault);
    }
}


void setPWM(float duty) {
    OCR1A = (uint8_t)(duty * 255.0 + 0.5);
}