#include "StepsReview.h"
#include "StarletCast.h"

int main(int argc,char** argv)
{
    using namespace StepsReview;
    using namespace StarletReview;
    const bool Slip=argc==7 && std::string_view(argv[6])=="--slip";
    if (argc!=3 && argc!=6 && !Slip) return 2;
    Cast Actors(argv[1],argv[2]);
    if (argc==6 || Slip)
    {
        const int Mix=std::atoi(argv[4]);
        if (Mix<1 || Mix>3) return 2;
        const auto N=At(Mix,int(std::lround(std::atof(argv[5])*120.)),Slip);
        Actors.Place(N,false,argv[3]);
        Actors.Place(N,true,argv[3]);
        Frame(N);
        return 0;
    }
    const auto Rescued=At(1,9*120,true);
    assert(Rescued.Steps.Misses==1 && Rescued.Steps.Done==1 && Rescued.Steps.Help==1);
    std::puts("mix,time_s,phase,cut,progress,x_cm,tsarev_jaw,utug_jaw,tsarev_glance,utug_glance");
    int Poses=0;
    for (int Mix:{1,2,3})
    {
        std::array<S::Night,Ticks/4> Base{};
        for (int Rate:{30,60,120})
        {
            auto N=Start();
            double Prior=0.;
            for (int I=0;I<Ticks;I+=120/Rate)
            {
                const auto A=S::Face(N,false),B=S::Face(N,true);
                const auto Hero=S::Writer(N),Mate=S::Partner(N);
                assert(Hero.X==Mate.X && Hero.Y==-26.f && Mate.Y==26.f);
                assert(N.Steps.Progress()>=Prior && N.Steps.Progress()<=6.);
                Prior=N.Steps.Progress();
                assert(!(A.Jaw>.001f && B.Jaw>.001f));
                Actors.Place(N,false,{});Actors.Place(N,true,{});
                Poses+=2;
                const auto C=S::Camera(N);
                if (I%4==0)
                {
                    auto& P=Base[I/4];
                    if (Rate==30) P=N;
                    assert(P.Steps.Now==N.Steps.Now && P.Steps.Progress()==Prior &&
                        S::Face(P,false)==A && S::Face(P,true)==B && S::Camera(P).Cut==C.Cut);
                }
                if (I%30==0 && Rate==30)
                    std::printf("%d,%.2f,%d,%d,%.4f,%.3f,%.4f,%.4f,%.4f,%.4f\n",
                        Mix,I/120.,int(N.Steps.Now),C.Cut,Prior,Hero.X,A.Jaw,B.Jaw,A.Glance,B.Glance);
                Next(N,I,Rate,Mix);
            }
            assert(N.Steps.Saved() && N.Steps.Mix==Mix && N.Steps.Hits==6 && N.Steps.Together()==(Mix!=2));
        }
    }
    std::fprintf(stderr,"StepsCast: %d poses, 3 mixes, two actors\n",Poses);
}
