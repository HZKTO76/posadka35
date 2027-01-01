// Проверка поворота головы от посадки за рулём до полного возврата.
// Для каждого угла руля сравниваем с той же позой прямо до добавки.
#include "../StationDriver.h"

void AtWheel(const TSharedPtr<FHeroData>& Data,bool Utug)
{
    using namespace DriverReview;
    using PosadkaPassenger::Get;
    UPosadkaHero Pilot;
    Pilot.Pose=MakeShared<FPosadkaHeroPose>();
    auto& State=*Pilot.Pose;
    State.Data=Data;
    State.bSeated=true;
    assert(Pilot.RebuildAvatar(Utug));
    float Peak=0,PeakRate=0,Drift=0;
    int Samples=0;
    for (float Steer:{-1.f,0.f,1.f})
    {
        float Rest[324]{};
        Data->Clips.Sample(0,0,0,0,0,0,Steer,Rest);
        for (int Hz:{30,60,120}) for (auto Way:{Route::Caught,Route::Miss})
        {
            DriverRun R(Utug,Way,Hz);
            const PosadkaRig::Vec Tip{0.f,1.644f,.149f};
            auto Prev=Get(Rest,4).Point(Tip);
            const auto Start=Prev;
            float Excursion=0;
            const int End=Hz*6/5; // Промах Утюга заканчивается через 1,088 с.
            for (int Tick=0;Tick<=End;++Tick)
            {
                if (Tick) R.Step();
                auto Cue=R.Reaction.Apply(R.C,R.Line());
                float M[324];
                std::memcpy(M,Rest,sizeof(M));
                PosadkaFace::DriverLook(Cue,M);
                for (int I=0;I<27;++I) if (I!=3 && I!=4)
                    assert(!std::memcmp(M+I*12,Rest+I*12,12*sizeof(float)));
                const auto P=Get(M,4).Point(Tip);
                const float Rate=Hz*100.f*std::sqrt((P+Prev*(-1.f)).Size2());
                PeakRate=std::max(Rate,PeakRate);
                Excursion=std::max(Excursion,100.f*std::sqrt((P+Start*(-1.f)).Size2()));
                Prev=P;
                if (Tick==0 || Tick==End) assert(!std::memcmp(M,Rest,sizeof(M)));
                ++Samples;
                if (Steer!=0.f || Tick%(Hz/30)) continue;
                // Сам компонент, включая кэш предыдущего поворота и родителя глаз.
                Pilot.Drive(Tick ? 1.f/30.f:0.f,Steer,&Cue);
                const auto F=Pilot.Top.Forward;
                const auto Expected=Get(M,4).Rotate({0,0,1}).UE();
                const float Error=float(std::abs(F.X-Expected.X)+std::abs(F.Y-Expected.Y)+std::abs(F.Z-Expected.Z));
                Drift=std::max(Drift,Error);
                assert(Error<1.e-5f && State.Previous==Cue);
            }
            Peak=std::max(Peak,Excursion);
            assert(Excursion>.5f && Excursion<4.5f);
        }
    }
    std::fprintf(stderr,"station_driver utug=%d samples=%d nose_cm=%.4f peak_cm_s=%.4f error=%.8f\n",
        Utug,Samples,Peak,PeakRate,Drift);
    assert(PeakRate<32.f);
}
