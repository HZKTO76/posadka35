// EncoreReach DATA UTUG WARD [--solo]. По расстояниям между треугольниками в см UE.
// В таблице нижние оценки просветов до 40 мм. Ноль требует проверки.
#include "PosadkaEncorePose.h"
#ifndef P35_BEFORE_ACTING
#include "PosadkaFingers.h"
#endif
#include "PosadkaEncoreTrim.h"
#include "PosadkaWardrobe.h"
#include "PosadkaDelivery.h"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <cstdio>
#include <string_view>
#include <cassert>
namespace
{
using namespace PosadkaRig;
using PosadkaFirst::Get;
using Mesh=PosadkaStory::Handset::Mesh;
std::vector<unsigned char> Read(const std::filesystem::path& File)
{
    std::ifstream In(File,std::ios::binary);
    assert(In);
    return {std::istreambuf_iterator<char>(In),{}};
}
struct Box
{
    Vec A{300,300,300},B{-300,-300,-300};
    void grow(Vec p)
    {
        A={std::min(A.X,p.X),std::min(A.Y,p.Y),std::min(A.Z,p.Z)};
        B={std::max(B.X,p.X),std::max(B.Y,p.Y),std::max(B.Z,p.Z)};
    }
};
using PlanePoints=std::array<Vec,3>;
using Positions=std::vector<Vec>;


struct FaceIndex
{
    int I,J,K;
    PlanePoints points(const Positions& v) const {return {v[I],v[J],v[K]};}
    Box bounds(const Positions& v) const
    {
        Box b;
        b.grow(v[I]);b.grow(v[J]);b.grow(v[K]);
        return b;
    }
};

struct Tree
{
    struct Node
    {
        int begin,end,left=-1,right=-1;
        Box bounds{};
        bool leaf() const {return left<0;}
    };
    std::vector<FaceIndex> items;
    std::vector<Node> nodes;

    int build(const Positions& v,int begin,int end)
    {
        const int index=int(nodes.size());
        nodes.push_back({begin,end});
        if (end-begin<=12) return index;
        Box b;
        for (int i=begin;i<end;++i) b.grow(v[items[i].I]);
        const Vec d=b.B+b.A*(-1);
        const auto value=[&](FaceIndex f)
        {
            const Vec p=v[f.I]+v[f.J]+v[f.K];
            if (d.X>d.Y && d.X>d.Z) return p.X;
            return d.Y>d.Z ? p.Y:p.Z;
        };
        int mid=(begin+end)/2;
        std::nth_element(items.begin()+begin,items.begin()+mid,items.begin()+end,
            [&](FaceIndex a,FaceIndex c){return value(a)<value(c);});
        nodes[index].left=build(v,begin,mid);
        nodes[index].right=build(v,mid,end);
        return index;
    }
    void update(const Positions& v)
    {
        for (auto it=nodes.rbegin();it!=nodes.rend();++it)
        {
            auto& n=*it;
            Box b;
            if (n.leaf())
                for (int i=n.begin;i<n.end;++i)
                {
                    const auto& f=items[i];
                    b.grow(v[f.I]);b.grow(v[f.J]);b.grow(v[f.K]);
                }
            else
            {
                b=nodes[n.left].bounds;
                const auto& other=nodes[n.right].bounds;
                b.grow(other.A);b.grow(other.B);
            }
            n.bounds=b;
        }
    }
};

float gap(const Box& a,const Box& b)
{
    const auto u=a.A+b.B*(-1),v=b.A+a.B*(-1);
    return std::max({0.f,u.X,u.Y,u.Z,v.X,v.Y,v.Z});
}
// Оси обеих граней и пары рёбер. Дополнительно проверяем копланарные лица.
float bound(const PlanePoints& a,const PlanePoints& b,float d)
{
    using PosadkaReunion::Gesture::Cross;
    const auto axis=[&](Vec p)
    {
        p=p.Unit();
        const auto project=[&](const auto& tri)
        {
            const auto x=p.Dot(tri[0]),y=p.Dot(tri[1]),z=p.Dot(tri[2]);
            return std::pair{std::min({x,y,z}),std::max({x,y,z})};
        };
        const auto x=project(a),y=project(b);
        d=std::max({d,x.first-y.second,y.first-x.second});
    };
    for (const auto& f:{a,b})
    {
        const Vec n=Cross(f[1]+f[0]*(-1),f[2]+f[0]*(-1));
        axis(n);
        for(int i=0;i<3;++i) axis(Cross(n,f[i]+f[(i+1)%3]*(-1)));
    }
    for(int i=0;i<3;++i) for(int j=0;j<3;++j)
        axis(Cross(a[i]+a[(i+1)%3]*(-1),b[j]+b[(j+1)%3]*(-1)));
    return d;
}
void closest(const Positions& v,const Tree& a,const Tree& b,float& best,int i=0,int j=0)
{
    const auto& x=a.nodes[i];const auto& y=b.nodes[j];
    if (gap(x.bounds,y.bounds)>=best) return;
    if (!x.leaf() && (y.leaf() || x.end-x.begin>=y.end-y.begin))
    {
        closest(v,a,b,best,x.left,j);
        closest(v,a,b,best,x.right,j);
    }
    else if (!y.leaf())
    {
        closest(v,a,b,best,i,y.left);
        closest(v,a,b,best,i,y.right);
    }
    else for (int k=x.begin;k<x.end;++k)
    {
        const auto& f=a.items[k];
        const auto box=f.bounds(v);
        if (gap(box,y.bounds)>=best) continue;
        for (int l=y.begin;l<y.end;++l)
        {
            const auto& g=b.items[l];
            const auto d=gap(box,g.bounds(v));
            if (d<best) best=std::min(best,bound(f.points(v),g.points(v),d));
        }
    }
}
enum Region {Hand,Arm,Upper,Head,Band,Cape,Wire,BodyPanel,Count};
int region(const Vertex& p,bool Right)
{
    const int k=p.Joint[std::max_element(p.Weight,p.Weight+4)-p.Weight];
    const int A=Right ? 9:5;
    if (k==A+2 || k==A+3 || k==21+int(Right) || k==23+int(Right)) return Hand;
    if (k==A+1 || (k==A && p.P.Y<1.093f)) return Arm;
    if (k==A) return Upper;
    return k<=4 || (k>=13 && k<=20) ? BodyPanel:-1;
}
struct Report {float Min=4;int Tick=0,Hits=0;};
}
int main(int argc,char** argv)
{
#ifdef P35_BEFORE_ACTING
    assert(argc==5 && std::string_view(argv[4])=="--baseline");
    constexpr bool Solo=false;
#else
    const bool Solo=argc==5 && std::string_view(argv[4])=="--solo";
    assert(argc==4 || Solo);
#endif
    namespace fs=std::filesystem;
    PosadkaGait::Library gait;
    Model rig;
    const auto load=[](auto& obj,const fs::path& f)
    {
        const auto data=Read(f);
        assert(obj.Load(data.data(),data.size()));
    };
    load(gait,fs::path(argv[1])/"runtime/hero.gait");
    load(rig,fs::path(argv[2])/"runtime/utug.rig");
    const auto suit=Read(fs::path(argv[3])/"runtime/wardrobe/utug_1.wear");
    assert(PosadkaWardrobe::Read(rig.Parts[Body],true,1,suit.data(),suit.size()));
    const auto band=PosadkaEncore::Headwear(),cape=PosadkaEncore::Cape();
    const auto& rest=PosadkaEncore::TrimRest();
    std::puts("hz,side,member,object,gap_floor_mm,at_s,hits");
    bool clear=true;
    for (bool right:{false,true})
    {
        Tree tree[Count];
        Positions p;
        Report results[3][3][Count]{};
        auto face=rig.Parts[Face];
        PosadkaFace::Patch patch;
        patch.Prepare(face,true);
        // Обе версии совпадают до последней реплики (EncoreActing).
        const int start=Solo ? 14*120:0;
        for (int tick=start;tick<=1920;++tick)
        {
            const bool first=tick==start;
            p.clear();
            const auto add=[&](const auto& mesh,auto type)
            {
                const int base=int(p.size());
                if (!first) return;
                for (size_t k=0;k<mesh.size();k+=3)
                {
                    const int i=mesh[k],j=mesh[k+1],l=mesh[k+2];
                    const int r=type(i),s=type(j),u=type(l);
                    const int part=r==s || r==u ? r:s;
                    if (part>=0) tree[part].items.push_back({base+i,base+j,base+l});
                }
            };
            float bones[324]{};
            const float t=tick/120.f;
#ifdef P35_BEFORE_ACTING
            const float blink=PosadkaEncore::Pose(true,t,gait,rig,bones);
            const auto cue=PosadkaFace::Recording(true,true,t,0.f);
#else
            const float blink=PosadkaEncore::Pose(true,t,gait,rig,bones,Solo);
            const auto cue=PosadkaFace::Recording(true,true,t,0.f,Solo);
            const PosadkaEncore::Fingers Digits(true,t,bones);
#endif
            face=rig.Parts[Face];
            patch.Apply(face,cue.Smile,cue.Tension,cue.Jaw,cue.Round);
            const auto head=Get(bones,4);
            for (auto l:{Body,Face,Hair})
            {
                const auto& layer=l==Face ? face:rig.Parts[l];
                add(layer.Index,[&](int i){return l==Body ? region(layer.Rest[i],right):int(Head);});
                Skin(layer,bones,cue.Lids(blink),[&](size_t k,Vec pos,Vec,Vec)
                {
#ifndef P35_BEFORE_ACTING
                    if (l==Body) Digits.Apply(layer.Rest[k],pos);
#endif
                    if (l!=Body)
                    {
                        Vec d{};
                        PosadkaFace::Brow(layer.Rest[k],d,cue.Brow,true);
                        pos=pos+head.Rotate({-d.Y,d.Z,d.X}).UE();
                    }
                    p.push_back(pos);
                });
            }
            const auto attach=[&](const Mesh& m,int joint,int part)
            {
                add(m.Indices,[&](int k){return part==Wire && size_t(k)>=rest.WireCount ? int(Cape):part;});
                const auto b=Get(bones,joint);
                for (const auto& v:m.Vertices)
                {
                    auto q=v.Position;
                    p.push_back(b.Point(Vec{-q[1],q[2],q[0]}*.01f).UE(100));
                }
            };
            attach(band,4,Band);
            attach(cape,2,Cape);
            attach(PosadkaEncore::Trim(bones,t),2,Wire);
            for (auto& q:tree)
            {
                assert(!q.items.empty());
                if (first) q.build(p,0,int(q.items.size()));
                q.update(p);
            }
            for(int i=Hand;i<=Upper;++i) for (int j=Head;j<Count;++j)
            {
                if (i==Upper && j==BodyPanel) continue; // общий шов на плече
                float d=4;
                closest(p,tree[i],tree[j],d);
                for (int f=0;f<3;++f) if (tick%(4>>f)==0)
                {
                    auto& r=results[f][i][j];
                    if(d<r.Min) {r.Min=d;r.Tick=tick;}
                    r.Hits+=d==0;
                }
            }
        }
        constexpr const char* name[]={"hand","forearm","upper","face_hair","band","cape","wire","torso"};
        for(int f=0;f<3;++f) for(int i=Hand;i<=Upper;++i) for (int j=Head;j<Count;++j)
        {
            if (i==Upper && j==BodyPanel) continue;
            const auto& r=results[f][i][j];
            std::printf("%d,%s,%s,%s,%.4f,%.4f,%d\n",30<<f,right ? "right":"left",name[i],name[j],10*r.Min,r.Tick/120.,r.Hits);
            if (r.Hits) clear=false;
        }
    }
#ifdef P35_BEFORE_ACTING
    assert(!clear);
#else
    assert(clear);
#endif
}
