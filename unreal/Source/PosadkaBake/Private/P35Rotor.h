// Сменные роторы. Сантиметры в системе ступицы. Y направлен к колесу
// справа, левую сторону поворачиваем вместе с крепежом вокруг Z.
#pragma once
#include "P35Refine.h"
#include <array>
#include <string_view>
#include <utility>

namespace PosadkaBake::Rotor
{
struct Finish
{
    unsigned RGB;
    float Rough,Metal;
};
inline constexpr Finish Casting{0x22211f,.58f,.65f},Scale{0x130f0c,.69f,.47f},
    Recess{0x080708,.76f,.26f},Steel{0x666564,.29f,.87f},Edge{0x92908c,.27f,.89f},
    Ceramic{0x252423,.48f,.27f},Gold{0x825121,.37f,.74f},Zinc{0x484844,.36f,.79f};

struct Builder
{
    using Index=std::uint32_t;
    static constexpr double Circle=6.283185307179586;
    static constexpr double Front=-3.57,Back=-4.8,Plate=.41;
    static constexpr int N=112;
    static constexpr double Twist=Circle/30.;
    FRefinedSection& Mesh;
    int Side,Style;
    double R;

    bool Drilled() const {return Style==1 || Style==3;}
    bool Slotted() const {return Style>=2;}
    bool Carbon() const {return Style==3;}
    double Start() const {return .54*R;}
    double End() const {return R-.15;}
    double Sweep(double Q) const {return Twist*std::clamp((Q-Start())/(End()-Start()),0.,1.);}

    Index Point(double X,double Y,double Z,double NX,double NY,double NZ,Finish F)
    {
        const double L=std::sqrt(NX*NX+NY*NY+NZ*NZ);
        const auto C=F.RGB;
        Mesh.Vertices.push_back({{float(Side*X),float(Side*Y),float(Z)},
            {float(Side*NX/L),float(Side*NY/L),float(NZ/L)},
            {-12.f-F.Rough,-12.f-F.Metal},{std::uint8_t(C>>16),std::uint8_t(C>>8),std::uint8_t(C),255}});
        return Index(Mesh.Vertices.size()-1);
    }

    void Tri(Index A,Index B,Index C)
    {
        const auto& V=Mesh.Vertices[A];
        const auto* P=Mesh.Vertices[B].Position;
        const auto* Q=Mesh.Vertices[C].Position;
        double Dot=0.;
        for (int I=0;I<3;++I)
        {
            const int J=(I+1)%3,K=(I+2)%3;
            Dot+=V.Normal[I]*((Q[J]-V.Position[J])*(P[K]-V.Position[K])-
                              (Q[K]-V.Position[K])*(P[J]-V.Position[J]));
        }
        if (Dot<0.) std::swap(B,C);
        Mesh.Indices.insert(Mesh.Indices.end(),{A,B,C});
    }

    void Quad(Index A,Index B,Index C,Index D)
    {
        Tri(A,B,C);
        Tri(A,C,D);
    }

    // Каждая восьмая доля окружности включает места под скосы насечки.
    // Те же углы у буртиков, внутренних стенок диска и наклонных каналов.
    double Angle(int I) const
    {
        if (!Slotted()) return Circle*I/N;
        constexpr double Arc[]={-.13,.13,.29,1.,2.,3.,4.,5.,6.,7.,8.,9.,10.,10.71};
        return Circle*(11*(I/14)+Arc[I%14])/88.;
    }

    // Профиль вращения. Знак задаёт сторону металла относительно профиля.
    void Band(double A,double Y,double B,double H,Finish F,int Sign=1)
    {
        const auto First=Index(Mesh.Vertices.size());
        const double NR=Sign*(Y-H),NY=Sign*(B-A);
        for (int I=0;I<N;++I)
        {
            const double T=Angle(I)+Sweep(A),C=std::cos(T),S=std::sin(T);
            Point(A*C,Y,A*S,NR*C,NY,NR*S,F);
            Point(B*C,H,B*S,NR*C,NY,NR*S,F);
        }
        for (int I=0;I<N;++I)
        {
            const Index P=First+2*I,Q=First+2*((I+1)%N);
            Quad(P,P+1,Q+1,Q);
        }
    }

    // Рельеф кольцевых следов колодки. В зонах сверления шаг оставляет
    // место для раззенковки. На изнанке и внутри вентиляции сетка реже.
    static constexpr double Samples[]={0.,.018,.039,.074,.115,.18,.245,.285,.31,.324,
        .36,.433,.50,.567,.60,.619,.632,.68,.755,.82,.885,.92,.938,.967,1.};
    static constexpr int Last=24;
    static constexpr int BoreRows[]={5,12,19};
    double Radius(int Row) const {return Start()+(End()-Start())*Samples[Row];}
    static double Wear(int Row)
    {
        constexpr double Cut[]={0.,.003,.009,.003,.002,.003,.002,.004,.006,.014,
            .003,.002,.004,.003,.002,.011,.004,.005,.003,.002,.004,.003,.012,.005,0.};
        return Cut[Row];
    }

    Finish Friction(int Row) const
    {
        const double Mark=Wear(Row)*55.;
        const unsigned C=unsigned((Carbon() ? 31. : 115.)*(1.-Mark*.65+.088*std::cos(Row*2.81)));
        const unsigned RGB=(C+2)*65536+(C+1)*256+C;
        return {RGB,float((Carbon() ? .43 : .255)+.17*Mark),Carbon() ? .31f : .86f};
    }

    // Сверло проходит через обе щеки. Сектора по три и четыре отверстия
    // оставляют промежутки для восьми насечек и внутренних рёбер.
    static bool Bore(int I)
    {
        const int J=I%14;
        return (I/14)%4==3 ? (J==4 || J==7 || J==10) : (J==3 || J==6 || J==9 || J==12);
    }

    using Grid=std::array<std::array<Index,N>,Last+1>;

    void Hole(const Grid& G,int Row,int Col,double Y,int Facing,bool Inner)
    {
        const double R0=Radius(Row),A=Angle(Col)+Sweep(R0),X=R0*std::cos(A),Z=R0*std::sin(A);
        constexpr int DR[]={1,1,0,-1,-1,-1,0,1},DC[]={0,1,1,1,0,-1,-1,-1};
        const double H=Y-(Inner ? 0. : Facing*Wear(Row));
        const double Depth=Inner ? 0. : .046;
        const double Shoulder=Inner ? .236 : .284;
        const auto First=Index(Mesh.Vertices.size());
        for (int I=0;I<8;++I)
        {
            const double U=A+Circle*I/8.,C=std::cos(U),S=std::sin(U);
            const double P=X+Shoulder*C,Q=Z+Shoulder*S;
            Point(P,H,Q,0,Facing,0,Inner ? Recess : Friction(Row));
            if (Inner) continue;
            const double B=X+.236*C,D=Z+.236*S;
            Point(P,H,Q,-C,Facing,-S,Carbon() ? Ceramic : Edge);
            Point(B,H-Depth*Facing,D,-C,Facing,-S,Carbon() ? Recess : Zinc);
            Point(B,H-Depth*Facing,D,-C,0,-S,Scale);
            Point(B,Y-Plate*Facing,D,-C,0,-S,Recess);
        }
        for (int I=0;I<8;++I)
        {
            const int J=(I+1)%8;
            const auto P=First+(Inner ? 1 : 5)*I,Q=First+(Inner ? 1 : 5)*J;
            Quad(G[Row+DR[I]][Col+DC[I]],G[Row+DR[J]][Col+DC[J]],Q,P);
            if (!Inner)
            {
                Quad(P+1,Q+1,Q+2,P+2);
                Quad(P+3,Q+3,Q+4,P+4);
            }
        }
    }

    void Track(int Face,bool Inner)
    {
        const double Y=(Face>0 ? Front : Back)-(Inner ? Face*Plate : 0.);
        const int Facing=Inner ? -Face : Face;
        Grid G{};
        int Prev=-1;
        for (int J=0;J<=Last;++J)
        {
            const bool Lane=J==5 || J==12 || J==19;
            const bool Drilling=Drilled() && Lane;
            if (Inner && J && J<Last && !(Drilled() && (J%7>=4 && J%7<=6))) continue;
            if (!Inner && Face<0 && J && J<Last && J!=2 && J!=8 && J!=15 && J!=22 &&
                !(Drilled() && (J%7>=4 && J%7<=6))) continue;
            const double Q=Radius(J),A=Sweep(Q);
            const double Amount=Inner || !Slotted() ? 0. : std::clamp((std::min(J,Last-J)-1.)*.5,0.,1.);
            for (int I=0;I<N;++I)
            {
                if (Drilling && Bore(I)) continue;
                const double U=Angle(I)+A,C=std::cos(U),S=std::sin(U);
                const int B=I%14;
                const bool Low=B==0 || B==1,Left=B==13 || B==0,Right=B==1 || B==2;
                const double Slot=Low ? .118*Amount : 0.;
                const double Slope=Amount*(Left ? 1. : Right ? -1. : 0.)*.41;
                const double NR=(Inner || J==0 || J==Last ? 0. :
                    (Wear(J+1)-Wear(J-1))/(Radius(J+1)-Radius(J-1)))-Slope*Q*Twist/(End()-Start());
                const double H=Y-Facing*(Slot+(Inner ? 0. : Wear(J)));
                const Finish F=Inner ? Recess : (Slot>.01 ? Scale : Friction(J));
                G[J][I]=Point(Q*C,H,Q*S,NR*C-Slope*S,Facing,NR*S+Slope*C,F);
            }
            if (Prev>=0) for (int I=0;I<N;++I)
            {
                const int K=(I+1)%N;
                if (Drilled() && (Bore(I) || Bore(K)) && (J%7==5 || J%7==6)) continue;
                Quad(G[Prev][I],G[Prev][K],G[J][K],G[J][I]);
            }
            Prev=J;
        }
        if (Drilled())
            for (int J:BoreRows) for (int I=0;I<N;++I) if (Bore(I)) Hole(G,J,I,Y,Facing,Inner);
    }

    void EdgeProfile(int Face)
    {
        const double Y=Face>0 ? Front : Back;
        const auto Lip=Carbon() ? Ceramic : Zinc;
        Band(End(),Y,R-.09,Y,Lip,Face);
        Band(R-.09,Y,R,Y-Face*.085,Carbon() ? Ceramic : Steel,Face);
        Band(R,Y-Face*.085,R,Y-Face*.32,Casting,Face);
        Band(R,Y-Face*.32,R-.09,Y-Face*Plate,Scale,Face);
        Band(R-.09,Y-Face*Plate,End(),Y-Face*Plate,Recess,Face);
    }

    // Перемычки доходят до обеих стенок. Устья открыты, лопатки стоят
    // между рядами отверстий и следуют за изгибом рядов по радиусу.
    void Vanes()
    {
        for (int I=0;I<N;++I) if (Bore(I))
        {
            int J=I+1;
            while (!Bore(J)) ++J;
            const double A=(Angle(I)+Angle(J))*.5;
            constexpr int Steps=5;
            const double H0=Back+Plate,H1=Front-Plate;
            for (int Sidewall:{-1,1})
            {
                const Index First=Index(Mesh.Vertices.size());
                for (int K=0;K<=Steps;++K)
                {
                    const double Q=Start()+.06+(End()-Start()-.024)*K/Steps;
                    const double U=A+Sweep(Q),C=std::cos(U),S=std::sin(U);
                    const double W=Sidewall*(.14+.06*K/Steps);
                    const double Slope=Twist*Q/(End()-Start());
                    const double NX=Sidewall*(-S-Slope*C),NZ=Sidewall*(C-Slope*S);
                    for (const double H:{H0,H1}) Point(Q*C-W*S,H,Q*S+W*C,NX,0.,NZ,K==Steps ? Casting : Scale);
                }
                for (int K=0;K<Steps;++K)
                {
                    const auto Q=First+2*K;
                    Quad(Q,Q+1,Q+3,Q+2);
                }
            }
            for (int Sign:{-1,1})
            {
                const double Q=Sign<0 ? Start()+.06 : End()+.036;
                const double U=A+Sweep(Q),C=std::cos(U),S=std::sin(U);
                const double W=Sign<0 ? .14 : .20;
                const Index First=Index(Mesh.Vertices.size());
                for (const double D:{-W,W}) for (const double H:{H0,H1})
                    Point(Q*C-D*S,H,Q*S+D*C,Sign*C,0.,Sign*S,Casting);
                Quad(First,First+1,First+3,First+2);
            }
        }
    }

    // Привалочная часть, буртик и расточка ступицы. У углеродного
    // варианта отдельная бронзовая чашка с кольцом крепления.
    void Bell()
    {
        const double A=Start(),D=.435*R;
        const Finish Bowl=Carbon() ? Gold : Casting;
        Band(2.92,-1.94,3.01,-1.80,Steel);
        Band(3.01,-1.80,3.32,-1.80,Zinc);
        Band(3.32,-1.80,3.41,-1.89,Scale);
        Band(3.41,-1.89,D-.15,-1.89,Bowl);
        Band(D-.15,-1.89,D,-2.02,Carbon() ? Gold : Steel);
        Band(D,-2.02,A-.64,-3.31,Bowl);
        Band(A-.64,-3.31,A-.52,-3.44,Carbon() ? Gold : Zinc);
        Band(A-.52,-3.44,A-.47,Front,Scale);
        Band(A-.47,Front,A-.24,Front,Casting);
        Band(A-.24,Front,A-.20,Front-.035,Scale);
        Band(A-.20,Front-.035,A-.08,Front-.035,Recess);
        Band(A-.08,Front-.035,A,Front,Zinc);
        Band(A,Front-Plate,A-.58,Front-Plate,Scale);
        Band(A-.58,Front-Plate,D-.49,-2.21,Casting);
        Band(D-.49,-2.21,2.92,-2.21,Scale);
        Band(2.92,-2.21,2.92,-1.94,Recess);
        Band(A,Back,A-.13,Back+.13,Casting);
        Band(A-.13,Back+.13,A-.13,Back+Plate-.055,Scale);
        Band(A-.13,Back+Plate-.055,A,Back+Plate,Recess);

        for (int I=0;I<8;++I)
        {
            const double T=Circle*I/8.-.4;
            const double Rad=I%2 ? D-.57 : 4.9;
            const double X=Rad*std::cos(T),Z=Rad*std::sin(T);
            const auto Collar=[&](double R0,double H,double R1,double Y,int Count,Finish F)
            {
                const double NR=Y-H,NY=R0-R1;
                for (int K=0;K<Count;++K)
                {
                    const auto First=Index(Mesh.Vertices.size());
                    const double U=T+Circle*(K+.5)/Count;
                    for (int L:{K,K+1})
                    {
                        const double B=T+Circle*L/Count,C=std::cos(B),S=std::sin(B);
                        Point(X+R0*C,H,Z+R0*S,NR*std::cos(U),NY,NR*std::sin(U),F);
                        if (R1>0.) Point(X+R1*C,Y,Z+R1*S,NR*std::cos(U),NY,NR*std::sin(U),F);
                    }
                    if (R1>0.) Quad(First,First+1,First+3,First+2);
                    else Tri(First,First+1,Point(X,Y,Z,0.,1.,0.,F));
                }
            };
            Collar(.50,-1.90,.46,-1.83,12,Recess);
            Collar(.46,-1.83,.37,-1.79,12,Steel);
            Collar(.37,-1.79,.37,-1.66,6,Zinc);
            Collar(.37,-1.66,.31,-1.60,6,Edge);
            Collar(.31,-1.60,.18,-1.60,6,Zinc);
            Collar(.18,-1.60,.145,-1.68,6,Scale);
            Collar(.145,-1.68,0.,-1.68,6,Recess);
        }
    }

    void Build()
    {
        for (int Face:{1,-1})
        {
            Track(Face,false);
            Track(Face,true);
            EdgeProfile(Face);
        }
        Vanes();
        Bell();
    }
};

inline bool Prepare(std::string_view Name,std::vector<FSection>& Parts,FRefinedSection& Out)
{
    constexpr std::string_view Prefix="mod_disc_";
    if (!Name.starts_with(Prefix)) return true;
    Name.remove_prefix(Prefix.size());
    if (Name.size()<3 || Name[0]<'0' || Name[0]>'3' || Name[1]!='_') return true;
    const int Style=Name[0]-'0';
    Name.remove_prefix(2);
    const double R=Name.starts_with("s2_") ? 13.4 : Name.starts_with("s3_") ? 16. : 16.5;
    if (R!=16.5) Name.remove_prefix(3);
    const int Side=Name=="l" ? -1 : Name=="r" ? 1 : 0;
    if (!Side || Parts.size()!=1 || Parts.front().Material!=1) return true;
    const auto& Source=Parts.front();
    if (!Source.Vertices || !Source.Indices) return false;
    // Различаем исходную геометрию, уже запечённый диск и чужие версии.
    constexpr unsigned Original[]={9504,14364,9744,14604};
    if (Source.NumVertices!=Original[Style] || Source.NumIndices!=Source.NumVertices) return true;
    double Radius=0.;
    for (unsigned I=0;I<Source.NumVertices;++I)
    {
        const auto V=Source.Vertex(I);
        Radius=std::max(Radius,std::hypot(double(V.Position[0]),double(V.Position[2])));
    }
    if (std::abs(Radius-R)>.001) return true;
    FRefinedSection Next;
    Builder{Next,Side,Style,R}.Build();
    Out=std::move(Next);
    Parts[0]=Out.View(1);
    return true;
}
}
