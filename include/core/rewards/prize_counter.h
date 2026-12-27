#ifndef GT3_CORE_REWARDS_PRIZE_COUNTER_H
#define GT3_CORE_REWARDS_PRIZE_COUNTER_H

namespace gt2k_menu {

// Paces the sound of the running digits.
struct PrizeBlinkTimer {
    float phase;
    int count;

    int step(float dt);
};

// Counts the player's credits up to what they are after a prize.
class PrizeCounter {
    enum { Stopped, Starting, Running, Finished };

    long long m_target;
    long long m_current;
    unsigned int m_frames;
    float m_fraction;
    float m_speed;
    float m_acceleration;
    float m_scale;
    PrizeBlinkTimer m_sound;
    unsigned char m_state;

public:
    PrizeCounter(long long initial, long long target);
    virtual ~PrizeCounter() {}
    float digitWheelAngle(int digit);
    void update();
    void setScale(float scale);
    void start();
    void skip();
    bool isFinished() const;
    long long current() const { return m_current; }
    long long remaining() const { return m_target - m_current; }
};

} // namespace gt2k_menu

#endif
