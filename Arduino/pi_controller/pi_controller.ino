/*
 * Reference voltage: 3 V
 * PWM frequency: 31.37 kHz
 * Sampling frequency: 2 kHz
 *
 * Continuous PI controller:
 * Kp = 0.0025
 * Ki = 10
 *
 * Discrete controller (Tustin):
 * d[k] = d[k-1] + 0.005 * e[k]
 */

const int PWM_PIN = 9;
const int ADC_PIN = A0;

// System parameters
const float TARGET_VOLTAGE = 3.0;
const float ADC_REF = 5.0;
const float DIVIDER_GAIN = 3.0;

// Digital controller parameters
const unsigned long TS_US = 500;
const float KI_DIGITAL = 0.005;

// Protection limits
const float MAX_DUTY = 0.50;
const float MAX_VOLTAGE = 3.6;

// Controller variables
float outputVoltage = 0.0;
float error = 0.0;
float dutyCycle = 0.0;
float referenceVoltage = 0.0;

bool running = false;
bool fault = false;

unsigned long nextSample;
unsigned long lastPrint = 0;


void setup() {
    Serial.begin(115200);

    pinMode(PWM_PIN, OUTPUT);
    digitalWrite(PWM_PIN, LOW);

    // Configure Timer1 for 8-bit phase-correct PWM
    // f_PWM = 16 MHz / 510 = 31.37 kHz

    TCCR1A = 0;
    TCCR1B = 0;
    OCR1A = 0;

    TCCR1A = (1 << COM1A1) | (1 << WGM10);
    TCCR1B = (1 << CS10);

    nextSample = micros();

    Serial.println(
        "Time_ms,Voltage,Duty_percent,Reference,Fault"
    );
}


void loop() {

    // Serial start and stop commands
    if (Serial.available()) {
        char command = Serial.read();

        if (command == 's' && !fault && !running) {
            dutyCycle = 0.0;
            referenceVoltage = 0.0;
            running = true;
        }

        if (command == 'x') {
            running = false;
            dutyCycle = 0.0;
            OCR1A = 0;
        }
    }

    // Maintain a sampling period of 500 us
    unsigned long now = micros();

    if ((long)(now - nextSample) < 0) {
        return;
    }

    nextSample += TS_US;

    if ((long)(now - nextSample) >= 0) {
        nextSample = now + TS_US;
    }

    // Measure and reconstruct output voltage
    int adcValue = analogRead(ADC_PIN);

    outputVoltage = adcValue * ADC_REF / 1023.0;
    outputVoltage *= DIVIDER_GAIN;

    // Overvoltage protection
    if (outputVoltage > MAX_VOLTAGE) {
        fault = true;
        running = false;
    }

    if (running && !fault) {

        // Gradual reference increase during startup
        referenceVoltage = min(TARGET_VOLTAGE, referenceVoltage + 0.005);

        // Calculate error
        error = referenceVoltage - outputVoltage;

        // Discrete PI controller
        dutyCycle = dutyCycle + KI_DIGITAL * error;

        // Duty cycle saturation and anti-windup
        dutyCycle = constrain(dutyCycle, 0.0, MAX_DUTY);

    } else {
        dutyCycle = 0.0;
        referenceVoltage = 0.0;
    }

    // Convert duty cycle to 8-bit PWM
    setPWM(dutyCycle);

    // Serial monitoring at 20 Hz
    if (millis() - lastPrint >= 50 &&
        Serial.availableForWrite() >= 48) {

        lastPrint = millis();

        Serial.print(millis());
        Serial.print(",");

        Serial.print(outputVoltage, 4);
        Serial.print(",");

        Serial.print(dutyCycle * 100.0, 2);
        Serial.print(",");

        Serial.print(referenceVoltage, 3);
        Serial.print(",");

        Serial.println(fault);
    }
}

void setPWM(float duty) {
    OCR1A = (uint8_t)(duty * 255.0 + 0.5);
}

