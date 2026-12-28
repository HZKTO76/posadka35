// Сменные блок-фары и решётка Tico SX. Подгонка в плоскости передка
// до общего наклона, чтобы стёкла и рассеиватели повторяли проём крыла.
#pragma once
#include "P35Tico.h"

namespace PosadkaBake::TicoNose
{
using namespace Niva;
inline constexpr Surface Foil{1,0xd6d9d5,.16f,.94f},Nickel{1,0x888f93,.24f,.87f},
    Carbon{1,0x15191e,.31f,.52f},Wire{1,0x25292c,.38f,.64f},Guide{1,0xd0e1e4,.24f,.23f},
    Cherry{1,0x8e0805,.29f,.35f},BlueGrey{1,0x10191e,.17f,.51f};

struct Assembly : Tico::Body
{
    bool Sport;
    Assembly(int Part,bool Sprint) : Body(Part),Sport(Sprint) {}

    // Отверстие с круглыми углами. Контур колпака и все слои его
    // завальцовки получают одни и те же координаты на прямых и дугах.
    struct Aperture
    {
        int S;
        double Y,Z,Width,Height,Radius;
        Vec At(double U,double V,double Inset,double Depth) const
        {
            const double W=Width-Inset,H=Height-Inset;
            // Над бампером углы круче, у капота закругление шире.
            const double RadiusAtHeight=Y==0. ? Radius : Radius*(.51+.49*Smooth(-.32,.52,V));
            const double R=std::max(.22,RadiusAtHeight-.63*Inset);
            const double A=std::max(0.,1.-W*(1.-std::abs(U))/R);
            const double B=std::max(0.,1.-H*(1.-std::abs(V))/R);
            const double L=W*U-std::copysign(R*A*(1.-std::sqrt(1.-.5*B*B)),U);
            const double T=H*V-std::copysign(R*B*(1.-std::sqrt(1.-.5*A*A)),V);
            return EndPoint(false,S*(Y+L),Z+T,Depth);
        }
        static double Ease(double U) {return U*(1.39-.39*U*U);}
        Vec Edge(double Angle,double Inset,double Depth) const
        {
            const double T=Angle*4.;
            if (T<=1.) return At(1.,Ease(2.*T-1.),Inset,Depth);
            if (T<=2.) return At(Ease(3.-2.*T),1.,Inset,Depth);
            if (T<=3.) return At(-1.,Ease(5.-2.*T),Inset,Depth);
            return At(Ease(2.*T-7.),-1.,Inset,Depth);
        }
    };
    struct Layer {double Inset,Depth; Surface Finish;};
    template<class Sample,std::size_t Count>
    void Bezel(int S,int W,Sample At,const Layer (&Path)[Count])
    {
        auto& V=Out[1].Vertices;
        const auto Start=V.size();
        const auto Root=At(0.,Path[0].Inset,Path[0].Depth);
        const auto A=At(1./W,Path[0].Inset,Path[0].Depth)-Root;
        const auto B=At(0.,Path[1].Inset,Path[1].Depth)-Root;
        Grid(Black,W,int(Count)-1,A.Cross(B)*S,[&](double U,double T)
        {
            const auto& L=Path[std::lround(T*(Count-1))];
            return At(U,L.Inset,L.Depth);
        });
        for (auto I=Start;I<V.size();++I)
        {
            const auto Mat=Path[(I-Start)/(W+1)].Finish;
            Vintage::FinishVertex(V[I],{Mat.RGB,Mat.R,Mat.M});
        }
    }
    template<std::size_t Count>
    void Frame(const Aperture& A,int W,const Layer (&Path)[Count])
    {
        Bezel(A.S,W,[&](double T,double I,double D){return A.Edge(T,I,D);},Path);
    }
    void Capsule(const Aperture& A,bool Turn)
    {
        const auto Edge=Sport ? Carbon : Chrome;
        const Layer Trim[]={{0.,-1.22,Black},{0.,.11,Seal},{.044,.55,Black},
            {.11,1.02,Edge},{.19,1.19,Edge},{.31,1.30,Sport ? Wire : Foil},
            {.48,1.35,Edge},{.58,1.18,Black},{.69,1.02,Seal},{.81,.52,Edge},
            {1.02,-.88,Sport ? Carbon : Nickel}};
        const int W=Turn ? 16 : 28;
        Frame(A,4*W,Trim);
        Grid(Sport ? Carbon : Steel,W,12,Forward,[&](double U,double V)
            {return A.At(2.*U-1.,2.*V-1.,.72,-.85);});
        // Оптическая линза без цветной заливки. Рифление поворотника
        // находится на внутренней стороне, на лампе остаётся янтарь.
        Grid(Lens,W,W,Forward,[&](double U,double V)
        {
            const double X=Aperture::Ease(2.*U-1.),T=Aperture::Ease(2.*V-1.);
            return A.At(X,T,.48,1.39+(Turn ? .41 : .76)*(1.-X*X)*(1.-T*T));
        });
    }
    // Сегменты параболического зеркала разделены узкими продольными
    // гранями. Секции не дублируют наружный слой прозрачного стекла.
    void Flutes(const Aperture& A,int Count,bool Turn)
    {
        for (int J=0;J<Count;++J)
            Grid(Sport ? Wire : J%2 ? Foil : Chrome,4,10,Forward,[&](double U,double V)
            {
                const double Q=2.*(J+U)/Count-1.,B=2.*V-1.;
                const double Relief=.11*std::sin(Pi*U)+.04*std::cos(8.*Pi*V);
                return A.At(Q,B,.87,(Turn ? -.69 : -.65)+.72*Q*Q+.49*B*B+Relief);
            });
    }
    // Круглые модули устанавливаются в общий корпус. Дуги профиля
    // начинаются на внешней стенке и оканчиваются у горловины лампы.
    template<std::size_t Count>
    void Ring(int S,double Y,double Z,int W,const Layer (&Path)[Count])
    {
        Bezel(S,W,[&](double T,double R,double D)
            {return EndPoint(false,S*(Y+R*std::cos(Pi*2.*T)),Z+R*std::sin(Pi*2.*T),D);},Path);
    }
    void Dome(int S,Surface Mat,double Y,double Z,double R,double Depth,double Crown)
    {
        // Переход от квадратной UV-сетки к кругу с одним центром и
        // непрерывными нормалями, без вырожденных полярных треугольников.
        const int W=R>2. ? 20 : 12;
        Grid(Mat,W,W,Forward,[&](double U,double V)
        {
            const double X=U*2.-1.,T=V*2.-1.;
            const double L=X*std::sqrt(1.-.5*T*T),H=T*std::sqrt(1.-.5*X*X);
            const double D=Depth+Crown*std::sqrt(std::max(0.,1.-.93*(L*L+H*H)));
            return EndPoint(false,S*(Y+L*R),Z+R*H,D);
        });
    }
    void Crystal(int S,const Aperture& A)
    {
        Flutes(A,20,false);
        // Широкая светлая отражающая чаша и экран лампы на ножке.
        Grid(Lamp,24,16,Forward,[&](double U,double V)
        {
            const double Q=2.*U-1.,B=2.*V-1.;
            return A.At(Q,B,1.46,-.29+.67*Q*Q+.53*B*B+.055*std::cos(Pi*24.*U));
        });
        const Layer Rim[]={{1.69,-.41,Steel},{1.66,.64,Nickel},{1.54,.88,Foil},
                           {1.42,.91,Chrome},{1.32,.83,Steel}};
        Ring(S,A.Y,A.Z,36,Rim);
        Dome(S,Foil,A.Y,A.Z,1.4,.81,.38);
        Grid(Chrome,4,6,Forward,[&](double U,double V)
            {return A.At((U-.5)*.052,-.92+.72*V,0.,.73+.061*std::sin(Pi*U));});
    }
    void Projector(int S,const Aperture& A)
    {
        Flutes(A,18,false);
        const Layer Mask[]={{4.36,-.41,Black},{4.33,.52,Carbon},{4.21,.85,Wire},{4.05,.97,Carbon},
            {3.86,.94,Black},{3.68,.87,Steel},{3.49,1.08,Nickel},{3.34,1.19,Foil},{3.09,1.15,Chrome},
            {2.97,1.,Barrel},{2.86,.81,Black},{2.74,.65,Seal}};
        Ring(S,A.Y,A.Z+.18,56,Mask);
        Dome(S,Lamp,A.Y,A.Z+.18,2.87,.56,1.11);
        // Световод уложен в паз. Две полки уходят до зеркала маски.
        const auto Channel=[&](double U,double Offset,double D)
        {
            const double L=2.*U-1.,Z=A.Z-4.51+2.89*std::pow(L,8.)+Offset;
            return EndPoint(false,S*(A.Y+L*10.17),Z,D);
        };
        for (int K:{-1,1})
            Grid(Carbon,36,2,Up*K,[&](double U,double V)
                {return Channel(U,K*(.42-.075*V),-.61+1.53*V);});
        Grid(Black,36,2,Forward,[&](double U,double V)
            {return Channel(U,.69*(V-.5),.92);});
        Grid(Guide,36,4,Forward,[&](double U,double V)
            {return Channel(U,.36*(V-.5),.918+.126*std::sin(Pi*V));});
    }
    void Indicator(int S,const Aperture& A)
    {
        Flutes(A,8,true);
        const Layer Holder[]={{1.62,-.68,Steel},{1.60,.41,Nickel},{1.46,.56,Foil},
            {1.28,.56,Chrome},{1.13,.41,Barrel}};
        Ring(S,A.Y,A.Z,28,Holder);
        Dome(S,Amber,A.Y,A.Z,1.18,.38,.63);
        for (int J=-5;J<=5;++J)
            Grid(White,3,12,Forward,[&](double U,double V)
            {
                const double T=V*2.-1.;
                return A.At((J+.25*(U-.5))*.179,T,.58,1.105+.052*std::sin(Pi*U)+.082*(1.-T*T));
            });
    }
    void Headlight(int S)
    {
        // Задняя стенка проходит за обеими секциями до внутреннего
        // загиба крыла. По сторонам остаются штатные межпанельные швы.
        const Aperture Main{S,44.5,62.52,12.12,6.47,2.27};
        const Aperture Turn{S,60.,62.52,3.24,6.47,1.62};
        EndSkin(false,S*32.26,S*63.43,55.63,69.36,-1.19,Seal,32);
        Capsule(Main,false);
        Capsule(Turn,true);
        if (Sport) Projector(S,Main);
        else Crystal(S,Main);
        Indicator(S,Turn);
    }
    void Bars()
    {
        for (int J=-3;J<=3;++J)
            Grid(Barrel,4,3,Forward,[&](double U,double V)
                {return EndPoint(false,8.81*J+.41*(U-.5),56.24+5.14*V,-.54+.61*std::sin(Pi*U));});
        for (double Z:{57.74,59.88})
        {
            constexpr Surface Coating[]={Black,Steel,Nickel,Foil,Chrome,Steel,Black};
            for (int K=0;K<6;++K)
                Grid(Coating[K],32,1,Forward,[&](double U,double V)
                {
                    constexpr double D[]={-.22,.41,.69,.76,.74,.63,-.22};
                    return EndPoint(false,62.66*(U-.5),Z+.153*(K+V-3.),D[K+int(V)]);
                });
        }
    }
    void Net()
    {
        for (int S:{-1,1}) for (int J=-10;J<=10;++J)
        {
            const double Y=3.17*J;
            const double A=std::max(-2.49,(-31.56-Y)*.693);
            const double B=std::min(2.49,(31.56-Y)*.693);
            Grid(Wire,5,4,Forward,[&](double U,double V)
            {
                const double T=std::lerp(A,B,U);
                return EndPoint(false,S*(Y+T/.693+.24*(V-.5)),58.8+T,.18*std::sin(Pi*V)+.105*S);
            });
        }
    }
    void Badge()
    {
        const auto At=[](double U,double V,double D){return EndPoint(false,4.97*U,64.42+2.21*V,D);};
        const Layer Border[]={{1.,.56,Seal},{1.,.79,Black},{.984,.97,Sport ? Carbon : Steel},
            {.946,1.22,Sport ? Wire : Foil},{.877,1.24,Sport ? Wire : Chrome},{.841,1.11,Barrel},{.81,.97,Seal}};
        Bezel(1,52,[&](double U,double R,double D)
            {return At(R*std::cos(Pi*2.*U),R*std::sin(Pi*2.*U),D);},Border);
        Grid(BlueGrey,20,12,Forward,[&](double U,double V)
        {
            const double Q=2.*U-1.,T=V*2.-1.;
            return At(.866*Q*std::sqrt(1.-.5*T*T),.866*T*std::sqrt(1.-.5*Q*Q),1.027+.094*(1.-Q*Q)*(1.-T*T));
        });
        for (int S:{-1,1})
        {
            const auto Accent=Sport ? Nickel : Foil;
            Grid(Accent,5,12,Forward,[&](double U,double V)
            {
                const double Q=.054+.59*V*V+(.101+.048*V)*(U-.5);
                return At(S*Q,-.724+1.149*V,1.11+.112*std::sin(Pi*U));
            });
            Grid(Accent,10,4,Forward,[&](double U,double V)
                {return At(S*(.037+.579*U),.45-.129*U*U+.169*V,1.11+.12*std::sin(Pi*V));});
        }
    }
    void Grille()
    {
        EndSkin(false,-32.22,32.22,54.,69.54,-1.2,Dark,32);
        const Aperture Face{1,0.,58.8,32.19,3.1,1.6};
        const auto Accent=Sport ? Cherry : Chrome;
        const Layer Border[]={{0.,-1.22,Seal},{0.,.07,Black},{.071,.57,Carbon},{.164,.78,Wire},
            {.296,.88,Sport ? Carbon : Nickel},{.431,.86,Accent},{.601,.83,Accent},{.724,.69,Barrel},
            {.789,.43,Black},{.887,-.51,Tico::Graphite},{1.01,-1.22,Dark}};
        Frame(Face,192,Border);
        if (Sport) Net();
        else Bars();
        Badge();
    }
};
inline bool Apply(int Panel,int Style,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel<5 || Panel>7 || Style<0 || Style>2 || Parts.size()!=Storage.size()) return false;
    const bool Intake=Panel==7;
    if (Intake)
    {
        if (Parts.size()!=2 || Parts[0].Material!=17 || Parts[1].Material!=1) return false;
    }
    else if (Parts.size()!=3 || Parts[0].Material!=1 || Parts[1].Material!=3 || Parts[2].Material!=5)
        return false;
    if (!Style) return true;
    Assembly Model(Panel,Style==2);
    if (Intake) Model.Grille();
    else Model.Headlight(Panel==5 ? -1 : 1);
    if (!Model.Valid) return false;
    for (auto& Section:Model.Out)
        for (auto& V:Section.Vertices)
            if (!Vintage::Transform(V,Tico::Slope)) return false;
    for (std::size_t I=Intake ? 1 : 0;I<Parts.size();++I)
    {
        const auto Material=Parts[I].Material;
        Storage[I]=std::move(Model.Out[Material]);
        Parts[I]=Storage[I].View(Material);
    }
    return true;
}
}
