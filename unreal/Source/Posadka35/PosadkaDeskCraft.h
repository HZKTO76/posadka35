// №91. Заниженный бит. Собственная модель в сантиметрах UE.
// Шейный шарнир у основания черепа, кисти с предплечьями опираются на локти.
#pragma once
#include "PosadkaWharfCraft.h"
#include "PosadkaRoccoCoat.h"

namespace PosadkaDesk::Craft
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaContract::Set::Detail::Type;
using PosadkaWharf::Decor::Form;
namespace Surface=PosadkaRocco::Dog::Coat;
constexpr Finish Jacket{0x040812,.77f,.01f},Piping{0x0c1926,.65f,.011f},Flannel{0x08111d,.87f,.009f},
    Onyx{0x04070a,.34f,.024f},Button{0x755530,.31f,.72f},Cotton{0x96a09e,.89f,.007f},
    SilkRed{0x480905,.39f,.03f},Hair{0x1b1613,.82f,.018f},SilverHair{0x4a433b,.76f,.025f},
    Skin{0x95462b,.56f,0.f},Flush{0x813724,.54f,0.f},Crease{0x541c11,.55f,0.f},
    Iris{0x172016,.18f,.011f},Ivory{0xb1a793,.32f,.014f},Lip{0x59231e,.47f,.01f},
    Specs{0x120d0a,.19f,.34f},SteelRim{0xa2865e,.29f,.68f};

inline Mesh FaceModel()
{
    Mesh M;
    using Surface::Sq;
    const std::initializer_list<Surface::Station> Skull={
        {5.53,1.3,2.72,2.7,90.},{3.53,2.83,5.87,6.34,90.},
        {1.25,5.46,7.02,8.41,90.},{.91,9.37,7.65,8.98,90.},
        {.21,12.11,7.62,9.38,90.},{-.39,15.08,7.49,9.57,90.},
        {-.41,17.95,7.83,9.77,90.},{-.7,21.6,7.5,9.15,90.},
        {-.9,24.48,5.69,6.68,90.},{-1.,25.8,2.01,3.,90.}};
    Surface::Skin(M,84,73,[&](double T,double C,double S)
    {
        auto P=Surface::Contour(Surface::Sample(Skull,T),0.,C,S);
        const double Y=std::abs(P.Y),Z=P.Z;
        const double Eye=std::exp(-Sq((Y-3.06)/1.75)-Sq((Z-13.36)/1.22));
        const double Cheek=std::exp(-Sq((Y-4.16)/2.56)-Sq((Z-10.73)/1.9));
        const double Brow=std::exp(-Sq((Y-2.35)/2.86)-Sq((Z-15.36)/.82));
        P.X+=std::max(0.,-S)*(.76*Cheek-1.15*Eye+.52*Brow);
        return P;
    },[](Point P)
    {
        const double Nose=std::exp(-Surface::Sq((P.Z-10.)/3.21));
        const double Dark=Surface::Blend(6.9,3.,P.Z-.29*std::abs(P.Y));
        return Surface::Mix(Surface::Mix(Skin,Flush,.51*Nose),Hair,.48*Dark);
    });
    // Седые виски, залысины и зачёс. Линия роста поднимается над бровью.
    const auto HairStart=M.Indices.size();
    Surface::Skin(M,82,36,[&](double T,double C,double S)
    {
        const double Forehead=Surface::Blend(.58,-.79,S);
        const double Temples=Surface::Blend(.81,1.,std::abs(C));
        const double Line=.31+.473*Forehead+.095*Temples+.013*std::sin(8.*C+S);
        const auto D=Surface::Sample(Skull,Line+(1.-Line)*T);
        const double K=.066+.53*std::sin(T*1.96);
        auto P=Surface::Contour(D,0.,C,S);
        P.X-=K*S+.38*T;
        P.Y+=K*C-.39*T;
        P.Z+=.84*T*T;
        return P;
    },[](Point P)
    {
        const double Bang=Surface::Blend(23.,10.,P.Z);
        const double Grain=.5+.5*std::sin(17.*P.Y+P.X*3.7+P.Z*2.);
        return Surface::Mix(Hair,SilverHair,.86*Bang+.087*Grain);
    },{{-.93,-.61,.17},.57,1.58});
    // Вместо плоской крышки у основания оставляем край причёски на черепе.
    const auto Base=M.Indices.begin()+HairStart+6*82*36;
    M.Indices.erase(Base,Base+3*82);
    for (double S:{-1.,1.})
    {
        Form(M,{-.24,7.71*S,11.34},1.82,1.21,3.41,Flush,-.33,.12*S);
        Form(M,{.42,8.2*S,11.41},.95,.76,1.97,Crease,-.25);
        Form(M,{.63,8.52*S,11.56},.71,.44,1.66,Skin,-.12);
        Form(M,{7.96,3.14*S,13.51},1.23,1.71,.71,Surface::Tone(Ivory,.66));
        Form(M,{9.04,3.06*S,13.48},.28,.69,.71,Iris);
        Form(M,{9.23,3.06*S,13.48},.17,.38,.37,Onyx);
        Form(M,{9.38,3.22*S,13.68},.055,.097,.093,Ivory,0.,0.,0.,12);
        Form(M,{8.16,3.19*S,12.39},1.21,1.9,.77,Skin,-.24);
        Tube(M,Crease,.078,7,.93,{{9.2,1.76*S,12.08},{9.37,3.03*S,11.69},{8.62,4.49*S,11.86}});
        Form(M,{8.58,3.07*S,14.63},1.01,2.07,.75,Skin,-.28);
        Tube(M,Hair,.292,10,1.46,{{9.53,1.12*S,14.87},{9.51,2.38*S,15.13},
                                    {8.38,4.47*S,15.45},{6.47,6.39*S,14.83}});
        Form(M,{10.01,1.27*S,9.64},1.42,.96,.92,Flush,.28);
        Form(M,{10.85,1.12*S,9.16},.49,.41,.28,Crease);
        Tube(M,Surface::Tone(Flush,.72),.058,7,.92,{{10.23,2.1*S,9.86},{9.94,3.34*S,8.62},{9.16,3.95*S,6.26}});
        // Тонкая металлическая оправа с шарнирами и заушниками.
        const auto Oval=[&](double U)
        {
            return Point{11.24-.41*std::cos(U),S*(3.73+2.91*std::cos(U)),13.14+1.94*std::sin(U)};
        };
        for (int K=0;K<38;++K)
            Tube(M,K<19 ? Specs:SteelRim,K<19 ? .165:.092,8,0.,
                 {Oval(K*Pi/19.),Oval((K+1)*Pi/19.)});
        Tube(M,Specs,.13,9,1.16,{{10.86,6.36*S,13.96},{10.62,7.91*S,14.07},
            {1.73,8.38*S,14.48},{-.82,8.57*S,14.42},{-2.47,8.29*S,12.02}});
        Form(M,{10.71,7.14*S,14.06},.29,.54,.24,Button);
        Form(M,{9.62,1.36*S,7.51},.72,1.68,.61,Skin,.22);
    }
    Form(M,{9.71,0.,12.08},1.29,1.09,3.68,Skin,-1.07);
    Form(M,{11.08,0.,9.94},1.53,1.4,1.51,Flush,-.39);
    Tube(M,SteelRim,.17,10,.83,{{11.6,-1.14,13.91},{11.96,0.,14.23},{11.6,1.14,13.91}});
    Form(M,{9.81,0.,6.21},.39,2.71,.79,{0x200c0c,.92f,0.f},0.,0.,0.,28);
    for (double S:{-1.,1.})
        {
            Form(M,{9.87,1.24*S,6.75},.64,1.47,.33,Lip,0.,-.52*S);
            Form(M,{9.71,.83*S,7.65},1.02,1.16,.63,Surface::Tone(Skin,.87),.24,.27*S,.013);
            Tube(M,Crease,.082,7,.8,{{10.25,2.57*S,6.37},{10.01,2.64*S,5.93},{9.71,2.89*S,5.73}});
            // Полосы щетины над уголками рта, короткие волоски у скул.
            Noise R{S>0. ? 13u:17u};
            for (int K=0;K<117;++K)
            {
                const double Y=.18+2.75*R.Next(),Z=7.18+.58*R.Next();
                const double X=10.57-.139*Y+.031*R.Next();
                Tube(M,Shade(Hair,.52+.87*R.Next()),.031,5,0.,
                    {{X,Y*S,Z},{X+.068,(Y+.24)*S,Z-.29-.08*R.Next()}});
            }
        }
    return M;
}
inline Mesh JawModel()
{
    Mesh M;
    Form(M,{8.22,0.,3.63},2.14,3.83,2.49,Surface::Tone(Skin,.8),.49);
    Form(M,{9.55,0.,5.34},.78,2.71,1.06,Flush,.24);
    Form(M,{10.04,0.,5.98},.55,2.49,.43,Lip);
    return M;
}
inline Mesh LidsModel()
{
    Mesh M;
    for (double S:{-1.,1.})
    {
        Form(M,{8.64,3.13*S,14.74},.89,1.93,.94,Skin,-.14);
        Tube(M,Crease,.088,8,.83,{{9.16,1.71*S,14.34},{9.43,3.21*S,14.06},{9.09,4.69*S,14.2}});
    }
    return M;
}
inline Mesh Suit()
{
    Mesh M;
    Surface::Loft(M,0.,56,6,{{0.,44.3,14.8,10.,90.},{1.,49.5,18.8,13.,90.},
        {2.,68.,18.,14.,90.},{3.,79.,19.3,14.33,90.},{4.,93.,21.09,15.6,90.},
        {4.1,102.37,21.69,13.9,90.},{4.18,107.4,16.,11.23,90.},{3.,111.,8.5,8.4,90.}},
        [](Point P){return Shade(Jacket,.93+.071*std::cos(P.Y*1.53+P.Z*.65));});
    Form(M,{5.27,0.,111.67},6.83,7.19,10.29,Flush,1.83);
    M.Part({4.2,0.,104.7},Axis::Top,0.,0.,17,{{0.,10.41,-18.,Piping},{2.,9.91,22.,Cotton},
        {6.64,9.22,12.,Cotton},{7.3,7.13,67.,Flannel}});
    const auto Chest=[](double V)
    {
        return 18.62+1.17*std::sin(V*Pi)-2.73*std::pow(V,5.);
    };
    for (double S:{-1.,1.})
    {
        const auto Cloth=[&](double U,double V)
        {
            const double A=S<0. ? U:1.-U;
            return Point{Chest(V)+.38-.69*A*A,S*(.03+A*(.9+7.7*V)),78.+28.3*V};
        };
        Drapery(M,16,26,Cloth,[](double,double){return Cotton;});
        Drapery(M,16,28,[&](double U,double V)
        {
            const double A=S<0. ? U:1.-U;
            return Point{Chest(V)+1.1-3.72*A*A,S*(.67+6.92*V+A*(.88+5.63*V)),
                         77.86+29.84*V-1.51*A*V};
        },[](double U,double V){return Shade(Piping,.75+.19*U+.073*std::cos(V*51.));});
        Tube(M,Flannel,.19,8,3.,{{19.75,S*.81,78.},{20.73,S*4.06,92.},{19.83,S*6.,100.},{16.97,S*7.43,107.}});
        Drapery(M,12,10,[&](double U,double V)
        {
            const double A=S<0. ? U:1.-U;
            return Point{22.01-4.89*V-.57*A,S*(3.53-1.56*V+A*(.34+4.71*V)),98.91+10.41*V};
        },[](double,double){return Cotton;});
        Form(M,{4.41,21.21*S,96.61},8.31,7.79,10.86,Jacket,.41,.44*S,.03,27);
        Form(M,{10.29,22.26*S,90.37},8.16,7.37,15.26,Jacket,-6.49,-.84*S,.029,30);
        Form(M,{17.24,21.47*S,82.11},7.43,7.16,6.76,Jacket,-2.1,.64*S,.025);
        Form(M,{19.4,S*10.44,54.4},26.91,9.23,10.57,Flannel,-.83,.24*S,.022,30);
        Form(M,{40.11,S*11.79,49.01},9.82,9.21,10.7,Flannel,.93);
        Form(M,{39.28,S*13.6,29.4},8.47,7.83,23.41,Flannel,1.46,-1.59*S,.027,29);
        Form(M,{44.36,S*13.78,7.69},14.61,6.28,6.38,Onyx,-3.1);
        Shell(M,{44.36,S*13.78,.05},Axis::Top,12.99,29.2,4.46,5.9,Onyx,8,.66);
    }
    Surface::Loft(M,0.,28,6,{{19.91,78.,1.21,.39,90.},{20.74,87.,2.42,.71,90.},
        {21.16,96.,1.81,.62,90.},{19.73,103.,1.43,.61,90.},{18.17,105.8,1.61,.76,90.},{18.17,106.9,1.61,.76,90.}},
        [](Point P){return Shade(SilkRed,.88+.15*std::cos(P.Z*2.+P.Y));});
    Form(M,{19.83,0.,103.97},1.81,2.26,3.34,SilkRed,-1.4,0.,.016);
    Tube(M,SteelRim,.19,9,0.,{{21.89,-2.3,91.4},{21.89,2.31,91.4}});
    return M;
}

inline Mesh Sleeve(bool Holding)
{
    Mesh M;
    Surface::Loft(M,0.,38,5,{{-4.71,1.13,3.98,4.26},{.57,.79,6.98,7.18},{8.,.41,7.1,6.91},
        {17.,.23,6.39,6.41},{25.,.21,5.76,5.46},{29.1,.36,5.18,5.04},
        {32.,.33,4.4,4.53},{34.13,.28,4.19,3.92}},
        [](Point P){return P.X>33. ? Skin:P.X>29. ? Cotton:Shade(Jacket,.92+.077*std::sin(P.X*2.48+.64*P.Y));});
    Tube(M,Piping,5.34,26,0.,{{28.,0.,.36},{28.56,0.,.36}});
    const double S=Holding ? -1.:1.;
    for (int J=0;J<3;++J)
        Tube(M,Button,.78,14,0.,{{21.+J*2.48,S*5.52,1.75},{21.+J*2.48,S*6.26,1.75}});
    if (Holding)
    {
        // Большой палец поперёк рукоятки, четыре согнутых пальца на дальнем плече.
        Form(M,{38.1,.18,-.68},6.82,4.81,3.44,Skin,.37,-.19,0.,28);
        for (int J=0;J<4;++J)
        {
            const double Y=(J-1.5)*2.04,L=44.51+.67*std::sin(J*1.53);
            Tube(M,Skin,1.09,14,3.31,{{40.,Y,1.13},{L+1.38,Y,1.16},{L+2.69,Y,-1.18},
                                    {L+1.65,Y,-3.39},{L-.49,Y,-3.76}});
            Form(M,{L-.29,Y,-3.72},1.47,1.,1.12,Flush,.23,0.,0.,16);
        }
        Tube(M,Skin,1.28,13,4.8,{{37.,2.,.69},{41.,5.43,.11},{45.11,4.,-2.17}});
        Form(M,{45.24,4.12,-2.28},1.19,1.32,1.21,Skin,.18,.29);
        const auto K=M.Vertices.size();
        auto Base=PosadkaContract::Set::Stamp();
        const auto Start=Mesh::Index(K);
        M.Vertices.insert(M.Vertices.end(),Base.Vertices.begin(),Base.Vertices.end());
        for (auto I:Base.Indices) M.Indices.push_back(Start+I);
        Yaw(M,K,{44.8,0.,-7.385},0.);
        Tube(M,Onyx,4.93,28,0.,{{32.,0.,.21},{34.12,0.,.21}});
        M.Part({33.,0.,4.87},Axis::Top,0.,0.,12,{{0.,2.21,-13.,Brass},{.31,2.32,0.,Steel},
            {.89,2.26,23.,Button},{.94,2.02,70.,Onyx}});
        for (int J=0;J<12;++J)
        {
            const auto At=[&](double D){return Point{33.+D*std::cos(Pi*J/6.),D*std::sin(Pi*J/6.),5.86};};
            Tube(M,Cotton,.053,6,0.,{At(1.51),At(1.81)});
        }
        Tube(M,SteelRim,.091,8,0.,{{33.,0.,5.94},{32.47,.83,5.94}});
        Tube(M,Cotton,.062,8,0.,{{33.,0.,6.03},{34.39,-.43,6.03}});
    }
    else
    {
        Form(M,{38.54,0.,-.87},6.41,4.54,3.08,Skin,-.24);
        for (int J=0;J<4;++J)
        {
            const double Y=(J-1.5)*2.11,L=44.77+(J==0 ? 4.31:1.43*std::sin(J*1.41));
            Tube(M,Skin,1.,13,2.11,{{40.,Y,-.37},{L-1.64,Y,-1.37},{L,Y,-2.56},{L+.71,Y,-4.05}});
            Form(M,{L+.71,Y,-4.09},1.11,.96,1.42,Flush,-.24);
            Form(M,{L+1.63,Y,-4.29},.28,.67,.88,{0xc58362,.42f,.002f},-.19,0.,0.,13);
        }
        Tube(M,Skin,1.31,12,2.67,{{35.,-2.,-.92},{38.,-5.63,-2.82},{41.56,-6.06,-4.01}});
        Form(M,{41.31,-6.,-4.},1.54,1.16,1.37,Flush);
    }
    return M;
}
}
