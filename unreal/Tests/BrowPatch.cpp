// c++ -std=c++20 -O2 Tests/BrowPatch.cpp -o Saved/BrowPatch
// Saved/BrowPatch Data/runtime/utug.rig Content/PosadkaData/runtime/hero.rig
#include "../Source/Posadka35/PosadkaExpression.h"
#include "../Source/Posadka35/PosadkaPhoneClose.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace
{
using namespace PosadkaRig;
#define CHECK(x) do {if (!(x)) throw std::runtime_error("BrowPatch.cpp "+std::to_string(__LINE__)+" " #x); } while(false)

// Compare all three vertices of every original triangle byte for byte,
// including winding, UVs and material channels. Sorting retains duplicates.
using Triangle=std::array<uint8_t,3*sizeof(Vertex)>;
void collect(const Section& part,std::vector<Triangle>& output)
{
    CHECK(part.Index.size()%3==0 && part.Blink.empty());
    std::vector<bool> touched(part.Rest.size());
    for (size_t i=0;i<part.Index.size();i+=3)
    {
        auto& tri=output.emplace_back();
        for (size_t j=0;j<3;++j)
        {
            const auto id=size_t(part.Index[i+j]);
            CHECK(id<part.Rest.size());
            touched[id]=true;
            std::memcpy(tri.data()+j*sizeof(Vertex),&part.Rest[id],sizeof(Vertex));
        }
    }
    CHECK(std::find(touched.begin(),touched.end(),false)==touched.end());
}

void check(const char* path,bool utug)
{
    std::ifstream input(path,std::ios::binary);
    const std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(input),{}};
    Model model;
    CHECK(model.Load(bytes.data(),bytes.size()) && PosadkaUtug::IsWitness(model)==utug);
    if (!utug) CHECK(PosadkaPortrait::Fit(model) && PosadkaScalp::Fit(model));
    const auto& original=model.Parts[Hair];
    auto fixed=original;
    const auto brows=PosadkaFace::SplitBrow(fixed,utug);
    CHECK(fixed.Index.size()+brows.Index.size()==original.Index.size());
    CHECK(!brows.Rest.empty() && brows.Rest.size()*100<original.Rest.size()*12);
    CHECK((fixed.Rest.size()+brows.Rest.size())*100<original.Rest.size()*102);
    std::vector<Triangle> before,after;
    before.reserve(original.Index.size()/3);
    after.reserve(original.Index.size()/3);
    collect(original,before);
    collect(fixed,after);
    collect(brows,after);
    std::sort(before.begin(),before.end());
    std::sort(after.begin(),after.end());
    CHECK(before==after);

    size_t phoneOnly=0,moving=0;
    float maxPhone=0;
    for (const Section* section:std::array<const Section*,2>{&fixed,&brows})
    {
        for (const auto& v:section->Rest)
        {
            Vec phone{},up{},down{};
            PosadkaPassenger::Brow(model,v,phone);
            PosadkaFace::Brow(v,up,1.f,utug);
            PosadkaFace::Brow(v,down,-1.f,utug);
            if (phone.Size2()==0 && up.Size2()==0 && down.Size2()==0) continue;
            CHECK(section==&brows);
            ++moving;
            if (phone.Size2()>0 && up.Size2()==0 && down.Size2()==0)
            {
                ++phoneOnly;
                maxPhone=std::max(maxPhone,10.f*std::sqrt(phone.Size2()));
            }
        }
    }
    CHECK(phoneOnly>0 && moving<=brows.Rest.size());
    std::printf("%s,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%.5f\n",utug ? "utug":"tsarev",
        original.Index.size()/3,brows.Index.size()/3,original.Rest.size(),fixed.Rest.size(),
        brows.Rest.size(),moving,phoneOnly,maxPhone);
}
}
int main(int argc,char** argv)
try
{
    CHECK(argc==3);
    std::puts("actor,triangles,dynamic_triangles,vertices,static_vertices,dynamic_vertices,moving_vertices,phone_only,max_phone_only_mm");
    check(argv[1],true);
    check(argv[2],false);
    return std::fflush(stdout)==0 ? 0:1;
}
catch (const std::exception& e)
{
    std::fprintf(stderr,"%s\n",e.what());
    return 1;
}
