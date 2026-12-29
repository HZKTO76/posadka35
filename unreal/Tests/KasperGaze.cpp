// Export actual UE-space eye, lash and face positions at the four blinks
// and the gaze holds of APosadkaKasper. See Tests/KasperExpressionRun.sh.
#include "../Source/Posadka35/PosadkaKasperBlink.h"
#include <fstream>
#include <iterator>
#include <iostream>
#include <stdexcept>

using namespace PosadkaRig;
static void Check(bool Good)
{
    if(!Good) throw std::runtime_error("Kasper gaze sample");
}

// Reproduce the local eye updates of PosadkaKasper::Tick. Count work,
// not elapsed GPU time. Compare accumulated float time to exact ticks.
static void Cadence(const Model& Rig,int Rate,bool Fitted)
{
    const auto Sample=Fitted ? PosadkaKasper::Blink : PosadkaRig::Blink;
    float Bones[27*12]{},Ideal[27*12]{};
    Rig.Gaze(Bones,0,2,true);
    float Time=0,Previous=0,MaxError=0,MinPeak=1,Peak=0,MaxShift=0;
    int Cycles=0,Full=0,EyeUpdates=0,LidUpdates=0;
    const int Frames=157*Rate/10;
    for(int Frame=1;Frame<=Frames;++Frame)
    {
        const float Exact=float(Frame)/Rate;
        Time+=1.f/Rate;
        float Old[24];
        std::memcpy(Old,Bones+25*12,sizeof(Old));
        Rig.Gaze(Bones,Time,2,true);
        Rig.Gaze(Ideal,Exact,2,true);
        const float Closed=Sample(Time);
        Check(Closed>=0 && Closed<=1);
        MaxError=std::max(MaxError,std::abs(Closed-Sample(Exact)));
        Peak=std::max(Peak,Closed);
        if(Previous>0 && Closed==0)
        {
            ++Cycles;
            if(Peak==1) ++Full;
            MinPeak=std::min(MinPeak,Peak);
            Peak=0;
        }
        if(std::memcmp(Old,Bones+25*12,sizeof(Old)))
        {
            ++EyeUpdates;
            const auto& S=Rig.Parts[Eyes];
            Skin(S,Bones,0,[&](size_t Id,Vec P,Vec,Vec)
            {
                const auto& V=S.Rest[Id];
                const Vec Ref=Bone(Ideal,V).Point(V.P).UE(100.f);
                Check(P.Valid(250));
                MaxShift=std::max(MaxShift,(Ref+P*(-1.f)).Size2());
            });
        }
        if(Previous!=Closed)
        {
            ++LidUpdates;
            for(const auto L : {Face,Lashes})
                Skin(Rig.Parts[L],nullptr,Closed,[](size_t,Vec P,Vec N,Vec T)
                {
                    Check(P.Valid(250) && N.Valid(1.001f) && T.Valid(1.001f));
                });
        }
        Previous=Closed;
    }
    std::cout<<(Fitted?"fitted":"original")<<" cadence "<<Rate<<" fps, ticks "<<Frames<<", blinks "<<Cycles
             <<", complete "<<Full<<", lowest peak "<<MinPeak<<", blink error "<<MaxError
             <<", eye updates "<<EyeUpdates<<", lid updates "<<LidUpdates
             <<", updated eye drift mm "<<10.f*std::sqrt(MaxShift)<<std::endl;
    Check(Cycles==4 && MinPeak>.90f && MaxError<.01f && MaxShift<.0001f);
    Check(EyeUpdates>0 && LidUpdates>0 && (!Fitted || Full==4));

    // The camera can start at any point within a frame. Check that the
    // four holds are not just a lucky alignment of time zero and dt.
    int Total=0;
    constexpr int Offsets=128;
    for(int Phase=0; Phase<Offsets; ++Phase)
    {
        float Now=float(Phase)/(Offsets*Rate);
        float Last=0;
        int Hits=0;
        for(int Frame=0; Frame<Frames; ++Frame)
        {
            const float W=Sample(Now);
            Check(W>=0 && W<=1);
            if(W==1 && Last!=1) ++Hits;
            Last=W;
            Now+=1.f/Rate;
        }
        Check(Hits<=4 && (!Fitted || Hits==4));
        Total+=Hits;
    }
    std::cout<<"  captured seals "<<Total<<"/"<<4*Offsets<<std::endl;
}

int main(int Argc,char** Argv)
{
    if(Argc!=3) return 2;
    std::ifstream File(Argv[1],std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(File),{}};
    Model Rig;
    Check(Rig.Load(Data.data(),Data.size()));
    for(const int Rate : {30,60,120})
        for(bool Fitted : {false,true}) Cadence(Rig,Rate,Fitted);
    std::ofstream Samples(Argv[2],std::ios::binary);
    std::vector<float> Moments{0.f,1.15f,1.5f,1.95f,5.1f,5.8f,6.9f,9.3f,13.14f,13.8f,15.69f};
    for(const float Start : {2.82f,7.16f,7.53f,11.84f})
        for(const float Dt : {0.f,.032f,.066f,.075f,.131f,.184f})
            Moments.push_back(Start+Dt);
    std::sort(Moments.begin(),Moments.end());
    float Bones[27*12]{};
    int ClosedCount=0;
    for(const float Time : Moments)
    {
        Rig.Gaze(Bones,Time,2,true);
        const float Closed=PosadkaKasper::Blink(Time);
        if(Closed==1.f) ++ClosedCount;
        const float State[2]{Time,Closed};
        Samples.write(reinterpret_cast<const char*>(State),sizeof(State));
        for(const auto L : {Face,Lashes,Eyes})
            Skin(Rig.Parts[L],L==Eyes ? Bones : nullptr,Closed,[&](size_t,Vec P,Vec N,Vec T)
            {
                Check(P.Valid(250) && N.Valid(1.001f) && T.Valid(1.001f));
                Samples.write(reinterpret_cast<const char*>(&P),sizeof(P));
            });
    }
    Samples.close();
    Check(Samples.good() && ClosedCount==8);
    std::cout<<Moments.size()<<" gaze and blink frames, "<<ClosedCount<<" closed\n";
}
