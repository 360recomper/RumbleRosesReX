#ifndef RRXX_TUNING_H
#define RRXX_TUNING_H
#include <cstdint>

// Shared by the game, add-on, Feeder and OptiScaler. Slider values use whole percentages.
struct RRXXTuning {
    int32_t preset = 0;
    int32_t sharpness = 0;
    int32_t strength = 80;
    int32_t intensity = 100;
    int32_t tone = 35;
    int32_t detail = 80;
    int32_t skin = 20;
    int32_t colour = 40;
    int32_t protect = 1;
    int32_t scale = 50;
    int32_t style = 0;

    bool valid() const {
        return (preset == 0 || (preset >= 10 && preset <= 13)) &&
               sharpness >= 0 && sharpness <= 100 && strength >= 0 && strength <= 200 &&
               intensity >= 0 && intensity <= 200 && tone >= 0 && tone <= 200 &&
               detail >= 0 && detail <= 200 && skin >= 0 && skin <= 200 &&
               colour >= 0 && colour <= 100 && (protect == 0 || protect == 1) &&
               scale >= 25 && scale <= 100 && style >= 0 && style <= 2;
    }
};
static_assert(sizeof(RRXXTuning) == 44, "Update the Feeder protocol before changing the payload");
#endif
