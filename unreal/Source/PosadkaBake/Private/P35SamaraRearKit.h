// Задний обвес собирается целиком в панели 3. Верхний кант и привалочная
// плоскость у арки исходные. Глушитель остаётся на панели 0 при отрыве.
#pragma once
#include "P35SamaraBumpers.h"

namespace PosadkaBake::SamaraRearKit
{
using SamaraBumpers::Shell;
using SamaraBumpers::Vertex;
using SamaraBumpers::Finish;
using Coachwork::Step;
constexpr Finish Edging{0x090a0d,.41f,.065f},Matte{0x0e1012,.49f,.085f},
    Red{0x970507,.18f,.21f},Frame{0x270203,.26f,.075f};

struct Apron
{
    Shell Cover;
    bool Sport;
    double Tip() const { return Cover.Sedan ? 212.98 : 193.06; }
    // Дополнительные сечения нужны только вокруг выпускной трубы.
    // Шаг на профиле уплотнителя совпадает с шагом окрашенной части.
    static constexpr double Extra[]={39.6,40.15,40.55,40.85,41.2,41.55,42.6,43.6,
        46.4,47.4,48.45,48.8,49.15,49.45,49.85,50.4};
    static constexpr int Split=13;
    struct Row { double T,Inset; };
    static constexpr Row Profile[]={
        {0.,0.},{.013,.028},{.045,.125},{.105,.21},{.22,.24},
        {.31,.14},{.345,.09},{.37,.085},{.385,.115},{.405,.18},{.43,.23},
        {.465,.32},{.54,.41},{.64,.48},{.77,.44},{.835,.28},{.88,.09},
        {.9,-.02},{.92,-.015},{.935,.12},{.945,.28},{.954,.40},
        {.968,.43},{.982,.38},{.995,.4},{1.,.53},{1.005,.88},{1.007,2.43}};
    static constexpr int Last=int(std::size(Profile))-1;

    // PosadkaBake::SamaraBumpers::Exhaust проходит на Y=45, Z=27,71.
    // По краям вырез плавно уходит в нижний загиб, не трогая кантик.
    double Base(double Y) const
    {
        const double D=std::abs(Y-45.);
        const double Lip=(Sport ? 20.6 : 23.4)+.62*Step(39.,68.,std::abs(Y));
        return std::lerp(32.6-.126*D*D,Lip,Step(3.28,5.5,D));
    }
    double Depth(double T,double D,double Y) const
    {
        if (!Sport) return D+.93*Step(.15,.84,T);
        const double Inside=1.-Step(32.,37.,std::abs(Y));
        return D-.8*Step(.18,.89,T)+Inside*(3.13*Step(.345,.54,T)+3.4*Step(.54,1.,T));
    }

    void Build(FRefinedSection& Paint,FRefinedSection& Trim) const
    {
        Paint={};
        Trim={};
        // Каждое сечение хранит индекс ближайшей штатной станции и
        // точную поперечную координату на плоской части бампера.
        struct Station { int I; double Y; };
        std::vector<Station> Path;
        for (int I=-Shell::End;I<=Shell::End;++I)
        {
            const int K=std::abs(I);
            if (I>0 && I<=Shell::Face)
                for (double Y:Extra) if (Y>Shell::FaceY[I-1] && Y<Shell::FaceY[I]) Path.push_back({I,Y});
            Path.push_back({I,(I<0 ? -1. : 1.)*Shell::FaceY[std::min(K,Shell::Face)]});
        }
        const auto At=[&](int I,int J)
        {
            const auto [Index,Y]=Path[I];
            const bool Band=J>12 && J<16;
            auto V=Cover.At(Index,std::min(J,16),Band);
            if (std::abs(Index)<=Shell::Face)
            {
                V.Position[0]+=float(1.12*(Y*Y-V.Position[1]*V.Position[1])/4900.);
                V.Position[1]=float(Y);
            }
            if (J<=16) return V;
            const auto [T,D]=Profile[J-16];
            const double Angle=std::clamp(double(std::abs(Index)-Shell::Face)/12.,0.,1.)*.5*std::numbers::pi;
            const double Wrap=Step(Shell::Corner,Shell::Side,std::abs(Index));
            const double In=Depth(T,D,Y)*(1.-.57*Wrap);
            V.Position[0]+=float(std::cos(Angle)*In);
            V.Position[1]-=float((Index<0 ? -1. : 1.)*std::sin(Angle)*In);
            V.Position[2]=float(std::lerp(double(V.Position[2]),Base(Y)-1.1*Wrap,T));
            return V;
        };
        const int End=int(Path.size())-1;
        const auto Strip=[&](int A,int B,int Top,int Bottom,int Type)
        {
            auto& M=Type<2 ? Paint : Trim;
            Vintage::Grid(M,B-A,Bottom-Top,[&](double U,double V)
            {
                const int I=A+int(std::lround(U*(B-A))),J=Top+int(std::lround(V*(Bottom-Top)));
                auto P=At(I,J);
                if (Type==1)
                {
                    P.UV[0]=float(I)/End;
                    P.UV[1]=float(Last+16-J)/Last;
                    for (auto& C:P.Color) C=255;
                }
                if (Type==2) Vintage::FinishVertex(P,J<=16 ? SamaraBumpers::Shadow : Edging);
                if (Type==3) Vintage::FinishVertex(P,Matte);
                return P;
            });
        };
        Strip(0,End,0,12,0);
        Strip(0,End,12,16,2);
        // Центральная накладка под диффузор занимает собственные ячейки
        // сетки. На границе совпадают позиции, но не материалы.
        const int Border=16+8,Lip=16+20;
        if (Sport)
        {
            Strip(0,End,16,Border,1);
            Strip(0,Shell::End-Split,Border,Lip,1);
            Strip(Shell::End-Split,Shell::End+Split,Border,16+Last,3);
            Strip(Shell::End+Split,End,Border,Lip,1);
            Strip(0,Shell::End-Split,Lip,16+Last,2);
            Strip(Shell::End+Split,End,Lip,16+Last,2);
            for (int K=-2;K<=2;++K) Blade(Trim,13.6*K);
            for (int Side:{-1,1}) Reflector(Trim,Side);
        }
        else
        {
            Strip(0,End,16,Lip,1);
            Strip(0,End,Lip,16+Last,2);
        }
    }

    // Продольная лопатка с передней и задней фасками. Внутренний
    // торец заходит в наклонный щиток, основание огибает нижний подворот.
    void Blade(FRefinedSection& Trim,double Y) const
    {
        struct Section {double D,T;};
        constexpr Section Edge[]={{3.77,.437},{3.24,.47},{2.42,.539},{1.43,.676},{.63,.90},
            {.54,1.002},{.67,1.032},{1.2,1.049},{2.58,1.055},{6.7,1.05},
            {9.04,1.032},{9.43,1.011},{9.44,.958},{8.41,.79},{4.25,.45},{3.77,.437}};
        constexpr int Count=int(std::size(Edge))-1;
        struct Cut {double Y,Scale;};
        constexpr Cut Arc[]={{-.38,.967},{-.35,.987},{-.26,.998},{-.19,1.},
                             {.19,1.},{.26,.998},{.35,.987},{.38,.967}};
        const auto At=[&](int I,double Offset,double Scale)
        {
            const double T=std::lerp(.83,Edge[I].T,Scale);
            const double D=std::lerp(4.,Edge[I].D,Scale);
            const double X=-Tip()+.6+1.12*Y*Y/4900.+D;
            return Vertex(X,Y+Offset,std::lerp(43.55,Base(Y),T),Edging);
        };
        Vintage::Grid(Trim,7,Count,[&](double U,double V)
        {
            const auto R=Arc[int(std::lround(U*7))];
            return At(int(std::lround(V*Count)),R.Y,R.Scale);
        });
        for (int Sign:{-1,1})
        {
            const auto Start=std::uint32_t(Trim.Vertices.size());
            for (int I=-1;I<=Count;++I)
            {
                auto P=At(std::max(0,I),.38*Sign,I<0 ? 0. : .967);
                P.Normal[1]=float(Sign);
                Trim.Vertices.push_back(P);
                if (I<1) continue;
                const auto K=Start+I;
                if (Sign>0) Trim.Indices.insert(Trim.Indices.end(),{Start,K,K+1});
                else Trim.Indices.insert(Trim.Indices.end(),{Start,K+1,K});
            }
        }
    }

    void Reflector(FRefinedSection& Trim,int Side) const
    {
        // Скруглённый катафот по дуге бампера. Мелкая насечка под
        // красным стеклом даёт чередование ярких и тёмных граней.
        struct Rim {double Radius,Lift;Finish F;};
        constexpr Rim Rings[]={{1.75,-.58,Edging},{1.73,.2,Edging},{1.58,.39,Edging},
            {1.39,.41,Frame},{1.28,.56,Frame},{1.17,.66,Red}};
        const auto Sample=[&](double Y,double Z,double D,Finish F)
        {
            const double A=57.+Y;
            const double X=-Tip()+.83+1.12*A*A/4900.-D;
            return Vertex(X,Side*A,38.05+Z+.045*Y,F);
        };
        for (int S:{-1,1})
        {
            Vintage::Grid(Trim,24,5,[&](double U,double V)
            {
                const auto R=Rings[int(std::lround(V*5))];
                return Sample((U-.5)*14.,S*R.Radius,R.Lift,R.F);
            },S!=Side);
            Vintage::Grid(Trim,12,5,[&](double U,double V)
            {
                const auto R=Rings[int(std::lround(V*5))];
                const double A=(U-.5)*std::numbers::pi;
                return Sample(S*(7.+R.Radius*std::cos(A)),R.Radius*std::sin(A),R.Lift,R.F);
            },S==Side);
            // Заполняем полукруг веером без вырожденных граней у полюсов.
            const auto Start=std::uint32_t(Trim.Vertices.size());
            for (int J=-1;J<=12;++J)
            {
                const double A=(J/12.-.5)*std::numbers::pi;
                auto P=J<0 ? Sample(S*7.,0.,.66,Red) :
                    Sample(S*(7.+1.17*std::cos(A)),1.17*std::sin(A),.66,Red);
                P.Normal[0]=-1.f;
                Trim.Vertices.push_back(P);
                if (J>0)
                {
                    const auto K=Start+J;
                    if (S==Side) Trim.Indices.insert(Trim.Indices.end(),{Start,K,K+1});
                    else Trim.Indices.insert(Trim.Indices.end(),{Start,K+1,K});
                }
            }
        }
        Vintage::Grid(Trim,48,12,[&](double U,double V)
        {
            const bool Bright=(int(std::lround(48.*U))+int(std::lround(12.*V)))%2;
            const double D=.66+std::sin(std::numbers::pi*V)*std::sin(std::numbers::pi*U)*(Bright ? .071 : .024);
            return Sample(14.*U-7.,(V-.5)*2.34,D,Bright ? Finish{0xd91411,.165f,.18f} : Red);
        },Side>0);
    }
};

inline bool Apply(int Id,int Style,FRefinedSection& Paint,FRefinedSection& Trim)
{
    if ((Id!=2 && Id!=12 && Id!=13) || Style<1 || Style>2) return false;
    Apron{{false,Id==13},Style==2}.Build(Paint,Trim);
    return true;
}
}
