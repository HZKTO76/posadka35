// c++ -std=c++20 -O2 Tests/RescueContact.cpp -o Saved/RescueContact
// Saved/RescueContact Content/PosadkaData/runtime/kasper_melange.rig
// Melange Body skin against both generated sections of the mixing desk.
#include "../Source/Posadka35/PosadkaRescuePose.h"
#include "../Source/Posadka35/PosadkaSoundDesk.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>

namespace
{
using namespace PosadkaStory::Rescue;
using namespace PosadkaRig;
namespace Desk=PosadkaStory::SoundDesk;
#define CHECK(x) do { if (!(x)) throw std::runtime_error("RescueContact.cpp "+std::to_string(__LINE__)+" " #x); } while(false)

Vec operator-(Vec a,Vec b) {return a+b*(-1);}
float distance(Vec a,Vec b) {return std::sqrt((a-b).Size2());}
Vec point(const Desk::Mesh& m,size_t i)
{
    const auto& p=m.Vertices[m.Indices[i]].Position;
    return Fader+Vec{p[0],p[1],p[2]};
}

struct Box
{
    Vec lo{999,999,999},hi{-999,-999,-999};
    void add(Vec p)
    {
        lo={std::min(lo.X,p.X),std::min(lo.Y,p.Y),std::min(lo.Z,p.Z)};
        hi={std::max(hi.X,p.X),std::max(hi.Y,p.Y),std::max(hi.Z,p.Z)};
    }
    // Conservative signed separation. Positive on any axis guarantees
    // separation of the entire faces, including the edges between vertices.
    float gap(const Box& b) const
    {
        return std::max({b.lo.X-hi.X,lo.X-b.hi.X,b.lo.Y-hi.Y,lo.Y-b.hi.Y,b.lo.Z-hi.Z,lo.Z-b.hi.Z});
    }
};

struct Surface
{
    Box all;
    std::map<std::array<int,3>,Box> regions;
    explicit Surface(const Desk::Mesh& mesh)
    {
        CHECK(!mesh.Indices.empty() && mesh.Indices.size()%3==0);
        for (size_t i=0;i<mesh.Indices.size();i+=3)
        {
            const auto a=point(mesh,i),b=point(mesh,i+1),c=point(mesh,i+2);
            const auto centre=(a+b+c)*(1.f/3.f);
            auto& cell=regions[{int(centre.X/4),int(centre.Y/4),int(centre.Z)}];
            for (auto v:{a,b,c}) { cell.add(v); all.add(v); }
        }
    }
    void measure(const Box& face,float& closest) const
    {
        if (all.gap(face)>=closest) return;
        for (const auto& region:regions) closest=std::min(closest,region.second.gap(face));
    }
};

// Cast vertically at the actual fingertip. Verify the top face rather than
// just comparing the hand to the IK target (which also drives the animation).
float surfaceZ(const Desk::Mesh& cap,Vec finger)
{
    float best=-999;
    for (size_t i=0;i<cap.Indices.size();i+=3)
    {
        const Vec a=point(cap,i),u=point(cap,i+1)-a,v=point(cap,i+2)-a,w=finger-a;
        const float det=Cross(u,v).Z;
        if (std::abs(det)<1.e-8f) continue;
        const float x=Cross(w,v).Z/det,y=Cross(u,w).Z/det;
        if (x>=-1.e-5f && y>=-1.e-5f && x+y<=1.00001f)
            best=std::max(best,a.Z+u.Z*x+v.Z*y);
    }
    return best;
}

void sweep(const Model& rig,size_t pad,const Surface& desk,int hz,bool called)
{
    const auto& body=rig.Parts[Body];
    std::vector<Vec> skin(body.Rest.size());
    float upperError=0,lowerError=0,seam=0,tipError=0,capError=0;
    float deskGap=99,sliderGap=99,first=0,last=0;
    int contacts=0;
    const int frames=4*hz;
    for (int frame=0;frame<frames;++frame)
    {
        const double t=12.+double(frame)/hz;
        float bones[27*12];
        const auto blink=Pose(rig,bones,t,called);
        const auto joint=[&](int id,Vec rest)
        {
            Transform tr;
            std::memcpy(tr.M,bones+id*12,sizeof(tr.M));
            return tr.Point(Vec{-rest.Y,rest.Z,rest.X}*.01f).UE(100);
        };
        const auto shoulder=joint(9,Shoulder),elbow=joint(9,Elbow),wrist=joint(10,Wrist);
        upperError=std::max(upperError,std::abs(distance(shoulder,elbow)-distance(Shoulder,Elbow)));
        lowerError=std::max(lowerError,std::abs(distance(elbow,wrist)-distance(Elbow,Wrist)));
        seam=std::max({seam,distance(shoulder,Shoulder),distance(elbow,joint(10,Elbow)),distance(wrist,joint(11,Wrist))});
        Skin(body,bones,blink,[&](size_t i,Vec p,Vec,Vec){ CHECK(p.Valid(300)); skin[i]=p; });
        const auto mesh=Desk::BuildMoving(Slide(t));
        const Surface cap(mesh);
        for (size_t i=0;i<body.Index.size();i+=3)
        {
            Box face;
            for (int k=0;k<3;++k) face.add(skin[body.Index[i+k]]);
            desk.measure(face,deskGap);
            cap.measure(face,sliderGap);
        }
        if (t>=13.10 && t<=13.76)
        {
            const auto finger=skin[pad];
            if (!contacts++) first=finger.X;
            last=finger.X;
            tipError=std::max(tipError,distance(finger,Knob(t)));
            capError=std::max(capError,std::abs(surfaceZ(mesh,finger)-finger.Z));
        }
    }
    std::printf("%d,%d,%d,%d,%.5f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f\n",hz,int(called),frames,contacts,
        10*(first-last),10*upperError,10*lowerError,10*seam,10*tipError,10*capError,10*deskGap,10*sliderGap);
    CHECK(contacts>0 && std::abs(first-last-6)<.0001f);
    CHECK(upperError<.0001f && lowerError<.0001f && seam<.0001f);
    CHECK(tipError<.0001f && capError<.0001f);
    CHECK(deskGap>0 && sliderGap>=-.0001f);
}
}

int main(int argc,char** argv)
try
{
    CHECK(argc==2);
    std::ifstream in(argv[1],std::ios::binary);
    CHECK(in);
    const std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(in),{}};
    Model rig;
    CHECK(rig.Load(bytes.data(),bytes.size()));
    const auto& rest=rig.Parts[Body].Rest;
    const auto gap=[](const Vertex& v){ return distance(v.P.UE(100),Pad); };
    const auto tip=std::min_element(rest.begin(),rest.end(),[&](const Vertex& a,const Vertex& b){return gap(a)<gap(b);});
    CHECK(tip!=rest.end() && gap(*tip)<.0001f);
    const auto pad=size_t(tip-rest.begin());
    const auto& indices=rig.Parts[Body].Index;
    CHECK(std::find(indices.begin(),indices.end(),int32_t(pad))!=indices.end());
    const Surface desk(Desk::BuildStatic());
    std::puts("hz,called,frames,contact_frames,travel_mm,upper_error_mm,lower_error_mm,joint_error_mm,target_error_mm,cap_error_mm,desk_bound_mm,slider_bound_mm");
    for (int hz:{30,60,120}) for (bool called:{false,true}) sweep(rig,pad,desk,hz,called);
    return std::fflush(stdout)==0 ? 0:1;
}
catch (const std::exception& e)
{
    std::fprintf(stderr,"%s\n",e.what());
    return 1;
}
