#ifndef LED_ANIMATOR_H
#define LED_ANIMATOR_H

#include <LP5036.h>
#include <cmath>
#include <queue>

#define LED_COLOR_CHANGE_SIGNAL_QUEUE_LENGTH 10

struct Color {
    uint8_t red, green, blue;
};

const Color RED = {255, 0, 0};
const Color GREEN = {0, 255, 0};
const Color BLUE = {0, 0, 255};
const Color YELLOW = {255, 255, 0};
const Color CYAN = {0, 255, 255};
const Color MAGENTA = {255, 0, 255};
const Color ORANGE = {255, 165, 0};
const Color PURPLE = {128, 0, 128};
const Color PINK = {255, 192, 203};
const Color BROWN = {165, 42, 42};
const Color GRAY = {128, 128, 128};
const Color BLACK = {0, 0, 0};
const Color WHITE = {255, 255, 255};
const Color MAROON = {128, 0, 0};
const Color OLIVE = {128, 128, 0};
const Color NAVY = {0, 0, 128};

class LedAnimator {
   public:
    LedAnimator(int numLeds, const std::vector<int>& ledOrder);

    void init();  // Initialize hardware and settings

    void setBaseColor(Color newColor);
    void setBaseBrightness(uint8_t brightness);
    void setPointBrightness(uint8_t brightness);
    void setFadeSteps(uint8_t steps);
    void setDelayTime(int time);

    void signalEventWithColorBlink(Color eventColor);

    void update();  // Should be called regularly to update the LEDs


   private:

    LP5036 ledController;

    Color baseColor;
    uint8_t baseBrightness, pointBrightness;
    uint8_t fadeSteps;
    int delayTime;

    unsigned long previousMillis;
    int currentLedIndex;
    int currentStep;

    int numLeds;
    std::vector<int> ledOrder;  // LED order for animation

    std::queue<Color> colorChangeSignalQueue;
    int colorChangeSignalLed = -1;
    int colorChangeSignalLedPrevious = -1;

    void updateBaseColor();
    void updateBaseBrightness(bool allLeds = false);
    void updateSingleColor(int led, Color newColor);
};

#endif  // LED_ANIMATOR_H
