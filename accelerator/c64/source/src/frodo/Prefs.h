#pragma once
enum {SIDTYPE_NONE=0,SIDTYPE_DIGITAL_6581=1,SIDTYPE_DIGITAL_8580=2};
struct Prefs {bool TestBench=false;bool SpriteCollisions=true;bool CIAIRQHack=false;int NormalCycles=63;int BadLineCycles=23;int SIDType=SIDTYPE_DIGITAL_6581;};
extern const Prefs ThePrefs;
