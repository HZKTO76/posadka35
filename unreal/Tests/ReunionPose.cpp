// From unreal/: c++ -std=c++20 -O2 Tests/ReunionPose.cpp -o Saved/ReunionPose
// Saved/ReunionPose DATA UTUGDATA [WALK.bin beat newLead utug seconds]
#include "../Source/Posadka35/PosadkaReunionPose.h"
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
using namespace PosadkaReunion;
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

    Layer make(const Library& gait,const Model& model,float t,float blend,Bones& b) const
    {
        const float time=1.2f+t;
        auto acting=PosadkaDuoPose::State().Frame(time,Utug,false);
        Perform(Beat,Lead,Utug,t,blend,acting);
        acting.Gaze(model,b.data(),2.f);
        gait.Sample(time,0,0,0,0,0,2.f,b.data(),&acting.Posture);
        Hands(Beat,Lead,Utug,t,blend,b.data());
        return acting;
    }
};

void write(const fs::path& path,const Model& rig,const Library& gait,Take take,float t)
{
    Bones b;
    const auto acting=take.make(gait,rig,t,1,b);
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

void audit(const Model& model,const Skeleton& skeleton,const Library& gait,Take take)
{
    float speed=0,angular=0,wrist=0,elbow=1,offset=0;
    float shirt=1,clearance=1,palm=1,maxPadGap=0;
    std::array<Bones,181> reference;
    std::vector<Vertex> fingers,cuffs;
    std::array<std::vector<Vec>,2> pads;
    for (auto& v:model.Parts[Body].Rest)
    {
        const int i=int(std::max_element(v.Weight,v.Weight+4)-v.Weight);
        const int j=v.Joint[i];
        if (j==7 || j==8 || j==11 || j==12 || j>=21) fingers.push_back(v);
        if (take.Beat==1 && (j==6 || j==10)) cuffs.push_back(v);
    }
    for (int hz:{30,60,120})
    {
        Bones last{};
        for (int frame=0;frame<=6*hz;++frame)
        {
            const float t=float(frame)/hz;
            Bones b,base;
            take.make(gait,model,t,1,b);
            take.make(gait,model,t,0,base);
            if (frame%(hz/30)==0)
            {
                auto& shared=reference[frame/(hz/30)];
                if (hz==30) shared=b;
                else require(shared==b,"different gesture at shared timestamp");
            }
            if (frame==0 || frame==6*hz) require(base==b,"pose discontinuity");
            if (frame==3*hz/2 || frame==9*hz/2)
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
                const auto chest=Gesture::Get(b.data(),2);
                const float phase=t-(take.Lead ? 0.f:3.f);
                const bool rubbing=take.Beat==1 && phase>=.95f && phase<=2.f;
                for (auto& side:pads) side.clear();
                for (const auto& v:fingers)
                {
                    const auto p=local(chest,Bone(b.data(),v).Point(v.P));
                    if (p.Y>.95f && p.Y<1.405f)
                        clearance=std::min(clearance,std::hypot(p.X,p.Z-.025f));
                    // Conservative centre of the front panel on the two stock
                    // bodies. This does not replace a collision test for all outfits.
                    if (p.Y>1.05f && p.Y<1.43f && std::abs(p.X)<.14f)
                        shirt=std::min(shirt,p.Z-(take.Utug ? .171f:.213f)+.23f*std::max(0.f,p.Y-1.25f));
                    if (take.Beat==1) palm=std::min(palm,p.X*(v.P.X>0?1.f:-1.f));
                    // Test the metacarpals themselves, not just two close fingertips.
                    if (rubbing && std::abs(p.X)<.012f && v.P.Y<.80f && v.P.Y>.723f)
                    {
                        const int j=v.Joint[std::max_element(v.Weight,v.Weight+4)-v.Weight];
                        if (j==7 || j==11) pads[j==7].push_back(p);
                    }
                }
                for (const auto& v:cuffs)
                {
                    const auto p=local(chest,Bone(b.data(),v).Point(v.P));
                    require(p.X*(v.P.X>0?1.f:-1.f)>0.f,"sleeves cross at the wrist");
                }
                if (rubbing)
                {
                    float nearest=1;
                    for (const auto a:pads[0]) for (const auto c:pads[1])
                        nearest=std::min(nearest,(a+c*(-1.f)).Size2());
                    maxPadGap=std::max(maxPadGap,std::sqrt(nearest));
                }
            }
            last=b;
        }
    }
    require(offset>.35f && speed<3.f && angular<7.f,"insufficient travel or abrupt gesture");
    require(wrist<.80f && elbow>.20f,"bent wrist or elbow near ribs");
    require(clearance>.14f && shirt>0.f,"hand inside coat envelope");
    if (take.Beat==1)
    {
        require(palm>0 && palm<.005f,"hands intersect or too far apart");
        // Nearest vertex pair on the two palm pads, over the full rubbing phase.
        // Conservative for sparse skin meshes; the surfaces can be closer.
        require(maxPadGap>0 && maxPadGap<.014f,"palms separated during rubbing");
    }
    std::cout<<take.Beat<<','<<take.Lead<<','<<take.Utug<<','<<speed<<','<<angular<<','<<offset<<','<<clearance<<','<<(take.Beat==1 ? std::to_string(palm):"")<<','<<wrist*57.296f<<','<<elbow<<','
             <<(shirt<1.f ? std::to_string(shirt):"")<<','<<(take.Beat==1 ? std::to_string(maxPadGap):"")<<std::endl;
}
}

int main(int argc,char** argv)
{
    if (argc!=3 && argc!=8) return 2;
    Library gait;
    Skeleton skeleton;
    load(gait,fs::path(argv[1])/"runtime/hero.gait",&skeleton);
    if (argc==3)
        std::cout<<"beat,new_lead,utug,peak_mps,peak_radps,travel_m,torso_m,min_half_gap_m,wrist_deg,elbow_m,shirt_m,max_pad_gap_m\n";
    else
    {
        const int beat=std::stoi(argv[4]);
        const float t=std::stof(argv[7]);
        if (beat<0 || beat>=4 || !(t>=0 && t<=6)) return 2;
        for (int i:{5,6}) if (std::string(argv[i])!="0" && std::string(argv[i])!="1") return 2;
    }
    for (bool utug:{false,true})
    {
        if (argc==8 && int(utug)!=std::stoi(argv[6])) continue;
        Model model;
        load(model,utug ? fs::path(argv[2])/"runtime/utug.rig":fs::path(argv[1])/"runtime/hero.rig");
        require(PosadkaUtug::IsWitness(model)==utug,"incorrect actor");
        if (!utug) require(PosadkaPortrait::Fit(model) && PosadkaScalp::Fit(model),"hero topology");
        if (argc==8)
        {
            write(argv[3],model,gait,{std::stoi(argv[4]),bool(std::stoi(argv[5])),utug},std::stof(argv[7]));
            return 0;
        }
        for (int beat=0;beat<4;++beat) for (bool lead:{false,true})
            audit(model,skeleton,gait,{beat,lead,utug});
    }
    return argc==3 ? 0:2;
}
