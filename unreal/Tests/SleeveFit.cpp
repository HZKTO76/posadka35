// g++ -std=c++20 -O2 Tests/SleeveFit.cpp -o SleeveFit
// ./SleeveFit Content/PosadkaData/runtime/hero.gait Content/PosadkaData/runtime/wardrobe/hero_1.wear
// Tests/WaitingWear.sh also writes this packet under OUTPUT/hero/1/body.wear.
// --baseline reports the open boundaries in the previous North P35W.
#include "../Source/Posadka35/PosadkaWaitingPose.h"
#include "../Source/Posadka35/PosadkaWardrobe.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{
using namespace PosadkaRig;
using PosadkaReunion::Gesture::Cross;
using Tri=std::array<int,3>;

std::vector<uint8_t> read(const char* name)
{
    std::ifstream input(name,std::ios::binary);
    if (!input) throw std::runtime_error(name);
    return {std::istreambuf_iterator<char>(input),{}};
}

// Restrict the test to the wrist. Keep separate copies of a welded point
// on each UV island so the actual skinner must agree on their positions.
struct Wrist
{
    Section skin;
    std::vector<Tri> strip;
    std::vector<std::pair<int,int>> seam;
    int open=0,shared=0,poses=0;
    float split=0,minDot=1;

    Wrist(const Section& body,int side)
    {
        std::map<std::array<float,3>,int> unique;
        std::vector<int> local(body.Rest.size(),-1),weld;
        for (size_t i=0;i<body.Rest.size();++i)
        {
            const auto& v=body.Rest[i];
            const auto p=v.P;
            if (side*p.X<.12f || p.Y<.78f || p.Y>.94f || (v.Color[0]!=128 && v.Color[0]!=133)) continue;
            const int index=int(skin.Rest.size());
            local[i]=index;
            skin.Rest.push_back(v);
            const auto [it,added]=unique.emplace(std::array{p.X,p.Y,p.Z},index);
            const auto key=it->second;
            weld.push_back(key);
            if (!added && p.Y>.862f && p.Y<.88f)
            {
                const auto& ref=skin.Rest[key];
                if (std::abs(v.V-ref.V)>.5f)
                {
                    ++shared;
                    if (std::memcmp(v.Joint,ref.Joint,4) || std::memcmp(v.Weight,ref.Weight,4) ||
                        v.N.Dot(ref.N)<.999f) throw std::runtime_error("wrist skin mismatch");
                }
                seam.emplace_back(key,index);
            }
        }
        std::map<std::pair<int,int>,int> incidence;
        for (size_t i=0;i<body.Index.size();i+=3)
        {
            const Tri f{local[body.Index[i]],local[body.Index[i+1]],local[body.Index[i+2]]};
            if (std::min({f[0],f[1],f[2]})<0) continue;
            float y=0;
            for (int j=0;j<3;++j)
            {
                const int a=weld[f[j]],b=weld[f[(j+1)%3]];
                const float h=.5f*(skin.Rest[a].P.Y+skin.Rest[b].P.Y);
                if (h>.810f && h<.905f) ++incidence[std::minmax(a,b)];
                y+=h/3;
            }
            if (y>.864f && y<.905f) strip.push_back(f);
        }
        for (const auto& edge:incidence) if (edge.second!=2) ++open;
        if (strip.empty()) throw std::runtime_error("missing forearm");
    }

    void sample(const float* bones)
    {
        ++poses;
        std::vector<Vec> pos(skin.Rest.size()),normal(pos.size());
        Skin(skin,bones,0,[&](size_t i,Vec p,Vec n,Vec){ pos[i]=p; normal[i]=n; });
        for (auto [a,b]:seam)
            split=std::max(split,10.f*std::sqrt((pos[a]+pos[b]*-1.f).Size2()));
        for (auto [a,b,c]:strip)
        {
            // Skin emits left-handed UE centimetres.
            const auto n=Cross(pos[c]+pos[a]*-1.f,pos[b]+pos[a]*-1.f);
            const auto dot=n.Unit().Dot((normal[a]+normal[b]+normal[c]).Unit());
            if (!(n.Size2()>1.e-9f && dot>0)) throw std::runtime_error("collapsed or inverted wrist");
            minDot=std::min(minDot,dot);
        }
    }
};
}

int main(int argc,char** argv)
{
    const bool before=argc==4 && std::string_view(argv[3])=="--baseline";
    if (argc!=3 && !before) return 2;
    const auto keys=read(argv[1]),wear=read(argv[2]);
    PosadkaGait::Library gait;
    Section body;
    if (!gait.Load(keys.data(),keys.size()) || !PosadkaWardrobe::Read(body,false,1,wear.data(),wear.size()))
        throw std::runtime_error("hero.gait or hero_1.wear");
    Wrist left(body,1),right(body,-1);
    std::array<float,27*12> bones{};
    const auto sample=[&]()
    {
        left.sample(bones.data());
        right.sample(bones.data());
    };
    // All baked steering positions, both strides and an airborne sweep.
    for (int i=0;i<=32;++i)
    {
        const float x=(i-16)/16.f;
        gait.Sample(0,0,0,0,0,0,x,bones.data());
        sample();
        gait.Sample(0,0,1,1,1,850.f*x,2.f,bones.data());
        sample();
    }
    for (int i=0;i<96;++i) for (float run:{0.f,1.f})
    {
        gait.Sample(0,i/96.f,1,run,0,0,2.f,bones.data());
        sample();
    }
    for (int beat=0;beat<6;++beat) for (bool lead:{false,true})
    {
        const auto act=beat<4 ? PosadkaReunion::Perform:PosadkaWaiting::Perform;
        const auto hands=beat<4 ? PosadkaReunion::Hands:PosadkaWaiting::Hands;
        for (int frame=0;frame<=360;++frame)
        {
            const float t=frame/60.f;
            auto layer=PosadkaDuoPose::State().Frame(1.2f+t,false,false);
            act(beat,lead,false,t,1.f,layer);
            gait.Sample(1.2f+t,0,0,0,0,0,2.f,bones.data(),&layer.Posture);
            hands(beat,lead,false,t,1.f,bones.data());
            sample();
        }
    }
    std::cout<<"side,poses,open_edges,shared_uv_vertices,max_split_mm,min_normal_dot\n";
    for (auto* w:{&left,&right})
    {
        std::cout<<(w==&left?"left":"right")<<','<<w->poses<<','<<w->open<<','<<w->shared<<','
                 <<(w->shared ? std::to_string(w->split):"n/a")<<','<<w->minDot<<'\n';
        if (!before && (w->open || w->shared!=21 || w->split>.001f)) return 1;
    }
}
