// №78. Один непрерывный фрагмент на реальных тактах сценария.
// Шумы из игрового микшера. Речевые слоты пусты до поставки записи.
#include "StarletCast.h"
#include "SpoolReview.h"
#include "PosadkaSpoolSound.h"
#include <bit>
#include <cstdio>

int main(int argc,char** argv)
{
    static_assert(std::endian::native==std::endian::little);
    using namespace PosadkaSpool;
    if (argc==2 && std::string_view(argv[1])=="--reply")
    {
        // №91. Действительные команды на 120 Гц. Два нажатия через 44 такта.
        PosadkaChapters::WallReply Reply;
        std::vector<int16_t> Stereo(240*800);
        int Events=0;
        for (int Tick=0;Tick<240;++Tick)
        {
            const int Cue=Reply.Step(1./120.,Tick==0 || Tick==120 || Tick==164);
            if (!Cue) continue;
            ++Events;
            assert(Cue==Events);
            const auto Clip=Foley::Knock(Cue);
            assert(800*Tick+Clip.size()<=Stereo.size());
            std::copy(Clip.begin(),Clip.end(),Stereo.begin()+800*Tick);
        }
        assert(Reply.Matched() && Events==3);
        return std::fwrite(Stereo.data(),sizeof(int16_t),Stereo.size(),stdout)==Stereo.size() ? 0:1;
    }
    const bool Short=argc==2 && std::string_view(argv[1])=="--sound";
    if (!Short && argc!=1) return 2;
    constexpr int Begin=1872,Join=2352,PerTick=48000/120;
    const int End=Short ? Join+144:Join+1008;
    std::vector<int16_t> Bed;
    auto N=SpoolReview::At(1,15.6);
    int Start=0,Frames=0;
    for (int Tick=Begin;Tick<End;++Tick)
    {
        const auto& V=N.Spool;
        if (Tick==Begin || Tick==Join)
        {
            assert(V.Pick==1 && V.Recorded && V.T==0.);
            assert((Tick==Begin && V.Now==Phase::Listen && !V.Caught) ||
                   (Tick==Join && V.Now==Phase::After && V.Caught));
            Start=Tick;Bed=Foley::Sound(V);
        }
        for (int I=0;I<PerTick;++I)
        {
            const int From=(Tick-Start)*PerTick+I;
            const int In=(Tick-Begin)*PerTick+I,Left=(End-Tick)*PerTick-I-1;
            const double Fade=std::min(1.,std::min(In,Left)/384.);
            const int16_t LR[]={int16_t(Bed.at(2*From)*Fade),int16_t(Bed.at(2*From+1)*Fade)};
            if (std::fwrite(LR,sizeof(LR),1,stdout)!=1) return 1;
            ++Frames;
        }
        SpoolReview::Next(N,1,Tick,120);
    }
    assert(Frames==(Short ? 249600:595200));
}
