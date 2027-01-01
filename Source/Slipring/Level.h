#pragma once
#include <algorithm>
namespace SR {
constexpr double sectorLength=2700;
constexpr double finish=sectorLength*8;
constexpr double reactorStart=finish-1140;
constexpr double escapeStart=finish-540;
struct District {
 const char* name;
 int waveSpacing, gateSpacing, squad;
 double spin;
 unsigned accent, secondary, hull;
};
inline constexpr District districts[]={
 {"Departure Array",180,360,2,.14,0x36ecff,0xffb340,0x315176},
 {"Sapphire Orbit",210,420,3,.23,0x459dff,0x96ffea,0x283773},
 {"The Foundry",160,230,3,.42,0xff822e,0xffe280,0x633048},
 {"Gravity Well",150,300,4,.34,0xb388ff,0x52daff,0x352462},
 {"Cryo Vaults",130,270,4,.54,0x79fff1,0xecffff,0x246178},
 {"Solar Causeway",175,350,5,.32,0xffcf68,0xff6bad,0x773457},
 {"The Interlock",140,190,4,.61,0xfd5eab,0x39e3ff,0x562364},
 {"Crown Reactor",130,230,5,.46,0xff6736,0xffda68,0x601d41}
};
inline int sector(double d){return std::clamp(int(d/sectorLength),0,7);}
inline bool quietZone(double x){
 double local=x-sector(x)*sectorLength;
 return local<160||local>2570||(local>1250&&local<1460);
}
}

namespace SR {
enum class Device { Hatch, Fan, Glass, Scanner, Seal, Cache, Sweep, Helix, Split };
inline const char* hint(Device kind){
 switch(kind){
  case Device::Fan:return "FAN    /    THREAD THE BLADES";
  case Device::Glass:return "GLASS    /    BOOST ABOVE 52";
  case Device::Scanner:return "SCANNER    /    BRAKE BELOW 24";
  case Device::Seal:return "SHUTTER    /    HOLD Q TO BREAK";
  case Device::Cache:return "GREEN CELL    /    REPAIR";
  case Device::Sweep:return "LIVE CABLE    /    DODGE THE BEAM";
  case Device::Helix:return "CHARGE TRAIL    /    FOLLOW THE DIAMONDS";
  case Device::Split:return "CHOOSE    /    GREEN HULL OR GOLD MISSILES";
  default:return "GATE    /    FLY BETWEEN GREEN EDGES";
 }
}
// One event every 300 m. Dots create a breather before the relay fight.
inline constexpr const char* choreography[]={
 "HCFGBPFSC", "PGDLCGFDB", "FSFBCGLFS", "DLPCFDSBG",
 "CSBGDLPFF", "GDLPGFBSC", "FLFSDLFPG", "SPFGB..FG"
};
inline Device deviceFor(char code){
 switch(code){
  case 'F':return Device::Fan;
  case 'G':return Device::Glass;
  case 'B':return Device::Scanner;
  case 'S':return Device::Seal;
  case 'C':return Device::Cache;
  case 'L':return Device::Sweep;
  case 'D':return Device::Helix;
  case 'P':return Device::Split;
  default:return Device::Hatch;
 }
}
inline bool collectible(Device k){
 return k==Device::Cache||k==Device::Split||k==Device::Helix;
}
}
