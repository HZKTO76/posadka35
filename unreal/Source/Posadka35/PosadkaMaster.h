// Проигрыватель мастер-записи Царёва. Оригинал остаётся в UFS целиком.
// Две метки в одном MP3. Сэмплы эффектов и состояние выбора хранятся отдельно.
#pragma once
#include <cstdint>
#include <vector>

namespace PosadkaSound
{
class Master
{
    static constexpr int Hz=44100;
    static constexpr int IntroStart=13892,BetStart=8426*(Hz/100);
    std::vector<int16_t> Intro,Bet;
    void Play(int16_t* Stereo,int Frames,double At,const std::vector<int16_t>& Source,
              double In,double Out,double Level,int Rate=48000,int Offset=0) const;
public:
    static constexpr int Bytes=3147303;
    bool Load(const uint8_t* File,int Size);
    bool Ready() const { return !Bet.empty(); }
    void FirstRow(int16_t* Stereo,int Frames,double At,double Delay,double Wait) const;
    void Premiere(int16_t* Stereo,int Frames,int FirstFrame,bool Full) const;
    void OnTheBet(int16_t* Stereo,int Frames,double At) const;
};
}
