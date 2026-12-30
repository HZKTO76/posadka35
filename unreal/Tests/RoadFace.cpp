// One Torp, flat road. Integrate at 120 Hz, sample at three display rates.
#include "../Source/Posadka35/PosadkaRoadFace.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/Posadka35/PosadkaExpression.h"
#include "../Source/Posadka35/PosadkaPhoneTake.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iomanip>

using PosadkaFace::Cue;
using PosadkaFace::RoadFace;
enum class Trial { Coast, Tap, Brake, Turn, Spikes, Crash };
static constexpr const char* Names[]={"coast","tap","brake","turn","spikes","crash"};
using Frame=std::array<Cue,4>;
using Trace=std::array<Frame,91>;

static Trace Run(Trial Test,int Hz,bool Wet,std::ostream* Poses=nullptr)
{
    using namespace PosadkaDrive;
    constexpr int Id=PosadkaLineup::Torp;
    State D;
    D.Spec=PosadkaLineup::Cars[Id].Spec;
    D.HalfTrack=.01*PosadkaLineup::Hub(1,Id).Y;
    D.RearHalfTrack=.01*PosadkaLineup::Hub(3,Id).Y;
    D.Gear=4;
    D.Vx=22.;
    D.SetRoadWetness(Wet ? 1.:0.,true);
    Contact Corners[4];
    for (int K=0;K<4;++K)
    {
        const auto H=PosadkaLineup::Hub(K,Id);
        Corners[K]={.01*H.X,.01*H.Y,0,true};
    }
    double Z=0;
    RoadFace Response;
    Trace Shared{};
    Frame Peak{};
    PosadkaStory::Campaign Story;
    Story.Place=PosadkaStory::Stop::Station;
    Story.Mode=PosadkaStory::Phase::Travel;
    PosadkaStory::PhoneTake Take;
    int Draws=0,Extra=0;
    Cue Screen;
    int First[4]={-1,-1,-1,-1};
    for (int I=0;I<=360;++I)
    {
        if (I==60 && Test==Trial::Crash) D.Impact(-1,0,0,0);
        if (I==60 && Test==Trial::Tap) D.Impact(-1,0,0,0,D.Vx-.5);
        if (Test==Trial::Spikes && (I==60 || I==74)) D.Tyres.Pierce(I==60 ? 0:2);
        for (int K=0;K<4;++K) Corners[K].Height=-D.Tyres.Collapse(K)*D.Spec.WheelRadius;
        Road R(Corners,D.Pitch,D.Roll);
        D.Advance({Test==Trial::Brake && I>=60 && I<125 ? -1.:0.,
                   Test==Trial::Turn && I>=60 && I<100 ? 1.:0.},R,Z);
        Response.Step(D);
        if (Response.Reflex()) assert(Test>=Trial::Spikes && I>=60 && I<94);
        if (I%(120/Hz)) continue;
        Frame Faces{};
        for (int J=0;J<4;++J)
        {
            const bool Passenger=J>=2,Utug=(J%2)!=0;
            auto& Face=Faces[J];
            Response.Blend(Face,Passenger,Utug);
            const Cue Line={.5f,.07f,-.1f,.05f,.37f,-.5f,.2f,-.06f};
            Cue Talk=Line;
            Response.Blend(Talk,Passenger,Utug);
            assert(Talk.Jaw==Line.Jaw && Talk.Round==Line.Round && Talk.Glance==Line.Glance && Talk.Pitch==Line.Pitch);
            assert(Talk.Smile<=Line.Smile && Talk.Smile>=0 && Talk.Tension>=Line.Tension && Talk.Tension<=1);
            assert(Talk.Squint>=Line.Squint && Talk.Squint<=1 && std::abs(Talk.Brow)<=1);
            if (I<60 || Test<=Trial::Tap) assert(Face==Cue{} && Talk==Line);
            if (Face.Squint>0 && First[J]<0) First[J]=I-60;
            Peak[J].Squint=std::max(Peak[J].Squint,Face.Squint);
            Peak[J].Tension=std::max(Peak[J].Tension,Face.Tension);
            if (I==96 && Test==Trial::Crash)
                assert((Passenger ? Face.Brow>0:Face.Brow<0) && Talk.Smile<.001f);
        }
        if (Poses && (I==60 || I==70 || I==78 || I==96 || I==240))
        {
            for (int J:{0,3})
            {
                const auto& Face=Faces[J];
                *Poses<<(J ? "utug":"hero")<<','<<I-60<<','<<std::setprecision(9)
                      <<Face.Tension<<','<<Face.Brow<<','<<Face.Squint<<'\n';
            }
        }
        // Sample the actual idle timer. Only bypass it for the blink.
        const bool Regular=Take.Tick(Story,1.f/float(Hz),0,0);
        if (Regular || Response.Reflex())
        {
            Screen=Faces[3];
            ++Draws;
            if (!Regular) ++Extra;
        }
        // Utug in the passenger seat reaches full closure at 72+66 ms,
        // between steps 16 and 17. All three rates sample step 20.
        if (Test==Trial::Crash && I>=77 && I<=80) assert(Screen.Squint==1.f);
        if (Test==Trial::Crash && I==76) assert(Screen.Squint>.95f && Screen.Squint<1.f);
        if (I%4==0) Shared[I/4]=Faces;
    }
    assert(!Response.Active() && Shared.back()==Frame{} && Screen==Cue{});
    assert(Draws-Extra<=73 && Draws-Extra>=72);
    assert(Extra<=(Test>=Trial::Spikes ? (Hz*28+99)/100:0));
    if (Test>=Trial::Brake) assert(Peak[0].Tension>.01f && Peak[3].Tension>.01f);
    if (Test>=Trial::Spikes)
    {
        assert(First[0]>0 && First[0]<First[2] && First[1]<First[3]);
        if (Hz==120) assert(First[0]<First[1] && First[2]<First[3]);
        assert(Peak[0].Squint==(Test==Trial::Crash ? 1.f:.53f));
        if (Test==Trial::Spikes) assert(Shared[23][0].Squint<.2f); // no second blink
    }
    std::printf("%s,%d,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%d,%d\n",
        Names[int(Test)],int(Wet),Hz,First[0],First[1],First[2],First[3],
        Peak[0].Squint,Peak[0].Tension,Peak[3].Tension,D.Vx,Draws,Extra);
    return Shared;
}

int main(int argc,char** argv)
{
    if (argc==2)
    {
        std::ofstream Poses(argv[1]);
        Poses.exceptions(std::ios::failbit|std::ios::badbit);
        Poses<<"role,tick,tension,brow,squint\n";
        Run(Trial::Crash,120,false,&Poses);
        return 0;
    }
    if (argc!=1) return 2;
    std::puts("trial,wet,hz,driver_ts_tick,driver_ut_tick,partner_ts_tick,partner_ut_tick,driver_ts_blink,driver_ts_tension,partner_ut_tension,end_vx,partner_updates,extra_updates");
    for (bool Wet:{false,true})
    for (int I=0;I<=int(Trial::Crash);++I)
    {
        const Trace A=Run(Trial(I),30,Wet);
        for (int Hz:{60,120}) assert(A==Run(Trial(I),Hz,Wet));
    }
    PosadkaDrive::State D;
    D.Vx=20.;
    RoadFace R;
    R.Step(D);
    D.Tyres.Overturned=true;
    R.Step(D);
    assert(R.Active());
    D.Tyres.Pierce(0);
    R={};
    R.Step(D);
    assert(!R.Active());
}
