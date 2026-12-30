// From unreal/: c++ -std=c++20 -O2 Tests/SpeechFrame.cpp -o SpeechFrame
// SpeechFrame hero.rig hero a pose.bin   (a, u, i or rest)
#include "../Source/Posadka35/PosadkaExpression.h"
#include "../Source/Posadka35/PosadkaFirstPose.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <stdexcept>

int main(int argc,char** argv)
{
    using namespace PosadkaRig;
    if (argc!=5) return 2;
    const std::string_view Who=argv[2],Key=argv[3];
    const bool Utug=Who=="utug";
    if (!Utug && Who!="hero") return 2;
    const char* Vowel=Key=="a" ? "а":Key=="u" ? "у":Key=="i" ? "и":nullptr;
    if (!Vowel && Key!="rest") return 2;
    PosadkaFace::Cue Cue;
    // One isolated vowel at its peak, without a change of expression.
    if (Vowel) PosadkaFace::Say(Cue,Vowel,.21f,1.f);
    if (bool(Vowel)!=(Cue.Jaw>0) || Cue.Smile!=0 || Cue.Tension!=0) return 3;

    std::ifstream Stream(argv[1],std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(Stream),{}};
    Model Rig;
    if (!Rig.Load(Bytes.data(),Bytes.size()) || PosadkaUtug::IsWitness(Rig)!=Utug) return 4;
    if (!Utug && (!PosadkaPortrait::Fit(Rig) || !PosadkaScalp::Fit(Rig))) return 5;
#ifndef P35_REFERENCE
    if (!PosadkaOral::Fit(Rig,Utug)) return 7;
#endif
    Section Expression=Rig.Parts[Face];
    PosadkaFace::Patch Cheeks;
    Cheeks.Prepare(Expression,Utug);
    Cheeks.Apply(Expression,0,0);
#ifndef P35_REFERENCE
    const auto Neutral=Expression.Rest;
    Cheeks.Apply(Expression,0,0,Cue.Jaw,Cue.Round);
#endif
    float Bones[27*12];
    for (int I=0;I<27;++I) std::memcpy(Bones+I*12,Identity.M,sizeof(Identity.M));
    std::ofstream Out(argv[4],std::ios::binary);
    Out.exceptions(std::ios::failbit|std::ios::badbit);
    Out.write("WALK",4);
    float Max[LayerCount]{};
    for (int L=0;L<LayerCount;++L)
    {
        const auto& Bind=Rig.Parts[L];
        Skin(L==Face ? Expression:Bind,Bones,0,[&](size_t K,Vec P,Vec N,Vec)
        {
            const Vec Rest=P;
#ifdef P35_REFERENCE
            if (L==Face || L==Teeth)
                PosadkaFirst::Mouth(Utug,{Cue.Jaw,Cue.Round},L==Face ? Bones:nullptr,Bind.Rest[K],P);
#else
            if (L==Teeth)
                PosadkaFirst::Mouth(Utug,{Cue.Jaw,Cue.Round},nullptr,Bind.Rest[K],P,K,true);
            if (L==Face) Max[L]=std::max(Max[L],1000*std::sqrt((Expression.Rest[K].P+Neutral[K].P*(-1)).Size2()));
#endif
            if (!P.Valid(270) || !(std::abs(N.Size2()-1)<.001f))
                throw std::runtime_error("Invalid speech geometry");
            Max[L]=std::max(Max[L],10*std::sqrt((P+Rest*(-1)).Size2()));
            Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
            Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
        });
    }
    Out.flush();
    if (Vowel ? Max[Face]<=0 || Max[Teeth]<=0 : Max[Face]!=0 || Max[Teeth]!=0) return 6;
    std::printf("%s,%s,%.5f,%.5f,%.5f,%.5f\n",argv[2],argv[3],Cue.Jaw,Cue.Round,Max[Face],Max[Teeth]);
}
