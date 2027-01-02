// №37. Тот же P35W и та же замена Body, что и при выборе одежды в UE.
#pragma once
#include "PosadkaWardrobe.h"
#include "PosadkaUtug.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>
#include <stdexcept>

inline int WarmSuit(PosadkaRig::Model& Pilot,const char* Root,const char* SlotId)
{
    if (!PosadkaUtug::IsWitness(Pilot)) throw std::runtime_error("Expected Utug P35H");
    const std::string_view Id=SlotId;
    if (Id.size()!=1 || Id[0]<='0' || Id[0]>='0'+PosadkaWardrobe::Count)
        throw std::invalid_argument("Expected outfit slot 1..3");
    const int Slot=Id[0]-'0';
    const auto File=std::filesystem::path(Root)/"runtime/wardrobe"/("utug_"+std::to_string(Slot)+".wear");
    std::ifstream Input(File,std::ios::binary);
    const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(Input),{}};
    if (!Input || !PosadkaWardrobe::Read(Pilot.Parts[PosadkaRig::Body],true,Slot,Bytes.data(),Bytes.size()))
        throw std::runtime_error("Cannot read "+File.string());
    return Slot;
}
