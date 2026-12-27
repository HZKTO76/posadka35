// Формовка наружных панелей в сантиметрах UE. Соседние панели, приваренные
// канты, стёкла и оптика получают одно поле смещений независимо от материала.
#pragma once
#include "P35Refine.h"
#include "P35Nose.h"
#include "P35Tail.h"
#include "P35Roof.h"
#include "P35WindowFrame.h"
#include <string_view>

namespace PosadkaBake::Coachwork
{
struct Profile
{
    double FrontHub,RearHub,Belt,Height,Header,Back; // оси, пояс, крыша и её кромки по X
    double FrontDrop,BackDrop,Bow,Waist,Rake;       // стрела свода и профиль остекления
    double Haunch,Skirt,Arch,RearTaper,Stern;       // выштамповки и свес
};
// 2104, 2106, 2109, 2114, 2170, 2190 и патрульный седан. На классике
// сохраняем прямые водостоки, у хетчбэков свод уходит прямо в пятую дверь.
inline constexpr Profile Profiles[]={
    {127.5,115.5, 95,145,26,180, 1.9,1.8,1.1,.9,1.5,   .35, .65,.55,1.2,4.0},
    {127,  115,   95,144,26, 84, 2.1,2.5,1.6,1.,2.1,   .55, .70,.65,1.6,3.8},
    {129,  117,   92,139,16,112, 3.7,3.5,2.2,1.9,3.4,  .78,1.30,.85,2.8,4.6},
    {129.5,117.5, 93,140,20,100, 4.2,4.1,2.7,2.4,4.2, 1.23,1.70,1.1,4.8,5.2},
    {130.5,118.5, 95,142,30, 86, 5.8,6.6,3.8,3.5,6.5, 1.64,2.40,1.3,7.2,4.6},
    {130,  118,  100,150,32, 88, 6.4,7.1,4.5,3.8,5.8, 1.75,2.55,1.5,6.4,4.6},
    {130.5,118.5, 96,144,30, 86, 5.8,6.6,3.8,3.5,6.5, 1.64,2.40,1.3,7.2,4.6}
};

struct V3
{
    double X,Y,Z;
    V3 operator-(V3 B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
    double Dot(V3 B) const { return X*B.X+Y*B.Y+Z*B.Z; }
    V3 Cross(V3 B) const { return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X}; }
};

inline double Step(double A,double B,double V)
{
    const double T=std::clamp((V-A)/(B-A),0.,1.);
    return T*T*(3.-2.*T);
}
inline double Ridge(double V,double Span) { return 1.-Step(0.,Span,std::abs(V)); }

// У исходной штамповки передние ряды крышки находятся на уровне пояса
// (ниже на 1–6 см), а срез полой рейки торчит из крыла. Подгоняем детали
// до деления сетки, иначе ошибку наследуют и новые вершины. У обрезанных
// по границе багажника треугольников UV непрерывны на обоих фрагментах.
inline unsigned SeatRails(int Model,std::vector<FSection>& Parts,std::vector<std::vector<FVertex>>& Fitted)
{
    if (Model<0 || Model>=int(std::size(Profiles))) return 0;
    struct Deck { double Foot, Lift, Half, Width, Cowl; };
    constexpr Deck Decks[]={{},{132,1,206,81,84},{186,4,200,82.5,100},{180,5,207,83,102},
                            {146,5,216,84,102},{148,6,212,85,106},{146,5,216,85,102}};
    constexpr unsigned Paint[]={0,17,19,20,21,22,23};
    const auto D=Decks[Model];
    const auto Belt=Profiles[Model].Belt;
    unsigned Count=0;
    Fitted.resize(Parts.size());
    for (std::size_t K=0;K<Parts.size();++K)
    {
        auto& S=Parts[K];
        if (S.Material!=Paint[Model]) continue;
        auto& Buffer=Fitted[K];
        Buffer.resize(S.NumVertices);
        std::memcpy(Buffer.data(),S.Vertices,Buffer.size()*sizeof(FVertex));
        S.Vertices=reinterpret_cast<const std::uint8_t*>(Buffer.data());
        FitBonnet(Model,S,Buffer);
        if (!Model)
        {
            Roof::Fit(S,Buffer,true);
            continue;
        }
        // Открытый конец — последний из 14 пролётов водостока, от
        // скругления крыши до крыла. Рядом есть отдельный кант стойки.
        std::vector<bool> Foot(Buffer.size());
        for (unsigned I=0;I<S.NumIndices;I+=3)
        {
            bool AtRoof=false,AtDeck=false;
            for (unsigned J=I;J<I+3;++J)
            {
                const auto& V=Buffer[S.IndexAt(J)];
                const auto X=V.Position[0], Z=V.Position[2];
                AtRoof|=std::abs(V.UV[0]-13./14.)<1.e-5 && Z>Belt+23. && X<-45.;
                AtDeck|=V.UV[0]==1.f && std::abs(X+D.Foot-1.)<4. && std::abs(Z-Belt-D.Lift+1.)<5.;
            }
            if (AtRoof && AtDeck)
                for (unsigned J=I;J<I+3;++J)
                    if (Buffer[S.IndexAt(J)].UV[0]==1.f) Foot[S.IndexAt(J)]=true;
        }
        for (std::size_t I=0;I<Buffer.size();++I)
        {
            auto& V=Buffer[I];
            const double X=V.Position[0],Y=V.Position[1],Z=V.Position[2];
            if (X>5.-D.Foot || Z<Belt-10. || Z>Belt+11.) continue;
            const double U=1.-2.*V.UV[0], T=V.UV[1];
            const double Sign=Y<0 ? -1. : 1.;
            // Кольцо сечения в конце продольного водостока.
            if (Foot[I])
            {
                // Короткая пятая дверь «Клина» заканчивается сразу за
                // стеклом. На обоих хетчбэках наружная дуга сечения
                // должна уходить под наклонную панель по всей ширине.
                V.Position[0]-=Model==2 ? .4f : Model==1 ? 3.7f : 5.2f;
                V.Position[1]=float(Y-Sign*1.7);
                V.Position[2]-=Model==2 ? 7.f : Model==3 ? 6.f : 4.3f;
                ++Count;
                continue;
            }
            // Профиль у стекла. Опознаём поперечные ряды по развёртке
            // и положению, не по порядковым номерам вершин панелей.
            if (T<.61 || V.Normal[2]<.16 || X<-D.Foot-25. ||
                std::abs(Y-std::copysign(std::pow(std::abs(U),.85),U)*(D.Width-2.))>4.) continue;
            const double DeckX=D.Half-(D.Half-D.Foot+3.)*std::pow(T,1.5);
            if (std::abs(X+DeckX)>4.) continue;
            const double Fall=Model==1 ? 3.5 : 5.5;
            const double Dist=std::max(0.,-X-D.Foot);
            const double Run=D.Half-D.Foot;
            const double H=Belt+D.Lift-2.4-Fall*Dist*Dist/(Run*Run);
            const double ZTop=H+(2.4*(1.-std::pow(U,14.))+2.*(1.-U*U))*(1.-std::pow(1.-T,16.));
            if (Z>ZTop+.24 || Z<ZTop-D.Lift-.24) continue;
            const double W=Step(.62,.80,T);
            const double Rim=(H-74.)/20.;
            V.Position[1]=float(Y-Sign*std::max(0.,2.2*Rim*Rim-1.7)*std::pow(U,12.)*W);
            V.Position[2]=float(Z+(ZTop-Z)*W);
            const double NX=-2.*Fall*Dist/(Run*Run);
            const double NY=(33.6*std::pow(U,13.)+4.*U)/(D.Width-2.);
            const double L=std::hypot(NX,NY,1.);
            V.Normal[0]=float(NX/L);
            V.Normal[1]=float(NY/L);
            V.Normal[2]=float(1./L);
        }
        Roof::Fit(S,Buffer,false);
    }
    return Count;
}

inline V3 Form(int Model,double X,double Y,double Z)
{
    const auto& P=Profiles[Model];
    const bool Sedan=Model>=4;
    const double A=std::abs(Y), Sign=Y<0 ? -1. : 1.;
    const double Side=Step(54.,78.,A), Outer=Step(22.,68.,A);
    double DX=0,DY=0,DZ=0;
    Nose(Model,X,Y,Z,DX,DY,DZ);

    // Единая дуга продольного сечения крыши с плавным сопряжением
    // лобового и заднего стекла. Балку ДПС выше опор не изгибаем.
    const double Rear=Step(6.,P.Back-12.,-X);
    const double PaneHeight=P.Height-P.Belt-3.;
    // Между скруглениями у пояса и крыши наклон стойки постоянный.
    // Узкие зоны сопряжения оставляют одну касательную на границах.
    const auto Ramp=[](double H)
    {
        constexpr double R=.12;
        const double T=std::clamp(H,0.,1.), D=std::min(T,1.-T);
        const double K=(D<R ? D*D/(2.*R) : D-.5*R)/(1.-R);
        return T>.5 ? 1.-K : K;
    };
    const double Top=Model ? Ramp((Z-P.Belt+1.)/PaneHeight) : Step(P.Belt+8.,P.Height-3.,Z);
    const double Blend=Model==6 ? 1.-Step(143.,149.,Z) : 1.;
    const double Mid=(P.Header-P.Back)*.5;
    const bool Forward=X>Mid;
    const double Span=(P.Header+P.Back)*.5;
    const double U=std::min(std::abs(X-Mid)/Span,1.);
    const double Arch=U*U*(2.-U*U);
    const double Deep=Forward ? P.FrontDrop*.73 : P.BackDrop*.58;
    const double Corner=Step(42.,64.,A);
    const double Crown=Top*Blend;
    DZ-=Crown*(Deep*Arch+Corner*P.Bow*.17);
    // Верх стойки отведён назад, середина стекла выпуклая. Центр салона
    // ниже поясной линии не затрагиваем, в том числе колонку и руль.
    const double Front=Step(-2.,P.Header+2.,X);
    const double Pane=4.*Top*(1.-Top);
    DX+=Blend*((Rear*.36-Front)*Top*P.Rake + (Front-Rear*.45)*Pane*(1.-.84*Outer)*P.Bow*.58);
    DY+=Sign*Blend*Step(35.,58.,A)*(Pane*.095*P.Bow-Top*P.Bow*.19);
    // У 2104 и 2106 более отвесная передняя стойка и длинная прямая
    // кромка крыши. У Samara сдвиг крыши сопрягается с пятой дверью.
    // Стёкла, стойки и водостоки перемещаются в одном сечении.
    constexpr double Header[]={10.,11.,6.5,6.,2.5,3.,2.5};
    constexpr double Back[]={0.,-7.,-5.5,-7.,-2.5,-1.8,-2.5};
    const double FrontCab=Step(-18.,P.Header,X);
    const double RearCab=Step(29.,P.Back,-X);
    const double CabinT=Ramp((Z-P.Belt+1.)/PaneHeight);
    // Над неподвижной полкой багажника сдвиг начинается от основания
    // заднего стекла. Нижняя кромка остаётся на усилителе.
    const double Heel=Model==3 ? Ramp((Z-99.5)/35.) :
                      Sedan ? Ramp((Z-P.Belt-5.)/(PaneHeight-6.)) : CabinT;
    DX+=Blend*(CabinT*Header[Model]*FrontCab+Heel*Back[Model]*RearCab);
    // У седанов линия подоконника поднимается к задней двери. На старых
    // кузовах оставляем её горизонтальной до самого угла форточки.
    const double Kick=Model==5 ? 3.4 : Sedan ? 1.7 : Model==3 ? .9 : 0.;
    DZ+=Kick*Step(51.,71.,A)*Step(18.,107.,-X)*Step(144.,105.,-X)*
        Step(P.Belt-27.,P.Belt,Z)*(1.-CabinT);
    // Линия выштамповки от переднего крыла к заднему фонарю.
    if (Sedan)
    {
        const double Run=Step(106.,-124.,X)*Step(-189.,-136.,X);
        DZ+=(Model==5 ? 5.4 : 3.1)*Run*Step(66.,80.,A)*Ridge(Z-74.,20.);
    }

    // Восходящий пояс стекла, плечо над задней аркой, поднутрение
    // порога и мягкая выштамповка под боковым молдингом.
    const double Quarter=Step(5.,151.,-X);
    const double Length=Step(-206.,-139.,X)*(1.-Step(111.,179.,X));
    const double Belt=Step(P.Belt-26.,P.Belt,Z)*(1.-Top);
    const double Shoulder=Ridge(Z-P.Belt+14.,14.);
    const double Door=Ridge(X+1.,126.);
    const double WheelX=X>0 ? X-P.FrontHub : X+P.RearHub;
    const double Distance=std::sqrt(WheelX*WheelX+(Z-28.1)*(Z-28.1));
    const double Flare=Ridge(Distance-(Model ? 38.3 : 35.),8.7)*Step(16.,27.,Z);
    const double Edge=Side*Length*(Model ? 1. : Step(35.,52.,Z));
    DZ+=Edge*Belt*P.Waist*(Quarter*.36-.14);
    DY+=Sign*(Edge*(P.Haunch*Shoulder*(.78+Quarter*.46)-P.Waist*.24*Belt
         -P.Skirt*(Ridge(Z-35.,18.)*.67+Ridge(Z-21.,12.)*.86)
         +Door*P.Haunch*(Ridge(Z-64.,17.)*.58-Ridge(Z-49.,12.)*.38))
         +Side*P.Arch*Flare*(Model ? 1. : Step(34.,49.,Z)));
    // Уход задней панели к фонарям, корона крышки, заворот бампера.
    // Середина ниши номера остаётся плоской, внешние углы фонаря
    // оборачиваются вокруг крыла. На универсале сохраняем прямой проём.
    // На хетчбэках стекло продолжается за ось колеса. Распределяем
    // подворот равномерно по всей его длине, без перегиба внизу.
    const double Hatch=(Model==2 || Model==3) ? Step(69.,94.,Z) : 0.;
    const double Tail=Step(150.,207.,-X)*(1.-Hatch)+Hatch*Ramp((-X-P.Back+7.)/(214.-P.Back));
    const double Corners=Step(30.,83.,A);
    const double Lamp=Ridge(Z-78.,26.);
    const double Lip=Step(46.,22.,Z);
    const double Boot=Step(76.,98.,Z)*(1.-Top);
    const double Backlight=Step(15.,P.Back+2.,-X)*Step(-223.,-163.,X);
    DX+=Tail*(P.Stern+P.RearTaper*(Corners*(1.+.42*Lamp)+.62*Lip+.45*Boot*(1.-Hatch)));
    DY+=Sign*Tail*(P.RearTaper*(.51*Step(31.,51.,A)*(1.-Step(60.,83.,A))*Lamp-
        .51*Side*(.35+.65*Boot))-.8*Side*Lip);
    DZ+=Tail*(P.Haunch*(.92*Lip-.56*Boot*Corners)+
        (Sedan ? Lamp*(1.5*Step(41.,65.,A)-.4)+Boot*.75 : 0.));
    DZ+=Backlight*Belt*(Sedan ? 2.1 : Model==1 ? .6 : 0.);
    return {X+DX,Y+DY,Z+DZ};
}

// Касательные меняются вместе с профилем. Кофакторы якобиана переносят
// авторские нормали, сохраняя жёсткие грани, швы UV и раздельные блики.
inline bool Shape(int Model,FVertex& V)
{
    SeatFrontTrim(Model,V);
    Tail::Fit(Model,V);
    const double X=V.Position[0],Y=V.Position[1],Z=V.Position[2];
    if (X<=130 && X>=-15 && std::abs(Y)<=22 && Z<Profiles[Model].Belt-1.) return true;
    const auto P=Form(Model,X,Y,Z);
    constexpr double H=.025;
    const V3 I=Form(Model,X+H,Y,Z)-Form(Model,X-H,Y,Z);
    const V3 J=Form(Model,X,Y+H,Z)-Form(Model,X,Y-H,Z);
    const V3 K=Form(Model,X,Y,Z+H)-Form(Model,X,Y,Z-H);
    const V3 A=J.Cross(K),B=K.Cross(I),C=I.Cross(J);
    if (!(I.Dot(A)>H*H*H*.01)) return false;
    V.Position[0]=float(P.X);
    V.Position[1]=float(P.Y);
    V.Position[2]=float(P.Z);
    const double L=V.Normal[0],M=V.Normal[1],N=V.Normal[2];
    const V3 R{L*A.X+M*B.X+N*C.X,L*A.Y+M*B.Y+N*C.Y,L*A.Z+M*B.Z+N*C.Z};
    const double D=std::sqrt(R.Dot(R));
    if (D>1.e-13)
    {
        V.Normal[0]=float(R.X/D);
        V.Normal[1]=float(R.Y/D);
        V.Normal[2]=float(R.Z/D);
    }
    return true;
}

// Перед формовкой добавляем детали к исходным секциям. При росте векторов
// адреса сбрасываются, поэтому заново привязываем и индексы, и вершины.
inline bool Dress(int Model,std::string_view Id,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (!Tail::Lamps(Model,Parts,Storage)) return false;
    if (!WindowFrame::Fit(Model,Id,Parts,Storage)) return false;
    for (std::size_t K=0;K<Parts.size();++K) Parts[K]=Storage[K].View(Parts[K].Material);
    return true;
}

inline bool Finish(int Model,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (!DressFront(Model,Parts,Storage)) return false;
    for (std::size_t K=0;K<Parts.size();++K) Parts[K]=Storage[K].View(Parts[K].Material);
    return true;
}

inline bool ShapeBody(int Model,std::vector<FRefinedSection>& Parts)
{
    if (Model<0 || Model>=int(std::size(Profiles))) return false;
    for (auto& Part:Parts) for (auto& V:Part.Vertices)
        if (!Shape(Model,V)) return false;
    return true;
}

// Канал UV0 штатного остекления развёрнут в 0…1. Сдвиг на целое
// число тайлов отмечает стёкла с заводской окантовкой и обогревом.
inline void MarkGlass(const std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    for (std::size_t K=0;K<Parts.size();++K)
        if (Parts[K].Material==2)
            for (auto& V:Storage[K].Vertices) V.UV[0]+=2.f;
}

inline bool WorkshopModule(std::string_view Id)
{
    if (Id=="saray" || Id=="saray_base" || Id=="saray_tuned") return true;
    if (!Id.starts_with("mod_")) return false;
    for (const char* Skip:{"mod_tyre_","mod_rims_","mod_caliper_","mod_disc_","mod_air_","mod_boost_","mod_sound_"})
        if (Id.starts_with(Skip)) return false;
    return true;
}
}
