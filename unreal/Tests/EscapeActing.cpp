// №58. Сравниваем фазы всех реплик на общей сетке времени.
// Водитель не должен артикулировать команды напарника и Ромы.
#include "../Source/Posadka35/PosadkaEscapeFace.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace PosadkaEscape;
    static_assert(DurationMs==2400);
    std::puts("event,driver,hz,frames,jaw_max,jaw_peak_s,gaze_max");
    for (int Id=1;Id<=int(Event::Arrive);++Id) for (bool Utug:{false,true})
    {
        const auto E=static_cast<Event>(Id);
        const bool Talking=Say(E).Role==(Utug ? Voice::Utug:Voice::Tsarev);
        std::array<PosadkaFace::Cue,72> Expected;
        for (int Hz:{30,60,120})
        {
            int Peak=0;
            float Jaw=0,Gaze=0;
            Run V;
            V.Live=V.Introduced=true;
            V.Speak(E);
            int Frames=0;
            while (V.Speaking())
            {
                assert(V.Playing==E && Frames<Hz*12/5);
                const auto F=Expression(V,Utug);
                assert(F==Expression(V,Utug));
                assert(F.Jaw>=0 && F.Jaw<=1 && std::abs(F.Round)<=1 &&
                       F.Lids(.5f)>=.5f && F.Lids(.5f)<=1.f && std::abs(F.Glance)<.3f);
                if (E!=Event::Clear && E!=Event::Arrive) assert(F.Smile==0);
                if (Frames==Hz/3)
                {
                    if (E==Event::Found) assert(F.Brow>.5f && F.Glance<-.18f);
                    if (E==Event::Seen) assert(F.Brow<-.55f && F.Glance==0.f);
                }
                if (Frames%(Hz/30)==0)
                {
                    const int J=Frames/(Hz/30);
                    if (Hz==30) Expected[J]=F;
                    else
                    {
                        const auto& A=Expected[J];
                        for (float D:{F.Jaw-A.Jaw,F.Round-A.Round,F.Brow-A.Brow,F.Smile-A.Smile,
                                     F.Squint-A.Squint,F.Tension-A.Tension,F.Glance-A.Glance})
                            assert(std::abs(D)<.0001f);
                    }
                }
                if (F.Jaw>Jaw) {Jaw=F.Jaw;Peak=Frames;}
                Gaze=std::max(Gaze,std::abs(F.Glance));
                V.Tick(1./Hz,{1,3,Utug},{});
                ++Frames;
            }
            assert(Frames==Hz*12/5 && Expression(V,Utug)==PosadkaFace::Cue{});
            assert(Talking ? Jaw>.3f:Jaw==0);
            std::printf("%s,%s,%d,%d,%.4f,%.4f,%.4f\n",Say(E).Key,Utug ? "utug":"tsarev",
                        Hz,Frames,Jaw,double(Peak)/Hz,Gaze);
        }
    }
}
