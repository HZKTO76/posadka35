// Triangle pairs in the lips, cheek lining and mouth floor, in P35H millimetres.
#pragma once
#include "../Source/Posadka35/PosadkaPortrait.h"
#include <set>

namespace OralContacts
{
using namespace PosadkaRig;
using PosadkaPortrait::Cross;
inline Vec operator-(Vec a,Vec b) { return a+b*(-1.f); }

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
inline Hits contacts(const Section& face,const Section& teeth)
{
    std::vector<Triangle> patch;
    for (const Section* part:{&face,&teeth})
        for (size_t i=0;i<part->Index.size();i+=3)
        {
            Triangle tri(*part,i,part==&face ? int(i):-1-int(i));
            if (tri.lo.Y<=1644 && tri.hi.Y>=1530 && tri.hi.Z>=62 && tri.lo.X<=68 && tri.hi.X>=-68)
                patch.push_back(tri);
        }
    std::sort(patch.begin(),patch.end(),[](const auto& a,const auto& b){return a.lo.X<b.lo.X;});
    Hits found;
    for (auto i=patch.begin();i!=patch.end();++i)
        for (auto j=i+1;j!=patch.end() && j->lo.X<=i->hi.X;++j)
            if ((i->id>=0 || j->id>=0) && i->crosses(*j)) found.insert(std::minmax(i->id,j->id));
    return found;
}

}
