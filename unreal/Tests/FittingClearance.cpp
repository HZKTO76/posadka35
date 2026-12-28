// После RimFittings: Saved/FittingClearance Saved/Valve/bake/marked > Saved/Clearance.csv
// В локальных см. Ось Y зеркалим наружу, общий масштаб колеса сохраняет пересечения.
#include "ReleaseMesh.h"
#include <cstdio>
#include <numbers>

namespace
{
using namespace ReleaseMesh;
constexpr double Pi=std::numbers::pi;
double Smooth(double A,double B,double X)
{
    const double T=std::clamp((X-A)/(B-A),0.,1.);
    return T*T*(3.-2.*T);
}

struct Fold
{
    double Depth,Axis,Arc;
    double At(double Phase) const
    {
        if (Depth==0.) return 0.;
        return Depth*(1.-Smooth(0.,Arc,std::abs(std::remainder(Phase-Axis,2.*Pi))));
    }
};

// WHEEL_CONTACT. Одна жёсткая трансляция для всех вершин детали.
Point Shift(int Tag,double Phase,Fold Bend)
{
    const double D=Bend.At(Phase);
    double S=(Tag==2 || Tag==29 ? .915 : .82)*D,Y=0.;
    if (Tag==1 || Tag==27 || Tag==28)
    {
        const double Extra=std::min(D,.34)*(1.-Smooth(.90,1.55,D));
        S=std::min(1.06*D+Extra,Tag==27 ? 1.55 : 1.76);
        Y=Tag==27 ? .85*D : Tag==28 ? .68*D : .53*D+.50*Smooth(1.55,1.75,D);
    }
    return {-S*std::cos(Phase),-Y,-S*std::sin(Phase)};
}

struct Triangle
{
    Face Shape;
    Box Bounds;
    explicit Triangle(Face F):Shape(F),Bounds{F.A,F.A} { Bounds.Add(F.B); Bounds.Add(F.C); }
    bool Cuts(const Triangle& T) const
    {
        return Bounds.Overlaps(T.Bounds) && Shape.Crosses(T.Shape);
    }
};
struct Results { int Valves=0,Studs=0,Cases=0,Detached=0,Pierced=0,Notches=0; };

void Check(const fs::path& Path,Results& Sum)
{
    const auto Raw=Read(Path);
    const auto Name=Path.stem().string();
    std::vector<PosadkaBake::FSection> Parts;
    if (Parse(Raw,Parts) || Parts.size()!=3 || Parts[2].Material!=1) throw std::runtime_error(Name);
    const double Side=Name.ends_with("_r") ? 1. : -1.;
    const bool Custom=Name.starts_with("mod_");
    std::vector<Face> Mount[30],Lip,Cover;
    double F=0.;
    const auto Radius=[](Point P){ return std::hypot(P.X,P.Z); };
    for (const auto& S:{Parts[1],Parts[2]})
        for (unsigned I=0;I<S.NumIndices;I+=3)
        {
            const auto Get=[&](unsigned J)
            {
                const auto V=S.Vertex(S.IndexAt(I+J));
                return Point{V.Position[0],Side*V.Position[1],V.Position[2]};
            };
            const Face T{Get(0),Get(1),Get(2)};
            if (S.Material==1)
            {
                const auto K=S.Vertex(S.IndexAt(I)).Color[3];
                if (K==30) { Cover.push_back(T);continue; }
                if (K>30) throw std::runtime_error(Name+" / unmarked");
                if (K) Mount[K].push_back(T);
            }
            else
            {
                Lip.push_back(T);
                F=std::max({F,Radius(T.A),Radius(T.B),Radius(T.C)});
            }
        }
    F=std::round(F*100.)*.01;
    for (int K=1;K<30;++K) if (!Mount[K].empty())
    {
        const bool Stud=K>=3 && K<=26;
        if (Stud) ++Sum.Studs; else ++Sum.Valves;
        const double Phase=Stud ? (K-3)*Pi/12. : K==29 ? (Side>0 ? -7. : -1.)*Pi/8. :
            K==2 ? (Side>0 ? .52-Pi : -.52) : Side>0 ? 2. : Pi-2.;
        const Point Ray{std::cos(Phase),0.,std::sin(Phase)},Tangent{-Ray.Z,0.,Ray.X};
        std::vector<Face> Inner,Outer;
        for (auto M:Lip)
        {
            // Смещение металла направлено строго по радиусу. Фурнитура уже 1,13 см.
            const double A=M.A.Dot(Tangent),B=M.B.Dot(Tangent),C=M.C.Dot(Tangent);
            const double Lo=std::min({M.A.Y,M.B.Y,M.C.Y}),Hi=std::max({M.A.Y,M.B.Y,M.C.Y});
            if (Hi<3. || std::min({A,B,C})>1. || std::max({A,B,C})< -1. || M.A.Dot(Ray)<F-6.) continue;
            const double R=std::min({Radius(M.A),Radius(M.B),Radius(M.C)});
            // Наружная цилиндрическая стенка под бортом шины и внутренняя посадка.
            if (R>F-.201 && Hi<=(Custom ? 8.601 : 7.526) && Hi-Lo>1.e-6) Outer.push_back(M);
            else if (R>F-4.5) Inner.push_back(M);
        }
        if (Inner.empty() || Outer.empty()) throw std::runtime_error(Name+" / lip");
        std::vector<Face> Notch;
        for (auto T:Cover)
        {
            const double A=T.A.Dot(Tangent),B=T.B.Dot(Tangent),C=T.C.Dot(Tangent);
            if (std::min({A,B,C})<=1. && std::max({A,B,C})>=-1. &&
                std::max({T.A.Dot(Ray),T.B.Dot(Ray),T.C.Dot(Ray)})>=F-4.) Notch.push_back(T);
        }
        const auto Trial=[&](Fold Bend)
        {
            const auto Delta=Shift(K,Phase,Bend);
            const auto Deform=[&](Point P)
            {
                const double R=Radius(P);
                const double D=Bend.At(std::atan2(P.Z,P.X))*Smooth(5.4,7.2,P.Y)*Smooth(F-4.5,F-.5,R);
                return Point{P.X*(1.-D/R),P.Y,P.Z*(1.-D/R)};
            };
            std::vector<Triangle> Moved;
            for (auto H:Mount[K]) Moved.emplace_back(Face{H.A+Delta,H.B+Delta,H.C+Delta});
            if (!Notch.empty())
            {
                const auto Flex=[&](Point P)
                {
                    const double R=Radius(P);
                    if (R<=8.) return P;
                    const double Angle=std::atan2(P.Z,P.X);
                    const double U=std::min(1.,std::abs(std::remainder(Angle-Bend.Axis,2.*Pi))/1.40);
                    const double D=Bend.Depth*(1.-U)*(1.-U)*(1.-U)*(1.+3.*U);
                    const double Gain=1.-Smooth(8.,16.3,R)*2.*D/(1.+.48*D)/R;
                    return Point{P.X*Gain,P.Y,P.Z*Gain};
                };
                ++Sum.Notches;
                for (auto M:Notch)
                {
                    const Triangle Panel({Flex(M.A),Flex(M.B),Flex(M.C)});
                    for (const auto& T:Moved) if (T.Cuts(Panel)) throw std::runtime_error(Name+" / notch");
                }
            }
            int Seat=0,Leaks=0,Shaft=0,Cap=0;
            for (auto Layer:{&Outer,&Inner}) for (auto M:*Layer)
            {
                const Triangle Sheet({Deform(M.A),Deform(M.B),Deform(M.C)});
                for (const auto& T:Moved) if (T.Cuts(Sheet))
                {
                    // Высоты исходных ярусов WheelTrim::Valve. Винт и сменный вентиль
                    // крепятся непосредственно в полке. Подсчитываем пары треугольников.
                    const double Top=T.Bounds.Hi.Y-Delta.Y;
                    if (Layer==&Outer) ++Leaks;
                    else if (Custom || Top<6.251) ++Seat;
                    else if (Top<7.861) ++Shaft;
                    else ++Cap;
                }
            }
            ++Sum.Cases;
            Sum.Detached+=Seat==0;
            Sum.Pierced+=Leaks!=0;
            std::printf("%s,%d,%.7f,%.7f,%.7f,%.7f,%.6f,%.6f,%d,%d,%d,%d\n",
                Name.c_str(),K,Phase,Bend.Depth,Bend.Axis,Bend.Arc,-10.*Delta.Dot(Ray),-10.*Delta.Y,Seat,Leaks,Shaft,Cap);
        };
        Trial({});
        Trial(Custom ? Fold{1.447697997,-2.621675253,.7607895732} : Fold{1.549845934,1.999998569,.7726075649});
        for (double D:{.4,.6,.8,1.,1.2,1.4,1.5,1.55,1.6,1.65,1.7,1.75,1.8})
            for (double Q:{-.4,-.25,-.1,-.05,0.,.05,.1,.25,.4})
                Trial({D,std::remainder(Phase+Q,2.*Pi),.42+.38*std::sqrt(D/1.8)});
    }
}
}

int main(int Argc,char** Argv)
{
    if (Argc!=2) return 2;
    std::vector<fs::path> Paths;
    for (const auto& P:fs::directory_iterator(Argv[1]))
    {
        const auto N=P.path().stem().string();
        if (P.path().extension()==".p35" && ((N.starts_with("stock_") && N.find("_rim")!=N.npos) ||
            (N.starts_with("mod_rims_") && !N.starts_with("mod_rims_0_")))) Paths.push_back(P.path());
    }
    std::sort(Paths.begin(),Paths.end());
    std::puts("name,tag,phase,depth_cm,axis,arc,radial_mm,axial_mm,seat_pairs,outer_pairs,stem_pairs,cap_pairs");
    Results Sum;
    for (const auto& P:Paths) Check(P,Sum);
    std::cerr<<"valves="<<Sum.Valves<<" studs="<<Sum.Studs<<" cases="<<Sum.Cases
             <<" notches="<<Sum.Notches<<" detached="<<Sum.Detached<<" pierced="<<Sum.Pierced<<'\n';
    return Paths.size()==234 && Sum.Valves==234 && Sum.Studs==192 && Sum.Notches==714 && !Sum.Detached && !Sum.Pierced ? 0 : 1;
}
