// Реальный вход в UPosadkaHero::Photograph после реплики по связи.
// Сравниваем две версии при одном угле телефона и одном времени речи.
#include "../StationExchange.h"

void SeatExchange(const TSharedPtr<FHeroData>& Data,bool Utug)
{
    using namespace DriverReview;
    using namespace PosadkaRig;
    UPosadkaHero Actor;
    Actor.Pose=MakeShared<FPosadkaHeroPose>();
    Actor.bPassenger=true;
    auto& S=*Actor.Pose;
    S.Data=Data;
    S.bSeated=true;
    S.Grip=PosadkaPassenger::At(Utug,0,0,0,0);
    S.LastSteer=0;
    assert(Actor.RebuildAvatar(Utug));
    const auto& Rig=*Data->Actors[Utug];
    int Count=0,Turns=0;
    float MaxAngle=0,MinYaw=0;
    for (int Hz:{30,60,120}) for (auto Way:{Route::Caught,Route::Miss})
    {
        PassengerRun R(Utug,Way,Hz);
        for (int I=0;I<=7*Hz;++I)
        {
            if (I) R.Next();
            auto G=PosadkaDuoPose::State{}.Frame(R.Phone.Seconds,Utug,true);
            PosadkaPassenger::Focus(R.Pose,G);
            PosadkaFace::SeatEyes(G,R.LineNow,Utug,R.Phone.Seconds);
            PosadkaFace::PassengerEyes(G,R.Pose);
            float Bones[324]{};
            Data->Clips.Sample(R.Phone.Seconds,0,0,0,0,0,0,Bones);
            PosadkaPassenger::Pose(R.Pose,Bones);
            float Base[324]{};
            Data->Clips.Sample(R.Phone.Seconds,0,0,0,0,0,0,Base);
            PosadkaPassenger::Pose(R.Base,Base);
            for (int J=5;J<25;++J) assert(!std::memcmp(Base+J*12,Bones+J*12,12*sizeof(float)));
            const auto Head=PosadkaPassenger::Get(Bones,4);
            // Проверяем полный взгляд при разных фазах фоновых движений глаз.
            for (float Offset:{0.f,1.5f,5.f,9.2f,13.4f})
            {
                auto L=G;
                L.Clock+=Offset;
                L.Gaze(Rig,Bones,0);
                for (int Eye:{0,1})
                {
                    const auto Look=PosadkaPassenger::Get(Bones,25+Eye);
                    const auto Centre=Rig.Centers[Eye];
                    assert((Look.Point(Centre)+Centre*(-1)).Size2()<1.e-10f);
                    const auto V=Look.Rotate({0,0,1});
                    MaxAngle=std::max(MaxAngle,std::acos(std::clamp(V.Z,-1.f,1.f)));
                    const auto Direction=Head.Rotate(V).UE();
                    MinYaw=std::min(MinYaw,std::atan2(Direction.Y,Direction.X)/PosadkaPassenger::Rad);
                    if (I==4*Hz) assert(Direction.Y<-.52f);
                }
            }
            if (I%(Hz/10)) continue;
            const float T=R.Phone.Seconds;
            assert(Actor.Photograph(Utug,R.Pose,T,&R.LineNow));
            assert(S.Previous==R.LineNow && S.PreviousGrip==R.Pose);
            const auto F=Actor.Top.Forward;
            const auto Expected=Head.Rotate({0,0,1}).UE();
            assert(std::abs(F.X-Expected.X)+std::abs(F.Y-Expected.Y)+std::abs(F.Z-Expected.Z)<1.e-5);
            if (F.Y<-.38) ++Turns;
            if (I==7*Hz) assert(R.Pose==R.Base && !S.Previous.Jaw);
            ++Count;
        }
    }
    assert(Turns>0 && MaxAngle<.36f);
    std::fprintf(stderr,"seat_reply utug=%d samples=%d turned=%d eye_deg=%.3f world_yaw_deg=%.3f\n",
                 Utug,Count,Turns,MaxAngle/PosadkaPassenger::Rad,MinYaw);
}
