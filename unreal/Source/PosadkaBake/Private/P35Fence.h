// Два двора Харовска. Восстанавливаем профиль только на известных
// вертикальных листах MI79. Локальные размеры в сантиметрах UE.
#pragma once
#include "P35Mesh.h"
#include <algorithm>
#include <array>
#include <numbers>
#include <string_view>
#include <utility>

namespace PosadkaBake::Fence
{
struct Vec
{
    double X,Y,Z;
    Vec operator+(Vec B) const {return {X+B.X,Y+B.Y,Z+B.Z};}
    Vec operator-(Vec B) const {return {X-B.X,Y-B.Y,Z-B.Z};}
    Vec operator*(double K) const {return {K*X,K*Y,K*Z};}
    double Dot(Vec B) const {return X*B.X+Y*B.Y+Z*B.Z;}
    Vec Cross(Vec B) const {return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
    Vec Unit() const {return *this*(1./std::sqrt(Dot(*this)));}
};
struct Storage
{
    std::vector<FVertex> Vertices;
    std::vector<uint32_t> Indices;
    FSection View() const
    {
        return {79,uint32_t(Vertices.size()),uint32_t(Indices.size()),
                reinterpret_cast<const uint8_t*>(Vertices.data()),reinterpret_cast<const uint8_t*>(Indices.data())};
    }
};

inline int Count(std::string_view Name)
{
    return Name=="detail_15" ? 57 : Name=="detail_34" ? 26 : 0;
}

struct Panel
{
    Storage& Out;
    std::array<FVertex,4> V;
    Vec Origin,Axis,Front;
    double Width,Height,Rise,Offset;
    Vec World(Vec P) const
    {
        return Origin+Axis*P.X+Front*P.Y+Vec{0.,0.,P.Z+Rise*P.X/Width};
    }
    uint32_t Point(Vec P,Vec N,double U,double T,int Mask)
    {
        const auto W=World(P);
        const auto D=(Axis*(N.X-N.Z*Rise/Width)+Front*N.Y+Vec{0.,0.,N.Z}).Unit();
        const auto K=uint32_t(Out.Vertices.size());
        FVertex B{{float(W.X),float(W.Y),float(W.Z)},{float(D.X),float(D.Y),float(D.Z)},
                  {float(U),float(T)},{0,0,0,uint8_t(Mask)}};
        const double S=std::clamp(P.X/Width,0.,1.);
        const double H=std::clamp(P.Z/Height,0.,1.);
        for(int I=0;I<3;++I)
        {
            const double Low=V[0].Color[I]*(1.-S)+V[1].Color[I]*S;
            const double Top=V[3].Color[I]*(1.-S)+V[2].Color[I]*S;
            const double Sheet=Low*(1.-H)+Top*H;
            B.Color[I]=Mask==32 ? 8 : Mask==64 ? 184 :
                uint8_t(std::round(Mask==255 ? Sheet : .42*Sheet+10.));
        }
        Out.Vertices.push_back(B);
        return K;
    }
    void Quad(Vec A,Vec B,Vec C,Vec D,Vec Direction,int Mask,bool Sheet=false)
    {
        const auto N=(D-A).Cross(B-A).Unit();
        const bool Reverse=N.Dot(Direction)<0.;
        const auto Normal=N*(Reverse ? -1. : 1.);
        // На узких фасках ведём U по длинной стороне. У трапеций
        // раскладываем UV в ортогональном базисе, включая торцы стоек.
        const auto X=B-A,Y=D-A;
        const auto Across=(X.Dot(X)>Y.Dot(Y) ? X : Y).Unit();
        const auto Up=Across.Cross(Normal);
        const double RateU=std::max(1./520.,.008/std::max(std::abs(Across.Dot(X)),std::abs(Across.Dot(Y))));
        const double RateV=std::max(1./204.,.008/std::max(std::abs(Up.Dot(X)),std::abs(Up.Dot(Y))));
        const auto Add=[&](Vec P)
        {
            const double U=Sheet ? Offset+.5*P.X/Width : Offset+(P-A).Dot(Across)*RateU;
            const double T=Sheet ? 1.-P.Z/Height : .42-(P-A).Dot(Up)*RateV;
            return Point(P,Normal,U,T,Mask);
        };
        // Длинная сторона профиля развёрнута по U.
        const auto I=Add(A),J=Add(B),K=Add(C),L=Add(D);
        if(Reverse) Out.Indices.insert(Out.Indices.end(),{I,K,J,I,L,K});
        else Out.Indices.insert(Out.Indices.end(),{I,J,K,I,K,L});
    }
    // Гнутый профиль стойки или поперечины, со снятыми углами и закрытыми торцами.
    void Tube(Vec Centre,double Span,double W,double H,bool Upright,double Chamfer)
    {
        const Vec Along=Upright ? Vec{0.,0.,1.} : Vec{1.,0.,0.};
        const Vec Side=Upright ? Vec{1.,0.,0.} : Vec{0.,0.,1.};
        const Vec N{0.,1.,0.};
        const auto P=Centre-Along*(Span*.5),Q=Centre+Along*(Span*.5);
        const double A=W*.5,B=H*.5,R=Chamfer;
        const std::array<Vec,8> Ring={Side*(A-R)+N*B,Side*A+N*(B-R),Side*A-N*(B-R),
            Side*(A-R)-N*B,Side*(R-A)-N*B,Side*(-A)-N*(B-R),Side*(-A)+N*(B-R),Side*(R-A)+N*B};
        for(size_t I=0;I<Ring.size();++I)
        {
            const auto X=Ring[I],Y=Ring[(I+1)%Ring.size()];
            Quad(P+X,Q+X,Q+Y,P+Y,X+Y,128);
        }
        for(const auto End:{P,Q})
        {
            const auto Dir=End-Centre;
            Quad(End+Ring[0],End+Ring[3],End+Ring[4],End+Ring[7],Dir,128);
            Quad(End+Ring[0],End+Ring[1],End+Ring[2],End+Ring[3],Dir,128);
            Quad(End+Ring[4],End+Ring[5],End+Ring[6],End+Ring[7],Dir,128);
        }
    }
    // Уплотнение, оцинкованная пресс-шайба, шестигранная головка.
    void Screw(double X,double Z)
    {
        const double Phase=Offset*4.+X*.038+Z*.12;
        const auto Part=[&](double Radius,double Start,double End,int Sides,int Mask,bool Cap)
        {
            const auto At=[&](int I,double R,double Y)
            {
                const double Angle=Phase+2.*std::numbers::pi*(I%Sides)/Sides;
                return Vec{X+R*std::cos(Angle),Y,Z+R*std::sin(Angle)};
            };
            const double Inner=Mask==32 ? .76 : .385;
            const Vec Face{0.,1.,0.};
            if(!Cap)
            {
                // Общие вершины и непрерывная касательная у круглой стенки.
                // На лицевом кольце отдельная развертка под плоскую нормаль.
                const auto First=uint32_t(Out.Vertices.size());
                for(int I=0;I<=Sides;++I)
                {
                    const auto A=At(I,Radius,Start),B=At(I,Radius,End);
                    const auto N=(A-Vec{X,A.Y,Z}).Unit();
                    Point(A,N,.25+I*.0004,.422,Mask);
                    Point(B,N,.25+I*.0004,.421,Mask);
                    for(const auto P:{B,At(I,Inner,End)})
                        Point(P,Face,.42+(P.X-X)*.025,.42-(P.Z-Z)*.025,Mask);
                    if(!I) continue;
                    const auto K=First+4*(I-1);
                    Out.Indices.insert(Out.Indices.end(),{K,K+4,K+5,K,K+5,K+1,
                        K+2,K+6,K+7,K+2,K+7,K+3});
                }
                return;
            }
            for(int I=0;I<Sides;++I)
            {
                const auto A=At(I,Radius,Start),B=At(I+1,Radius,Start);
                const auto C=At(I+1,Radius,End),D=At(I,Radius,End);
                const auto N=(A-Vec{X,A.Y,Z}).Unit();
                Quad(A,B,C,D,N,Mask);
                // Фаска головки под ключ 8 мм.
                const auto Tip=At(I,Radius-.055,End+.045);
                const auto Next=At(I+1,Radius-.055,End+.045);
                Quad(D,C,Next,Tip,Face+N,Mask);
                const auto K=Point({X,End+.045,Z},Face,.42,.42,Mask);
                for(const auto V0:{Tip,Next}) Point(V0,Face,.42+(V0.X-X)*.025,.42-(V0.Z-Z)*.025,Mask);
                Out.Indices.insert(Out.Indices.end(),{K,K+1,K+2});
            }
        };
        Part(.88,-1.,-.84,28,32,false);
        Part(.79,-.84,-.69,28,64,false);
        Part(.46,-.69,-.30,6,64,true);
    }
    void Build(int LeftPost,int RightPost)
    {
        constexpr double Gauge=.07;
        const Vec Frontward{0.,1.,0.},Up{0.,0.,1.},Z=Up*Height,Back{0.,-Gauge,0.};
        // 11 гофр на 2,60 м, подгибы у полок. На стыке оставляем
        // температурный шов 1,6 мм. Смещения одинаковы с двух сторон.
        const double Pitch=Width/11.;
        Vec A{.08,-1.,0.};
        const auto Edge=[&](Vec P,double Sign)
        {
            Quad(P,P+Z,P+Z+Back,P+Back,{Sign,0.,0.},128);
        };
        Edge(A,-1.);
        for(int I=0;I<11;++I)
        {
            constexpr double Shape[][2]={{.225,-1.},{.236,-.92},{.354,.92},{.365,1.},
                                          {.635,1.},{.646,.92},{.764,-.92},{.775,-1.},{1.,-1.}};
            for(const auto& Step:Shape)
            {
                const Vec B{std::min(Width-.08,Pitch*(I+Step[0])),Step[1],0.};
                Quad(A,B,B+Z,A+Z,Frontward,255,true);
                Quad(A+Back,B+Back,B+Back+Z,A+Back+Z,Frontward*(-1.),255,true);
                Quad(A,B,B+Back,A+Back,Up*(-1.),128);
                // Верх листа находится внутри защитной планки.
                A=B;
            }
        }
        Edge(A,1.);
        // Защитный колпак и две отбортовки по верхней кромке.
        Tube({Width*.5,0.,Height+.09},Width-.16,.18,2.88,false,.045);
        for(double Side:{-1.,1.})
            Tube({Width*.5,Side*1.36,Height-.8},Width-.16,1.6,.14,false,.035);
        for(int End=0;End<2;++End)
        {
            const int Owner=End ? RightPost : LeftPost;
            if(!Owner) continue;
            // Общая стойка находится ровно под стыком двух поперечин.
            const double Inset=Owner==2 ? 0. : 3.4;
            const double At=End ? Width-Inset : Inset;
            Tube({At,-6.07,Height*.5-11.},Height+12.,6.,6.,true,.35);
            Tube({At,-6.07,Height-4.75},.5,6.3,6.3,true,.18);
        }
        for(const double Level:{33.,Height-18.})
        {
            Tube({Width*.5,-2.07,Level},Width-.16,4.,2.,false,.22);
            for(int K:{1,4,7,10}) Screw(K*Pitch,Level);
        }
    }
};

inline bool Prepare(std::string_view Name,std::span<const uint8_t> Bytes,
                    std::vector<FSection>& Parts,Storage& Out)
{
    const int N=Count(Name);
    if(!N) return false;
    uint64_t Hash=14695981039346656037ULL;
    for(const auto B:Bytes) Hash=(Hash^B)*1099511628211ULL;
    if(Hash!=(N==57 ? 0x37b2da889c0a6b3eULL : 0x6b5bd4425717ca28ULL)) return false;
    auto It=std::find_if(Parts.begin(),Parts.end(),[](const auto& P){return P.Material==79;});
    if(It==Parts.end() || It->NumVertices!=4u*N || It->NumIndices!=6u*N) return false;
    Storage Built;
    Built.Vertices.reserve(5400*N);
    Built.Indices.reserve(8800*N);
    const auto Position=[](FVertex V){return Vec{V.Position[0],V.Position[1],V.Position[2]};};
    for(int I=0;I<N;++I)
    {
        const uint32_t K=4*I;
        std::array<FVertex,4> V{It->Vertex(K),It->Vertex(K+1),It->Vertex(K+2),It->Vertex(K+3)};
        constexpr uint32_t Order[]={0,1,2,0,2,3};
        for(int J=0;J<6;++J) if(It->IndexAt(6*I+J)!=K+Order[J]) return false;
        const Vec A=Position(V[0]),B=Position(V[1]);
        const Vec Axis{B.X-A.X,B.Y-A.Y,0.};
        const double Width=std::sqrt(Axis.Dot(Axis));
        const double H=V[3].Position[2]-A.Z;
        if(std::abs(Width-260.)>.02 || H<184.9 || H>200.1) return false;
        const Vec Unit=Axis.Unit(),Front{-Unit.Y,Unit.X,0.};
        // Центрируем период U без изменения фазы бесшовной карты.
        const double Shift=std::fmod((I+N)*.61803398875,1.);
        const double U=Shift>.25 ? Shift-1. : Shift;
        Panel P{Built,V,A,Unit,Front,Width,H,B.Z-A.Z,U};
        const auto Support=[&](Vec End)
        {
            for(int J=0;J<N;++J)
                if(J!=I) for(int L=0;L<2;++L)
                {
                    const auto Delta=Position(It->Vertex(4*J+L))-End;
                    if(Delta.Dot(Delta)<.01) return J<I ? 0 : 2;
                }
            return 1;
        };
        P.Build(Support(A),Support(B));
    }
    Out=std::move(Built);
    *It=Out.View();
    return true;
}

// Оставляем нелистовой декор на прежнем пути. Непрозрачный металл
// обрабатывается Nanite независимо от штакетника с маской и стекла.
inline bool Split(std::string_view Name,std::span<const uint8_t> Bytes,
                  std::vector<FSection>& Parts,Storage& Out)
{
    if(Parts.size()<2 || std::count_if(Parts.begin(),Parts.end(),
        [](const FSection& S){return S.Material==79;})!=1) return false;
    if(!Prepare(Name,Bytes,Parts,Out)) return false;
    std::erase_if(Parts,[](const FSection& S){return S.Material==79;});
    return true;
}
}
