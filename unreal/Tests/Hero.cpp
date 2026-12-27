// Проверка сетки, моргания и общего скелета. Вывод --pose читает tools/unreal/preview.py.
#include "../Source/Posadka35/PosadkaRig.h"
#include "../Source/Posadka35/PosadkaGait.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <string>

using namespace PosadkaRig;
static std::vector<uint8_t> Read(const std::string& Name)
{
    std::ifstream File(Name,std::ios::binary);
    assert(File);
    return {std::istreambuf_iterator<char>(File),{}};
}
int main(int ArgC,char** ArgV)
{
    const bool Motion=ArgC==4 && std::string(ArgV[2])=="--motion";
    if (ArgC!=2 && !Motion && !(ArgC==6 && std::string(ArgV[2])=="--pose"))
    {
        std::cerr<<"Hero Content/PosadkaData/runtime [--pose output.bin idle|walk|run|jump|car seconds]\n";
        return 2;
    }
    const std::string Base=std::string(ArgV[1])+"/hero.";
    auto Raw=Read(Base+"rig");
    const auto Keys=Read(Base+"gait");
    Model M;
    PosadkaGait::Library G;
    assert(M.Load(Raw.data(),Raw.size()) && G.Load(Keys.data(),Keys.size()));
    if (Motion)
    {
        // Ключи для автономного 3D-просмотра. Один проход в покое, по
        // полному циклу походки и бега и вращение руля в обе стороны.
        std::ofstream Out(ArgV[3],std::ios::binary);
        for (int Clip=0;Clip<4;++Clip)
        {
            const int Frames=Clip==0?480:Clip==3?180:96;
            for (int J=0;J<Frames;++J)
            {
                const float F=float(J)/Frames;
                const float T=F*(Clip==3?6.f:16.f);
                const float Steer=Clip==3 ? .9f*std::sin(6.2831853f*F) : 2.f;
                float B[27*12];
                G.Sample(T,F,Clip>0,Clip==2,0,0,Steer,B);
                M.Gaze(B,Clip==0?T:0.f,Steer);
                const float Eye=Clip==0 || Clip==3 ? Blink(T) : 0.f;
                for (const auto X:B) assert(std::isfinite(X));
                Out.write(reinterpret_cast<const char*>(&Eye),sizeof(Eye));
                Out.write(reinterpret_cast<const char*>(B),sizeof(B));
            }
        }
        Out.close();
        return Out.good()?0:1;
    }
    if (ArgC==2)
    {
        // Вращение не сдвигает сами центры и не меняет радиус глаза.
        float Focus[27*12]{};
        for (int K=0;K<=1570;++K)
        {
            M.Gaze(Focus,K*.01f,2.f,true);
            for (int J=0;J<2;++J)
            {
                Transform A;
                std::memcpy(A.M,Focus+12*(25+J),sizeof(A.M));
                const Vec V=M.Centers[J];
                assert((A.Point(V)+V*(-1)).Size2()<1.e-12f);
                assert(std::abs(A.Rotate({0,0,1}).Size2()-1)<1.e-5f);
            }
        }
        Model Bad;
        for (const size_t N:{size_t(0),size_t(22),Raw.size()/2,Raw.size()-1}) assert(!Bad.Load(Raw.data(),N));
        for (const size_t P:{0,4,8,15,36,40,44,51,79,87,100,103})
        {
            uint8_t Save=Raw[P];Raw[P]=255;
            assert(!Bad.Load(Raw.data(),Raw.size()));
            Raw[P]=Save;
        }
        Raw.push_back(0);assert(!Bad.Load(Raw.data(),Raw.size()));
        assert(Blink(1.f)==0 && Blink(2.89f)>.99f && Blink(3.03f)==0);
    }
    const std::string Mode=ArgC==2?"idle":ArgV[4];
    const bool Car=Mode=="car",Run=Mode=="run",Walk=Mode=="walk",Jump=Mode=="jump";
    assert(Car || Walk || Run || Jump || Mode=="idle");
    const float Time=ArgC==2?0:std::stof(ArgV[5]);
    const float Phase=Time*(Run?550.f:200.f)/G.StrideCm(Run);
    float Bones[27*12]{};
    G.Sample(Time,Phase,Run||Walk||Jump,Run,Jump,0,Car?0:2,Bones);
    M.Gaze(Bones,Time,Car?0.f:2.f);
    const auto Closed=Blink(Time);
    std::ofstream Out;
    if (ArgC==6)
    {
        Out.open(ArgV[3],std::ios::binary);
        Out.write(Car?"CAR1":"WALK",4);
    }
    size_t Count=0,Faces=0,Active=0;
    float Top=-500,Floor=500;
    for (int L=0;L<LayerCount;L++)
    {
        const auto& S=M.Parts[L];
        Count+=S.Rest.size();Faces+=S.Index.size()/3;
        if (L==Face) for (const auto& K:S.Blink) if (K.P.Size2()>1.e-6f) ++Active;
        Skin(S,Bones,Closed,[&](size_t I,Vec P,Vec N,Vec T)
        {
            assert(P.Valid(270) && N.Valid(1.001f) && N.Size2()>.999f);
            assert(T.Valid(1.001f) && T.Size2()>.999f && std::abs(T.Dot(N))<.001f);
            if (L>=Lashes && L!=Eyes)
            {
                // В клиенте эта же часть вращается через компонент головы.
                Transform Head;
                std::memcpy(&Head,Bones+48,sizeof(Head));
                const auto& V=S.Rest[I];
                if (!Closed) assert((Head.Point(V.P).UE(100)+P*(-1)).Size2()<1.e-8f);
            }
            Top=std::max(Top,P.Z);Floor=std::min(Floor,P.Z);
            if (ArgC==6)
            {
                Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
                Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
            }
        });
    }
    if (ArgC==6){Out.close();assert(Out);}
    if (Mode=="idle") assert(Top>167 && Top<190 && Floor>-6 && Floor<6);
    if (Car) assert(Top+24.5<146 && Top+24.5>115);
    assert(Active>100 && M.Parts[Body].Rest.size()>12000 && M.Parts[Face].Rest.size()>18000);
    std::cout<<Mode<<" "<<Count<<" vertices "<<Faces<<" triangles, blink="<<Closed<<" active="<<Active<<", Z="<<Floor<<".."<<Top<<" cm\n";
}
