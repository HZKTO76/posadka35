// №15 «До отбоя». Пригородный автобус, локальные размеры в сантиметрах UE.
// +X вперёд, +Y к дверям, Z=0 под колёсами. Обе секции статичны.
// Плафоны аварийки показываются отдельным компонентом поверх тёмных линз.
#pragma once
#include "PosadkaFirstDeck.h"

namespace PosadkaStranded
{
namespace Coach
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Finish;
constexpr Finish Paint{0x97815a,.43f,.04f},Roof{0x827d66,.64f,.03f},
    Lower{0x092027,.50f,.14f},Stripe{0x1a4544,.40f,.07f},
    Gasket{0x080909,.59f,.01f},Tyre{0x090908,.85f,0.f},
    Dust{0x27221a,.83f,.09f},Rim{0x646054,.46f,.56f},
    Pane{0x04080c,.118f,.035f},Slide{0x080f14,.145f,.03f},
    Bead{0x4b5553,.35f,.5f},Dull{0x702204,.32f,.055f},
    Hot{0xff7909,.21f,.04f},Stop{0x560301,.238f,.02f},
    Headlamp{0x95977c,.205f,.31f},Mirror{0x414a50,.14f,.78f};

// Местная ось X — наружу от борта. Поворот сохраняет обход и нормали.
inline void Rotate(Mesh& M,std::size_t Begin,double Sign)
{
    for (auto I=Begin;I<M.Vertices.size();++I)
        for (auto* P:{M.Vertices[I].Position,M.Vertices[I].Normal})
        {
            const float T=P[0]*float(Sign);
            P[0]=-P[1]*float(Sign);
            P[1]=T;
        }
}

inline void PanelAt(Mesh& M,Point P,double W,double H,double Depth,double R,Finish F,int N=2)
{
    // Торец на наружной глубине, у основания бортик уходит в металл.
    const double B=std::min(R*.5,Depth*.45);
    M.Part(P,Axis::Back,W*.5-R,H*.5-R,N,{
        {0.,R,-25.,F},{Depth-B,R,0.,F},{Depth-.28*B,R-.28*B,45.,F},{Depth,R-B,90.,F}});
}


// Сколы на нижней отбортовке, окисление у петель и замков.
// Отдельные неровные пятна не размножаются узором по всему борту.
inline void Chips(Mesh& M,double Depth,double Y,double Z,double Reach,double Height,int Count,int Seed)
{
    unsigned Bits=1531u*unsigned(Seed+120);
    const auto Random=[&](){Bits=1664525u*Bits+1013904223u;return double(Bits>>8)/16777216.;};
    for (int I=0;I<Count;++I)
    {
        const double T=Random()-.5;
        const double U=Y+T*Reach,V=Z+(Random()-.5)*Height*(1.-T*T);
        const double W=.09+1.35*std::pow(Random(),4.),H=.06+.74*Random();
        const double D=Depth+.065+.004*I;
        const auto K=Mesh::Index(M.Vertices.size());
        const Finish Stain=I%3 ? Finish{0x301808,.82f,.04f}:Finish{0x59321c,.87f,.03f};
        for (int J=0;J<6;++J)
        {
            const double A=J*Pi/3.,R=.39+.68*Random();
            M.Add({D,U+W*R*std::cos(A),V+H*R*std::sin(A)},{1.,0.,0.},Stain);
        }
        M.Add({D,U,V},{1.,0.,0.},Stain);
        for (unsigned J=0;J<6;++J) M.Indices.insert(M.Indices.end(),{K+6,K+(J+1)%6,K+J});
    }
}

// Узкая светлая полоса у кромки, изгиб отражения по горизонту.
inline void Glaze(Mesh& M,Point P,double W,double H,double D,double R,Finish F,int Steps)
{
    const auto Begin=M.Vertices.size();
    PanelAt(M,P,W,H,D,R,F,Steps);
    for (auto I=Begin;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        if (V.Normal[0]<.95f) continue;
        const double X=(V.Position[1]-P.Y)/W,Y=(V.Position[2]-P.Z)/H;
        const Point N=Unit({1.,.10*X,.18*Y-.034});
        V.Normal[0]=float(N.X); V.Normal[1]=float(N.Y); V.Normal[2]=float(N.Z);
        for (int J=0;J<3;++J) V.Color[J]=std::uint8_t(V.Color[J]*(1.+1.1*Y));
    }
}

// Табличка условного маршрутного парка, без привязки к реальному автобусу.
inline void Fleet(Mesh& M)
{
    constexpr unsigned Digits[]={0x3f,0x4f,0x6d,0x07,0x66,0x3f};
    for (int I=0;I<6;++I)
    {
        const double Y=17.5-6.9*I;
        for (int J=0;J<7;++J)
        {
            if (!(Digits[I]&(1u<<J))) continue;
            const bool Flat=J==0 || J==3 || J==6;
            const double DY=Flat ? 0.:J<=2 ? -2.:2.;
            const double DZ=J==0 ? 3.7:J==3 ? -3.7:J==6 ? 0.:J==1 || J==5 ? 1.84:-1.84;
            Stroke(M,{409.74,Y+DY,43.+DZ},.19,Flat ? 4.8:.9,Flat ? .87:3.,Gasket);
        }
    }
}

inline void Wheel(Mesh& M,double X)
{
    // Поверхность качения, две дорожки протектора и завальцовка диска.
    M.Part({106.,X,46.},Axis::Back,0.,0.,13,{
        {-11.,34.,-89.,Tyre},{-10.8,41.,-70.,Tyre},{-8.6,45.4,-31.,Tyre},
        {-7.,46.,0.,Tyre},{-3.7,46.,0.,Tyre},{-3.5,45.2,78.,Tyre},
        {-2.8,45.2,0.,Tyre},{-2.6,46.,-78.,Tyre},{2.6,46.,0.,Tyre},
        {2.8,45.2,78.,Tyre},{3.5,45.2,0.,Tyre},{3.7,46.,-78.,Tyre},
        {7.,46.,0.,Tyre},{8.6,45.4,31.,Tyre},{10.4,42.,67.,Tyre},
        {11.3,38.2,82.,Tyre},{11.55,38.,69.,Dust},{11.4,37.6,99.,Tyre},
        {11.5,34.,90.,Tyre},{10.6,28.,108.,Tyre},{9.5,26.,81.,Tyre},
        {10.4,25.8,61.,Rim},{10.9,25.15,81.,Rim},{10.3,24.2,126.,Rim},
        {6.2,23.,166.,Trim},{5.8,19.,90.,Rim},{8.,14.5,68.,Rim},
        {8.3,8.7,88.,Rim},{11.7,8.3,4.,Trim},{12.1,7.7,80.,Rim}});
    for (int I=0;I<8;++I)
    {
        const double A=I*Pi/4.,B=A+Pi/8.;
        PanelAt(M,{111.48,X+20.*std::cos(A),46.+20.*std::sin(A)},5.6,5.6,.88,2.8,Ebony,3);
        PanelAt(M,{113.82,X+11.45*std::cos(B),46.+11.45*std::sin(B)},3.25,3.25,2.8,1.45,Steel);
    }
}

inline void Arch(Mesh& M,double X)
{
    // Настоящий вырез в юбке. Верх криволинейной панели уходит под пояс.
    constexpr int Steps=40;
    for (int I=0;I<=Steps;++I)
    {
        const double A=Pi*I/Steps,C=std::cos(A),S=std::sin(A);
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add({121.,X+55.*C,104.}, {1.,0.,0.},Lower);
        M.Add({121.,X+55.*C,46.+55.*S},{1.,0.,0.},Lower);
        M.Add({121.,X+55.*C,46.+55.*S},{.86,-.510294*C,-.510294*S},Gasket);
        M.Add({123.,X+52.*C,46.+52.*S},{.98,-.198997*C,-.198997*S},Gasket);
        M.Add({121.,X+50.*C,46.+50.*S},{.37,-.929032*C,-.929032*S},Gasket);
        M.Add({93.,X+50.*C,46.+50.*S},{0.,-C,-S},Felt);
        if (I) for (auto J:{K,K+2,K+3,K+4})
            M.Indices.insert(M.Indices.end(),{J-6,J+1,J,J-6,J-5,J+1});
    }
    for (double Sign:{-1.,1.})
        PanelAt(M,{119.,X+Sign*52.5,39.},5.,14.6,3.7,.83,Gasket);
}

inline void WindowPane(Mesh& M,double X,double Width,int K)
{
    const Finish Tint=K%3 ? Pane:Finish{0x060a0d,.124f,.03f};
    PanelAt(M,{121.8,X,198.},Width,98.,.96,8.,Gasket,5);
    Glaze(M,{122.62,X,198.},Width-3.,95.,.42,6.7,Tint,5);
    Glaze(M,{122.98,X,224.8},Width-5.,39.,.31,5.,Slide,4);
    PanelAt(M,{122.95,X,205.},Width-2.8,2.7,.84,.54,Gasket);
    PanelAt(M,{123.09,X+6.,225.1},2.7,39.4,.64,.49,Bead);
    PanelAt(M,{123.66,X+6.,211.5},6.1,2.7,1.,.88,Trim);
}

inline void Doors(Mesh& M,double X)
{
    PanelAt(M,{120.4,X,139.},88.,219.,3.1,2.4,Ebony);
    for (double Offset:{-20.6,20.6})
    {
        const double U=X+Offset;
        PanelAt(M,{123.37,U,140.},39.8,213.,.6,1.8,Paint);
        PanelAt(M,{123.88,U,191.},35.6,103.,.55,4.6,Gasket,4);
        Glaze(M,{124.29,U,191.},33.,100.,.4,3.5,Pane,4);
        PanelAt(M,{123.91,U,89.},35.6,72.,.55,4.6,Gasket,4);
        Glaze(M,{124.31,U,89.},33.,69.,.4,3.5,Pane,4);
        for (double Z:{72.,186.}) PanelAt(M,{123.1,X+Offset*1.96,Z},2.,7.,1.78,.88,Trim);
    }
    Chips(M,123.97,X-25.,36.9,18.,2.1,30,int(X*.1));
    Chips(M,123.97,X+21.,38.,24.,2.9,25,29+int(X*.1));
    PanelAt(M,{122.2,X,30.5},86.,4.4,2.6,.86,Steel);
}

// Листы обшивки у дверей сменены в разное время. Сохраняем нормальный
// просвет под фартуками, утопленные замки и отбортовки сервисных люков.
inline void SideWall(Mesh& M,double Sign)
{
    const auto Start=M.Vertices.size();
    for (double X:{-207.,207.})
    {
        Wheel(M,X);
        Arch(M,X);
        PanelAt(M,{91.,X+Sign*54.,29.},3.1,37.,26.,1.2,Tyre);
    }
    for (int I=-2;I<=2;++I) WindowPane(M,I*106.,101.6,I);
    if (Sign>0.) for (double X:{-320.,320.}) Doors(M,X);
    else for (double X:{-324.,324.}) WindowPane(M,X,111.,1);
    PanelAt(M,{121.28,0.,142.},764.,3.6,2.2,.97,Bead);
    PanelAt(M,{121.65,0.,252.5},765.,3.,2.1,.94,Bead);
    PanelAt(M,{121.33,0.,110.},761.,3.9,2.05,.98,Stripe);
    for (int I=-1;I<=1;++I)
    {
        const double X=97.*I;
        PanelAt(M,{121.2,X,68.},94.7,59.,1.1,3.,Gasket);
        PanelAt(M,{122.19,X,68.},93.65,57.8,.37,2.4,
                I==-1 ? Finish{0x0e252e,.43f,.08f}:Lower);
        PanelAt(M,{122.48,X,87.},10.,3.8,1.,1.,Ebony);
        Chips(M,122.56,X+2.,83.5,11.,4.,18,5*I+int(Sign));
        Chips(M,122.56,X+23.*I,44.2,34.,2.2,32,67*I+2*int(Sign));
        PanelAt(M,{123.34,X,87.4},7.7,1.,.42,.43,Rim);
    }
    PanelAt(M,{121.73,0.,42.},291.,3.,1.5,.68,Trim);
    for (double X:{-266.,0.,266.})
        PanelAt(M,{121.76,X,115.4},8.2,3.67,1.61,1.35,Dull);
    if (Sign<0.)
    {
        PanelAt(M,{121.46,319.,78.},73.,36.,1.42,3.3,Gasket);
        for (int I=0;I<7;++I)
            PanelAt(M,{122.51,319.,64.+4.6*I},70.,2.9,1.4,.96,Lower);
        PanelAt(M,{121.5,-302.,72.},34.,31.,1.1,3.,Bead);
        PanelAt(M,{122.53,-302.,72.},32.5,29.5,.53,2.3,Lower);
        PanelAt(M,{123.,-302.,72.},3.,3.,.76,1.5,Rim);
    }
    Rotate(M,Start,Sign);
    // Плечо и нижняя распорка зеркала. Кромки отстоят от стекла.
    Tube(M,Trim,1.36,10,3.,{{372.,120.*Sign,241.},{385.,131.*Sign,241.},{385.,143.*Sign,236.},{385.,143.*Sign,201.}});
    Tube(M,Trim,1.08,9,1.,{{373.,120.*Sign,212.},{385.,143.*Sign,231.}});
    Shell(M,{384.9,143.*Sign,205.},Axis::Face,18.6,36.,5.2,4.,Ebony,4,1.2);
    Shell(M,{379.8,143.*Sign,205.},Axis::Face,16.6,33.5,.45,3.3,Mirror,5,.19);
}

// Две крашеные цифры на маршрутной табличке за лобовым стеклом.
inline void Number(Mesh& M)
{
    PanelAt(M,{401.18,0.,258.},45.,20.,4.05,1.45,Ebony);
    PanelAt(M,{405.13,0.,258.},42.,17.,.7,.85,Ivory);
    for (double Y:{-6.,6.})
    {
        for (double Z:{252.,258.,264.}) PanelAt(M,{405.73,Y,Z},9.2,1.9,.34,.73,Vinyl);
        PanelAt(M,{405.73,Y-3.69,255.},1.9,5.,.34,.63,Vinyl);
        PanelAt(M,{405.73,Y+(Y<0. ? 3.69:-3.69),261.},1.9,5.,.34,.63,Vinyl);
    }
}

inline void End(Mesh& M,bool Front)
{
    const auto Begin=M.Vertices.size();
    for (double Side:{-1.,1.})
    {
        const double Y=51.5*Side;
        PanelAt(M,{401.83,Y,192.},101.,104.,1.82,11.,Gasket,6);
        Glaze(M,{403.46,Y,192.},97.5,100.8,.68,9.54,Pane,6);
        if (Front)
        {
            Tube(M,Ebony,.89,9,1.4,{{404.46,Y-25.,135.},{406.,Y-26.,140.},{406.,Y+5.,159.}});
            Tube(M,Gasket,1.12,10,2.,{{405.15,Y-25.,154.2},{405.61,Y+5.,159.},{405.,Y+35.,163.8}});
            PanelAt(M,{402.,Y-25.,135.},5.5,5.5,3.51,2.75,Trim,4);
            PanelAt(M,{402.,81.*Side,86.},39.,26.,2.5,4.,Ebony,4);
            for (double Offset:{-8.,8.})
            {
                M.Part({404.28,81.*Side+Offset,87.},Axis::Back,0.,0.,8,{
                    {0.,7.3,-10.,Steel},{1.12,7.7,38.,Nickel},{1.5,7.1,90.,Steel},
                    {1.58,6.4,87.,Headlamp},{2.65,4.7,73.,Headlamp},
                    {3.15,2.1,85.,Headlamp}});
            }
            PanelAt(M,{404.43,81.*Side,78.},23.,2.9,1.11,.9,Steel);
        }
        else
        {
            PanelAt(M,{401.6,92.*Side,91.},19.,36.,2.,3.4,Gasket);
            for (int J=0;J<2;++J)
                PanelAt(M,{403.35,92.*Side,81.+10.2*J},15.5,9.5,1.85,1.9,J ? Stop:Headlamp);
            PanelAt(M,{402.,93.*Side,63.},12.5,4.6,1.4,1.4,Stop);
        }
        PanelAt(M,{402.,86.*Side,259.},10.4,5.7,1.2,2.,Front ? Dull:Stop);
        PanelAt(M,{408.73,64.*Side,43.},15.,16.,1.15,1.9,Gasket);
    }
    if (Front)
    {
        Number(M);
        Chips(M,402.,77.,99.,19.,2.,21,90);
        PanelAt(M,{401.53,0.,95.},123.,47.,1.2,6.,Gasket,5);
        for (int I=0;I<9;++I)
            PanelAt(M,{402.51,0.,76.+4.74*I},118.,2.,1.9,.94,I%2 ? Steel:Bead);
    }
    else
    {
        PanelAt(M,{401.66,0.,93.},126.,60.,1.74,5.,Gasket,5);
        PanelAt(M,{403.26,0.,93.},124.6,58.4,1.1,4.5,Paint,5);
        PanelAt(M,{404.23,0.,71.},21.,4.,1.74,.92,Bead);
        for (double Y:{-43.,43.}) PanelAt(M,{404.,Y,122.},12.,4.,1.62,.99,Trim);
        Tube(M,Dust,3.21,14,6.,{{359.,-67.,28.},{384.,-67.,28.},{407.,-67.,24.}});
        PanelAt(M,{406.1,-67.,24.},5.,5.,1.53,2.5,Felt,5);
    }
    PanelAt(M,{398.,0.,43.},232.,21.,10.9,4.,Lip,5);
    PanelAt(M,{408.77,0.,43.},54.,11.5,.93,1.1,Ivory);
    Fleet(M);
    Chips(M,408.9,-37.,35.,21.,1.9,19,Front ? 1:2);
    Chips(M,408.9,83.,47.,17.,3.8,18,Front ? 3:6);
    // Поворот кормы вокруг Z.
    if (!Front)
    {
        Rotate(M,Begin,1.);
        Rotate(M,Begin,1.);
    }
}

inline Mesh Lights(bool On)
{
    Mesh M;
    for (double Sign:{-1.,1.})
    {
        const auto Start=M.Vertices.size();
        const double Z=Sign>0. ? 111.:102.;
        for (double Side:{-1.,1.})
            PanelAt(M,{On ? 405.06:401.74,92.*Side,Z},On ? 14.:15.5,On ? 7.6:9.4,
                    On ? .51:3.44,1.89,On ? Hot:Dull,4);
        if (Sign<0.)
        {
            Rotate(M,Start,1.);
            Rotate(M,Start,1.);
        }
        const auto Mark=M.Vertices.size();
        PanelAt(M,{On ? 123.22:121.8,-Sign*266.,129.},On ? 7.:8.4,On ? 4.:5.4,
                On ? .41:1.51,1.8,On ? Hot:Dull,4);
        Rotate(M,Mark,Sign);
    }
    return M;
}
}

inline PosadkaStory::Handset::Mesh Hazards() {return Coach::Lights(true);}

inline PosadkaStory::Handset::Mesh Bus()
{
    using namespace Coach;
    auto M=Lights(false);
    // Мягкие плечи крыши, водосток, пояс и запылённая нижняя кромка.
    M.Part({},Axis::Top,103.,383.,10,{
        {102.,18.,-90.,Lower},{103.,18.95,-41.,Lower},{110.,19.,0.,Lower},
        {113.,19.,0.,Stripe},{121.,19.,0.,Paint},{136.,19.,0.,Lower},
        {145.,19.,0.,Paint},{253.,19.,0.,Paint},{254.,19.9,-32.,Bead},
        {256.,19.84,26.,Bead},{257.,19.,45.,Paint},{263.,18.5,12.,Paint},
        {269.,16.7,25.,Roof},{274.,13.,45.,Roof},{278.,7.,66.,Roof},
        {279.,2.1,84.,Roof}});
    Shell(M,{0.,0.,31.},Axis::Top,242.6,305.,72.6,1.2,Lower,3,.53);
    Shell(M,{0.,0.,26.},Axis::Top,163.,733.,67.,8.,Dust,3,.93);
    for (double Sign:{-1.,1.})
    {
        Shell(M,{332.*Sign,0.,31.},Axis::Top,243.,140.,72.6,18.5,Lower,6,.91);
        Shell(M,{157.*Sign,0.,278.54},Axis::Top,75.,105.,3.45,4.,Gasket,5,.94);
        Shell(M,{157.*Sign,0.,281.78},Axis::Top,72.,103.,4.22,3.6,Roof,5,1.47);
        for (int I=-2;I<=2;++I)
            PanelAt(M,{401.39,Sign*42.,127.+1.56*I},33.,.82,1.48,.36,Trim);
        Shell(M,{278.*Sign,0.,31.7},Axis::Top,241.8,32.,71.2,.71,Lower,3,.33);
        SideWall(M,Sign);
    }
    End(M,true);
    End(M,false);
    return M;
}
}
