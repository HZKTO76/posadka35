// ВАЗ-2108, 2109 и 21099. Внутренняя арматура перед подгонкой габаритов.
// Сантиметры UE. Рулевая колонка остаётся на каркасе, руль запекается отдельно.
#pragma once
#include "P35Niva.h"
#include "P35Vintage.h"
#include "../../Posadka35/PosadkaSamaraDials.h"
#include "P35Samara.h"

namespace PosadkaBake::SamaraCabin
{
using Niva::Surface;
using Niva::Vec;
using Niva::Forward;
using Niva::Up;
using Niva::Right;
using Niva::Pi;
using Coachwork::FrontTrim::Match;
constexpr Vec Face{-1.,0.,0.};
constexpr Surface Vinyl{1,0x17191d,.66f,.025f},Padded{1,0x23272b,.76f,.01f},
    Polymer{1,0x0b0d10,.41f,.045f},Rim{1,0x313437,.34f,.1f},Ink{1,0xcad2c7,.5f,.025f},
    Soot{1,0x010102,.85f,0},DialBlack{1,0x050608,.61f,0},Copper{1,0xdd490d,.31f,.03f},
    Red{1,0xaa0a05,.45f,.02f},Blue{1,0x09388f,.39f,.04f},Green{1,0x0e4223,.41f,.03f},
    Amber{1,0xa13907,.37f,.06f},Steel{1,0x888b8f,.27f,.8f},Rubber{1,0x040506,.59f,.01f},
    Lining{1,0x14161a,.94f,0},Stitch{1,0x37383b,.89f,.01f};

// Стрелка в локальных координатах оси. Для хэтчбека 2109
// размер подстраивается масштабом компонента под радиус шкалы.
inline bool Pointer(FRefinedSection& Part)
{
    Niva::Car G{false,0};
    constexpr double Radius=PosadkaSamaraDials::ReferenceRadius;
    G.Rod(Up*(-.21*Radius),Up*(.845*Radius),.104,Copper,8);
    if (!G.Valid || G.Out[1].Indices.empty()) return false;
    Part=std::move(G.Out[1]);
    return true;
}

struct Interior
{
    int Id;
    Niva::Car G{false,0};
    bool Running=false;

    // Разметка на плоскости щитка. Все знаки остаются на отрывной секции.
    void Line(Vec P,Vec A,Vec B,double Width,Surface F)
    {
        const auto D=(B-A).Cross(Forward).Unit()*Width;
        G.Grid(F,1,1,Face,[&](double U,double V){return P+A+(B-A)*U+D*(V-.5);});
    }
    void Print(Vec P,double W,double H,Surface F)
    {
        G.Grid(F,1,1,Face,[&](double U,double V){return P+Right*(W*(U-.5))+Up*(H*(V-.5));});
    }
    struct Mark { double Y,Z; };
    void Trace(Vec P,double K,std::initializer_list<Mark> Path,double W=.09,Surface F=Ink)
    {
        auto A=*Path.begin();
        for (auto B=Path.begin()+1;B!=Path.end();++B)
        {
            const Vec U{0.,K*A.Y,K*A.Z},V{0.,K*B->Y,K*B->Z};
            const auto D=(V-U).Unit()*(W*.19);
            Line(P,U-D,V+D,W,F);
            A=*B;
        }
    }
    void Oval(Vec P,double W,double H,double Stroke,Surface F)
    {
        constexpr int Segments=12;
        auto At=[&](int J){return Vec{0.,W*std::cos(2.*Pi*J/Segments),H*std::sin(2.*Pi*J/Segments)};};
        for (int J=0;J<Segments;++J) Line(P,At(J),At(J+1),Stroke,F);
    }
    void Digits(Vec P,int Value,double H,Surface F)
    {
        const int Count=Value>99 ? 3 : Value>9 ? 2 : 1;
        for (int I=0;I<Count;++I)
        {
            const Vec O=P+Right*((.5*(Count-1)-I)*H*.74);
            const double W=H*.105;
            const auto Stroke=[&](std::initializer_list<Mark> T){Trace(O,H*.25,T,W,F);};
            switch (Value%10)
            {
                case 0: Oval(O,H*.249,H*.48,W,F); break;
                case 1: Stroke({{-.8,1.2},{.29,1.91},{.29,-2}}); break;
                case 2: Stroke({{-1,1},{-.65,1.76},{0,2},{.69,1.76},{1,1.11},{.77,.44},{-1,-1.84},{1.1,-1.84}}); break;
                case 3: Stroke({{-.88,1.86},{.83,1.86},{-.16,.24},{.55,.18},{.93,-.35},{.83,-1.39},{.22,-1.95},{-.52,-1.86},{-.94,-1.26}}); break;
                case 4: Stroke({{.62,2},{-1.08,-.74},{1.06,-.74}}); Stroke({{.53,.43},{.53,-2}}); break;
                case 5: Stroke({{.86,1.87},{-.73,1.87},{-.91,.06},{-.05,.56},{.69,.27},{.95,-.51},{.75,-1.47},{.05,-2},{-.79,-1.68}}); break;
                case 6: Oval(O-Up*(H*.18),H*.244,H*.29,W,F); Stroke({{-.98,-.65},{-.89,.42},{-.38,1.62},{.37,2},{.87,1.62}}); break;
                case 7: Stroke({{-.96,1.83},{.99,1.83},{-.49,-1.97}}); break;
                case 8: Oval(O-Up*(H*.24),H*.242,H*.24,W,F); Oval(O+Up*(H*.24),H*.219,H*.23,W,F); break;
                case 9: Oval(O+Up*(H*.18),H*.244,H*.29,W,F); Stroke({{.98,.65},{.79,-.51},{.18,-1.7},{-.39,-2},{-.87,-1.62}}); break;
            }
            Value/=10;
        }
    }

    void Indicator(Vec P,int S,int J)
    {
        if (J==1)
        {
            Trace(P,1.,{{S*.4,.43},{S*.91,0},{S*.4,-.43}},.132);
            Print(P,.98,.14,Ink);
        }
        else if (!J && S<0)
        {
            Trace(P,.78,{{-1.,-.44},{-1.,.44},{1.,.44},{1.,-.44},{-1.,-.44}});
            for (double D:{-.45,.45})
            {
                Print(P+Right*D+Up*.45,.29,.15,Ink);
                Print(P+Right*D,.37,.09,Ink);
            }
            Print(P+Right*.45,.095,.39,Ink);
        }
        else if (J==2 || (J==4 && S<0))
        {
            const double T=J==4 ? 1. : 0.;
            Trace(P,.78,{{-.31,-.55},{-.31,.55},{.23,.55},{.57,.18},{.57,-.16},{.23,-.55},{-.31,-.55}});
            for (int K=-1;K<=1;++K) Line(P,{0,-.86,K*.31-.16*T},{0,-.36,K*.31},.11,Ink);
        }
        else if (J==3 && S>0)
        {
            Trace(P,.8,{{-.67,-.56},{-.67,.53},{.01,.53},{.01,-.56},{-.67,-.56}});
            Trace(P,.8,{{.01,-.1},{.33,-.12},{.34,-.52},{.7,-.52},{.7,.24},{.47,.51}});
            Print(P+Vec{0,-.26,.18},.28,.18,Ink);
        }
        else if (J==5 || !J)
        {
            Oval(P,.46,.45,.091,Ink);
            Print(P+Up*.14,.13,.34,Ink);
            Print(P-Up*.22,.14,.14,Ink);
            for (int T:{-1,1}) Trace(P,1.,{{T*.58,-.39},{T*.73,0.},{T*.58,.39}});
        }
        else
        {
            Trace(P,.82,{{-.81,.18},{-.49,-.46},{.3,-.46},{.88,.18},{1.17,-.08},{.9,.38},{.37,.12},{-.81,.18}});
            Print(P+Vec{0,-.24,.24},.15,.28,Ink);
            Print(P+Vec{0,-.24,.4},.61,.11,Ink);
        }
    }

    // Точка C на лицевой стороне кнопки, торец и фаска разделены.
    void Stud(Vec C,Vec N,double R,double Depth,Surface F,int Count=16)
    {
        const auto A=N.Cross(std::abs(N.Z)>.91 ? Right : Up).Unit(),B=N.Cross(A);
        auto Arc=[&](double U){return A*std::cos(U*2.*Pi)+B*std::sin(U*2.*Pi);};
        const auto Lip=std::min(R*.14,Depth*.54);
        G.Grid(F,Count,2,A,[&](double U,double V)
        {
            return C+Arc(U)*(V==1. ? R-Lip : R)-N*(V==0. ? Depth : V==1. ? 0. : Lip);
        });
        auto& M=G.Out[1];
        const auto Start=std::uint32_t(M.Vertices.size());
        for (int K=-1;K<Count;++K)
        {
            const auto Q=K<0 ? C : C+Arc(double(K)/Count)*(R-Lip);
            FVertex V{{float(Q.X),float(Q.Y),float(Q.Z)},{float(N.X),float(N.Y),float(N.Z)},{},{}};
            Vintage::FinishVertex(V,{F.RGB,F.R,F.M});
            M.Vertices.push_back(V);
            if (K>=0) M.Indices.insert(M.Indices.end(),{Start,Start+1+(K+1)%Count,Start+1+K});
        }
    }

    void Gauge(Vec P,double R,int Steps,int Increment,double Position)
    {
        Stud(P+Forward*.09,Face,R+.22,.57,Polymer,40);
        Stud(P,Face,R,.25,DialBlack,40);
        const int Minor=Increment==20 ? 4 : 5;
        const double Sweep=Steps>=8 ? PosadkaSamaraDials::Sweep : 2.45;
        auto Radial=[&](double T){const auto A=Sweep*(T-.5);return Vec{0.,std::sin(A),std::cos(A)};};
        for (int J=0;J<=Steps*Minor;++J)
        {
            const double T=double(J)/(Steps*Minor);
            const bool Major=J%Minor==0;
            const auto D=Radial(T);
            const auto F=(Increment==1 && T>.76) || (Steps==4 && J>=18) ? Red : Ink;
            Line(P+Face*.046,D*(R*(Major ? .76 : .86)),D*(R*.956),Major ? .109 : .057,F);
            if (Major && Increment) Digits(P+D*(R*.595)+Face*.054,J/Minor*Increment,.6,F);
        }
        const auto D=Radial(Position);
        if (Steps<8 || !Running)
            G.Rod(P-D*(R*.21)+Face*.21,P+D*(R*.845)+Face*.21,.104,Copper,6);
        Stud(P+Face*.355,Face,.57,.46,Polymer);
        Stud(P+Face*.42,Face,.23,.1,Rim,10);
        if (Increment==20)
        {
            const Vec K=P+Face*.066+Up*1.51;
            Trace(K,.18,{{-5,-1},{-5,1}},.065);
            Trace(K,.18,{{-3.5,1},{-5,0},{-3.5,-1}},.065);
            Trace(K,.18,{{-2.72,-1},{-2.72,1},{-1.63,-.3},{-.6,1},{-.6,-1}},.065);
            Trace(K,.18,{{.13,-1.24},{1.46,1.41}},.065);
            Trace(K,.18,{{2.17,1},{2.17,.12},{3.83,.12}},.065);
            Trace(K,.18,{{3.83,1},{3.83,-1}},.065);
            const auto O=P+Face*.057-Up*(R*.44);
            Print(O,4.18,1.01,Soot);
            for (int J=0;J<6;++J)
            {
                const auto Q=O+Right*((J-2.5)*.67);
                Print(Q+Face*.021,.6,.88,J==5 ? Ink : Vinyl);
                Digits(Q+Face*.04,0,.57,J==5 ? DialBlack : Ink);
            }
        }
    }

    // Сечение отдельного козырька. Нижний край выше вала рулевой колонки.
    void Cluster()
    {
        const bool Tall=Id==2;
        const double Z=Tall ? 88.21 : 87.26;
        struct Bead {double X,W,H; Surface F;};
        const Bead Rows[]={{74.,20.,8.1,Vinyl},{66.,20.23,8.4,Vinyl},{56.,19.47,8.27,Vinyl},
            {55.54,19.16,8.03,Rim},{55.44,18.8,7.68,Polymer},{55.81,18.54,7.39,Polymer},
            {64.39,18.25,7.1,DialBlack}};
        for (int I=1;I<int(std::size(Rows));++I)
            G.Grid(Rows[I].F,64,2,I<=2 ? Right : I>=5 ? Right*(-1.) : Face,[&](double U,double V)
            {
                const double C=std::cos(2.*Pi*U),S=std::sin(2.*Pi*U);
                const double R=std::pow(std::pow(C,10.)+std::pow(S,10.),-.1);
                const auto A=Rows[I-1],B=Rows[I];
                return Vec{std::lerp(A.X,B.X,V)-1.79*S*R,
                    -36.+std::lerp(A.W,B.W,V)*C*R,Z+std::lerp(A.H,B.H,V)*S*R};
            });
        G.Box({65.1,-36,Z},{6.61,38.16,15.39},Soot,.42);
        constexpr double X=61.38;
        for (int I=0;I<PosadkaSamaraDials::Count(Id);++I)
        {
            const auto [P,R,Limit]=PosadkaSamaraDials::Get(Id,I);
            const Vec Center{P.X-(Id==13 ? 2. : 0.),P.Y,P.Z-(Id==13 ? 3. : 0.)};
            Gauge(Center,R,int(Limit/(I ? 1000. : 20.)),I ? 1 : 20,I ? .105 : 0.);
        }
        if (!Tall)
        {
            for (int J=0;J<2;++J)
            {
                Gauge({X,-45.02,Z+(J ? -3.13 : 3.13)},2.33,4,0,J ? .23 : .38);
                const Vec Q{X,-26.86,Z+(J ? -3.13 : 3.13)};
                Gauge(Q,2.37,4,0,J ? .64 : .22);
            }
        }
        for (int S:{-1,1})
        {
            if (Tall) Gauge({X,-36.+S*14.73,Z+2.86},2.33,4,0,S>0 ? .51 : .23);
            const int Count=Tall ? 3 : 6;
            for (int J=0;J<Count;++J)
            {
                const Vec P{X,-36.+S*(Tall ? 14.86 : 15.03),Z-4.84+J*1.91};
                G.Box(P,{1.1,3.33,1.57},Polymer);
                const auto B=P+Face*.58;
                Print(B,2.96,1.28,J==1 ? Green : J==3 ? Amber : J==0 ? Red : Rim);
                Indicator(B+Face*.036,S,J);
            }
        }
        // Боковые клавиши и личинка замка зажигания на колонке.
        for (int S:{-1,1})
        {
            const Vec P{62.,-36.+14.8*S,76.01};
            G.Box(P,{15.,8.25,4.11},Polymer,.58);
            G.Box(P-Forward*7.81,{1.4,6.23,2.92},Vinyl,.32);
            for (int J=0;J<4;++J) Print(P+Face*8.55+Right*(J*.59-.88),.25,1.,Ink);
        }
        const Vec K{42.,-31.98,79.65};
        Stud(K+Right*.98,Right,2.08,2.5,Polymer);
        Stud(K+Right*1.28,Right,1.5,.51,Steel);
        G.Box(K+Right*1.32,{.32,.12,1.83},Soot);
    }

    void Vent(Vec P,double W,double H)
    {
        G.Box(P+Forward*1.74,{3.91,W+.61,H+.72},Rubber,.33);
        G.Box(P+Face*.29,{.27,W-.15,H-.12},Soot);
        for (int J=1;J<=5;++J)
            G.Box(P+Face*.48+Right*((J-3)*W/6.),{.19,.125,H-.27},Polymer);
        for (int J=-1;J<=1;++J)
        {
            const auto A=P+Face*.56+Up*(J*H*.24);
            G.Box(A,{.37,W-.31,.194},Vinyl);
            Print(A+Face*.205,W-.38,.051,Rim);
        }
        for (int S:{-1,1})
        {
            G.Box(P+Face*.42+Up*(S*(H*.5-.07)),{.78,W,.18},Polymer);
            G.Box(P+Face*.47+Right*(S*(W*.5-.07)),{.78,.21,H},Polymer);
        }
        G.Box(P+Face*.93+Right*1.8,{.63,1.81,.61},Rim,.16);
    }

    void Console()
    {
        // Две половины кожуха сходятся у щели вещевого кармана.
        G.Box({69.7,0.,64.61},{17.4,27.4,36.4},Vinyl,1.12);
        G.Box({61.14,0.,65.21},{1.78,26.65,34.1},Rubber,.5);
        for (int S:{-1,1})
        {
            G.Box({60.01,S*12.95,64.64},{1.32,.68,34.16},Padded,.28);
            Vent({59.59,S*6.31,79.11},11.81,5.36);
        }
        G.Box({59.86,0.,75.54},{1.71,25.78,.67},Rim,.25);
        for (int J=-2;J<=2;++J)
        {
            const Vec P{59.91,J*4.86,73.02};
            G.Box(P,{.97,4.46,4.13},Polymer,.37);
            G.Box(P+Face*.63,{1.08,4.02,3.45},J==0 ? Red : Vinyl,.36);
            const auto L=P+Face*1.21;
            if (J==0)
            {
                for (int S:{-1,1}) Line(L,Right*(S*.92)-Up*.64,Up*.89,.14,Ink);
                Line(L,Vec{0,-.92,-.64},Vec{0,.92,-.64},.14,Ink);
            }
            else if (J==1)
            {
                for (int S:{-1,1})
                {
                    Print(L+Up*(S*.52),1.92,.119,Ink);
                    Print(L+Right*(S*.9),.14,1.12,Ink);
                }
                for (int I=-1;I<=1;++I) Print(L+Right*(I*.48),.11,1.57,Ink);
            }
            else if (J!=2)
            {
                for (int I=-1;I<=1;++I)
                    Line(L,Vec{0,-.95,I*.39-.18},Vec{0,-.18,I*.39},.113,Ink);
                for (int I=0;I<7;++I)
                {
                    auto Q=[](int N){return Vec{0,.14+.69*std::sin(N*Pi/7.),.64*std::cos(N*Pi/7.)};};
                    Line(L,Q(I),Q(I+1),.124,Ink);
                }
                Print(L+Right*.14,.112,1.39,Ink);
            }
        }
        G.Box({59.9,0.,67.17},{1.53,24.74,6.87},Padded,.31);
        for (int J=0;J<3;++J)
        {
            const Vec P{59.094,0.,69.45-J*2.19};
            Print(P,16.38,.56,Soot);
            const Vec Knob=P+Face*.75+Right*(J==0 ? -4.21 : J==1 ? .47 : 6.78);
            G.Box(Knob,{1.83,1.54,1.08},Rubber,.33);
            Print(Knob+Face*.95,1.07,.203,Rim);
        }
        for (int J=0;J<17;++J)
            Print({59.082,(J-8)*.91,66.21},.81,.22+.025*J,J<8 ? Blue : Red);
        for (int S:{-1,1})
        {
            const Vec P{59.02,S*10.38,67.32};
            Stud(P,Face,1.68,1.05,Rubber);
            Stud(P+Face*.74,Face,1.28,.86,Polymer);
            Print(P+Face*.77+Up*.67,.18,.78,Ink);
        }
        // Ниша DIN. Задняя стенка остаётся в тени за выступающей рамкой.
        G.Box({59.9,0.,60.32},{1.18,23.3,6.05},Soot,.21);
        for (int S:{-1,1})
        {
            G.Box({58.78,S*11.56,60.32},{3.4,.95,6.49},Vinyl,.23);
            G.Box({58.78,0.,60.32+S*2.95},{3.4,22.52,.67},Polymer,.24);
            G.Box({59.47,S*11.24,49.41},{4.4,.77,2.73},Polymer,.3);
        }
        G.Box({59.12,2.21,53.91},{3.36,19.57,5.72},Padded,.44);
        G.Box({57.28,2.16,55.94},{1.63,17.31,.74},Polymer,.19);
        Stud({59.9,-9.94,54.46},Face,1.98,.91,Steel);
        Stud({58.45,-9.94,54.46},Face,1.52,1.72,Polymer);
        G.Box({67.3,0.,46.68},{17.66,24.66,2.28},Polymer,.51);
        G.Box({69.9,0.,40.9},{13.34,17.86,13.54},Rubber,.55);
        for (int S:{-1,1}) G.Box({58.83,S*7.15,39.44},{17.8,1.11,6.32},Vinyl,.41);
    }

    void Dashboard()
    {
        // Штатное основание под лобовым стеклом сохранено. Верхняя полка,
        // полоса вспененного пластика и нижняя кромка стыкуются с ним.
        G.Box({69.63,0.,78.85},{11.13,141.4,4.67},Vinyl,1.55);
        G.Box({66.02,0.,77.24},{4.38,140.23,.71},Polymer,.29);
        G.Box({66.51,27.84,81.24},{5.48,68.61,1.05},Padded,.4);
        G.Box({67.25,28.1,82.04},{1.63,66.72,1.22},Vinyl,.45);
        G.Box({70.53,36.56,69.74},{9.87,41.29,14.61},Rubber,.98);
        G.Box({66.45,36.56,69.73},{2.16,40.7,14.01},Padded,.65);
        const Vec Pull{65.38,36.56,73.87};
        G.Box(Pull,{1.25,7.75,3.82},Rubber,.44);
        G.Box(Pull+Face*.58+Up*.54,{1.27,7.,2.1},Vinyl,.34);
        G.Box(Pull+Face*1.08-Up*.21,{.72,6.7,.45},Rim,.19);
        G.Box({71.93,36.66,58.61},{14.61,43.53,1.27},Polymer,.6);
        G.Box({64.82,36.66,59.91},{1.48,43.49,2.26},Vinyl,.45);
        for (int S:{-1,1})
        {
            G.Box({69.3,S*63.65,69.22},{8.92,13.02,14.07},Vinyl,.91);
            Vent({64.24,S*63.63,72.47},11.27,4.94);
        }
        G.Box({68.13,28.,88.64},{1.87,71.5,.54},Vinyl,.21);
        for (int S:{-1,1})
        {
            G.Box({81.,S*27.5,92.49},{3.28,44.,.82},Rubber,.36);
            for (int I=-1;I<=1;++I) G.Box({81.+.81*I,S*27.5,92.92},{.33,43.,.16},Soot);
            for (int I=-2;I<=2;++I) G.Box({81.,S*27.5+I*8.3,93.04},{2.84,.28,.16},Vinyl);
        }
        Cluster();
        Console();
    }

    static constexpr Surface Mat{1,0x090a0c,.78f,.017f},Grip{1,0x111317,.54f,.017f},
        Stem{1,0x181b1e,.38f,.017f},Label{1,0xb9bfb9,.51f,.017f};

    void Floor()
    {
        for (int S:{-1,1})
        {
            const Vec C{31.,S*36.,24.18};
            G.Box(C,{58.,44.,.71},Mat,.31);
            for (int J:{-1,1})
            {
                G.Box(C+Vec{28.42*J,0.,.48},{.78,43.32,.61},Grip,.27);
                G.Box(C+Vec{0.,21.46*J,.48},{56.28,.81,.61},Grip,.27);
            }
            // Выпуклые продольные рёбра с пологими торцами.
            for (int I=-9;I<=9;++I)
                G.Grid(Grip,10,4,Up,[&](double U,double V)
                {
                    constexpr double H[]={.24,.55,.64,.55,.24};
                    return C+Vec{54.*(U-.5),2.13*I+1.45*(V-.5),U==0. || U==1. ? .24 : H[int(V*4)]};
                });
        }
        const double X=Id==13 ? 68. : 66.;
        G.Box({X,-36.,56.},{9.,40.,6.},Mat,.71);
        for (int I=0;I<3;++I)
        {
            const bool Gas=I==2;
            const double Y=-49.2+I*13.39,W=Gas ? 5.31 : 7.92,H=Gas ? 14. : 6.95;
            const Vec P{X-(Gas ? 8.4 : 13.9),Y,Gas ? 34.83 : 36.96};
            const Vec K{X-4.,Y,46.};
            G.Rod({X,Y,55.},K,.87,Stem,10);
            G.Rod(K,P,.9,Stem,10);
            const auto Begin=G.Out[1].Vertices.size();
            G.Box(P,{2.19,W,H},Mat,.91);
            G.Box(P+Face*1.09,{.52,W-.87,H-.68},Grip,.21);
            for (int J=-2;J<=2;++J)
                G.Box(P+Face*1.36+(Gas ? Right*.76 : Up*.91)*J,
                    Gas ? Vec{.31,.39,H-1.41} : Vec{.34,W-1.47,.41},Mat,.11);
            for (auto J=Begin;J<G.Out[1].Vertices.size();++J)
                if (!Vintage::Transform(G.Out[1].Vertices[J],[&](Coachwork::V3 Q)
                {
                    const double A=Q.X-P.X,B=Q.Z-P.Z;
                    Q.X=P.X+.8*A+.6*B;
                    Q.Z=P.Z-.6*A+.8*B;
                    return Q;
                })) G.Valid=false;
        }
    }

    void Boot()
    {
        const Vec P{Id==13 ? 11.6 : -2.4,0.,37.68};
        // Нижняя рамка остаётся на туннеле. Верхняя манжета охватывает
        // штатный шток с учётом его наклона в продольной плоскости.
        struct Ring {double Z,X,Y;};
        constexpr Ring Rows[]={{0.,8.23,6.76},{.93,8.21,6.74},{1.51,6.17,5.12},
            {2.13,7.43,6.04},{2.85,7.38,5.92},{3.59,5.03,4.21},
            {4.22,6.15,5.14},{4.94,6.02,5.01},{5.78,3.87,3.21},
            {6.41,4.84,3.96},{7.09,4.64,3.72},{8.11,2.59,2.14},
            {8.63,3.2,2.74},{9.27,3.01,2.44},{10.7,1.32,1.19},
            {11.61,1.29,1.18},{11.81,.62,.61}};
        for (int J=1;J<int(std::size(Rows));++J)
            G.Grid(J>=15 ? Stem : J%3==2 ? Mat : Grip,24,1,Forward,[&](double U,double V)
            {
                const auto R=Rows[J-1+int(V)];
                const double A=2.*Pi*U,X=std::cos(A),Y=std::sin(A);
                const double T=std::pow(X*X*X*X+Y*Y*Y*Y,-.25);
                const double D=std::lerp(T,1.,R.Z/11.81);
                return P+Vec{.043*R.Z+R.X*X*D,R.Y*Y*D,R.Z};
            });
    }

    void Stalks()
    {
        const Vec C{Id==13 ? 43. : 29.,-36.,Id==13 ? 82.5 : 79.5};
        G.Box(C,{8.41,11.51,7.81},Mat,1.87);
        for (int S:{-1,1})
        {
            const Vec N=Right*S;
            const auto K=C+N*10.42+Up*1.7;
            const auto End=C+N*19.8+Up*3.7+Face*4.88;
            G.Rod(C+N*5.2,K,.89,Stem,10);
            G.Rod(K,End,.88,Stem,10);
            G.Box(End,{2.94,8.41,3.31},Grip,1.05);
            G.Box(End+N*3.24,{3.11,1.41,3.44},Mat,.53);
            const auto P=End+Face*1.51;
            if (S<0)
            {
                Print(P,3.5,.17,Label);
                for (int J:{-1,1})
                    for (int L:{-1,1}) Line(P,{0.,J*1.73,0.},{0.,J*.93,L*.72},.15,Label);
            }
            else
            {
                Trace(P,1.,{{-1.7,.41},{0.,.8},{1.7,.41},{1.,-.78},{-1.,-.78},{-1.7,.41}},.12,Label);
                Line(P,{0.,0.,-.76},{0.,.77,.66},.16,Label);
            }
        }
    }

    void Rest(int S)
    {
        const double Seat=Id==13 ? -59.54 : -72.2;
        const double SeatTop=Id==13 ? 109.57 : 110.59;
        const Vec Base{Seat,36.*S,SeatTop};
        const Vec Lean{-.19,0.,1.};
        for (int J:{-1,1})
        {
            const auto P=Base+Right*(J*5.51);
            G.Rod(P-Lean*2.3,P+Lean*8.2,.69,Steel,12);
            Stud(P+Up*.86,Up,1.39,2.1,Polymer);
            Stud(P+Up*1.17,Up,1.08,.53,Rim);
            Stud(P+Lean*6.26,Up,.98,1.1,Rubber);
        }
        // Подушка построена вдоль оси Y. Боковые швы вшиты в те же
        // сечения чехла, с валиком по всему замкнутому контуру.
        struct Row { double Y,R; };
        constexpr Row Rows[]={{0.,1.},{5.,1.014},{9.92,1.},{10.5,.98},
            {10.69,.991},{10.84,.991},{10.99,.974},{11.82,.931},{12.73,.825},
            {13.38,.66},{13.76,.43},{13.89,.17},{13.93,.018}};
        const Surface Cloth=Id==12 ? Surface{1,0x221e1c,.91f,0.f} : Surface{1,0x202328,.91f,0.f};
        for (int J:{-1,1})
        {
            const auto Origin=Base+Lean*12.87;
            const auto At=[&](double U,Row R)
            {
                const double A=U*2.*Pi,X=std::cos(A),Z=std::sin(A);
                const double Q=R.R*std::pow(std::pow(X,4.)+std::pow(Z,4.),-.25);
                return Origin+Right*(J*R.Y)+Lean*(Z*Q*7.64)+Vec{1.,0.,.19}*(X*Q*5.81);
            };
            for (int K=1;K<int(std::size(Rows));++K)
                G.Grid(K==4 || K==5 ? Stitch : K>5 ? Lining : Cloth,32,1,Forward,
                    [&](double U,double V){return At(U,Rows[K-1+int(V)]);});
            Stud(Origin+Right*(J*13.94),Right*J,.22,.098,Lining,12);
        }
    }

    void Door(int Panel)
    {
        const bool Front=Panel<12;
        const int S=Panel%2 ? 1 : -1;
        const Vec N=Right*(-S);
        const double X=Front ? Id==13 ? 47.7 : Id==12 ? 35.76 : 39.92 : Id==13 ? -34.6 : -40.72;
        const double Y=Id==13 ? 76.82 : 75.;
        const auto At=[&](double U,double D,double Z){return Vec{X+U,S*(Y-D),Z};};
        if (!Front && Id==12)
        {
            // У трёхдверной машины здесь неподвижная облицовка арки.
            G.Box({-64.,S*(Y+.28),76.18},{22.78,2.53,18.97},Vinyl,.97);
            G.Box({-64.,S*(Y-.93),76.18},{21.34,.64,16.86},Lining,.27);
            G.Box({-64.,S*(Y-1.36),67.91},{21.11,4.45,2.37},Padded,.82);
            return;
        }
        const double L=Front ? Id==12 ? 51.3 : 41.5 : 29.4;
        G.Box(At(-.5*L,2.86,59.72),{L,8.52,3.63},Polymer,1.11);
        G.Box(At(-.5*L,2.92,61.38),{L-.43,8.25,1.37},Padded,.61);
        const Vec Low=At(-3.65,5.41,61.03),High=At(-.68,4.81,76.47);
        G.Box(At(-.68,2.12,76.47),{4.61,7.31,3.95},Polymer,.98);
        G.Rod(Low,High,1.63,Polymer,12);
        G.Rod(Low+N*1.07,High+N*1.16,.81,Vinyl,10);
        Stud(Low+N*1.98,N,.84,.83,Rim);
        Stud(High+N*1.98,N,.83,.93,Rim);
        const auto P=At(-11.51,.19,75.41);
        G.Box(P,{12.17,2.49,5.52},Polymer,.73);
        G.Box(P+N*1.07,{10.92,1.06,4.34},Soot,.31);
        G.Box(P+N*2.18+Up*.52,{8.93,1.67,1.69},Rim,.55);
        G.Box(P+N*3.+Up*.91,{7.91,.24,.17},Steel);
        const Vec Crank=Front ? At(9.2,1.23,53.28) : At(-1.94,1.69,53.58);
        Stud(Crank,N,2.73,2.89,Polymer,22);
        Stud(Crank+N*1.12,N,1.98,1.56,Vinyl,18);
        const auto End=Crank-Forward*7.19-Up*4.88;
        G.Rod(Crank+N*.97,End+N*.97,1.08,Polymer,10);
        Stud(End+N*3.99,N,1.66,3.7,Polymer);
        Stud(End+N*4.04,N,1.14,.21,Rim);
        if (!Front) return;
        const double Length=L+10.;
        G.Box(At(-.5*L,2.14,34.33),{Length,7.72,1.76},Polymer,.52);
        G.Box(At(-.5*L,5.48,39.01),{Length,1.47,10.54},Vinyl,.64);
        G.Box(At(-.5*L,5.42,44.24),{Length,1.68,.87},Polymer,.33);
        for (int J:{-1,1})
            G.Box(At(-.5*L+J*(Length*.5-.51),2.14,39.22),{1.08,7.73,10.26},Vinyl,.41);
    }
};

inline bool ExistingDash(const FVertex& V)
{
    const auto [X,Y,Z]=Vintage::Point(V);
    if (X<62. || X>91. || Z<48. || Z>101. || std::abs(Y)>60.) return false;
    const auto R=V.Color[0];
    return (R==12 && (Match(V,.7,0.) || Match(V,.8,0.))) || (R==16 && Match(V,.75,0.)) ||
        (R==13 && Match(V,.4,0.)) || (R==26 && Match(V,.3,.5)) || (R==9 && Match(V,.25,0.)) ||
        (R==19 && Match(V,.4,0.)) || (R==2 && Match(V,.5,0.));
}

inline bool ExistingHandle(const FVertex& V)
{
    const auto [X,Y,Z]=Vintage::Point(V);
    if (X< -86. || X>54. || Z<50. || Z>78. || std::abs(Y)<64. || std::abs(Y)>79.) return false;
    return (V.Color[0]==17 && Match(V,.7,0.)) || (V.Color[0]==199 && Match(V,.25,1.)) ||
           (V.Color[0]==13 && Match(V,.5,0.));
}

inline bool ExistingBoot(const FVertex& V)
{
    const auto [X,Y,Z]=Vintage::Point(V);
    return X> -13. && X<23. && std::abs(Y)<8. && Z>=37.55 && Z<46. &&
        (Match(V,.73,0.) || Match(V,.63,0.) || Match(V,.61,0.));
}

inline bool ExistingRest(const FVertex& V)
{
    const auto [X,Y,Z]=Vintage::Point(V);
    if (X> -45. || X< -90. || Z<106. || std::abs(Y)>53.) return false;
    return (V.Color[0]==19 && Match(V,.9,0.) && Z>113.) || (V.Color[0]==199 && Match(V,.2,1.));
}

// Каркас меняет положение стоек и стекла. Приборы, рулевая колонка
// и сиденья остаются в системе координат салона, ручки едут с дверьми.
inline bool Preserve(const FVertex& V)
{
    const auto [X,Y,Z]=Vintage::Point(V);
    const auto A=std::abs(Y);
    if (std::abs(V.UV[1]+12.017)<.0005 && A<61. && X<74. && X> -13.) return true;
    if (A>78. || Z<24. || Z>132.) return false;
    if (X<10. && X> -130. && A<64. && Z<113. &&
        ((V.Color[0]>=13 && (Match(V,.90,0.) || Match(V,.92,0.))) ||
         (V.Color[0]>=30 && Match(V,.95,0.)))) return true;
    if (X>0. && X<80. && Y<0. && Z>65. && Match(V,.52,0.)) return true;
    if (X>60. && X<115. && Z>49. && V.Color[0]==13 && Match(V,.82,0.)) return true;
    const bool Dash=X>38. && X<86. && Z>32. && Z<100. && (X>61. || A<62.);
    const bool Rest=X> -86. && X< -47. && A<52. && Z>104.;
    if (!Dash && !Rest) return false;
    for (const auto& F:{Vinyl,Padded,Polymer,Rim,Ink,Soot,DialBlack,Copper,Red,Blue,Green,
                        Amber,Steel,Rubber,Lining,Stitch})
        if (V.Color[0]==(F.RGB>>16) && Match(V,F.R,F.M)) return true;
    return Rest && Match(V,.91,0.);
}

// Удлинение двери трёхдверки затрагивало и наружную половину кресла.
// Инвертируем только продольное смещение в салоне с нормалями.
inline Coachwork::V3 SeatStation(Coachwork::V3 P)
{
    if (P.X<=-94. || P.X>=71. || std::abs(P.Y)<=29.) return P;
    const auto At=[&](double X){return Samara::Profile(12,{X,P.Y,P.Z}).X;};
    const double Target=P.X;
    for (int J=0;J<5;++J)
    {
        const double Error=At(P.X)-Target;
        if (std::abs(Error)<1.e-8) break;
        P.X-=Error*.02/(At(P.X+.01)-At(P.X-.01));
    }
    return P;
}

inline bool Apply(int Id,int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Id!=2 && Id!=12 && Id!=13) return true;
    if (Panel< -1 || Panel>14 || Parts.empty() || Parts.size()!=Storage.size()) return false;
    const bool Base=Panel<=0,Door=Panel<0 || (Panel>=10 && Panel<=13);
    if (!Base && !Door) return true;
    auto It=std::find_if(Parts.begin(),Parts.end(),[](const FSection& P){return P.Material==1;});
    if (It==Parts.end()) return false;
    auto& Mesh=Storage[It-Parts.begin()];
    Interior Trim{Id};
    Trim.Running=Panel==0;
    auto& Add=Trim.G.Out[1];
    if (Base)
    {
        Trim.Dashboard();
        if (Id==13) for (auto& V:Add.Vertices) { V.Position[0]+=2.f; V.Position[2]+=3.f; }
        Trim.Floor();
        Trim.Boot();
        Trim.Stalks();
        for (int S:{-1,1}) Trim.Rest(S);
    }
    if (Door)
        for (int Side=10;Side<=13;++Side) if (Panel<0 || Panel==Side) Trim.Door(Side);
    if (!Trim.G.Valid || Add.Indices.empty()) return false;
    Vintage::Remove(Mesh,[&](const FVertex& V)
    {
        return (Base && (ExistingDash(V) || ExistingRest(V) || ExistingBoot(V))) || (Door && ExistingHandle(V));
    });
    for (auto& V:Mesh.Vertices)
    {
        if (Id==12 && Base && Preserve(V) && !Vintage::Transform(V,SeatStation)) return false;
        if (Base && V.Color[0]==13 && Match(V,.82,0.) && Preserve(V) &&
            !Vintage::Transform(V,[](Coachwork::V3 P)
            {
                P.Y-=std::copysign(6.17*Coachwork::Step(63.,78.,std::abs(P.Y)),P.Y);
                return P;
            })) return false;
        const auto [X,Y,Z]=Vintage::Point(V);
        if (Base && X<10. && Z>33. && Z<113. && std::abs(Y)<65.)
        {
            const bool PanelCloth=V.Color[0]==33 && Match(V,.95,0.);
            if (PanelCloth || (V.Color[0]==19 && (Match(V,.90,0.) || Match(V,.92,0.))))
            {
                const double Q=Z>59. ? Z : X-(Id==13 ? 14. : 0.);
                const double Fold=Z>59. ? std::min({std::abs(Q-69.1),std::abs(Q-83.37),std::abs(Q-93.9)}) :
                    std::min(std::abs(Q+25.),std::abs(Q+40.));
                const double Weave=3.*std::sin(.72*Y)*std::cos(.58*(X+Z));
                const double D=PanelCloth ? 34.+Weave+19.*Coachwork::Step(.12,2.,Fold) : 29.;
                V.Color[0]=std::uint8_t(D+(Id==12 ? 6. : 0.));
                V.Color[1]=std::uint8_t(D+2.);
                V.Color[2]=std::uint8_t(D+(Id==12 ? -2. : 6.));
            }
        }
        if (Door && std::abs(Y)>69. && Z>28. && Z<88. && X<94. && X> -84. && Match(V,.8,0.))
            Vintage::FinishVertex(V,{V.Color[0]>13 ? 0x22262bu : 0x16191du,.8f,.01f});
    }
    const auto Offset=std::uint32_t(Mesh.Vertices.size());
    Mesh.Vertices.insert(Mesh.Vertices.end(),Add.Vertices.begin(),Add.Vertices.end());
    for (auto I:Add.Indices) Mesh.Indices.push_back(I+Offset);
    *It=Mesh.View(1);
    return true;
}
}
