// StationArms DATA UTUG PANELS [--reply | WARDROBE_DATA SLOT]. Check both actors
// in their default clothes or the corresponding pair of P35W garments.
#define POSADKA_CONTACT_LIBRARY
#include "PassengerClearance.cpp"
#include "StationGesture.h"
#include "StationExchange.h"
#include "../Source/Posadka35/PosadkaWardrobe.h"

int main(int argc,char** argv)
try
{
    const bool Reply=argc==5 && std::string_view(argv[4])=="--reply";
    if (!Reply && argc!=4 && argc!=6) return 2;
    const int Slot=argc==6 ? std::stoi(argv[5]):0;
    if (argc==6 && (Slot<=0 || Slot>=PosadkaWardrobe::Count)) return 2;
    const auto Panels=Cabin(argv[3]),Device=Handset();
    const auto Clips=Read(fs::path(argv[1])/"runtime/hero.gait");
    PosadkaGait::Library Gait;
    Check(Gait.Load(Clips.data(),Clips.size()),"hero.gait");
    std::puts("case,tick,utug,hold,yaw,pitch,phone_face_cm,hand_face_cm,lens_cm,left_box_mm,right_box_mm,elbow_min,elbow_max,wrist_max");
    for (bool U:{false,true})
    {
        PosadkaRig::Model Rig;
        const auto Bytes=Read(fs::path(argv[U ? 2:1])/"runtime"/(U ? "utug.rig":"hero.rig"));
        Check(Rig.Load(Bytes.data(),Bytes.size()) && PosadkaUtug::IsWitness(Rig)==U,"passenger");
        if (!U) Check(PosadkaPortrait::Fit(Rig) && PosadkaScalp::Fit(Rig),"portrait");
        if (Slot)
        {
            const auto Name=(U ? "utug_":"hero_")+std::to_string(Slot)+".wear";
            const auto Wear=Read(fs::path(argv[4])/"runtime/wardrobe"/Name);
            Check(PosadkaWardrobe::Read(Rig.Parts[PosadkaRig::Body],U,Slot,Wear.data(),Wear.size()),"garment");
        }
        if (Reply)
        {
            // Первые 2 с опускания телефона и поворот при ответе водителя.
            for (int Case=0;Case<4;++Case)
            {
                using DriverReview::Route;
                DriverReview::PassengerRun Run(U,Case<2 ? Route::Caught:Route::Miss,120,Case%2 ? 18.f:-18.f);
                for (int Step=0;Step<=756;++Step)
                {
                    if (Step) Run.Next();
                    if (Step%6 || (Step>240 && Step<330)) continue;
                    std::printf("%d,%d,",Case,Step);
                    Measure(Rig,Gait,Panels,Device,U,Run.Pose,Run.Phone.Seconds,Run.Pose.Hold(),true);
                }
            }
            continue;
        }
        for (int Case=0;Case<6;++Case)
        {
            StationReview::Run Run(U,Case==0);
            const float Yaw=Case<2 ? -12.f:Case%2 ? 18.f:-18.f;
            const float Pitch=Case<2 ? -3.f:Case<4 ? -6.f:8.f;
            for (int Step=0;Step<=(Case ? 264:348);++Step)
            {
                Run.Step(Step,120,Yaw,Pitch);
                if (Case==0 && Step<221) continue;
                if (Case && Step>60 && Step<166) continue;
                std::printf("%d,%d,",Case,Step);
                try
                {
                    const float Wrist=Measure(Rig,Gait,Panels,Device,U,Run.Pose,Run.Take.Seconds,Run.Pose.Hold(),true);
                    if (Case) Check(Wrist<62.f,"wrist angle while aiming");
                }
                catch (const std::runtime_error& E)
                {
                    std::fprintf(stderr,"actor %d slot %d case %d tick %d hold %.6f: %s\n",
                                 U,Slot,Case,Step,Run.Pose.Hold(),E.what());
                    throw;
                }
            }
        }
    }
    return 0;
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"%s\n",E.what());
    return 1;
}
