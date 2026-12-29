// KasperFocus runtime/kasper.rig samples.bin [neutral.bin]
// Compare focused eye motion with the native gaze. File formats match
// KasperGaze.cpp (35 frames) and Kasper.cpp (optional WALK at t=0).
#include "../Source/Posadka35/PosadkaKasperBlink.h"
#include "../Source/Posadka35/PosadkaKasperFocus.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <numbers>
#include <stdexcept>

using namespace PosadkaRig;
using Pose=std::array<float,27*12>;
constexpr Vec Camera{105.f,4.02f,170.8f}; // Reference 4, local UE centimetres

static void Check(bool Good,const char* Message)
{
    if(!Good) throw std::runtime_error(Message);
}

static float Degrees(Vec A,Vec B)
{
    // acos(dot) loses precision close to the 0.01 degree threshold.
    const Vec Chord=A.Unit()+B.Unit()*(-1);
    return 360.f/std::numbers::pi_v<float>*std::asin(.5f*std::sqrt(Chord.Size2()));
}

static void Rejections(const Model& Rig,Pose Bones)
{
    // Include a pose where only the second eye exceeds the angle limit.
    Rig.Gaze(Bones.data(),1.5f,2,true);
    const Pose Saved=Bones;
    const float Inf=std::numeric_limits<float>::infinity();
    const float Nan=std::numeric_limits<float>::quiet_NaN();
    for(const Vec Bad : {Vec{Nan,4,170},Vec{105,Inf,170},Vec{105,4,-Inf},
                         Vec{std::numeric_limits<float>::max(),0,160},Vec{-90,0,170},
                         Vec{105,-6,170.8f},Vec{40,0,164},
                         Rig.Centers[0].UE(100),Rig.Centers[1].UE(100)})
    {
        Check(!PosadkaKasper::Focus(Rig,Bones.data(),Bad),"accepted invalid target");
        Check(!std::memcmp(Bones.data(),Saved.data(),sizeof(Bones)),"partial focus on rejection");
    }
    Check(!PosadkaKasper::Focus(Rig,nullptr,Camera),"accepted null pose");
    Check(!PosadkaKasper::Focus(Model{},Bones.data(),Camera),"accepted empty rig");
    Check(!std::memcmp(Bones.data(),Saved.data(),sizeof(Bones)),"changed pose on empty rig");
}

int main(int Argc,char** Argv)
{
    if(Argc!=3 && Argc!=4) return 2;
    std::ifstream File(Argv[1],std::ios::binary);
    std::vector<uint8_t> Data{std::istreambuf_iterator<char>(File),{}};
    Model Rig;
    Check(Rig.Load(Data.data(),Data.size()),"invalid rig");
    Pose Bones;
    Bones.fill(.42f); // A zeroed non-eye block would hide accidental clears.
    Rejections(Rig,Bones);

    std::vector<float> Times{0.f,1.15f,1.5f,1.95f,5.1f,5.8f,6.9f,9.3f,13.14f,13.8f,15.69f};
    for(const float Start : {2.82f,7.16f,7.53f,11.84f})
        for(const float Dt : {0.f,.032f,.066f,.075f,.131f,.184f})
            Times.push_back(Start+Dt);
    std::sort(Times.begin(),Times.end());
    std::ofstream Samples(Argv[2],std::ios::binary);
    std::ofstream Walk;
    Transform Neutral[2]{};
    int ClosedCount=0;
    float MaxMotion=0,MaxCenter=0,MaxRadius=0,Peak=0;
    const auto& Surface=Rig.Parts[Eyes].Rest;
    for(const float Time : Times)
    {
        Rig.Gaze(Bones.data(),Time,2,true);
        const Pose Native=Bones;
        Check(PosadkaKasper::Focus(Rig,Bones.data(),Camera),"camera focus rejected");
        Check(!std::memcmp(Bones.data(),Native.data(),25*12*sizeof(float)),"non-eye bones changed");
        for(int I=0;I<2;++I)
        {
            const Vec C=Rig.Centers[I];
            const Vertex& Pole=Surface[I*Surface.size()/2];
            Check(Pole.Joint[0]==25+I && Pole.Weight[0]==255,"unexpected cornea pole");
            const Transform Eye=Bone(Bones.data(),Pole),Raw=Bone(Native.data(),Pole);
            const Vec Axis=Pole.P+C*(-1);
            const Vec Ray=Eye.Rotate(Axis).UE();
            const float Drift=std::sqrt((Eye.Point(C)+C*(-1)).Size2())*1000;
            Check(Drift<.001f,"globe pivot moved");
            MaxCenter=std::max(MaxCenter,Drift);
            if(Time==0)
            {
                Neutral[I]=Eye;
                const Vec Goal=Camera+C.UE(-100);
                const float Error=Degrees(Ray,Goal);
                Check(Error<.01f,"neutral gaze misses camera");
                std::cout<<"eye "<<I<<" distance cm "<<std::sqrt(Goal.Size2())
                         <<" original deg "<<Degrees(Axis.UE(),Goal)<<" focused deg "<<Error<<'\n';
            }
            // Check signed motion on the whole basis, including eye roll.
            for(const Vec V : {Vec{1,0,0},Vec{0,1,0},Vec{0,0,1}})
            {
                const float Error=Degrees(Eye.Rotate(V),Neutral[I].Rotate(Raw.Rotate(V)));
                Check(Error<.01f,"relative gaze rotation changed");
                MaxMotion=std::max(MaxMotion,Error);
            }
            Peak=std::max(Peak,Degrees(Ray,Neutral[I].Rotate(Axis).UE()));
        }

        const float Closed=PosadkaKasper::Blink(Time);
        if(Closed==1.f) ++ClosedCount;
        const float State[]{Time,Closed};
        Samples.write(reinterpret_cast<const char*>(State),sizeof(State));
        const bool Capture=Argc==4 && Time==0;
        if(Capture)
        {
            Walk.open(Argv[3],std::ios::binary);
            Walk.write("WALK",4);
        }
        for(int L=0;L<LayerCount;++L)
        {
            const bool Sample=L==Face || L==Lashes || L==Eyes;
            if(!Sample && !Capture) continue;
            Skin(Rig.Parts[L],L==Eyes ? Bones.data() : nullptr,Closed,[&](size_t Id,Vec P,Vec N,Vec T)
            {
                Check(P.Valid(250) && std::abs(N.Size2()-1)<.0001f &&
                      std::abs(T.Size2()-1)<.0001f && std::abs(T.Dot(N))<.001f,"invalid skinned basis");
                if(L==Eyes)
                {
                    const Vertex& V=Surface[Id];
                    Check(V.Joint[0]>=25 && V.Weight[0]==255,"mixed globe weights");
                    const Vec C=Rig.Centers[V.Joint[0]-25];
                    const float Radius=std::sqrt((V.P+C*(-1)).Size2())*1000;
                    const float NewRadius=std::sqrt((P+C.UE(-100)).Size2())*10;
                    const float Error=std::abs(Radius-NewRadius);
                    Check(Error<.001f,"globe radius changed");
                    MaxRadius=std::max(MaxRadius,Error);
                }
                if(Sample) Samples.write(reinterpret_cast<const char*>(&P),sizeof(P));
                if(Capture)
                {
                    Walk.write(reinterpret_cast<const char*>(&P),sizeof(P));
                    Walk.write(reinterpret_cast<const char*>(&N),sizeof(N));
                }
            });
        }
        if(Capture)
        {
            Walk.close();
            Check(Walk.good(),"WALK write failed");
        }
    }
    Samples.close();
    Check(Samples.good() && Times.size()==35 && ClosedCount==8 && Peak>5.f,"incomplete gaze series");
    std::cout<<Times.size()<<" samples, "<<ClosedCount<<" closed, peak deg "<<Peak
             <<", relative error deg "<<MaxMotion<<", centre drift mm "<<MaxCenter
             <<", radius drift mm "<<MaxRadius<<'\n';
}
