// c++ -std=c++20 -O2 Tests/FacePatch.cpp -o Saved/FacePatch
// Saved/FacePatch Data/runtime/utug.rig Content/PosadkaData/runtime/hero.rig
#include "../Source/Posadka35/PosadkaFacePatch.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <stdexcept>

namespace
{
using namespace PosadkaRig;
using PosadkaPortrait::Cross;
#define CHECK(x) do {if (!(x)) throw std::runtime_error("FacePatch.cpp "+std::to_string(__LINE__)+" " #x); } while(false)
Vec operator-(Vec a,Vec b) { return a+b*(-1.f); }

struct Triangle
{
    Vec p[3],edge[3],normal,lo,hi;
    int id;
    Triangle(const Section& s,size_t start,int index):id(index)
    {
        for (int i=0;i<3;++i) p[i]=s.Rest[s.Index[start+i]].P*1000;
        lo=hi=p[0];
        for (int i=0;i<3;++i)
        {
            edge[i]=p[(i+1)%3]-p[i];
            lo={std::min(lo.X,p[i].X),std::min(lo.Y,p[i].Y),std::min(lo.Z,p[i].Z)};
            hi={std::max(hi.X,p[i].X),std::max(hi.Y,p[i].Y),std::max(hi.Z,p[i].Z)};
        }
        normal=Cross(edge[0],edge[1]);
    }
    // A transverse intersection must straddle both planes and overlap
    // along all nine edge-pair axes. Coplanar and adjacent faces are omitted.
    bool crosses(const Triangle& other) const
    {
        if (lo.Y>other.hi.Y || hi.Y<other.lo.Y || lo.Z>other.hi.Z || hi.Z<other.lo.Z) return false;
        for (auto a:p) for (auto b:other.p) if ((a-b).Size2()==0) return false;
        const auto overlap=[&](Vec axis)
        {
            if (axis.Size2()==0) return true;
            const auto range=[&](const Triangle& t)
            {
                const float a=axis.Dot(t.p[0]-p[0]),b=axis.Dot(t.p[1]-p[0]),c=axis.Dot(t.p[2]-p[0]);
                return std::pair{std::min({a,b,c}),std::max({a,b,c})};
            };
            const auto a=range(*this),b=range(other);
            return std::min(a.second-b.first,b.second-a.first)>.0002f*std::sqrt(axis.Size2());
        };
        if (!overlap(normal) || !overlap(other.normal)) return false;
        for (auto a:edge) for (auto b:other.edge) if (!overlap(Cross(a,b))) return false;
        return true;
    }
};
using Hits=std::set<std::pair<int,int>>;
Hits contacts(const Section& face,const Section& teeth)
{
    std::vector<Triangle> patch;
    for (const Section* part:{&face,&teeth})
        for (size_t i=0;i<part->Index.size();i+=3)
        {
            Triangle tri(*part,i,part==&face ? int(i):-1-int(i));
            if (tri.lo.Y<=1644 && tri.hi.Y>=1530 && tri.hi.Z>=82 && tri.lo.X<=68 && tri.hi.X>=-68)
                patch.push_back(tri);
        }
    std::sort(patch.begin(),patch.end(),[](const auto& a,const auto& b){return a.lo.X<b.lo.X;});
    Hits found;
    for (auto i=patch.begin();i!=patch.end();++i)
        for (auto j=i+1;j!=patch.end() && j->lo.X<=i->hi.X;++j)
            if ((i->id>=0 || j->id>=0) && i->crosses(*j)) found.insert(std::minmax(i->id,j->id));
    return found;
}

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
        CHECK(area>.5f && orthogonal<.001f && !added);
        if (utug && !smile && !tension)
            CHECK(std::abs(rise(1470))<1.f && std::abs(rise(10670))<1.f);
        if (utug && !smile && tension==1)
            CHECK(rise(1470)<-1.5f && rise(10670)<-1.5f);
        if (utug && smile==1 && !tension)
            CHECK(rise(1470)>5.f && rise(10670)>7.f);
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
