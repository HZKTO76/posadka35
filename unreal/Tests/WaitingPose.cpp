// From unreal/: c++ -std=c++20 -O2 Tests/WaitingPose.cpp -o Saved/WaitingPose
// Saved/WaitingPose DATA UTUGDATA [WALK.bin beat newLead utug seconds [blend [entry_s]]]
#include "../Source/Posadka35/PosadkaWaitingPose.h"
#include "../Source/Posadka35/PosadkaFooting.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
using namespace PosadkaRig;
using namespace PosadkaWaiting;
namespace fs=std::filesystem;
using Bones=std::array<float,27*12>;
using Layer=PosadkaDuoPose::Layer;
using Library=PosadkaGait::Library;
struct Joint { int32_t Parent; Vec Rest; };
using Skeleton=std::array<Joint,25>;

void require(bool value,const char* message)
{
    if (!value) throw std::runtime_error(message);
}
template<class T> void load(T& target,const fs::path& path,Skeleton* rig=nullptr)
{
    std::ifstream in(path,std::ios::binary);
    std::vector<uint8_t> data{std::istreambuf_iterator<char>(in),{}};
    if (!target.Load(data.data(),data.size())) throw std::runtime_error(path.string());
    if (rig) std::memcpy(rig->data(),data.data()+32,sizeof(*rig));
}
float length(Vec v){return std::sqrt(v.Size2());}
Vec local(const Transform& chest,Vec p)
{
    const auto r=p+chest.Point({})*(-1);
    return {r.Dot(chest.Rotate({1,0,0})),r.Dot(chest.Rotate({0,1,0})),r.Dot(chest.Rotate({0,0,1}))};
}

struct Take
{
    int Beat;
    bool Lead,Utug;

    Layer make(const Library& gait,const Model& model,float t,float blend,Bones& b,float start=1.2f,float entry=0.f) const
    {
        const float time=start+t;
        auto acting=PosadkaDuoPose::State().Frame(time,Utug,false);
        Perform(Beat,Lead,Utug,t+entry,blend,acting);
        acting.Gaze(model,b.data(),2.f);
        gait.Sample(time,0,0,0,0,0,2.f,b.data(),&acting.Posture);
        Hands(Beat,Lead,Utug,t+entry,blend,b.data());
        return acting;
    }
};

void write(const fs::path& path,const Model& rig,const Library& gait,Take take,float t,float blend,float entry)
{
    Bones b;
    const auto acting=take.make(gait,rig,t,blend,b,1.2f,entry);
    PosadkaFooting::Align(rig,b.data(),0,0,0);
    const auto head=Gesture::Get(b.data(),4);
    for (int i:{25,26})
    {
        auto* m=b.data()+12*i;
        for (int j=0;j<4;++j)
        {
            const Vec x{m[j],m[j+4],m[j+8]};
            const Vec v=j<3 ? head.Rotate(x):head.Point(x);
            m[j]=v.X;m[j+4]=v.Y;m[j+8]=v.Z;
        }
    }
    std::ofstream out(path,std::ios::binary);
    out.write("WALK",4);
    for (const auto& part:rig.Parts)
        Skin(part,b.data(),acting.Closed,[&](size_t,Vec p,Vec n,Vec)
        {
            require(p.Valid(220) && std::abs(n.Size2()-1)<.0001f,"invalid WALK vertex");
            out.write(reinterpret_cast<const char*>(&p),sizeof(p));
            out.write(reinterpret_cast<const char*>(&n),sizeof(n));
        });
    require(bool(out.flush()),"writing WALK");
}

// Bound the crowns by support planes in the coordinate system of the head.
// At every sample at least one plane separates the actual skinned hand from
// scalp, stubble and face, including the transition from below the chin.
struct Envelope
{
    std::array<Vec,5> Normal{{{0,-1,0},{-1,0,0},{0,0,1},{-.78f,.4f,.46f},{-.615f,.788f,0}}};
    std::array<float,5> Limit;
    struct Sample { Vertex Skin; int Bone; };
    std::vector<Sample> Hands;

    explicit Envelope(const Model& model)
    {
        Limit.fill(-2.f);
        for (auto& n:Normal) n=n.Unit();
        for (auto section:{Face,Hair,Lashes,Glasses})
            for (const auto& v:model.Parts[section].Rest)
                if (v.P.Y>1.525f)
                    for (size_t i=0;i<Normal.size();++i)
                        Limit[i]=std::max(Limit[i],Normal[i].Dot(v.P));
        for (const auto& v:model.Parts[Body].Rest)
        {
            const int i=int(std::max_element(v.Weight,v.Weight+4)-v.Weight);
            const int j=v.Joint[i];
            if (j==7 || j==8 || j==11 || j==12 || j>=21) Hands.push_back({v,j});
        }
    }

    struct Result { float Head,Between,Contact; };
    Result measure(const Bones& b,bool checkTap) const
    {
        const auto chest=Gesture::Get(b.data(),2),head=Gesture::Get(b.data(),4);
        auto left=Limit,right=Limit;
        left.fill(2.f);
        right.fill(2.f);
        float minX=2,maxX=-2,high=-2,low=2;
        std::vector<Vec> tips,pad;
        for (const auto& [v,j]:Hands)
        {
            const auto pos=Bone(b.data(),v).Point(v.P);
            const auto q=local(head,pos),p=local(chest,pos);
            auto& side=v.P.X>0 ? left:right;
            for (size_t i=0;i<Normal.size();++i)
                side[i]=std::min(side[i],q.Dot(Normal[i])-Limit[i]);
            if (v.P.X>0)
            {
                minX=std::min(minX,p.X);
                high=std::max(high,p.Y);
                if (checkTap && j==7 && v.P.Y<.80f) pad.push_back(p);
            }
            else
            {
                maxX=std::max(maxX,p.X);
                low=std::min(low,p.Y);
                if (checkTap && j==22 && v.P.Y<.68f) tips.push_back(p);
            }
        }
        float nearest=1;
        if (checkTap && low-high<.02f)
            for (auto p:tips) for (auto q:pad)
                nearest=std::min(nearest,(p+q*(-1.f)).Size2());
        return {std::min(*std::max_element(left.begin(),left.end()),
                         *std::max_element(right.begin(),right.end())),
                std::max(minX-maxX,low-high),std::sqrt(nearest)};
    }
};

// Interrupt at a different idle phase. A direct blend between the low hand
// and the crown used to flip by nearly 180 degrees when the arm was lowered.
void checkFade(const Model& model,const Library& gait,Take take)
{
    for (float weight:{.2f,.46f,.70f,.88f})
    {
        Bones last{};
        for (int frame=0;frame<=60*4;++frame)
        {
            Bones b;
            take.make(gait,model,float(frame)/60.f,weight,b,take.Utug ? 7.25f:10.25f);
            if (frame)
                for (int j:{10,11,12,22,24})
                {
                    const auto x=Gesture::Axes::Read(Gesture::Get(last.data(),j));
                    const auto y=Gesture::Axes::Read(Gesture::Get(b.data(),j));
                    const auto c=(x.X.Dot(y.X)+x.Y.Dot(y.Y)+x.Z.Dot(y.Z)-1)*.5f;
                    require(c>std::cos(8.f/60.f),"interrupted wrist rotation jumped");
                }
            last=b;
        }
    }
}

void audit(const Model& model,const Skeleton& skeleton,const Library& gait,Take take)
{
    float speed=0,angular=0,wrist=0,elbow=1,offset=0;
    if (take.Lead && take.Beat==5) checkFade(model,gait,take);
    std::vector<Bones> reference(361);
    const Envelope surfaces(model);
    float headGap=1,handGap=1,tipGap=1,partialGap=1;
    std::array<bool,3> touching{};
    std::array<int,3> taps{};
    const bool concert=take.Lead && take.Beat==4;
    for (int hz:{30,60,120})
    {
        Bones last{};
        for (int frame=0;frame<=6*hz;++frame)
        {
            const float t=float(frame)/hz;
            Bones b,base;
            const auto acting=take.make(gait,model,t,1,b);
            take.make(gait,model,t,0,base);
            require(acting.Closed>=0.f && acting.Closed<=1.f,"invalid eyelid");
            if (take.Beat==5 && take.Lead && frame==hz*14/5)
                require(acting.Closed>.95f,"missing reaction to rain");
            if (hz!=120 || frame%2==0)
            {
                auto& shared=reference[frame*60/hz];
                if (hz==30 || (hz==60 && frame%2!=0)) shared=b;
                else require(shared==b,"different gesture at shared timestamp");
            }
            if (frame==0 || frame==6*hz) require(base==b,"pose discontinuity");
            if (frame==3*hz/2 || frame==49*hz/10)
            {
                const bool speaking=(frame<3*hz)==take.Lead;
                Bones mixed,invalid;
                take.make(gait,model,t,.5f,mixed);
                Take{-1,take.Lead,take.Utug}.make(gait,model,t,1.f,invalid);
                require(invalid==base,"unknown gesture changed pose");
                // The listener may nod without independently lifting an arm.
                auto relative=[&](const Bones& sample,int j)
                {
                    return local(Gesture::Get(sample.data(),2),
                        Gesture::Get(sample.data(),j).Point(skeleton[j].Rest));
                };
                float moved=0,partial=0;
                for (int j:{7,11})
                {
                    const auto ref=relative(base,j);
                    moved=std::max(moved,length(relative(b,j)+ref*(-1)));
                    partial=std::max(partial,length(relative(mixed,j)+ref*(-1)));
                }
                require(speaking ? moved>.28f && partial>.1f && partial<moved : moved<.0001f,
                        "wrong actor or invalid blend");
            }
            for (int i=0;i<25;++i)
            {
                const auto [parent,rest]=skeleton[i];
                const auto bone=Gesture::Get(b.data(),i);
                const auto p=bone.Point(rest);
                if (i==0 || (i>=13 && i<=20))
                    require(!std::memcmp(b.data()+12*i,base.data()+12*i,12*sizeof(float)),"legs changed");
                require(p.Valid(2.2f),"invalid joint");
                const auto axes=Gesture::Axes::Read(bone);
                require(std::abs(axes.X.Size2()-1)<.00002f && std::abs(axes.Y.Size2()-1)<.00002f &&
                        std::abs(axes.Z.Size2()-1)<.00002f && Gesture::Cross(axes.X,axes.Y).Dot(axes.Z)>.99998f,
                        "invalid bone rotation");
                if (i)
                {
                    const auto up=Gesture::Get(b.data(),parent);
                    const auto q=up.Point(skeleton[parent].Rest);
                    require(length(p+up.Point(rest)*(-1))<.00001f,"joint separated");
                    require(std::abs(length(p+q*(-1))-length(rest+skeleton[parent].Rest*(-1)))<.00001f,"bone length");
                }
                if (i==6 || i==10)
                {
                    const auto e=local(Gesture::Get(b.data(),2),p);
                    elbow=std::min(elbow,std::hypot(e.X,e.Z-.025f));
                }
                if (i==7 || i==11)
                {
                    const auto fore=Gesture::Get(b.data(),i-1);
                    wrist=std::max(wrist,std::acos(std::clamp(axes.Y.Dot(fore.Rotate({0,1,0})),-1.f,1.f)));
                    offset=std::max(offset,length(p+Gesture::Get(base.data(),i).Point(rest)*(-1)));
                }
                if (frame)
                {
                    const auto prev=Gesture::Get(last.data(),i);
                    speed=std::max(speed,hz*length(p+prev.Point(rest)*(-1)));
                    const auto old=Gesture::Axes::Read(prev);
                    const auto c=(old.X.Dot(axes.X)+old.Y.Dot(axes.Y)+old.Z.Dot(axes.Z)-1)*.5f;
                    angular=std::max(angular,hz*std::acos(std::clamp(c,-1.f,1.f)));
                }
            }
            if (hz==120)
            {
                const auto gap=surfaces.measure(b,concert);
                headGap=std::min(headGap,gap.Head);
                handGap=std::min(handGap,gap.Between);
                tipGap=std::min(tipGap,gap.Contact);
                // All three rates share the same poses at coincident samples.
                for (int i=0;i<3;++i)
                    if (frame%(1<<i)==0)
                    {
                        const bool close=gap.Contact<.003f;
                        if (close && !touching[i]) ++taps[i];
                        touching[i]=close;
                    }
                if (frame%12==0)
                    for (float w:{.25f,.50f,.67f,.75f,.86f,.94f})
                    {
                        Bones mixed;
                        take.make(gait,model,t,w,mixed);
                        const auto bounds=surfaces.measure(mixed,false);
                        partialGap=std::min({partialGap,bounds.Between,bounds.Head});
                    }
            }
            last=b;
        }
    }
    require(offset>.34f && speed<3.f && angular<7.f,"insufficient travel or abrupt gesture");
    require(wrist<.80f && elbow>.20f,"bent wrist or elbow too close to ribs");
    require(headGap>0.f && handGap>0.f && partialGap>0.f,"hands overlap head or each other");
    if (take.Lead && take.Beat==5) require(headGap<.006f,"missed the crown");
    if (concert)
    {
        require(tipGap<.002f,"fingers missed palm");
        for (auto count:taps) require(count==5,"lost or repeated beat");
    }
    std::cout<<take.Beat<<','<<take.Lead<<','<<take.Utug<<','<<speed<<','<<angular<<','<<offset<<','
             <<wrist*57.296f<<','<<elbow<<','<<headGap<<','<<handGap<<','
             <<(concert ? std::to_string(tipGap):"")<<','<<partialGap<<','<<taps[0]<<std::endl;
}
}

int main(int argc,char** argv)
{
    if (argc!=3 && (argc<8 || argc>10)) return 2;
    Library gait;
    Skeleton skeleton;
    load(gait,fs::path(argv[1])/"runtime/hero.gait",&skeleton);
    if (argc==3)
        std::cout<<"beat,new_lead,utug,peak_mps,peak_radps,travel_m,wrist_deg,elbow_m,head_m,hands_m,fingertips_m,partial_m,taps\n";
    else
    {
        const int beat=std::stoi(argv[4]);
        const float t=std::stof(argv[7]);
        const float entry=argc==10 ? std::stof(argv[9]):0.f;
        if (!(entry>=0 && entry<=7)) return 2;
        if (beat<4 || beat>=6 || !(t>=0 && t<=6)) return 2;
        for (int i:{5,6,8}) if (i<argc && std::string(argv[i])!="0" && std::string(argv[i])!="1") return 2;
    }
    for (bool utug:{false,true})
    {
        if (argc>=8 && int(utug)!=std::stoi(argv[6])) continue;
        Model model;
        load(model,utug ? fs::path(argv[2])/"runtime/utug.rig":fs::path(argv[1])/"runtime/hero.rig");
        require(PosadkaUtug::IsWitness(model)==utug,"incorrect actor");
        if (!utug) require(PosadkaPortrait::Fit(model) && PosadkaScalp::Fit(model),"hero topology");
        if (argc>=8)
        {
            write(argv[3],model,gait,{std::stoi(argv[4]),bool(std::stoi(argv[5])),utug},std::stof(argv[7]),
                  argc>=9 ? std::stof(argv[8]):1.f,argc==10 ? std::stof(argv[9]):0.f);
            return 0;
        }
        for (int beat=4;beat<6;++beat) for (bool lead:{false,true})
            audit(model,skeleton,gait,{beat,lead,utug});
    }
    return argc==3 ? 0:2;
}
