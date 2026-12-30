// №35. Вход — горизонтальная скорость кузова в м/с. Вертикальный
// ход колёс проверяется на дорогах отдельно в DeliveryRoad.py.
#include "PosadkaDeliveryRun.h"
#include "CheckoutReview.h"
#include <cassert>
#include <cstdio>
#include <limits>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

namespace
{
using namespace PosadkaDelivery;
struct Legacy
{
    int Tag=17;
    bool Load(std::string_view S,Reading& R){return R.Decode(S);}
};
void Journal()
{
    int Bad=0,Good=0,Longest=0;
    for (bool Relay:{false,true}) for (bool Escape:{false,true})
    {
        auto B=CheckoutReview::Book();
        B.Relay32=Relay;
        assert(B.Record(Escape ? 3:1,true));
        const auto Early=B.Encode();
        assert(B.Record(2,true));
        const std::string Story=B.Encode();
        Reading Later=B;
        assert(Later.Record(1,true));
        const auto Try=[&](const std::string& S,bool Valid)
        {
            Trip D;
            D.Plan=2;D.Cut(Phase::Receipt);
            Legacy P;P.Tag=24;
            Reading R;
            assert(D.Load(S,R,P)==Valid);
            if (Valid)
            {
                assert(D.Now==Phase::Drive && R.Encode()==Story && P.Tag==17);
                assert(D.Plan==S[4]-'0' && D.Second==(S[5]=='1') && D.Loose==(S[6]=='1'));
                assert(D.Save(R,"")==S);
                D.Cut(D.Loose ? Phase::Repair:Phase::Receipt);
                assert(D.Save(R,"")==S);
                assert(D.Load(Story,R,P) && !D.Active());
                Longest=std::max(Longest,int(S.size()));++Good;
            }
            else
            {
                assert(!R.Page && P.Tag==24 && D.Now==Phase::Receipt && D.Plan==2);
                ++Bad;
            }
        };
        for (int Plan=0;Plan<6;++Plan) for (int Second=0;Second<4;++Second) for (int Loose=0;Loose<4;++Loose)
        {
            auto Prefix=std::string("D35/")+char('0'+Plan)+char('0'+Second)+char('0'+Loose)+"/";
            bool OK=Plan>=1 && Plan<=(Relay && Escape ? 3:2) && Second<=(Plan==3) && Loose<=1;
            Try(Prefix+Story,OK);
            Try(Prefix+Early,false);Try(Prefix+Later.Encode(),false);
            if (OK)
            {
                const auto Full=Prefix+Story;
                for (size_t I=0;I<Full.size();++I)
                {
                    Try(Full.substr(0,I),false);
                    auto Broken=Full;Broken[I]='?';Try(Broken,false);
                }
            }
        }
    }
    assert(Good==20 && Longest<=128);
    std::fprintf(stderr,"DeliveryCargo: %d slots, %d invalid, max %d bytes\n",Good,Bad,Longest);
}

void Edges()
{
    for (int I=0;I<3;++I) for (int Edge:{-181,-180,179,180})
    {
        Trip D;
        D.Loose=I==2;
        D.Cut(D.Loose ? Phase::Repair:Phase::Strap);
        D.Clicks=I==1 ? 1:0;
        D.T=(I==0 ? .8:I==1 ? 1.6:1.)+.001*Edge;
        bool Hit=Edge>=-180 && Edge<180;
        assert(D.Lit()==Hit);
        bool Done=D.Belt(1./30,true);
        assert(Done==(Hit && I!=0));
        assert((D.Now==Phase::Miss)==!Hit);
    }
    Cargo C;
    for (double T:{0.,-1.,.3,std::numeric_limits<double>::quiet_NaN()})
    {
        assert(!C.Shake(.01,11.,1.));
        assert(!C.Shake(T,0.,0.) && !C.Primed && C.Accel()==0.);
    }
    assert(!C.Shake(.01,std::numeric_limits<double>::infinity(),1.) && !C.Primed);
}

void Trial(int Hz,int Case)
{
    constexpr const char* Names[]={"smooth","brake","wide","turn_left","turn_right","launch","cruise"};
    Cargo C;
    double Peak=0.,At=-1.;
    for (int I=0;I<=2*Hz;++I)
    {
        const double T=I/double(Hz);
        const double U=std::clamp(T-.5,0.,1.);
        const double Speed=Case==0 ? 6.*U:Case==1 ? 10.*(1.-U):Case==5 ? 12.*U:10.;
        const double Yaw=(Case==2 ? .50:Case==3 ? 1.:Case==4 ? -1.:0.)*U;
        if (C.Shake(1./Hz,Speed*std::cos(Yaw),Speed*std::sin(Yaw)) && At<0.) At=T;
        Peak=std::max(C.Accel(),Peak);
        if (I%(Hz/30)==0) std::printf("%d,%s,%.4f,%.3f,%.3f,%.5f,%d\n",Hz,Names[Case],T,Speed,Yaw,C.Accel(),At>=0.);
    }
    const bool Expect=Case==1 || Case==3 || Case==4 || Case==5;
    assert(Expect==(At>=0.));
    if (Expect) assert(At>=.65 && At<=.8);
    if (Hz==60) std::fprintf(stderr,"%s: %.3f m/s2, loose t=%.4f\n",Names[Case],Peak,At);
}
}
int main(int Argc,char** Argv)
{
    if (Argc==2 && std::string_view(Argv[1])=="--road")
    {
#ifdef _WIN32
        _setmode(_fileno(stdin),_O_BINARY);
#endif
        PosadkaDelivery::Cargo Cargo;
        double Data[3],Peak=0.;
        int Count=0;
        while (auto N=std::fread(Data,sizeof(double),3,stdin))
        {
            assert(N==3 && Data[0]>0. && Data[0]<.04);
            assert(!Cargo.Shake(Data[0],Data[1],Data[2]) && Cargo.Primed);
            Peak=std::max(Peak,Cargo.Accel());++Count;
        }
        assert(Count>0 && std::feof(stdin));
        std::printf("%d %.8f\n",Count,Peak);
        return 0;
    }
    Journal();Edges();
    std::puts("hz,trial,time_s,speed_mps,yaw_rad,filtered_mps2,loose");
    for (int Hz:{30,60,120}) for (int I=0;I<7;++I) Trial(Hz,I);
}
