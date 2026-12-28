// CPU reference for the incremental slope of the unloaded MT tread.
// The input shape is the existing cut/cord deformation before RoadContact.
// Unlike the C++ chassis this is only a vertex test, in tyre-local cm.
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace
{
double Ease(double Value)
{
    const double A=std::clamp(Value,0.,1.);
    return A*A*(3.-2.*A);
}
}

// Inputs are row-major doubles. Mesh has eight columns, Shape and Delta three.
// Down is the normalised working axis after the casing has selected Up or N.
extern "C" void FreeLug(const double* Mesh,const double* Shape,std::size_t Count,
                        const double* Down,double Drop,double Depth,double Weight,
                        bool Trail,double* Delta)
{
    const double Transmission=Weight>0. ? 1.-Ease(Depth/.2) : 1.;
    for (std::size_t K=0;K<Count;++K,Mesh+=8,Shape+=3,Delta+=3)
    {
        Delta[0]=Delta[1]=Delta[2]=0.;
        const double Radius=std::hypot(Mesh[0],Mesh[2]);
        if (!Trail || Radius<=26.01 || std::abs(Mesh[1])>=8.45 || Mesh[6]<=-12.95) continue;
        const double P=Mesh[0]*Down[0]+Mesh[2]*Down[1];
        const double Q=Shape[0]*Down[0]+Shape[2]*Down[1];
        const double Support=Ease((Q+Drop-25.48)/3.);
        const double Slope=.00375*Ease(Drop/3.)*Ease((Radius-P)/.4);
        const double Amount=Slope*std::max(0.,28.48-P)*Support*Transmission;
        Delta[0]=-Amount*Down[0];
        Delta[2]=-Amount*Down[1];
    }
}
