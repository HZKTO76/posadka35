// c++ -std=c++20 -O2 Tests/FacePatch.cpp -o Saved/FacePatch
// Saved/FacePatch Data/runtime/utug.rig Content/PosadkaData/runtime/hero.rig
#include "../Source/Posadka35/PosadkaFacePatch.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include "OralContacts.h"
#include "../Source/Posadka35/PosadkaOral.h"
#include <stdexcept>

namespace
{
using namespace PosadkaRig;
using namespace OralContacts;
#define CHECK(x) do {if (!(x)) throw std::runtime_error("FacePatch.cpp "+std::to_string(__LINE__)+" " #x); } while(false)
void check(const char* path,bool utug)
{
    std::ifstream input(path,std::ios::binary);
    const std::vector<uint8_t> data{std::istreambuf_iterator<char>(input),{}};
    Model model;
    CHECK(model.Load(data.data(),data.size()) && PosadkaUtug::IsWitness(model)==utug);
    if (!utug) CHECK(PosadkaPortrait::Fit(model));
    const auto& original=model.Parts[Face];
    const auto& teeth=model.Parts[Teeth];
    const auto before=contacts(original,teeth);
    CHECK(PosadkaOral::Fit(model,utug));
    CHECK(!PosadkaOral::Fit(model,utug));
    CHECK(contacts(original,teeth).empty());
    PosadkaFace::Patch patch;
    patch.Prepare(original,utug);
    auto face=original;
    for (float smile:{0.f,.25f,.5f,.75f,1.f})
    for (float tension:{0.f,.25f,.5f,.75f,1.f})
    {
        CHECK(patch.Apply(face,smile,tension) && !patch.Apply(face,smile,tension));
        float area=1,orthogonal=0;
        for (size_t i=0;i<face.Index.size();i+=3)
        {
            const auto n=Triangle(original,i,0).normal,m=Triangle(face,i,0).normal;
            CHECK(n.Size2()>0);
            area=std::min(area,m.Dot(n)/n.Size2());
        }
        for (size_t i=0;i<face.Rest.size();++i)
        {
            const auto& x=original.Rest[i];
            const auto& y=face.Rest[i];
            CHECK(y.P.Valid(2.5f) && std::abs(y.N.Size2()-1.f)<.001f && std::abs(y.T.Size2()-1.f)<.001f);
            orthogonal=std::max(orthogonal,std::abs(y.N.Dot(y.T)));
            if (i==893 || x.P.Y>=1.64f || x.P.Y<=1.535f || x.P.Z<=.082f)
                CHECK(!std::memcmp(&x,&y,sizeof(x)));
        }
        const auto rise=[&](size_t i){return (face.Rest[i].P.Y-face.Rest[1621].P.Y)*1000;};
        const auto after=contacts(face,teeth);
        size_t added=0,dental=0;
        for (auto pair:after) if (!before.contains(pair))
        {
            ++added;
            dental+=pair.first<0;
        }
        std::printf("%s,%.2f,%.2f,%.4f,%.4f,%.6f,%.8f,%zu,%zu,%zu,%zu\n",utug ? "utug":"tsarev",
            smile,tension,rise(1470),rise(10670),area,orthogonal,before.size(),after.size(),added,dental);
        CHECK(area>.5f && orthogonal<.001f && !added && after.empty());
        if (!smile && !tension)
            CHECK(std::abs(rise(1470))<1.f && std::abs(rise(10670))<1.f);
        if (utug && !smile && !tension)
            CHECK(rise(1470)<0 && rise(10670)<0);
        if (utug && !smile && tension==1)
            CHECK(rise(1470)<-1.5f && rise(10670)<-1.5f);
        if (utug && smile==1 && !tension)
            CHECK(rise(1470)>5.f && rise(10670)>7.f);
    }
    if (utug)
    {
        for (float drop:{0.f,.5f,1.f})
        {
            CHECK(patch.Apply(face,0,1,0,0,drop) && !patch.Apply(face,0,1,0,0,drop));
            for (size_t i=0;i<face.Index.size();i+=3)
            {
                const auto n=Triangle(original,i,0).normal,m=Triangle(face,i,0).normal;
                CHECK(m.Dot(n)>.40f*n.Size2());
            }
            for (int i:{1470,10670})
                CHECK(face.Rest[i].P.Y-face.Rest[1621].P.Y<-.0015f-.002f*drop);
            CHECK(contacts(face,teeth).empty());
        }
    }
    CHECK(patch.Apply(face,utug ? 1.f:0.f,0));
    CHECK(!std::memcmp(face.Rest.data(),original.Rest.data(),face.Rest.size()*sizeof(Vertex)));
}
}

int main(int argc,char** argv)
try
{
    CHECK(argc==3);
    std::puts("actor,smile,tension,left_mm,right_mm,min_projected_area_ratio,max_nt_dot,source_pairs,pose_pairs,new_pairs,new_dental");
    check(argv[1],true);
    check(argv[2],false);
    return std::fflush(stdout)==0 ? 0:1;
}
catch (const std::exception& e)
{
    std::fprintf(stderr,"%s\n",e.what());
    return 1;
}
