#include "led_animator.h"

LedAnimator::LedAnimator(int numLeds, const std::vector<int>& ledOrder)
    : baseColor(RED),
      baseBrightness(50),
      pointBrightness(255),
      fadeSteps(20),
      delayTime(30),
      previousMillis(0),
      currentLedIndex(0),
      currentStep(0),
      numLeds(numLeds),
      ledOrder(ledOrder) {}

void LedAnimator::init() {
    ledController.reset();
    delay(10);
    ledController.powerDown();
    delay(10);
    ledController.powerUp();
    delay(10);
    ledController.init();
    ledController.setRunMode();
    ledController.bankControlOff();

    // Initialize all LEDs to base color and brightness
    updateBaseColor();
    updateBaseBrightness(true);
}

void LedAnimator::setBaseColor(Color newColor) {
    baseColor = newColor;
    updateBaseColor();
}

void LedAnimator::updateBaseColor() {
    // Update LEDs not involved in active color change
    for (int i = 0; i < numLeds; ++i) {
        if (colorChangeSignalQueue.size() > 0 && i == colorChangeSignalLed) {
            continue;
        }
        updateSingleColor(i, baseColor);
    }
}

void LedAnimator::setBaseBrightness(uint8_t brightness) {
    baseBrightness = brightness;
    updateBaseBrightness();
}
void LedAnimator::updateBaseBrightness(bool allLeds) {
    // Update LEDs not currently changing brightness or all if allLeds ist true
    for (int i = 0; i < numLeds; ++i) {
        int currentLed = ledOrder[currentLedIndex];
        int previousLed = ledOrder[(currentLedIndex - 1 + numLeds) % numLeds];
        if (allLeds || (i != currentLed && i != previousLed)) {
            ledController.setBrightness(i, baseBrightness);
        }
    }
}

void LedAnimator::setPointBrightness(uint8_t brightness) {
    pointBrightness = brightness;
}

void LedAnimator::setFadeSteps(uint8_t steps) {
    fadeSteps = steps;
}

void LedAnimator::setDelayTime(int time) {
    delayTime = time;
}

void LedAnimator::signalEventWithColorBlink(Color eventColor) {

    if (colorChangeSignalQueue.size() >= LED_COLOR_CHANGE_SIGNAL_QUEUE_LENGTH) {
        // queue full. can't add another color change to the queue
        return;
    }
    colorChangeSignalQueue.push(eventColor);
}

void LedAnimator::updateSingleColor(int led, Color newColor) {
    ledController.setColor(led * 3, newColor.red);
    ledController.setColor(led * 3 + 1, newColor.green);
    ledController.setColor(led * 3 + 2, newColor.blue);
}


void LedAnimator::update() {
    unsigned long currentMillis = millis();

    if (currentMillis - previousMillis >= delayTime) {
        previousMillis = currentMillis;

        int currentLed = ledOrder[currentLedIndex];
        int previousLed = ledOrder[(currentLedIndex - 1 + numLeds) % numLeds];

        // Calculate easing factor for smooth brightness transition
        float t = static_cast<float>(currentStep) / fadeSteps;
        float easingFactor = 0.5f * (1.0f - cosf(t * M_PI));

        uint8_t brightnessCurrent =
            baseBrightness + ((pointBrightness - baseBrightness) * easingFactor);
        uint8_t brightnessPrevious =
            pointBrightness - ((pointBrightness - baseBrightness) * easingFactor);

        // Update brightness for current and previous LEDs
        ledController.setBrightness(currentLed, brightnessCurrent);
        ledController.setBrightness(previousLed, brightnessPrevious);

        if (colorChangeSignalLed == -1 && colorChangeSignalQueue.size() > 0) {
            colorChangeSignalLed = currentLed;
            updateSingleColor(currentLed, colorChangeSignalQueue.front());
        }

        if (currentStep == 0 && colorChangeSignalLedPrevious != -1){
            updateSingleColor(colorChangeSignalLedPrevious, baseColor);
        }

        if (currentStep == 0 && colorChangeSignalLed != -1) {
            colorChangeSignalQueue.pop();
            colorChangeSignalLedPrevious = colorChangeSignalLed;
            if (colorChangeSignalQueue.size() >= 1) {
                colorChangeSignalLed = currentLed;
                updateSingleColor(currentLed, colorChangeSignalQueue.front());
            } else {
                colorChangeSignalLed = -1;
            }
        }

        

        // Advance step or reset if cycle completed
        if (++currentStep > fadeSteps) {
            currentStep = 0;
            currentLedIndex = (currentLedIndex + 1) % numLeds;
        }
    }
}
