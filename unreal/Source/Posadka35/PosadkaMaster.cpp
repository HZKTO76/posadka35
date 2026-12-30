#include "PosadkaMaster.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

// Keep the decoder private to this module, including in UE unity builds.
#ifdef UE_BUILD_DEVELOPMENT
#include "CoreMinimal.h"
THIRD_PARTY_INCLUDES_START
#endif
#define MINIMP3_NO_SIMD
#define MINIMP3_ONLY_MP3
#define MINIMP3_IMPLEMENTATION
#define mp3dec_init p35_master_init
#define mp3dec_decode_frame p35_master_decode
#include "../../ThirdParty/minimp3/minimp3.h"
#undef mp3dec_init
#undef mp3dec_decode_frame
#undef MINIMP3_IMPLEMENTATION
#undef MINIMP3_ONLY_MP3
#undef MINIMP3_NO_SIMD
#undef LOAD
#undef S0
#undef S1
#undef S2
#undef HAVE_SIMD
#undef HAVE_ARMV6
#undef CHECK_BITS
#undef FLUSH_BITS
#undef PEEK_BITS
#ifdef UE_BUILD_DEVELOPMENT
THIRD_PARTY_INCLUDES_END
#endif

bool PosadkaSound::Master::Load(const uint8_t* File,int Size)
{
    Intro.clear();
    Bet.clear();
    if (!File || Size!=Bytes) return false;
    // Only the supplied r02 recording has these cue points. Reject stale
    // or incomplete UFS copies before invoking the decoder.
    uint32_t Table[256]{};
    for (uint32_t I=0;I<256;++I)
    {
        uint32_t V=I;
        for (int J=0;J<8;++J) V=(V>>1)^((V&1u) ? 0xedb88320u:0u);
        Table[I]=V;
    }
    uint32_t Check=0xffffffffu;
    for (int I=0;I<Size;++I) Check=(Check>>8)^Table[(Check^File[I])&255u];
    if (~Check!=0xf19bb2b0u) return false;

    // Start at the first MPEG frame after ID3. Keep only the two playback
    // windows in memory. No file I/O or decoding in the audio queue.
    mp3dec_t Decoder{};
    p35_master_init(&Decoder);
    constexpr int IntroEnd=IntroStart+8*Hz,BetEnd=BetStart+16*Hz+1;
    Intro.reserve(2*(IntroEnd-IntroStart));
    Bet.reserve(2*(BetEnd-BetStart));
    int Frame=0,Offset=71;
    while (Offset<Size && Frame<BetEnd)
    {
        int16_t Samples[MINIMP3_MAX_SAMPLES_PER_FRAME];
        mp3dec_frame_info_t Info{};
        const int N=p35_master_decode(&Decoder,File+Offset,Size-Offset,Samples,&Info);
        if (N<=0 || Info.channels!=2 || Info.hz!=Hz || Info.frame_bytes<=0) break;
        const auto Store=[&](std::vector<int16_t>& Dest,int Lower,int Upper)
        {
            const int A=std::max(Frame,Lower),B=std::min(Frame+N,Upper);
            if (B>A) Dest.insert(Dest.end(),Samples+2*(A-Frame),Samples+2*(B-Frame));
        };
        Store(Intro,IntroStart,IntroEnd);
        Store(Bet,BetStart,BetEnd);
        Frame+=N;
        Offset+=Info.frame_bytes;
    }
    if (Frame>=BetEnd) return true;
    Intro.clear();
    Bet.clear();
    return false;
}

void PosadkaSound::Master::Play(int16_t* Stereo,int Frames,double At,const std::vector<int16_t>& Source,
                              double In,double Out,double Level,int Rate,int Offset) const
{
    if (!Stereo || Frames<=0 || Source.empty() || !std::isfinite(At) || At<-.1 || At>=Out) return;
    const int First=int(std::lround((At-In)*Rate));
    const int Den=Rate/100;
    const int End=int(std::lround((Out-In)*Rate));
    for (int I=0;I<Frames;++I)
    {
        const int J=First+I;
        if (J<0) continue;
        if (J>=End) break;
        // 44.1 kHz -> 48 kHz in the garage or 32 kHz at the premiere.
        // Integer phase is independent of the size of a queued packet.
        const int K=J*441,Index=2*(Offset+K/Den);
        if (Index+3>=int(Source.size())) break;
        const double U=double(K%Den)/Den;
        const double Fade=std::min({1.,J/(Rate*.04),(End-J)/(Rate*.18)});
        const double Gain=Level*Fade*Fade*(3.-2.*Fade);
        for (int Ch=0;Ch<2;++Ch)
        {
            const auto* V=Source.data()+Index+Ch;
            auto& To=Stereo[2*I+Ch];
            double Value=V[0]+U*(V[2]-V[0]);
            if (Rate<Hz && Index>=2 && Index+5<int(Source.size()))
                Value=.5*Value+.25*(V[-2]+V[2]+U*(V[0]-V[-2]+V[4]-V[2]));
            To=int16_t(std::clamp(int(To)+int(std::lround(Gain*Value)),-32768,32767));
        }
    }
}

void PosadkaSound::Master::FirstRow(int16_t* Stereo,int Frames,double At,double Delay,double Wait) const
{
    Play(Stereo,Frames,At,Intro,5.6+Delay,12.+Wait,.38);
}

void PosadkaSound::Master::Premiere(int16_t* Stereo,int Frames,int FirstFrame,bool Full) const
{
    // Возвращаем ту же запись. В публикации из чата нет второй реплики.
    Play(Stereo,Frames,FirstFrame/32000.,Bet,4.,Full ? 12.:8.,.28,32000,8*Hz);
}

void PosadkaSound::Master::OnTheBet(int16_t* Stereo,int Frames,double At) const
{
    Play(Stereo,Frames,At,Bet,0.,16.,.34);
}
