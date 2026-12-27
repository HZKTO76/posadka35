// Экспедиционное оборудование 21214. Накладки остаются на своей съёмной панели.
#pragma once
#include "P35Niva.h"

namespace PosadkaBake::NivaTrail
{
using namespace Niva;
inline constexpr Surface Ochre{1,0xa84508,.45f,.24f},Edge{1,0xc86918,.39f,.32f},
    Powder{1,0x12151a,.48f,.42f},Zinc{1,0x4d5053,.35f,.76f};

struct Kit : Car
{
    explicit Kit(int P) : Car{false,P} {}

    void Stud(Vec P,Vec N,double R)
    {
        const auto A=N.Cross(std::abs(N.Z)>.9 ? Right : Up).Unit(),B=N.Cross(A);
        const auto Ring=[&](Surface Mat,int Count,double Min,double Max,double H,double D)
        {
            Grid(Mat,Count,1,N,[&](double U,double V)
            {
                const auto Axis=A*std::cos(2.*Pi*U)+B*std::sin(2.*Pi*U);
                return P+(Axis*std::lerp(Min,Max,V)+N*std::lerp(H,D,V))*R;
            });
        };
        Ring(Seal,12,.53,1.,.21,-.19);
        Ring(Zinc,6,.49,.64,.57,.14);
        Ring(Steel,6,.01,.49,.57,.57);
    }

    void Moulding(int S)
    {
        // Край повторителя на 86,65, основание ручки на 94,05 см.
        const double L=Panel<10 ? First+.39 : Panel<12 ? Pillar+.39 : -168.7;
        const double R=Panel<10 ? 168.7 : Panel<12 ? First-.39 : Pillar-.39;
        const int W=int(std::ceil((R-L)/3.));
        constexpr double Line[][2]={{87.04,-.11},{87.04,.19},{87.47,.43},{87.77,.51},
            {89.5,.51},{90.1,.51},{90.7,.51},{91.3,.51},{91.9,.51},{92.5,.51},
            {93.09,.51},{93.41,.41},{93.75,.19},{93.75,-.11}};
        const auto Node=[&](double U,int J)
        {
            const double X=std::lerp(L,R,U),Z=Line[J][0];
            return Vec{X,S*(Width(X,Z)+Line[J][1]),Z};
        };
        for (int J=0;J<13;++J)
        {
            const auto Finish=J<2 || J>=11 ? Seal : J==2 || J==10 ? Edge : Ochre;
            Grid(Finish,W,1,J==0 ? Up*-1. : J==12 ? Up : Right*S,
                [&](double U,double V){return Node(U,J+int(V));});
        }
        for (int End:{0,1})
        {
            Grid(Seal,1,11,Forward*(2.*End-1.),[&](double U,double V)
            {
                auto P=Node(End,1+int(std::lround(V*11.)));
                P.Y-=S*U*.71;
                return P;
            });
            if ((Panel<10 && End) || (Panel>=12 && !End))
            {
                Grid(Barrel,1,11,Right*S,[&](double U,double V)
                {
                    auto P=Node(End,1+int(std::lround(V*11.)));
                    P.X+=(1.-2.*End)*U*1.64;
                    P.Y+=S*.07;
                    return P;
                });
                // Рифлёная световозвращающая вставка на торцевой секции.
                const auto Prism=[&](double U,double V,double Height)
                {
                    const double X=End ? R-1.52-8.12*U : L+1.52+8.12*U;
                    const double Z=std::lerp(87.65,93.19,V);
                    return Vec{X,S*(Width(X,Z)+Height),Z};
                };
                const Surface Reflector=End ? Surface{1,0xdb710c,.24f,.34f} : Red;
                Grid(Reflector,3,32,Right*S,[&](double U,double V)
                    {return Prism(U,V,.605+.076*std::cos(V*Pi*16.));});
                for (double Side:{0.,1.})
                    Grid(Zinc,1,16,Right*S,[&](double U,double V)
                        {return Prism(Side+.016*U,V,.698);});
            }
        }
    }

    void Guard(int S)
    {
        // Развёртка рамки в сантиметрах. Тыльная плоскость решётки повторяет
        // наклон и выпуклость окна, не перекрывая вытяжные щели задней стойки.
        const auto WindowPoint=[&](double X,double Z,double D)
        {
            const double T=(3.6+Z)/(Gutter-Belt);
            return SideAt(S,std::lerp(GlassX(true,T)+15.,Pillar-4.2,X/108.),T,D);
        };
        const auto Bar=[&](double L,double R,double B,double T,double D,double H,Surface Mat)
        {
            const int W=int(std::ceil((R-L)/4.)),Rows=int(std::ceil((T-B)/3.));
            const auto At=[&](double U,double V,double Lift)
                {return WindowPoint(std::lerp(L,R,U),std::lerp(B,T,V),D+H*Lift);};
            for (int J:{0,1})
            {
                const double Sign=2.*J-1.;
                Grid(Mat,W,Rows,Right*(S*Sign),[&](double U,double V){return At(U,V,J);});
                Grid(Mat,W,1,Up*Sign,[&](double U,double V){return At(U,J,V);});
                Grid(Mat,Rows,1,Forward*Sign,[&](double U,double V){return At(J,U,V);});
            }
        };
        for (int I=1;I<=9;++I)
        {
            const double X=2.6+10.28*I;
            Bar(X-1.19,X+1.19,3.,41.2,1.54,.71,Ochre);
            Bar(X-.55,X+.55,4.,40.2,2.20,.24,Edge);
        }
        for (double Z:{14.8,29.4}) Bar(1.9,106.1,Z-1.06,Z+1.06,2.18,.71,Ochre);
        for (int K:{0,1})
        {
            const double X=K ? 103.7 : .35,Z=K ? 38.48 : .12;
            Bar(X,X+3.95,2.1,42.1,1.49,1.36,Ochre);
            Bar(X+.53,X+1.,5.15,39.05,2.82,.17,Edge);
            Bar(.4,107.6,Z,Z+5.6,1.95,1.18,Ochre);
            Bar(.76,107.24,Z+.48,Z+.89,3.08,.14,Edge);
            for (int J=0;J<=10;++J)
            {
                const double U=2.6+10.28*J;
                if (J%5==0)
                    Bar(U-1.57,U+1.57,Z+.28,Z+4.78,.28,1.77,Seal);
                Stud(WindowPoint(U,Z+2.8,3.13),Vec{0.,double(S),.28}.Unit(),J%5 ? .61 : .94);
            }
        }
    }

    void Spot(double Y)
    {
        const auto Ring=[&](Surface Mat,double R0,double R1,double X0,double X1,double Bulge=0.)
        {
            Grid(Mat,32,4,Forward,[&](double U,double V)
            {
                const double R=std::lerp(R0,R1,V);
                return Vec{std::lerp(X0,X1,V)+Bulge*4.*V*(1.-V),Y+R*std::cos(2.*Pi*U),178.4+R*std::sin(2.*Pi*U)};
            });
        };
        Ring(Powder,.01,5.98,30.2,25.8);
        Ring(Barrel,5.22,5.98,31.24,27.02);
        Ring(Seal,4.82,5.22,31.17,31.24);
        Ring(Steel,4.69,4.82,31.23,31.17);
        Ring(Lamp,.01,4.69,30.31,31.16,-.35);
        for (int I=-4;I<=4;++I)
            Grid(White,2,5,Forward,[&](double U,double T)
            {
                const double Q=I*.96+.13*(U-.5);
                const double Z=(2.*T-1.)*std::sqrt(21.-Q*Q);
                return Vec{31.38-.009*(Q*Q+Z*Z)+.061*std::sin(Pi*U),Y+Q,178.4+Z};
            });
        Ring(Surface{5,0x749599},.01,4.69,32.,31.24,.22);
        for (int S:{-1,1}) Stud({27.,Y+S*7.,178.4},Forward,.56);
    }

    void Rack()
    {
        // Шесть зажимов на водостоках. Поперечины проходят выше свода крыши.
        for (double X:{-132.,-64.,5.})
        {
            Box({X,0.,166.8},{4.6,132.,2.42},Powder,.42);
            for (int S:{-1,1})
            {
                Box({X,S*65.15,160.35},{8.96,3.16,2.13},Seal,.61);
                Box({X,S*66.43,160.37},{8.65,1.1,3.55},Zinc,.34);
                Box({X,S*63.6,163.81},{6.9,3.22,5.89},Powder,.71);
                Rod({X,S*65.4,160.62},{X,S*56.7,166.9},.92,Zinc,12);
                for (double D:{-2.52,2.52}) Stud({X+D,S*66.99,160.37},Right*S,.73);
            }
        }
        // Продольные профили с нескользящей дорожкой и отбортовкой по периметру.
        for (int J=-5;J<=5;++J)
        {
            const double Y=10.9*J;
            Box({-64.,Y,168.78},{168.,5.2,1.86},Powder,.37);
            Box({-64.,Y,169.84},{167.3,4.6,.45},Ochre,.16);
            for (double X:{-132.,-64.,5.}) Stud({X,Y,170.05},Up,.54);
        }
        for (int S:{-1,1})
        {
            Box({-64.,S*63.8,169.3},{169.,4.4,3.08},Powder,.5);
            Rod({-148.,S*64.6,173.4},{19.,S*64.6,173.4},1.04,Barrel,12);
            for (double X:{-147.,-108.,-66.,-24.,18.})
            {
                Rod({X,S*64.6,169.5},{X,S*64.6,173.4},.94,Barrel,10);
                Stud({X,S*66.02,169.3},Right*S,.73);
            }
            Box({S>0 ? 19. : -147.,0.,169.18},{3.2,127.6,2.8},Powder,.35);
            Box({18.,S*48.,174.4},{9.6,5.4,9.6},Barrel,.74);
            Rod({11.,S*48.,169.45},{20.,S*48.,180.43},1.2,Powder,12);
        }
        Rod({-147.,-65.,173.4},{-147.,65.,173.4},1.05,Barrel,12);
        Box({23.6,0.,178.4},{6.8,135.,15.45},Powder,1.52);
        Box({24.,0.,186.02},{9.1,134.,1.06},Black,.46);
        for (int I=-2;I<=2;++I) Spot(I*22.);
        for (int S:{-1,1})
        {
            // Защитные дуги не заслоняют лучи прожекторов.
            Rod({32.8,-65.,178.4+6.64*S},{32.8,65.,178.4+6.64*S},.77,Barrel,12);
            for (int J:{-1,1})
                Rod({26.55,J*64.86,178.4+6.64*S},{32.8,J*64.86,178.4+6.64*S},.77,Barrel,12);
            for (double Y:{55.,65.})
                Rod({32.8,Y*S,171.73},{32.8,Y*S,185.06},.69,Barrel,12);
            // Трафарет «4×4» на обеих боковых площадках балки.
            const auto Stroke=[&](double U0,double V0,double U1,double V1)
            {
                const Vec Stem{0.,U1-U0,V1-V0};
                const auto WidthDir=Stem.Cross(Forward).Unit();
                Grid(Edge,1,1,Forward,[&](double U,double V)
                    {return Vec{27.035,60.*S+U0,178.4+V0}+Stem*U+WidthDir*(.33*(V-.5));});
            };
            for (double X:{-2.8,2.8})
            {
                Stroke(X+.58,-1.73,X+.58,1.73);
                Stroke(X-1.08,-.46,X+.55,1.63);
                Stroke(X-1.08,-.46,X+1.11,-.46);
            }
            Stroke(-.86,-.91,.86,.91);
            Stroke(-.86,.91,.86,-.91);
        }
    }
};

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel<0 || Panel>14) return false;
    if (Panel!=0 && (Panel<8 || Panel>13)) return true;
    if (Parts.empty() || Parts.size()!=Storage.size()) return false;
    Kit Equipment(Panel);
    if (!Panel) Equipment.Rack();
    else
    {
        const int S=Panel%2 ? 1 : -1;
        Equipment.Moulding(S);
        if (Panel>=12) Equipment.Guard(S);
    }
    if (!Equipment.Valid) return false;
    for (unsigned M:{1,3,5})
    {
        auto& Extra=Equipment.Out[M];
        if (Extra.Indices.empty()) continue;
        const auto It=std::find_if(Parts.begin(),Parts.end(),[&](const auto& P){return P.Material==M;});
        if (It==Parts.end())
        {
            Parts.push_back({M,0,0,nullptr,nullptr});
            Storage.push_back(std::move(Extra));
        }
        else
        {
            auto& Dest=Storage[It-Parts.begin()];
            const auto FirstIndex=std::uint32_t(Dest.Vertices.size());
            Dest.Vertices.insert(Dest.Vertices.end(),Extra.Vertices.begin(),Extra.Vertices.end());
            for (auto I:Extra.Indices) Dest.Indices.push_back(FirstIndex+I);
        }
    }
    for (std::size_t I=0;I<Parts.size();++I) Parts[I]=Storage[I].View(Parts[I].Material);
    return true;
}
}
