#pragma once
// How long the SDK and each mod keep the game waiting. Time counts for whoever is running right now:
// a mod inside a callback, or the SDK in between. The game's own work counts for nobody.
namespace mxb::cost {
struct Meter {
    double running = 0;          // seconds since the last frame ended
    float ms = 0, worst = 0;     // per frame: smoothed, and the most in the last second or so
    float peak = 0;
};
class Running {
public:
    explicit Running(Meter* m); // nullptr: the game
    ~Running();
    Running(const Running&) = delete;
    Running& operator=(const Running&) = delete;
private:
    Meter* before_;
};
Meter& sdk();
void frame_over(Meter&, bool second_over);
}
