// From unreal/: c++ -std=c++20 -O2 Tests/ReunionLook.cpp -o Saved/ReunionLook
// Saved/ReunionLook Content/PosadkaData [UtugData] > Saved/look.csv
#include "../Source/Posadka35/PosadkaReunionLook.h"
#include "../Source/Posadka35/PosadkaWaitingPose.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaReunion;
using namespace PosadkaRig;
using Layer=PosadkaDuoPose::Layer;
using Bones=std::array<float,27*12>;

void check(bool ok,const char* message)
{
    if (!ok) throw std::runtime_error(message);
}

template<class T> void load(T& item,const fs::path& path)
{
    std::ifstream in(path,std::ios::binary);
    const std::vector<uint8_t> data{std::istreambuf_iterator<char>(in),{}};
    if (!item.Load(data.data(),data.size())) throw std::runtime_error(path.string());
}

// P35G +X points left. UE yaw is positive to the right. The actor's eye
// component inherits joint 4, so local pupil rotation alone is insufficient.
float yaw(Vec v) {return std::atan2(-v.X,v.Z);}
float pitch(Vec v) {return std::atan2(v.Y,std::hypot(v.X,v.Z));}
float angle(Vec a,Vec b) {return std::atan2(std::sqrt(Gesture::Cross(a,b).Size2()),a.Dot(b));}

struct Frame
{
    Bones B{};
    Vec Head,Eye;
};

struct Take
{
    int Beat;
    bool First,Utug;
    float Entry;
    const PosadkaGait::Library& Gait;
    const Model& Rig;

    Frame pose(float t,Layer layer) const
    {
        Frame f;
        auto* b=f.B.data();
        layer.Gaze(Rig,b,2.f);
        Gait.Sample(1.2f+t,0,0,0,0,0,2.f,b,&layer.Posture);
        if (Beat>=4) PosadkaWaiting::Hands(Beat,First,Utug,t+Entry,1,b);
        else Hands(Beat,First,Utug,t+Entry,1,b);
        for (float x:f.B) check(std::isfinite(x),"non-finite pose");
        const auto head=Gesture::Get(b,4);
        f.Head=head.Rotate({0,0,1});
        for (int i:{0,1})
        {
            const auto eye=Gesture::Get(b,25+i);
            const auto c=Rig.Centers[i];
            check((eye.Point(c)+c*(-1)).Size2()<1.e-12f,"eye moved out of socket");
            const auto ray=head.Rotate(eye.Rotate({0,0,1}));
            if (!i) f.Eye=ray;
            else check(angle(f.Eye,ray)<.00001f,"crossed gaze");
        }
        return f;
    }

    void audit(int side,int hz,std::array<Bones,361>& reference) const
    {
        const float target=.65f*side,up=.14f*side;
        float oldYaw=0,headYaw=0,eyeYaw=0,eyePitch=0,peakHead=0,peakEye=0;
        float eyeStarts=6,headStarts=6;
        Frame prev{};
        for (int frame=0;frame<=6*hz;++frame)
        {
            const float t=float(frame)/hz;
            auto base=PosadkaDuoPose::State().Frame(1.2f+t,Utug,false);
            if (Beat>=4) PosadkaWaiting::Perform(Beat,First,Utug,t+Entry,1,base);
            else Perform(Beat,First,Utug,t+Entry,1,base);
            const auto sample=[&](float x,float y,float blend)
            {
                auto l=base;
                Look(First,Utug,t,x,y,blend,l,Beat,t+Entry);
                const auto& p=l.Posture;
                const auto& q=base.Posture;
                check(l.Clock==base.Clock && l.Closed==base.Closed && p.IdleTime==q.IdleTime &&
                      p.Shoulders==q.Shoulders && p.Lean==q.Lean && p.ArmSwing==q.ArmSwing,"changed gesture or blink");
                check(p.Focus>=-.0001f && p.Focus<=1.0001f && std::abs(p.Turn)<1.1f &&
                      std::abs(p.Pitch)<.55f && std::abs(l.EyeYaw)<.35f && std::abs(l.EyePitch)<.23f,
                      "head or eyes out of range");
                return pose(t,l);
            };
            const auto old=pose(t,base),now=sample(target,up,1);
            check(old.B==sample(target,up,0).B,"cancelled look");
            if (!frame || frame==6*hz) check(old.B==now.B,"pose at scene boundary");
            if (First && Beat>=4 && t+Entry<=(Beat==4 ? 2.90f:2.94f))
                check(old.B==now.B,"turn before completion of hand gesture");
            for (int i=0;i<25;++i)
                if (i!=3 && i!=4)
                    check(std::equal(old.B.begin()+12*i,old.B.begin()+12*i+12,now.B.begin()+12*i),
                          "look changed torso, arms or gait");
            if ((frame*60)%hz==0)
            {
                auto& shared=reference[frame*60/hz];
                if (hz==30 || (hz==60 && (frame%2))) shared=now.B;
                else check(shared==now.B,"pose not repeatable at shared time");
            }
            if (frame)
            {
                peakHead=std::max(peakHead,hz*angle(now.Head,prev.Head));
                peakEye=std::max(peakEye,hz*angle(now.Eye,prev.Eye));
            }
            // First ray deviation of 0.015 rad from the same gesture without eye contact.
            if (angle(now.Head,old.Head)>.015f) headStarts=std::min(headStarts,t);
            if (angle(now.Eye,old.Eye)>.015f) eyeStarts=std::min(eyeStarts,t);
            // 1.2 s into the opening line or 1.2 s into the reply.
            if (frame==hz*(First ? 21:6)/5)
            {
                oldYaw=yaw(old.Eye);
                eyeYaw=yaw(now.Eye);
                headYaw=yaw(now.Head);
                eyePitch=pitch(now.Eye);
                check(side*headYaw>.05f && side*eyeYaw>.15f &&
                      std::abs(eyeYaw-target)<std::abs(oldYaw-target),"wrong gaze direction");
                check(std::abs(eyeYaw-target)<.2f && std::abs(eyePitch-up)<.15f,"missed interlocutor");
                check(side*(eyePitch-pitch(sample(target,-up,1).Eye))>.03f,"wrong gaze elevation");
                const auto partial=sample(target,up,.5f);
                check(angle(partial.Eye,old.Eye)>0 && angle(partial.Eye,now.Eye)<angle(old.Eye,now.Eye),"invalid blend");
                check(sample(side*3.14f,0,1).B==old.B && sample(target,1.57f,1).B==old.B,
                      "looking behind or overhead");
                const auto sidePose=sample(side*1.57f,.42f,1);
                check(std::abs(yaw(sidePose.Head))<1.25f,"extreme turn");
                const float bad=std::numeric_limits<float>::quiet_NaN();
                check(sample(bad,up,1).B==old.B && sample(target,bad,1).B==old.B &&
                      sample(target,up,bad).B==old.B,"invalid input changed gaze");
            }
            prev=now;
        }
        check(eyeStarts<headStarts,"eyes should lead head");
        check(peakHead<7.f && peakEye<14.f,"abrupt gaze");
        std::cout<<Beat<<','<<First<<','<<Utug<<','<<hz<<','<<Entry<<','<<target<<','<<up<<','<<oldYaw<<','<<headYaw
                 <<','<<eyeYaw<<','<<eyePitch<<','<<eyeStarts<<','<<headStarts<<','<<peakHead<<','<<peakEye<<std::endl;
    }
};
}

int main(int argc,char** argv)
try
{
    if (argc!=2 && argc!=3) return 2;
    PosadkaGait::Library gait;
    load(gait,fs::path(argv[1])/"runtime/hero.gait");
    std::cout<<"beat,first,utug,hz,entry_s,yaw_rad,pitch_rad,old_eye_yaw,head_yaw,eye_yaw,eye_pitch,"
               "eye_onset_s,head_onset_s,peak_head_radps,peak_eye_radps\n";
    for (bool utug:{false,true})
    {
        Model rig;
        load(rig,utug ? fs::path(argv[argc-1])/"runtime/utug.rig":fs::path(argv[1])/"runtime/hero.rig");
        check(PosadkaUtug::IsWitness(rig)==utug,"wrong rig");
        for (int beat=0;beat<6;++beat) for (bool first:{false,true}) for (int side:{1,-1})
        for (float entry:{0.f,1.1f})
        {
            if (entry && !first) continue;
            std::array<Bones,361> shared;
            for (int hz:{30,60,120}) Take{beat,first,utug,entry,gait,rig}.audit(side,hz,shared);
        }
    }
    return std::cout.flush() ? 0:1;
}
catch (const std::exception& e)
{
    std::cerr<<e.what()<<'\n';
    return 1;
}
