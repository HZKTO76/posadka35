// Профиль зазора за полный оборот в неподвижной системе ступицы.
// Единицы исходных мешей — см. Для каждой полосы радиуса сохраняем
// консервативную внутреннюю границу обода и наружную границу тормоза.
// Положительная нижняя оценка гарантирует зазор при любой фазе.
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string_view>
#include <string>

namespace
{
namespace fs=std::filesystem;
constexpr int Resolution=100; // полосы 0,1 мм
constexpr int Count=26*Resolution;
constexpr double Big=100.;
using Profile=std::array<double,Count>;

struct Point
{
    double X,Y,Z,Travel=0.;
    double R2() const { return X*X+Z*Z; }
    Point At(Point B,double H) const
    {
        const double T=(H-Y)/(B.Y-Y);
        return {X+(B.X-X)*T,H,Z+(B.Z-Z)*T,Travel+(B.Travel-Travel)*T};
    }
};

struct Polygon
{
    Point V[8]{};
    int N=0;
    Polygon Clip(double H,bool Above) const
    {
        Polygon Out;
        Point A=V[N-1];
        for (int I=0;I<N;++I)
        {
            const Point B=V[I];
            if ((A.Y<H && B.Y>H) || (A.Y>H && B.Y<H)) Out.V[Out.N++]=A.At(B,H);
            if (Above ? B.Y>=H : B.Y<=H) Out.V[Out.N++]=B;
            A=B;
        }
        return Out;
    }

    // В плоскости XZ минимум может оказаться внутри ребра или всей
    // грани. Радиусы трёх исходных вершин для этого недостаточны.
    std::pair<int,int> Span() const
    {
        double L=1.e8,H=0.,Margin=0.;
        bool AllPositive=N>=3,AllNegative=N>=3;
        auto A=V[N-1];
        for (int I=0;I<N;++I)
        {
            const auto B=V[I];
            Margin=std::max(Margin,B.Travel);
            const double Side=A.X*B.Z-A.Z*B.X;
            AllPositive&=Side>0.;
            AllNegative&=Side<0.;
            const double DX=B.X-A.X,DZ=B.Z-A.Z,Len=DX*DX+DZ*DZ;
            const double D=-(DX*A.X+DZ*A.Z);
            L=std::min(L,D>0. && D<Len ? Side*Side/Len : B.R2());
            H=std::max(H,B.R2());
            A=B;
        }
        const int First=AllPositive || AllNegative ? 0 : std::max(0,int(std::floor((std::sqrt(L)-Margin)*Resolution-1.e-7)));
        return {First,int(std::floor((std::sqrt(H)+Margin)*Resolution+1.e-7))};
    }
};

void Add(Profile& Face,const Polygon& Tri,bool Rim)
{
    const auto [A,B,C]=std::array{Tri.V[0].Y,Tri.V[1].Y,Tri.V[2].Y};
    const double Low=std::min({A,B,C}),High=std::max({A,B,C});
    const auto [First,Last]=Tri.Span();
    if (Last>=Count || First>Last || Low<-40. || High>40.) throw std::runtime_error("bad profile");
    const double Bound=Rim ? Low : -High;
    // Все полосы уже загорожены более близкой к соседней детали стенкой.
    if (std::all_of(Face.begin()+First,Face.begin()+Last+1,[&](double D){return D<=Bound;})) return;
    const int Start=int(std::floor(Low*Resolution)),End=int(std::floor(High*Resolution));
    for (int K=Start;K<=End;++K)
    {
        const double Min=double(K)/Resolution,Max=double(K+1)/Resolution;
        auto P=Tri;
        if (Min>Low) P=P.Clip(Min,true);
        if (Max<High && P.N) P=P.Clip(Max,false);
        if (!P.N) continue;
        const auto [Lo,Hi]=P.Span();
        const double Depth=Rim ? std::max(Min,Low) : -std::min(Max,High);
        for (int J=Lo;J<=Hi;++J) Face[J]=std::min(Face[J],Depth);
    }
}

// Строгая внешняя оценка смещений вершин в RIM_CONTACT/WHEEL_CONTACT.
// Угол удара и степень четырёх заминов произвольны. Максимум в вершинах
// ограничивает смещение любой точки треугольника по барицентрическим весам.
void Expand(Point& P,int Tag)
{
    if (Tag==1 || Tag==27 || Tag==28)
    {
        P.Travel=1.76;
        P.Y-=1.53; // max(.85*1.8, .68*1.8, .53*1.8+.50)
    }
    else if (Tag==30)
        P.Travel=1.94; // 2*1.8/(1+.48*1.8)
    else if ((Tag>=2 && Tag<=29) || (Tag==255 && P.Y>5.3999))
        P.Travel=1.8;
}

Profile Load(const fs::path& Root,const std::string& Mesh,int Side,bool Rim,bool Damage)
{
    std::ifstream File(Root/(Mesh+".p35"),std::ios::binary);
    std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
    std::vector<PosadkaBake::FSection> Parts;
    if (const auto Error=PosadkaBake::Parse(Bytes,Parts)) throw std::runtime_error(Mesh+" "+Error);
    Profile Face;
    Face.fill(Big);
    for (int J=0;J<int(Parts.size());++J)
    {
        if (Rim && Mesh.find("_wheel_")!=Mesh.npos && J==(Mesh.starts_with("saray_") ? 0 : 1)) continue;
        const auto& S=Parts[J];
        for (unsigned I=0;I<S.NumIndices;I+=3)
        {
            Polygon Tri;
            for (int K=0;K<3;++K)
            {
                const auto V=S.Vertex(S.IndexAt(I+K));
                const double Y=Side*V.Position[1];
                auto& P=Tri.V[Tri.N++];
                P={V.Position[0],Y,V.Position[2]};
                if (Damage && Rim) Expand(P,S.Material==1 ? V.Color[3] : 255);
            }
            Add(Face,Tri,Rim);
        }
    }
    return Face;
}
}

int main(int Argc,char** Argv)
try
{
    const bool Damage=Argc==6 && std::string_view(Argv[5])=="--dent-limit";
    if (Argc!=5 && !Damage) return 2;
    const fs::path Wheels=Argv[1],Factory=Argv[2],Tuned=Argv[3];
    std::ifstream Cases(Argv[4]);
    std::map<std::pair<std::string,int>,Profile> Cache;
    const auto Get=[&](const fs::path& Root,const std::string& Name,int Side,bool Rim)->const Profile&
    {
        const auto [It,New]=Cache.try_emplace(std::pair{Name,Side});
        if (New) It->second=Load(Root,Name,Side,Rim,Damage);
        return It->second;
    };
    std::string Wheel,Brake;
    double Offset;
    int Pairs=0,Closed=0;
    std::cout<<"wheel,brake,offset_cm,axial_mm,radius_mm,inside_mm,brake_mm,clearance_mm\n"<<std::setprecision(10);
    while (Cases>>Wheel>>Brake>>Offset)
    {
        const bool Stock=Brake.find("_brake_")!=Brake.npos;
        const int Side=Wheel.ends_with('r') ? 1 : -1;
        const auto& A=Get(Wheels,Wheel,Side,true);
        const auto& B=Get(Stock ? Factory : Tuned,Brake,Side,false);
        double Gap=Big,Distance=1.; // нижняя оценка расстояния, до 10 мм
        int At=-1;
        for (int I=0;I<Count;++I)
        {
            if (A[I]==Big) continue;
            if (B[I]!=Big && A[I]+B[I]-Side*Offset<Gap)
            {
                At=I;
                Gap=A[I]+B[I]-Side*Offset;
            }
            const int Span=int(std::ceil(Distance*Resolution))+1;
            for (int J=std::max(0,I-Span);J<=std::min(Count-1,I+Span);++J)
            {
                if (B[J]==Big) continue;
                const double Axial=std::max(0.,A[I]+B[J]-Side*Offset);
                if (Axial>=Distance) continue;
                const double Radial=std::max(0,std::abs(I-J)-1)/double(Resolution);
                Distance=std::min(Distance,std::sqrt(Axial*Axial+Radial*Radial));
            }
        }
        if (At<0) throw std::runtime_error(Wheel+" "+Brake+": no shared span");
        std::cout<<Wheel<<','<<Brake<<','<<Offset<<','<<Gap*10.<<','<<At*(10./Resolution)<<','
            <<A[At]*10.<<','<<(Side*Offset-B[At])*10.<<','<<Distance*10.<<'\n';
        if (Gap<=0.) ++Closed;
        ++Pairs;
    }
    std::cerr<<Pairs<<" pairs, "<<Closed<<" without guaranteed gap\n";
    return !Cases.eof() || !Pairs ? 2 : Closed ? 1 : 0;
}
catch (const std::exception& Err)
{
    std::cerr<<Err.what()<<'\n';
    return 2;
}
