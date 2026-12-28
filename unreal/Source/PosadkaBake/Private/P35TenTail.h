// Дорестайлинговая ВАЗ-21102. Двухъярусные фонари крыльев, блоки
// заднего хода и отдельная полноразмерная вставка на поднимаемой крышке.
#pragma once
#include "P35TenBoot.h"

namespace PosadkaBake::TenTail
{
using namespace TenBoot;
using Coachwork::FrontTrim::Finish;
constexpr Finish Rubber{0x030304,.58f,.02f},Dark{0x060609,.35f,.11f},
    Rim{0x181318,.25f,.39f},Wine{0x520407,.19f,.06f},Red{0xcd0405,.16f,.07f},
    Crystal{0xbabdc1,.15f,.4f},Chrome{0xd4d6d4,.2f,.72f},Smoke{0x524947,.175f,.14f};

inline FVertex At(double Y,double Z,double Depth,Finish F,double Gain=1.)
{
    auto V=Enamel(Rear(Y,Z,Depth),0.,0.);
    Vintage::FinishVertex(V,F);
    for (int I=0;I<3;++I) V.Color[I]=std::uint8_t(std::clamp(Gain*V.Color[I]+.5,0.,255.));
    return V;
}

struct Unit
{
    int S;
    double A,B;
    FRefinedSection& Trim;
    bool Outer() const {return B>Joint;}
    FVertex Lens(double U,double V,double Margin,double D,Finish F,double G=1.) const
    {
        const double Y=S*std::lerp(A+Margin,B-Margin,U);
        const double H=std::lerp(Lower+Margin,Upper-Margin,V);
        return At(Y,H,-1.64+D,F,G);
    }

    void Frame() const
    {
        struct StepRow {double W,D;Finish F;};
        constexpr StepRow Lip[]={{0.,3.45,Rubber},{0.,.26,Rubber},{.11,.007,Dark},
            {.26,-.056,Rim},{.41,0.,Dark},{.52,.16,Dark},{.58,.91,Rubber}};
        const int W=Outer() ? 42 : 36;
        Grid(Trim,W,14,[&](double U,double V){return Lens(U,V,.42,1.,Rubber);},S>0);
        for (int K=0;K<4;++K)
            for (int I:{0,1,4,5})
            {
                const int Count=I==1 ? 3 : 1;
                Grid(Trim,K%2 ? 22 : W,Count,[&](double U,double V)
                {
                    const double X[]={U,1.,1.-U,0.},Y[]={0.,U,1.,1.-U};
                    const auto R=Lip[I+std::lround(V*Count)];
                    return Lens(X[K],Y[K],R.W,R.D,R.F);
                },S>0);
            }
    }

    void Wing(FRefinedSection& Lit,FRefinedSection& Glass) const
    {
        Frame();
        Grid(Glass,42,22,[&](double U,double V)
        {
            auto P=Lens(U,V,.41,0.,{0xbccad2,.04f,0.f});
            P.UV[0]=float(U); P.UV[1]=float(1.-V);
            return P;
        },S>0);
        // Спаренный красный блок и верхний дымчатый указатель.
        // Продольные насечки на боковом завороте становятся мельче.
        for (int J=0;J<2;++J)
            Grid(J ? Trim : Lit,48,18,[&](double U,double V)
            {
                const int K=int(std::lround(U*48.)),L=int(std::lround(V*18.));
                const double X=2.*U-1.,Z=2.*V-1.;
                const double A0=J ? 1.26*X : 2.*std::abs(X)-1.;
                const double R=A0*A0+Z*Z;
                const double Rib=J ? .025*(K%2)+.061*(L%2) : .061*(K%2)+.027*(L%2);
                const double Border=Step(0.,.14,1.-std::max(std::abs(X),std::abs(Z)));
                const double Bowl=std::max(0.,(1.-A0*A0)*(1.-Z*Z));
                const double Ring=std::exp(-35.*(R-.58)*(R-.58));
                const double Socket=std::exp(-21.*R);
                const double G=(.78+.22*Bowl+.32*Ring-.46*Socket-2.6*Rib)*(.48+.52*Border);
                auto P=Lens(.008+.984*U,(J ? .499 : .014)+.475*V,.41,
                            .24+.41*Bowl-.085*Ring-.17*Socket+Rib,J ? Smoke : Red,G);
                if (!J) {P.UV[0]=float(U); P.UV[1]=float(1.-V);}
                return P;
            },S>0);
        Grid(Trim,42,2,[&](double U,double V)
        {
            return Lens(.008+.984*U,.486+.014*V,.41,.068+.17*std::abs(2.*V-1.),Rim);
        },S>0);
    }

    void Inner() const
    {
        Frame();
        // Внутренняя красная секция и рифлёный рассеиватель заднего хода.
        for (int K=0;K<2;++K)
            Grid(Trim,K ? 24 : 16,42,[&](double U,double V)
            {
                const double X=2.*U-1.,Z=2.*V-1.;
                const double R=X*X+1.85*(Z+.16)*(Z+.16);
                const double Groove=.018*(std::lround(U*(K ? 24. : 16.))%2)+.041*(std::lround(V*42.)%2);
                const double RimLight=std::exp(-27.*(R-.56)*(R-.56));
                const double Centre=std::exp(-2.4*R),Shade=Step(.17,.8,Z);
                const double G=(.44+.56*Step(0.,.14,1.-std::max(std::abs(X),std::abs(Z))))*
                    (.65+.52*Centre+.26*RimLight-.28*Shade-3.1*Groove);
                return Lens((K ? .421 : .012)+U*(K ? .568 : .394),.014+.972*V,.41,
                            .061+Groove+.064*Centre,K ? Crystal : Red,G);
            },S>0);
        for (int J=1;J<8;++J)
            Grid(Trim,24,2,[&](double U,double V)
            {
                return Lens(.01+.98*U,J*.125+.012*(V-.5),.41,.009+.037*std::abs(V*2.-1.),Rim);
            },S>0);
    }

    void Panel() const
    {
        Frame();
        Grid(Trim,56,50,[&](double U,double V)
        {
            const double Crown=16.*U*(1.-U)*V*(1.-V);
            const double Flute=.013*(std::lround(V*50.)%2);
            const double Groove=.015*(std::lround(U*56.)%2);
            return Lens(U,V,.48,.1-.14*Crown+Flute+Groove,{0x780508,.159f,.11f},
                        .88+.12*Crown-6.*Flute-3.2*Groove);
        },true);
    }
};

// У ранней машины на вертикальной части крышки расположены две
// раздельные надписи с вытянутым хромированным начертанием.
inline void Badge(FRefinedSection& M,double Y,std::string_view Word)
{
    struct Mark {double X,Z;};
    for (std::size_t I=0;I<Word.size();++I)
    {
        const double Center=Y+(I-.5*(Word.size()-1))*3.65;
        auto Stroke=[&](std::initializer_list<Mark> Path)
        {
            auto P=*Path.begin();
            for (auto Q=Path.begin()+1;Q!=Path.end();++Q)
            {
                const double A=Q->X-P.X,B=Q->Z-P.Z,L=std::hypot(A,B);
                for (int Layer=0;Layer<2;++Layer)
                    Grid(M,1,6,[&](double U,double V)
                    {
                        const double T=U+(U-.5)*(Layer ? .16 : .32)/L;
                        const double Angle=std::numbers::pi*V,R=(Layer ? .18 : .30)*std::cos(Angle)/L;
                        const double Z=std::lerp(P.Z,Q->Z,T)+A*R;
                        const double X=std::lerp(P.X,Q->X,T)-B*R+.235*Z;
                        return At(Center+X*1.48,82.19+Z*1.31,
                            Layer ? -.26-.19*std::sin(Angle) : .20-.56*std::sin(Angle),Layer ? Chrome : Dark);
                    });
                P=*Q;
            }
        };
        switch (Word[I])
        {
        case 'L': Stroke({{-.96,1},{-.96,-1},{1,-1}}); break;
        case 'A': Stroke({{-1,-1},{-.28,1},{.23,1},{.94,-1}}); Stroke({{-.68,-.25},{.62,-.25}}); break;
        case 'D': Stroke({{-.9,1},{.66,1},{.97,.59},{.97,-.56},{.66,-1},{-.9,-1},{-.9,1}}); break;
        case '-': Stroke({{-.85,0},{.84,0}}); break;
        case '1': Stroke({{-.85,.64},{-.19,1},{.22,1},{.22,-1}}); break;
        case '2': Stroke({{-.9,.66},{-.57,1},{.66,1},{.89,.71},{.89,.26},{-.92,-.78},{-.92,-1},{.98,-1}}); break;
        case '6': Stroke({{.81,1},{-.51,1},{-.9,.5},{-.9,-.73},{-.65,-1},{.64,-1},{.91,-.71},
                          {.91,-.18},{.67,.05},{-.89,.05}}); break;
        case 'V': Stroke({{-.95,1},{-.29,-1},{.24,-1},{1,1}}); break;
        case '0': Stroke({{-.68,1},{.68,1},{.91,.68},{.91,-.65},{.66,-1},{-.66,-1},
                          {-.91,-.65},{-.91,.68},{-.68,1}}); break;
        case '5': Stroke({{.94,1},{-.92,1},{-.92,0},{.65,0},{.94,-.24},{.94,-.79},
                          {.75,-1},{-.94,-1}}); break;
        case 'i': Stroke({{-.37,-1},{-.37,.3}}); Stroke({{-.37,.86},{-.37,1}}); break;
        }
        if (!I && Word.starts_with("15"))
            Grid(M,20,4,[&](double U,double V)
            {
                constexpr double R[]={.54,.52,.42,.34,.015},D[]={.18,-.35,-.40,-.52,-.52};
                const double A=2.*std::numbers::pi*U;
                const int K=int(4.*V);
                return At(Center+1.19+R[K]*std::cos(A),81.06+R[K]*std::sin(A),
                          D[K],K<2 ? Dark : Chrome);
            },true);
    }
}

inline void Lock(FRefinedSection& M)
{
    constexpr double R[]={1.,1.,.94,.83,.76,.7,.62,.58,.52,.01};
    constexpr double D[]={.73,-.41,-.68,-.73,-.63,-.82,-1.,-.94,-.99,-.99};
    for (int K=0;K<9;++K)
        Grid(M,32,1,[&](double U,double V)
        {
            const int J=K+int(V);
            const double A=U*2.*std::numbers::pi,C=std::cos(A),S=std::sin(A);
            const double T=J<=3 ? 1.51*std::tanh(6.*S)-1.51 : 0.;
            return At(1.78*R[J]*C,83.22+1.78*R[J]*S+T,D[J],K<3 || K==6 ? Dark : Chrome);
        },true);
    Grid(M,1,1,[](double U,double V){return At(.41*(U-.5),82.51+1.37*V,-1.09,Rubber);},true);
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage,bool Hatch=false)
{
    if (Panel!=-1 && Panel!=0 && Panel!=14) return true;
    if (Parts.size()!=Storage.size()) return false;
    auto Find=[&](unsigned Material)->FRefinedSection*
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Material) return &Storage[I];
        return nullptr;
    };
    auto* Paint=Find(21);
    auto* Trim=Find(1);
    if (!Paint || !Trim) return false;
    Press{*Paint,*Trim}.Build(Panel,Hatch);
    if (Panel<=0)
    {
        auto* Light=Find(4);
        auto* Cover=Find(5);
        if (!Light || !Cover) return false;
        Vintage::Remove(*Cover,[](const FVertex& V){return V.Position[0]<-173.f;});
        *Light={};
        for (int S:{-1,1}) Unit{S,Joint+Gap,86.5,*Trim}.Wing(*Light,*Cover);
    }
    if (Panel!=0)
    {
        Unit{1,-34.12,34.12,*Trim}.Panel();
        for (int S:{-1,1}) Unit{S,34.23,Joint-Gap,*Trim}.Inner();
        Lock(*Trim);
        Badge(*Trim,-36.65,Hatch ? "LADA-112" : "LADA-110");
        Badge(*Trim,Hatch ? 39.9 : 43.38,Hatch ? "15 16V" : "15i");
    }
    TorpBody::FinishFaces(*Trim);
    TorpBody::FinishFaces(*Paint);
    for (std::size_t I=0;I<Parts.size();++I) Parts[I]=Storage[I].View(Parts[I].Material);
    return true;
}
}
