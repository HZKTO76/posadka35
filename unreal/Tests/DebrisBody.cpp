// c++ -O3 -std=c++20 -Wall -Wextra -Werror -pedantic Tests/DebrisBody.cpp -o DebrisBody
// ./DebrisBody Content/PosadkaData/runtime Saved/Contact/final/3 [число шагов 120 Гц]
// ./DebrisBody Content/PosadkaData/runtime Saved/Contact/final/3 --drive > drive.csv
// Стенд ВАЗ-2114 wall70. Номера деталей в CSV соответствуют torp_K.p35.
// Строки для сорванных панелей с шага отрыва (2 — движется, 3 — покой).
// Капот — 1, основа — 0, моторный отсек — 4, передние крылья — 8/9.
// Считаем пары пересекающихся треугольников, без оценки глубины проникновения.
// Поза и поле смещения как в ImpactExport, без процедурных складок шейдера.
// С шага 60 все пять деталей должны отделиться. С первого шага отрыва
// пересечение с кузовом запрещено. Полный прогон (по умолчанию
// 1440 шагов) также требует остановки всех деталей до конца 12-й секунды.
// --drive повторяет удар на ровной дороге без стены. После 5 с покоя машины
// отъезжаем на 1 м назад, останавливаемся и проезжаем вперёд 6 м. Колёса
// в стенде отсутствуют. Контролируем движение кузова и лежащих панелей.
#include "ReleaseMesh.h"

namespace
{
using namespace ReleaseMesh;

// Кузов движется вдоль X UE, разгон и торможение по 4 м/с², максимум 2 м/с.
constexpr int Depart=600,Approach=780,Stop=1200;
Frame DriveFrame(int Step)
{
    Frame Road{};
    if (Step<=Depart) return Road;
    if (Step<=Depart+120)
    {
        const double T=(Step-Depart)/120.;
        const double S=std::min(T,1.-T);
        Road.X=T<.5 ? -2.*S*S : -1.+2.*S*S;
        Road.Vx=-4.*S;
        return Road;
    }
    const double T=(std::clamp(Step,Approach,Stop)-Approach)/120.;
    const double S=std::min(T,3.5-T);
    Road.X=T<.5 ? -1.+2.*T*T : T<=3. ? 2.*T-1.5 : 5.-2.*S*S;
    Road.Vx=std::min(2.,4.*S);
    return Road;
}

struct Track
{
    bool Woke=false;
    int PreviousMode=0;
    std::vector<Point> Last;
    bool Check(const PanelMesh& A,int Step,int K,const Frame& Road)
    {
        const auto B=A.Tree.front().Bounds;
        const double CentreX=Road.X+.005*(B.Lo.X+B.Hi.X);
        double Shift=0.;
        if (Step>=Depart)
        {
            const Point Origin{Road.X*100.,0.,0.};
            Last.resize(A.Now.size());
            for (std::size_t I=0;I<Last.size();++I)
            {
                const Point World=Origin+A.Now[I];
                if (Step>Depart) Shift=std::max(Shift,(World-Last[I]).Length());
                Last[I]=World;
            }
        }
        const bool Wake=Step>Approach && PreviousMode==3 && A.Mode==2;
        Woke|=Wake;
        std::cout<<','<<Road.X<<','<<Road.Vx<<','<<CentreX<<','<<B.Lo.Z<<','<<Shift<<','<<Wake;
        // На отъезде все детали лежат на земле. Спящая деталь не должна
        // следовать за кузовом. Допуск 0,1 мм на округление координат P35M.
        const bool Drift=Step>Depart && PreviousMode==3 && A.Mode==3 && Shift>.01;
        PreviousMode=A.Mode;
        if (B.Lo.Z<0. || Drift || Shift>10.) return false;
        if (Step>=Depart && Step<=Approach && A.Mode!=3) return false;
        // При наезде капот и бампер должны проснуться и сдвинуться перед
        // кузовом. Для фар вне траектории пробуждение не обязательно.
        return Step!=Stop || (K!=1 && K!=2) || (Woke && CentreX>Road.X);
    }
};

bool Run(const fs::path& Runtime,const fs::path& Root,int Ticks,bool Drive)
{
    constexpr int Model=3;
    Bodies Car;
    if (!Car.Load(Model,Read(Runtime/"torp.soft")) || !Car.Select(Model)) throw std::runtime_error("2114");
    auto World=FromPanels(Root,"torp");
    if (Drive) World.Test=1;
    Collection Panels;
    std::array<Track,15> Tracks;
    Load(Panels,Root,"torp");
    Hit(Car,Model);
    Field Core,Scratch;
    std::cout<<"step,panel,mode";
    for (int K:Body) std::cout<<",panel_"<<K;
    if (Drive) std::cout<<",car_x_m,car_vx_mps,centre_x_m,min_z_cm,max_step_cm,wake";
    std::cout<<'\n';
    bool Ok=true;
    for (int Step=1;Step<=Ticks;++Step)
    {
        const Frame Road=Drive ? DriveFrame(Step) : Frame{};
        Advance(Panels,Car,World,Road,Core,Scratch);
        for (int K:Loose)
        {
            const auto& A=Panels[K];
            if ((Step>=60 && A.Mode<2) || (Step==Steps && A.Mode!=3))
            {
                if (Ok) std::cerr<<"step "<<Step<<" panel "<<K<<" unexpected mode "<<A.Mode<<'\n';
                Ok=false;
            }
            if (A.Mode<2) continue;
            std::cout<<Step<<','<<K<<','<<A.Mode;
            for (int J:Body)
            {
                const unsigned Pairs=A.Count(Panels[J]);
                std::cout<<','<<Pairs;
                if (Pairs)
                {
                    if (Ok) std::cerr<<"step "<<Step<<" panel "<<K<<" crosses "<<J<<" ("<<Pairs<<" pairs)\n";
                    Ok=false;
                }
            }
            if (Drive && !Tracks[K].Check(A,Step,K,Road))
            {
                if (Ok) std::cerr<<"step "<<Step<<" panel "<<K<<" invalid drive response\n";
                Ok=false;
            }
            std::cout<<'\n';
        }
        if (Step%12==0) std::cout<<std::flush;
    }
    return Ok;
}
}

int main(int argc,char** argv)
try
{
    if (argc!=3 && argc!=4) return 2;
    const bool Drive=argc==4 && std::string(argv[3])=="--drive";
    const int Ticks=argc==4 && !Drive ? std::stoi(argv[3]) : DebrisFixture::Steps;
    if (Ticks<1 || Ticks>DebrisFixture::Steps) return 2;
    return Run(argv[1],argv[2],Ticks,Drive) ? 0:1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 2;
}
