// c++ -std=c++20 -O2 Tests/LipMotion.cpp -o Saved/LipMotion
// Saved/LipMotion Data/runtime/utug.rig Content/PosadkaData/runtime/hero.rig
#include "../Source/Posadka35/PosadkaDelivery.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "OralContacts.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace
{
using namespace PosadkaRig;
using PosadkaFace::Cue;
#define CHECK(x) do {if (!(x)) throw std::runtime_error("LipMotion.cpp "+std::to_string(__LINE__)+" " #x); } while(false)

// Head-local centimetres. Compare each triangle with its own bind-pose
// orientation, including the inner lip and the independent dental section.
struct Surface
{
    const Section& source;
    std::vector<Vec> points,reference;
    Vec area(size_t start) const
    {
        const auto& ids=source.Index;
        const Vec origin=points[ids[start]]*(-1.f);
        return PosadkaPortrait::Cross(points[ids[start+1]]+origin,points[ids[start+2]]+origin);
    }
    explicit Surface(const Section& section):source(section)
    {
        for (const auto& v:source.Rest) points.push_back(v.P.UE(100));
        for (size_t i=0;i<source.Index.size();i+=3)
        {
            const auto n=area(i);
            CHECK(n.Size2()>0);
            reference.push_back(n*(1.f/n.Size2()));
        }
    }
    float sample(const Section& posed,bool utug,Cue c,const float* bones)
    {
        for (size_t i=0;i<points.size();++i)
        {
            points[i]=posed.Rest[i].P.UE(100);
            if (!bones) PosadkaFirst::Mouth(utug,{c.Jaw,c.Round},nullptr,source.Rest[i],points[i],i,true);
            const auto& v=posed.Rest[i];
            CHECK(std::abs(v.N.Size2()-1)<.001f && std::abs(v.T.Size2()-1)<.001f && std::abs(v.N.Dot(v.T))<.001f);
        }
        float ratio=1;
        for (size_t i=0;i<reference.size();++i)
        {
            const float projected=area(i*3).Dot(reference[i]);
            if (!(projected>.04f)) std::fprintf(stderr,"triangle=%zu face=%d ratio=%g jaw=%g round=%g smile=%g tension=%g\n",i,int(bones!=nullptr),projected,c.Jaw,c.Round,c.Smile,c.Tension);
            CHECK(projected>.04f);
            ratio=std::min(ratio,projected);
        }
        return ratio;
    }
};

void check(const char* path,bool utug)
{
    std::ifstream input(path,std::ios::binary);
    const std::vector<uint8_t> data{std::istreambuf_iterator<char>(input),{}};
    Model model;
    CHECK(model.Load(data.data(),data.size()) && PosadkaUtug::IsWitness(model)==utug);
    if (!utug) CHECK(PosadkaPortrait::Fit(model));
    CHECK(PosadkaOral::Fit(model,utug));
    Surface face(model.Parts[Face]),teeth(model.Parts[Teeth]);
    auto posed=face.source;
    auto skinMesh=face.source,dentalMesh=teeth.source;
    const auto restore=[](Section& mesh,const Surface& surface)
    {
        for (size_t j=0;j<mesh.Rest.size();++j)
        {
            const Vec p=surface.points[j];
            mesh.Rest[j].P={-.01f*p.Y,.01f*p.Z,.01f*p.X};
        }
    };
    PosadkaFace::Patch patch;
    patch.Prepare(face.source,utug);
    float bones[25*12];
    for (int i=0;i<25;++i) std::copy_n(Identity.M,12,bones+i*12);
    const auto run=[&](const char* scene,auto play)
    {
        int speech=0,mixed=0,checks=0;
        float skin=1,dental=1,maxGap=0;
        play([&](Cue c)
        {
            patch.Apply(posed,c.Smile,c.Tension,c.Jaw,c.Round,c.Downturn);
            skin=std::min(skin,face.sample(posed,utug,c,bones));
            dental=std::min(dental,teeth.sample(teeth.source,utug,c,nullptr));
            restore(skinMesh,face);
            restore(dentalMesh,teeth);
            const auto hits=OralContacts::contacts(skinMesh,dentalMesh);
            if (!hits.empty())
                std::fprintf(stderr,"%s actor=%d frame=%d jaw=%g round=%g smile=%g tension=%g pair=%d,%d\n",
                    scene,int(utug),checks,c.Jaw,c.Round,c.Smile,c.Tension,hits.begin()->first,hits.begin()->second);
            CHECK(hits.empty());
            ++checks;
            // Two opposing points at the middle of the lip seam in P35H.
            const float gap=10.f*(face.points.at(1621).Z-face.points.at(2254).Z);
            if (c.Jaw==0) CHECK(gap>=0 && gap<.8f);
            else
            {
                ++speech;
                if (c.Smile>.05f || c.Tension>.05f) ++mixed;
                if (c.Jaw>=.8f) CHECK(gap>4.5f);
                maxGap=std::max(maxGap,gap);
            }
        });
        CHECK(speech>0 && mixed>0 && maxGap>(std::string_view(scene)=="downturn" ? 1.5f:4.5f));
        std::printf("%s,%s,%d,%d,%.4f,%.4f,%.3f,%d\n",utug?"utug":"tsarev",scene,speech,mixed,skin,dental,maxGap,checks);
    };
    for (bool encore:{false,true})
        run(encore?"encore":"prologue",[&](auto frame)
        {
            for (int i=0;i<=(encore?16:12)*30;++i) frame(PosadkaFace::Recording(utug,encore,i/30.f));
        });
    run("encore_solo",[&](auto frame)
    {
        // Последние две секунды зависят от выбора. Проверяем также
        // размыкание и смыкание губ на границе смены говорящего.
        for (int i=0;i<=16*120;++i)
            frame(PosadkaFace::Recording(utug,true,i/120.f,0.f,true));
    });
    if (utug) run("downturn",[&](auto frame)
    {
        for (float drop:{.5f,.78f,1.f})
        for (float tension:{.67f,.84f,1.f})
        for (float jaw:{0.f,.14f,.28f,.42f})
        for (float round:{-.25f,0.f,.22f,.43f})
        {
            Cue line;
            line.Downturn=drop;
            line.Tension=tension;
            line.Jaw=jaw;
            line.Round=round;
            frame(line);
        }
        frame(Cue{});
    });
    run("vowels",[&](auto frame)
    {
        for (float smile:{0.f,.5f,1.f})
        for (float tension:{0.f,.5f,1.f})
        {
            frame(Cue{smile,tension});
            for (const auto* text:{"а","у","о","и","е"})
            {
                Cue c{smile,tension};
                PosadkaFace::Say(c,text,.21f,4.f);
                CHECK(c.Jaw>.3f);
                frame(c);
            }
        }
    });
}
}

int main(int argc,char** argv)
{
    CHECK(argc==3);
    std::puts("actor,scene,speech_frames,expressive_frames,min_face_projection,min_teeth_projection,max_seam_mm,contact_free");
    check(argv[1],true);
    check(argv[2],false);
}
