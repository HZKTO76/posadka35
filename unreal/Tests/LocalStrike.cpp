// Из unreal/ — c++ -std=c++20 -O3 Tests/LocalStrike.cpp -o Saved/LocalStrike
// Saved/LocalStrike [variant] > Saved/local-strike.csv
// Saved/LocalStrike --profile > Saved/threshold.csv
// Отдельная серия для каждого угла и скорости. Нет качения, потери давления
// между пробами и работы подвески. Задан поворот колеса относительно контакта.
#include "LocalStrikeRig.h"

namespace
{
using namespace LocalStrikeRig;
constexpr char FreshTrial[]="fresh";

// Измеряем порог через фактический путь удара, включая поворот через ±π.
// Один профиль из пяти фаз должен остаться симметричным для обоих направлений.
int Profile()
{
    std::puts("phase_deg,offset_deg,single_mps,repeat_mps,relative_percent");
    const auto Limit=Single(Torp,1);
    std::array<double,721> Saved{};
    bool First=true;
    int Fail=0;
    for (double Phase:{.35,Pi-.003-Spot,-Pi+.003-Spot,.123456,6.*Pi+.123456})
    {
        Station R(Torp,1,0.);
        Check(!R.Hit(4.55,Phase),"first strike");
        for (int K=-720;K<=720;++K)
        {
            const auto V=Threshold(R,Phase+.25*Degree*K);
            std::printf("%.8f,%.2f,%.8f,%.8f,%.8f\n",Phase/Degree,.25*K,Limit,V,100.*V/Limit);
            if (First && K<=0) Saved[-K]=V;
            if (std::abs(V-Saved[std::abs(K)])>1.e-6 || (std::abs(K)>=120 && V!=Limit) ||
                (K==0 && V>=4.55) || V>Limit) ++Fail;
        }
        First=false;
    }
    std::fprintf(stderr,"profile failures %d\n",Fail);
    return Fail!=0;
}

int Sweep(int Id,int I,double Limit,double Scale,double Phase,double Steer)
{
    int Fail=0;
    const double First=4.55*Scale;
    Station New(Id,I,Steer),Weak=New;
    Check(!Weak.Hit(First,Phase),"primer ruptured a new tyre");
    const auto Probe=[&](Station Run,const char* Name,double Turn,double Move,double Speed,int Expected)
    {
        const double Spin=Phase+Turn*Degree,At=Spot+Move*Degree;
        const bool Torn=Run.Hit(Speed*Scale,Spin,At);
        const auto& T=Run.R.D.Tyres;
        const auto& C=T.Carcass[I];
        // Для промежуточных углов только измерение: ширину повреждения
        // и величину накопленного износа тест не диктует.
        const bool Pass=Expected<0 || int(Torn)==Expected;
        Fail+=!Pass;
        std::printf("%d,%d,%s,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%.8f,%u,%.8f,%.8f,%.8f,%d,%d\n",
            Id,I,Name,Run.Yaw,Limit,Name==FreshTrial ? 0. : First,Speed*Scale,Phase,Turn,Move,std::remainder(At+Spin,2.*Pi),
            T.Mask,C.Fatigue,C.Tear,C.Angle,Expected,int(Pass));
    };
    for (double Speed:{2.5,4.,4.55,5.})
    {
        Probe(New,FreshTrial,0.,0.,Speed,Speed>=5.);
        for (double Turn:{-360.,-180.,-90.,-45.,-15.,-5.,-1.,0.,1.,5.,15.,45.,90.,180.,360.})
        {
            const double Gap=std::abs(std::remainder(Turn,360.));
            const int Expected=Speed>=5. ? 1 : Gap>=90. || Speed==2.5 ? 0 :
                Speed==4.55 && Gap==0. ? 1 : -1;
            Probe(Weak,"pair",Turn,0.,Speed,Expected);
        }
    }
    // После полуоборота место первого удара оказалось с другой стороны ступицы.
    Probe(Weak,"opposite_point",0.,180.,4.55,0);
    Probe(Weak,"same_material",180.,180.,4.55,1);
    Probe(Weak,"same_material",-180.,180.,4.55,1);
    // Под нагрузкой 4,55 м/с ослабляем первый участок, через пол-оборота
    // наносим на другом участке более лёгкий удар 4 м/с. Память о первом
    // должна сохраниться. Контроль в 90° приходится в целый участок.
    Station Both=Weak;
    Check(!Both.Hit(4.*Scale,Phase+Pi),"lighter opposite strike caused rupture");
    Probe(Both,"return",360.,0.,4.55,1);
    Probe(Both,"unused",90.,0.,4.55,0);
    Weak.R.D.Tyres.Restore();
    Probe(Weak,"repair",360.,0.,4.55,0);
    return Fail;
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc==2 && std::string(Argv[1])=="--profile") return Profile();
    const int Start=Argc>1 ? std::stoi(Argv[1]) : 0;
    if (Argc>2 || Start<0 || Start>=PosadkaLineup::Count) return 2;
    const int End=Argc>1 ? Start+1 : PosadkaLineup::Count;
    const double Reference=Single(Torp,1);
    Check(Reference>4.55 && Reference<5.,"stock single-impact controls");
    int Failed=0;
    std::puts("id,corner,trial,steer_rad,fresh_limit_mps,primer_mps,probe_mps,initial_spin_rad,"
              "rotation_deg,contact_move_deg,material_rad,mask,fatigue,tear,tear_rad,expected,pass");
    for (int Id=Start;Id<End;++Id) for (int I=0;I<4;++I)
    {
        const double Limit=Single(Id,I),Scale=Limit/Reference;
        for (double Phase:{.35,Pi-.003-Spot})
            for (double Steer:{0.,.32})
            {
                if (Steer!=0. && I>=2) continue;
                Failed+=Sweep(Id,I,Limit,Scale,Phase,Steer);
            }
    }
    std::fprintf(stderr,"VAZ-2114 FR single %.8f m/s, %d model(s), %d failures\n",Reference,End-Start,Failed);
    return Failed!=0;
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"%s\n",E.what());
    return 2;
}
