// From unreal/, see Tests/WaitingWear.sh. Export actual C++ skinning as WALK.
// WaitingWear DATA UTUG CLOTH [WALK.bin beat lead utug seconds slot [blend]]
// WaitingWear DATA UTUG CLOTH [--look-left|--look-right] checks both dialogue roles.
#include "../Source/Posadka35/PosadkaWaitingPose.h"
#include "../Source/Posadka35/PosadkaReunionLook.h"
#include "../Source/Posadka35/PosadkaFooting.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "../Source/Posadka35/PosadkaWardrobe.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaRig;
using Bones=std::array<float,27*12>;
using Library=PosadkaGait::Library;
using PosadkaReunion::Gesture::Get;
void check(bool ok,const char* reason) { if (!ok) throw std::runtime_error(reason); }
std::vector<uint8_t> read(const fs::path& path)
{
    std::ifstream input(path,std::ios::binary);
    if (!input) throw std::runtime_error(path.string());
    return {std::istreambuf_iterator<char>(input),{}};
}
template<typename T> void load(T& object,const fs::path& path)
{
    auto bytes=read(path);
    check(object.Load(bytes.data(),bytes.size()),"P35H/P35G");
}

struct Take
{
    int Beat;
    bool Lead,Utug;
    int Side=0;
    float pose(Bones& bones,const Library& gait,const Model& model,float time,float blend) const
    {
        const float idle=1.2f+time;
        auto layer=PosadkaDuoPose::State().Frame(idle,Utug,false);
        const auto act=Beat<4 ? PosadkaReunion::Perform:PosadkaWaiting::Perform;
        const auto hands=Beat<4 ? PosadkaReunion::Hands:PosadkaWaiting::Hands;
        act(Beat,Lead,Utug,time,blend,layer);
        if (Side) PosadkaReunion::Look(Lead,Utug,time,Side*.91f,Side*.14f,blend,layer,Beat,time);
        layer.Gaze(model,bones.data(),2.f);
        gait.Sample(idle,0,0,0,0,0,2.f,bones.data(),&layer.Posture);
        hands(Beat,Lead,Utug,time,blend,bones.data());
        return layer.Closed;
    }
};

void write(const fs::path& path,const Library& gait,const Model& model,const Section& body,
           Take take,float time,float blend)
{
    Bones bones;
    const auto closed=take.pose(bones,gait,model,time,blend);
    PosadkaFooting::Align(model,bones.data(),0,0,0);
    const auto head=Get(bones.data(),4);
    for (int i:{25,26})
    {
        auto* m=bones.data()+12*i;
        for (int j=0;j<4;++j)
        {
            const Vec x{m[j],m[j+4],m[j+8]};
            const Vec v=j<3 ? head.Rotate(x):head.Point(x);
            m[j]=v.X;m[j+4]=v.Y;m[j+8]=v.Z;
        }
    }
    std::ofstream out(path,std::ios::binary);
    out.write("WALK",4);
    for (int i=0;i<LayerCount;++i)
        Skin(i==Body ? body:model.Parts[i],bones.data(),closed,[&](size_t,Vec p,Vec n,Vec)
        {
            check(p.Valid(220) && std::abs(n.Size2()-1)<.0001f,"WALK vertex");
            out.write(reinterpret_cast<const char*>(&p),sizeof(p));
            out.write(reinterpret_cast<const char*>(&n),sizeof(n));
        });
    check(bool(out.flush()),"WALK output");
}

// Separate clothing charts by the armature. Each triangle gets the majority
// joint group of its vertices. The sleeve ends 87 mm above the elbow.
// Higher up, the intentional join with the torso is checked separately.
enum Part {LeftHand,RightHand,LeftSleeve,RightSleeve,LeftUpper,RightUpper,Panel,Count};
int region(const Vertex& v)
{
    const int joint=v.Joint[std::max_element(v.Weight,v.Weight+4)-v.Weight];
    const int side=v.P.X<0;
    if (joint>=21 || (joint>=5 && joint<=12))
    {
        if (joint>=21 || joint==8 || joint==12 || v.P.Y<.805f) return LeftHand+side;
        if (v.P.Y<=1.18f) return LeftSleeve+side;
        return LeftUpper+side;
    }
    if (v.P.Y>.86f && v.P.Y<1.535f) return Panel;
    return -1;
}

struct Box
{
    Vec A{3,3,3},B{-3,-3,-3};
    void grow(Vec p)
    {
        A={std::min(A.X,p.X),std::min(A.Y,p.Y),std::min(A.Z,p.Z)};
        B={std::max(B.X,p.X),std::max(B.Y,p.Y),std::max(B.Z,p.Z)};
    }
    bool meets(const Box& b) const
    {
        return A.X<=b.B.X && A.Y<=b.B.Y && A.Z<=b.B.Z &&
               B.X>=b.A.X && B.Y>=b.A.Y && B.Z>=b.A.Z;
    }
};
using PlanePoints=std::array<Vec,3>;
using Positions=std::vector<Vec>;

bool cuts(const PlanePoints& from,const PlanePoints& to)
{
    using PosadkaReunion::Gesture::Cross;
    const Vec u=to[1]+to[0]*(-1),v=to[2]+to[0]*(-1);
    const Vec normal=Cross(u,v);
    for (int i=0;i<3;++i)
    {
        const Vec a=from[i]+to[0]*(-1),b=from[(i+1)%3]+to[0]*(-1);
        const float da=a.Dot(normal),db=b.Dot(normal);
        if (da*db>=0) continue;
        const Vec hit=a+(b+a*(-1))*(da/(da-db));
        const float x=Cross(hit,v).Dot(normal),y=Cross(u,hit).Dot(normal);
        if (x>=0 && y>=0 && x+y<=normal.Size2()) return true;
    }
    return false;
}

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

bool crosses(const Positions& v,const Tree& a,const Tree& b,int i=0,int j=0)
{
    const auto& x=a.nodes[i];const auto& y=b.nodes[j];
    if (!x.bounds.meets(y.bounds)) return false;
    if (!x.leaf() && (y.leaf() || x.end-x.begin>=y.end-y.begin))
        return crosses(v,a,b,x.left,j) || crosses(v,a,b,x.right,j);
    if (!y.leaf()) return crosses(v,a,b,i,y.left) || crosses(v,a,b,i,y.right);
    for (int u=x.begin;u<x.end;++u)
    {
        const auto& f=a.items[u];
        const auto box=f.bounds(v);
        if (!box.meets(y.bounds)) continue;
        for (int w=y.begin;w<y.end;++w)
        {
            const auto& g=b.items[w];
            if (!box.meets(g.bounds(v))) continue;
            const auto one=f.points(v),two=g.points(v);
            if (cuts(one,two) || cuts(two,one)) return true;
        }
    }
    return false;
}
struct Mesh
{
    Tree parts[Count];
    Positions pos;
    std::vector<int> used;
    explicit Mesh(const Section& body)
    {
        for (auto& v:body.Rest) pos.push_back(v.P);
        std::vector<bool> referenced(pos.size());
        for (size_t i=0;i<body.Index.size();i+=3)
        {
            int a=body.Index[i],b=body.Index[i+1],c=body.Index[i+2];
            const int j=region(body.Rest[a]),k=region(body.Rest[b]),l=region(body.Rest[c]);
            const int id=(j==k || j==l) ? j:k;
            if (id<0) continue;
            parts[id].items.push_back({a,b,c});
            referenced[a]=referenced[b]=referenced[c]=true;
        }
        for (size_t i=0;i<pos.size();++i)
            if (referenced[i]) used.push_back(int(i));
        for (auto& t:parts)
        {
            check(!t.items.empty(),"unclassified body");
            t.build(pos,0,int(t.items.size()));
        }
    }

    void update(const Bones& bones,const Section& body)
    {
        for (int i:used)
        {
            auto& v=body.Rest[i];
            pos[i]=Bone(bones.data(),v).Point(v.P);
        }
        for (auto& part:parts) part.update(pos);
    }
};

// Support planes of the face, hair, lashes and eyewear in head space.
// The neck below the chin belongs to the garment attachment, not this test.
struct Crown
{
    std::array<Vec,7> normal{{{0,-1,0},{-1,0,0},{1,0,0},{0,0,1},
                             {-.78f,.4f,.46f},{-.615f,.788f,0},{0,1,0}}};
    std::array<float,7> limit;
    explicit Crown(const Model& model)
    {
        limit.fill(-3.f);
        for (const auto layer:{Face,Hair,Lashes,Glasses})
            for (const auto& v:model.Parts[layer].Rest)
                if (v.P.Y>1.525f)
                    for (size_t i=0;i<normal.size();++i)
                        limit[i]=std::max(limit[i],normal[i].Dot(v.P));
    }
    Crown moved(const Transform& head) const
    {
        auto world=*this;
        for (size_t i=0;i<normal.size();++i)
        {
            world.normal[i]=head.Rotate(normal[i]);
            world.limit[i]+=head.Point({}).Dot(world.normal[i]);
        }
        return world;
    }
    bool clear(const Positions& v,const Tree& tree,int index=0) const
    {
        const auto& node=tree.nodes[index];
        const Vec a=node.bounds.A,b=node.bounds.B;
        for (size_t k=0;k<normal.size();++k)
        {
            const Vec n=normal[k];
            if (n.Dot({n.X>0 ? a.X:b.X,n.Y>0 ? a.Y:b.Y,n.Z>0 ? a.Z:b.Z})>limit[k]) return true;
        }
        if (!node.leaf()) return clear(v,tree,node.left) && clear(v,tree,node.right);
        for (int i=node.begin;i<node.end;++i)
        {
            const auto p=tree.items[i].points(v);
            bool safe=false;
            for (size_t k=0;k<normal.size();++k)
            {
                const Vec n=normal[k];
                if (std::min({p[0].Dot(n),p[1].Dot(n),p[2].Dot(n)})>limit[k]) {safe=true;break;}
            }
            if (!safe) return false;
        }
        return true;
    }
};

// Check each distinct time at the highest rate. Lower-rate frames coincide
// exactly, verified using every bone matrix, including both eyes.
int issues=0;
void audit(const Library& gait,const Model& model,const Section& body,bool utug,int slot,int direction)
{
    Mesh mesh(body);
    const Crown crown(model);
    for (int beat=0;beat<6;++beat) for (bool lead:{false,true})
    {
        const Take take{beat,lead,utug,direction};
        int hand=0,arm=0,coat=0,head=0,open=0,samples=0;
        float wrist=0;
        const auto test=[&](const Bones& bones)
        {
            mesh.update(bones,body);
            const auto bounds=crown.moved(Get(bones.data(),4));
            bool clipping=false,clothing=false,face=false;
            for (int i=0;i<4;++i)
            {
                if (!bounds.clear(mesh.pos,mesh.parts[i])) face=true;
                if (crosses(mesh.pos,mesh.parts[i],mesh.parts[Panel])) clothing=true;
                for (int j=i+1;j<Panel;++j)
                {
                    if (i%2==j%2 || j==RightHand) continue;
                    if (crosses(mesh.pos,mesh.parts[i],mesh.parts[j])) clipping=true;
                }
            }
            hand+=crosses(mesh.pos,mesh.parts[LeftHand],mesh.parts[RightHand]);
            arm+=clipping;
            coat+=clothing;
            head+=face;
            // The two sleeve caps must still meet the torso at the armholes.
            for (int side:{LeftUpper,RightUpper})
                if (!crosses(mesh.pos,mesh.parts[side],mesh.parts[Panel])) ++open;
            for (int j:{7,11})
            {
                const auto h=Get(bones.data(),j).Rotate({0,1,0});
                const auto f=Get(bones.data(),j-1).Rotate({0,1,0});
                wrist=std::max(wrist,std::acos(std::clamp(h.Dot(f),-1.f,1.f)));
            }
            ++samples;
        };
        std::vector<Bones> full(721);
        for (int hz:{120,60,30})
            for (int frame=0;frame<=6*hz;++frame)
            {
                Bones b;
                take.pose(b,gait,model,float(frame)/hz,1);
                auto& ref=full[frame*120/hz];
                if (hz==120) {ref=b;test(b);}
                else check(b==ref,"pose diverged at shared timestamp");
            }
        for (int frame=0;frame<60;++frame)
        {
            Bones b;
            take.pose(b,gait,model,float(frame)/10,.5f);
            test(b);
        }
        std::cout<<utug<<','<<slot<<','<<beat<<','<<lead<<','<<samples<<','<<hand<<','<<arm<<','
                 <<coat<<','<<head<<','<<open<<','<<wrist*57.29578f<<std::endl;
        if (hand || arm || coat || head || open || wrist>.8f) ++issues;
    }
}
}
int main(int argc,char** argv)
{
    int direction=0;
    if (argc==5)
    {
        if (std::string(argv[4])=="--look-left") direction=-1;
        else if (std::string(argv[4])=="--look-right") direction=1;
        else return 2;
    }
    else if (argc!=4 && argc!=10 && argc!=11) return 2;
    const bool exporting=argc>=10;
    if (exporting)
    {
        const auto t=std::stof(argv[8]);
        if (std::stoi(argv[5])<0 || std::stoi(argv[5])>=6 || !(t>=0 && t<=6) ||
            std::stoi(argv[9])<1 || std::stoi(argv[9])>3) return 2;
        for (int i:{6,7,10})
            if (i<argc && std::string(argv[i])!="0" && std::string(argv[i])!="1") return 2;
    }
    if (!exporting) std::cout<<"utug,slot,beat,new_lead,samples,hands,sleeves,torso,head,open_caps,wrist_deg\n";
    Library gait;
    load(gait,fs::path(argv[1])/"runtime/hero.gait");
    for (bool utug:{false,true})
    {
        if (exporting && std::stoi(argv[7])!=int(utug)) continue;
        Model model;
        const std::string role=utug ? "utug":"hero";
        load(model,fs::path(argv[utug ? 2:1])/"runtime"/(role+".rig"));
        check(PosadkaUtug::IsWitness(model)==utug,"incorrect actor");
        if (!utug) check(PosadkaPortrait::Fit(model) && PosadkaScalp::Fit(model),"hero topology");
        for (int slot=1;slot<=3;++slot)
        {
            if (exporting && std::stoi(argv[9])!=slot) continue;
            Section body;
            const auto packet=read(fs::path(argv[3])/role/std::to_string(slot)/"body.wear");
            check(PosadkaWardrobe::Read(body,utug,slot,packet.data(),packet.size()),"wear packet");
            if (exporting)
            {
                write(argv[4],gait,model,body,{std::stoi(argv[5]),bool(std::stoi(argv[6])),utug},
                      std::stof(argv[8]),argc==11 ? std::stof(argv[10]):1.f);
                return 0;
            }
            audit(gait,model,body,utug,slot,direction);
        }
    }
    if (issues) std::cerr<<issues<<" failing outfit/gesture runs\n";
    return exporting ? 2:int(issues!=0);
}
