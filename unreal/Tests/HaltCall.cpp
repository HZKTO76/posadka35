// Из unreal/. HaltCall <PosadkaData> <UtugBake>. Проверяем дорожную
// реакцию на обоих сидящих героях без изменения рук и угла руля.
#include "PosadkaHaltCall.h"
#include "PosadkaDelivery.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <string_view>

namespace
{
using Call=PosadkaHalt::SpeakerCall;
using Cue=PosadkaFace::Cue;
namespace fs=std::filesystem;
template<class T> void Load(T& Model,const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && Model.Load(Data.data(),Data.size()));
}

void Audio()
{
    const auto Wave=Call::Signal();
    assert(Wave.size()==96*Call::EndMs && Wave==Call::Signal());
    const auto Peak=[&](int A,int B)
    {
        int Top=0;
        for (int I=96*A;I<96*B;++I) Top=std::max(Top,std::abs(int(Wave[I])));
        return Top;
    };
    const int At=Call::AnswerMs;
    assert(!Peak(0,Call::RingMs) && Peak(Call::RingMs,At)>1900);
    assert(!Wave[96*At] && Peak(At,At+40)>1000 && Peak(At+200,At+420)<250);
    assert(!Wave.back() && Peak(0,Call::EndMs)<5200);
}

void Drive(const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,bool Partner,int Hz)
{
    Call V;
    V.Start(Partner);
    for (double Dt:{0.,-1.,std::numeric_limits<double>::quiet_NaN()}) V.Step(Dt,false);
    assert(V.Age==0. && V.Departure<0.);
    float Yaw=0.f,Jaw=0.f,Brow=0.f,Wait=0.f,Eye=0.f,Step=0.f;
    Cue Prior;
    int Count=0,Answer=-1;
    const double Dt=1.f/Hz;
    while (V.Active())
    {
        Cue F;
        V.React(F);
        assert(F.DriverBrake==0.f && F.DriverLift==0.f && F.Round==0.f && F.Smile==0.f);
        assert(F.Downturn>=0.f && F.Downturn<=.93f && std::abs(F.Downturn-Prior.Downturn)*Hz<3.4f);
        if (!Partner) assert(F.Downturn==0.f);
        if (Partner && V.Age>=.48 && V.Age<1.57) assert(F.Downturn>.91f);
        if (V.Answered() && Answer<0) Answer=Count;
        if (!V.Answered()) assert(!F.Jaw && F.Brow<=0.f);
        const float T=float(V.Age),Steer=.67f*std::sin(T*4.f);
        auto Layer=PosadkaDuoPose::State{}.Frame(T,Partner,true);
        const float BaseYaw=Layer.EyeYaw,BasePitch=Layer.EyePitch;
        PosadkaFace::SeatEyes(Layer,F,Partner,T);
        assert(std::abs(Layer.EyeYaw-BaseYaw-F.Glance)<1.e-6f);
        assert(std::abs(Layer.EyePitch-BasePitch-F.Pitch)<1.e-6f);
        Cue Speaking;
        Speaking.Jaw=.4f;Speaking.Round=.11f;
        V.React(Speaking);
        assert(Speaking.Jaw==.4f && Speaking.Round==.11f);
        float Bones[27*12]{};
        Layer.Gaze(Rig,Bones,Steer);
        Gait.Sample(T,0,0,0,0,0,Steer,Bones,&Layer.Posture);
        float Before[27*12];
        std::copy_n(Bones,27*12,Before);
        PosadkaFace::DriverLook(F,Bones);
        for (int I=0;I<27*12;++I)
        {
            assert(std::isfinite(Bones[I]));
            if (I/12!=3 && I/12!=4) assert(Bones[I]==Before[I]);
        }
        if (F.DriverYaw>3.f) assert(!std::equal(Bones+48,Bones+60,Before+48));
        Yaw=std::max(Yaw,F.DriverYaw);Jaw=std::max(Jaw,F.Jaw);
        Eye=std::max(Eye,F.Glance);Brow=std::max(Brow,F.Brow);Wait=std::min(Wait,F.Brow);
        Step=std::max(Step,std::abs(Prior.DriverYaw-F.DriverYaw));
        Prior=F;
        V.Step(Dt,true);
        ++Count;assert(Count<3*Hz);
    }
    assert(Count==(Hz*Call::EndMs+999)/1000 && Answer==(Hz*Call::AnswerMs+999)/1000);
    assert(Yaw>6.f && Eye>.23f && Brow>.30f && Wait<-.30f && Jaw>.06f);
    assert(Step*Hz<52.f && Prior==Cue{});
    std::printf("%d,%d,%d,%d,%.3f,%.4f,%.4f\n",Hz,int(Partner),Count,Answer,Yaw,Jaw,Step);
    // При разгоне 150 мс на возврат головы. Повторная остановка до
    // ответа не возобновляет взгляд вниз.
    V.Start(Partner);
    V.Step(.43,true);
    for (int I=0;I<Hz;++I)
    {
        V.Step(Dt,I!=0);
        Cue F;
        V.React(F);
        if ((I+1)*Dt>=.15) assert(F==Cue{});
    }
    assert(V.Answered());
    V.Step(3.,true);assert(!V.Active());
}
}
int main(int argc,char** argv)
{
    Audio();
    if (argc==2 && std::string_view(argv[1])=="--signal")
    {
        const auto Signal=Call::Signal();
        return std::fwrite(Signal.data(),sizeof(int16_t),Signal.size(),stdout)==Signal.size() ? 0:1;
    }
    if (argc!=3) return 2;
    PosadkaGait::Library Gait;
    Load(Gait,fs::path(argv[1])/"runtime/hero.gait");
    std::puts("hz,utug,frames,answer_frame,max_yaw_deg,max_jaw,max_yaw_step_deg");
    for (bool Utug:{false,true})
    {
        PosadkaRig::Model Rig;
        Load(Rig,fs::path(argv[Utug ? 2:1])/(Utug ? "runtime/utug.rig":"runtime/hero.rig"));
        for (int Hz:{30,60,120}) Drive(Gait,Rig,Utug,Hz);
    }
}
