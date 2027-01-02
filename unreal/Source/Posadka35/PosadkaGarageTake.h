#pragma once

namespace PosadkaChapters
{
// Temporary state, never serialized. The choice in the book stays empty until
// the player accepts a completed take, even during a retry or after a crash.
struct GarageTake
{
    enum class Part { Street, Offer, Film, Review };
    Part Now=Part::Street;
    int Pick=0;
    bool Marked=false,NoStage=false;

    bool Active() const {return Now!=Part::Street;}
    bool Panel() const {return Now==Part::Offer || Now==Part::Review;}
    int Outcome() const {return Pick==3 && !Marked ? 1:Pick;}
};
}
