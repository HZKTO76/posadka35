// Only observes fixed-step state. No writes to the car, controls or saves.
#pragma once
namespace PosadkaDrive { struct State; }
namespace PosadkaFace
{
struct Cue;
class RoadFace
{
    double VX=0,VY=0;
    unsigned Punctures=0;
    float Age=2,Shock=0,Brace=0;
    bool Ready=false,Inverted=false;
public:
    // 120 Hz. Park, vehicle swap and restart discard the previous sample.
    void Step(const PosadkaDrive::State& Drive);
    bool Active() const {return Shock>0 || Brace>0;}
    // Only bypass the passenger idle rate during the short reflex blink.
    bool Reflex() const {return Shock>0 && Age<.28f;}
    void Blend(Cue& Face,bool Passenger,bool Utug) const;
};
}
