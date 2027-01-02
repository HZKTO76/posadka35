// №34, 36–45. Из unreal/: ShotEyes Content/PosadkaData путь_к_данным_Утюга
// Измеряем оси обеих глазных костей P35H после игровой позы, включая саккады.
#include "StarletCast.h"
#include "SpotReview.h"
#include "WarmReview.h"
#include "MarketReview.h"
#include "AppraisalReview.h"
#include "DuetReview.h"
#include "WallReview.h"
#include "LatchReview.h"
#include "SpareReview.h"

namespace
{
using StarletReview::Bones;
using StarletReview::Cast;
using PosadkaReunion::Gesture::Get;

struct Sweep
{
    int Frames=0;
    float Horizontal=0,Vertical=0;

    void Check(const Cast& Actors,const PosadkaStarlet::Night& N,bool Friend)
    {
        const auto& Rig=Friend ? Actors.Pilot:Actors.Writer;
        Bones Pose{},Idle{};
        PosadkaStarlet::Pose(N,Friend,Actors.Gait,Rig,Pose.data());
        const auto Cue=PosadkaStarlet::Face(N,Friend);
        const float Clock=float(std::fmod(N.Clock,1100.));
        const auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
        Rig.Gaze(Idle.data(),Layer.Clock,2.f,true);
        for (int I=0;I<2;++I)
        {
            const auto Eye=Get(Pose.data(),25+I),Base=Get(Idle.data(),25+I);
            const auto C=Rig.Centers[I];
            assert((Eye.Point(C)+C*(-1.f)).Size2()<1.e-12f);
            const auto Axis=Eye.Rotate({0,0,1});
            assert(std::abs(Axis.Size2()-1.f)<1.e-5f);
            Horizontal=std::max(Horizontal,std::abs(std::atan2(-Axis.X,Axis.Z)));
            Vertical=std::max(Vertical,std::abs(std::asin(Axis.Y)));

            // Убираем индивидуальную саккаду справа (Eye * Base^T * Z).
            // Проверяем знак и амплитуду подсказки отдельно от итогового угла.
            const auto Signal=Eye.Rotate({Base.M[8],Base.M[9],Base.M[10]});
            const float Yaw=std::atan2(-Signal.X,Signal.Z),Pitch=std::asin(Signal.Y);
            assert(std::abs(Yaw-std::clamp(.45f*Cue.Glance,-.245f,.245f))<1.e-5f);
            assert(std::abs(Pitch-std::clamp(.36f*Cue.Pitch,-.20f,.12f))<1.e-5f);
        }
        ++Frames;
    }
};

template<class StartFn,class NextFn>
void Scene(const Cast& Actors,int Plans,int Seconds,StartFn Start,NextFn Next,int Driver=-1)
{
    for (int Hz:{30,60,120})
    {
        Sweep Both[2];
        for (int Plan=1;Plan<=Plans;++Plan)
        {
            auto N=Start(Plan);
            for (int I=0;I<Seconds*Hz;++I)
            {
                for (bool Friend:{false,true}) Both[Friend].Check(Actors,N,Friend);
                Next(N,Plan,I*(120/Hz),Hz);
            }
        }
        for (bool Friend:{false,true})
        {
            const auto& M=Both[Friend];
            std::printf("%d,%d,%d,%s,%d,%.6f,%.6f\n",Start(1).Number,Driver,Hz,Friend ? "Utug":"Tsarev",M.Frames,M.Horizontal,M.Vertical);
            assert(M.Horizontal>.01f && M.Horizontal<.36f && M.Vertical>.01f && M.Vertical<.26f);
        }
        std::fflush(stdout);
    }
}
}

int main(int Argc,char** Argv)
{
    assert(Argc==3);
    const Cast Actors(Argv[1],Argv[2]);
    std::puts("mission,driver,hz,actor,frames,max_abs_yaw_rad,max_abs_pitch_rad");
    Scene(Actors,3,22,[](int){return HomeReview::Start();},HomeReview::Next);
    Scene(Actors,3,23,SpotReview::Start,SpotReview::Next);
    Scene(Actors,3,24,WarmReview::Start,WarmReview::Next);
    for (bool Partner:{false,true})
        Scene(Actors,3,32,[Partner](int P){return MarketReview::Start(P,Partner);},MarketReview::Next,Partner);
    Scene(Actors,3,28,AppraisalReview::Start,AppraisalReview::Next);
    Scene(Actors,4,32,ProofReview::Start,ProofReview::Next);
    for (bool Partner:{false,true})
        Scene(Actors,6,28,[Partner](int P){return DuetReview::Start(P,Partner);},DuetReview::Next,Partner);
    Scene(Actors,4,34,LetterReview::Start,LetterReview::Next);
    Scene(Actors,2,40,WallReview::Start,WallReview::Next);
    Scene(Actors,4,28,LatchReview::Start,LatchReview::Next);
    Scene(Actors,4,38,SpareReview::Start,SpareReview::Next);
}
