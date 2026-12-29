#pragma once
#include "Engine.h"
struct Patch { float p[NUM_P]; float lane[LANES][STEPS]; };
inline const char* cats[] = {
 "FM Screaming Leads","Laser Leads","Metallic Leads","Acid Leads","Neuro Leads","Squawky Leads","Psychedelic Arpeggios","Digital Saw Leads","Formant Leads","Randomized Modular Leads",
 "Glitches","Digital Stutters","Granular Textures","Glitch Glitches","Reverse FX","Pitch Dives","Laser Zaps","Frequency Sweeps","Alien Transmissions","Robotic Transformations","Granular Vocal Chops","Spectral FX",
 "Dark Ambient Drones","Alien Atmospheres","Space Textures","Sci-Fi Backgrounds","Evolving Pads","Dissonant Atmospheres","Reversed Atmospheres","Cinematic Risers","Horror Textures","Ethereal Vocal Atmospheres",
 "Metallic Percussion","Psychedelic Clicks","Glitch Percussion","Digital Ticks","FM Toms","Industrial Hits","Reverse Cymbals","Shakers","Distorted Snares","Tribal Percussion",
 "FM Metallic Plucks","Granular Synthesis","Wavetable Morphing","Ring Modulated","FM Chaos","Bitcrushed Textures","Sample Rate Reduction","Spectral Morphing","Physical Modelling","Random LFO Modulation","Self-Oscillating Resonators","Formant Synthesis","Alien Talking","Robotic Vocals","Laser Shooting","Digital Bubbling","Fast Pitch Bends","Computer Errors","Mutating Metal","Liquid Bubbling","Sci-Fi Machines","Psychedelic Screams" };
constexpr int NC = 64, NV = 4, NPRE = NC * NV;
inline const char* vnames[] = { "Ignite", "Vortex", "Fracture", "Ritual" };

// Sequence styles
inline void makeSeq(Patch& s, int style, juce::Random& r) {
  static const int sc[4][7] { {0,1,4,5,7,8,10}, {0,2,3,5,7,8,11}, {0,1,3,6,7,10,12}, {0,3,5,7,10,12,15} };
  const int* k = sc[r.nextInt(4)];
  for (int i = 0; i < STEPS; ++i) {
    const int j = i % 16; float gate = 1, pit = 0;
    switch (style) {
      case 0: gate = j % 4 == 0 || r.nextFloat() < .7f; pit = float(k[r.nextInt(7)] + (r.nextFloat() < .2f ? 12 : 0)); break; // lead
      case 1: pit = float(k[(i * 2) % 7] + 12 * ((i / 3) % 2)); break;                                        // arp
      case 2: gate = j % 4 != 0; pit = r.nextFloat() < .2f ? 12.f : 0.f; break;                               // acid / psy roll
      case 3: gate = r.nextFloat() < .65f; pit = float(r.nextInt(37) - 18); break;                             // random
      case 4: gate = j % 8 == 0; pit = float(k[(i / 8 * 2) % 7]); break;                                       // slow
      case 5: gate = j % 4 == 0 || r.nextFloat() < .35f; pit = float(r.nextInt(3) * 5); break;                 // percussion
      case 6: gate = 1; pit = j % 4 == 0 ? 0.f : float(r.nextInt(5)); break;                                   // ticks
      default: gate = j == 0; pit = 0; break;                                                                  // one long
    }
    s.lane[0][i] = gate; s.lane[1][i] = pit;
    s.lane[2][i] = std::sin(i * TAU / 16 * float(1 + r.nextInt(3))) * .7f + (r.nextFloat() - .5f) * .3f;
    s.lane[3][i] = r.nextFloat() * 2 - 1;
    s.lane[4][i] = (j % 4 == 0 || r.nextFloat() < .65f) ? 1.f : 0.f;
  }
}

inline Patch makePreset(int cat, int var) {
  Patch s; juce::Random r(9001 + cat * 101 + var * 7);
  auto* p = s.p; for (int i = 0; i < NUM_P; ++i) p[i] = defs[i].def;
  auto R = [&](float a, float b) { return a + r.nextFloat() * (b - a); };
  auto set = [&](std::initializer_list<std::pair<P, float>> l) { for (auto& kv : l) p[kv.first] = kv.second; };
  int slot = 0;
  auto mod = [&](int src, int dst, float amt) { if (slot < 6) { p[ms1 + slot * 3] = float(src); p[md1 + slot * 3] = float(dst); p[mx1 + slot * 3] = amt; ++slot; } };
  enum { LFO1 = 1, LFO2, LFO3, ENV, LANE, RND, RAMP };
  enum { CUT, RES, POSA, POSB, WARPA, WARPB, FMD, RMD, AMD, PITCH, SPA, SPB, GPOS, GPIT, DIST, PAN };
  int style = 0;
  auto lead = [&] { style = 0; set({{att,.003f},{dec,.2f},{sus,.7f},{rel,.08f},{ftype,1},{cut,R(900,3500)},{res,R(.25f,.55f)},{fenv,.35f},{dmix,.18f},{rvb,.08f},{glen,.75f},{tuneA,0},{tuneB,12}}); };
  auto atmos = [&] { style = 4; set({{rate,2},{att,R(.4f,1.2f)},{dec,2},{sus,.8f},{rel,R(1.5f,4)},{glen,1},{uni,3},{det,R(.2f,.6f)},{width,.9f},{rvb,R(.45f,.7f)},{rsize,.9f},{dmix,.25f},{dtime,4},{levB,.6f},{tuneB,R(0,1) > .5f ? 12.f : 7.f},{cut,R(800,4000)},{motion,.3f},{l1r,R(.05f,.3f)},{l2r,R(.03f,.15f)}}); };
  auto perc = [&] { style = 5; set({{att,.001f},{dec,R(.05f,.18f)},{sus,0},{rel,.06f},{glen,.3f},{fenv,.2f},{cut,9000},{rvb,.1f},{dmix,.08f},{motion,.2f}}); };
  auto fx = [&] { style = 3; set({{att,.002f},{dec,.3f},{sus,.4f},{rel,.15f},{cut,R(2000,9000)},{dmix,.22f},{rvb,.18f}}); };
  switch (cat) {
    case 0: lead(); set({{tabA,0},{tabB,22},{fm,R(.45f,.8f)},{tuneB,19},{drive,R(.3f,.6f)},{glide,.06f}}); mod(LFO1,FMD,.25f); p[l1r] = R(4,9); break;
    case 1: lead(); set({{tabA,18},{penv,24},{ptime,.05f},{w1A,1},{a1A,.3f},{res,.6f}}); mod(ENV,WARPA,.5f); break;
    case 2: lead(); set({{tabA,6},{tabB,7},{levB,.5f},{rm,R(.3f,.6f)},{tuneB,7},{rmix,.3f},{rtune,12},{rfb,.6f}}); mod(LFO1,POSA,.5f); break;
    case 3: lead(); style = 2; set({{tabA,11},{cut,R(250,700)},{res,R(.75f,.9f)},{fenv,.7f},{dec,.14f},{sus,.1f},{glide,.05f},{drive,.45f},{tuneA,0}}); mod(LANE,CUT,.25f); break;
    case 4: lead(); style = 2; set({{tabA,12},{tabB,12},{levB,.7f},{tuneA,-12},{tuneB,-12},{w1A,3},{a1A,.5f},{fm,.3f},{spA,4},{saA,.5f},{drive,.6f},{dtype,2},{cut,1800},{res,.6f},{sub,.4f}}); mod(LFO1,CUT,.4f); mod(LFO2,POSA,.6f); set({{l1r,R(2,7)},{l2r,R(.5f,3)}}); break;
    case 5: lead(); set({{tabA,13},{ftype,2},{res,.7f},{cut,1500},{w1A,4},{a1A,.3f}}); mod(ENV,CUT,.5f); mod(LFO1,PITCH,.08f); p[l1r] = R(8,16); break;
    case 6: lead(); style = 1; set({{tabA,int(var)%2 ? 9.f : 0.f},{rate,var == 3 ? 5.f : 3.f},{dec,.12f},{sus,.2f},{dmix,.35f},{dtime,4},{rvb,.2f}}); mod(LFO2,CUT,.4f); mod(LFO1,PAN,.6f); p[l2r] = .15f; break;
    case 7: lead(); set({{tabA,0},{tabB,0},{levB,.7f},{uni,5},{det,.35f},{width,.8f},{w1A,1},{a1A,.2f},{cut,7000},{res,.15f}}); mod(RAMP,WARPA,.3f); break;
    case 8: lead(); set({{tabA,4},{ftype,6},{cut,800},{res,.5f},{glide,.08f},{drive,.2f}}); mod(LFO1,CUT,.35f); mod(LFO2,POSA,.7f); set({{l1r,R(1,5)},{l2r,.4f}}); break;
    case 9: lead(); style = 3; set({{tabA,float(r.nextInt(16))},{tabB,float(r.nextInt(16))},{levB,.4f},{fm,R(0,.4f)}}); mod(RND,POSA,.8f); mod(RND,CUT,.5f); mod(LFO3,WARPA,.5f); p[w1A] = float(1 + r.nextInt(6)); break;
    case 10: fx(); set({{tabA,14},{tabB,20},{levB,.4f},{stut,.6f},{srev,.3f},{bits,7},{rate,5}}); mod(RND,PITCH,.5f); mod(RND,POSA,.8f); break;
    case 11: fx(); style = 2; set({{tabA,14},{stut,1},{srev,.15f},{sus,.6f},{cut,6000}}); mod(LANE,WARPA,.6f); p[w1A] = 6; break;
    case 12: fx(); style = 4; set({{rate,2},{att,.3f},{sus,.8f},{rel,1.5f},{glen,1},{tabA,19},{gmix,.9f},{gsize,.18f},{gdens,35},{grand,.6f},{rvb,.4f}}); mod(LFO2,GPOS,.5f); break;
    case 13: fx(); set({{tabA,20},{tabB,14},{levB,.6f},{stut,.9f},{srev,.6f},{srate,6},{rate,5},{w1A,6},{a1A,.7f},{w1B,9},{a1B,.5f}}); mod(RND,PITCH,.8f); mod(RND,SPA,.7f); p[spA] = 6; break;
    case 14: fx(); set({{tabA,8},{att,.35f},{dec,.05f},{sus,1},{rel,.01f},{glen,1},{rate,1},{srev,1},{rvb,.35f}}); mod(ENV,CUT,.4f); break;
    case 15: fx(); style = 5; set({{tabA,0},{tabB,1},{levB,.4f},{rise,-36},{len,8},{penv,12},{ptime,.6f},{dec,.6f},{sus,.3f},{rate,2},{dmix,.3f}}); break;
    case 16: fx(); style = 5; set({{tabA,18},{penv,R(36,48)},{ptime,R(.04f,.12f)},{dec,.15f},{sus,0},{res,.5f},{dmix,.3f}}); break;
    case 17: fx(); style = 2; set({{tabA,0},{uni,3},{res,.85f},{cut,900},{sus,.9f},{glen,1},{len,32}}); mod(LFO1,CUT,.9f); p[l1r] = R(.1f,.4f); break;
    case 18: fx(); set({{tabA,19},{tabB,18},{levB,.4f},{rm,.6f},{ftype,2},{cut,1800},{res,.6f},{smode,3},{samt,.3f},{smix,.5f},{noise,.04f}}); mod(LFO3,PITCH,.4f); mod(LFO1,CUT,.4f); break;
    case 19: fx(); style = 0; set({{tabA,1},{smode,4},{smix,.9f},{w1A,3},{a1A,.6f},{rmix,.3f},{sus,.8f}}); mod(RAMP,POSA,1); mod(LFO1,WARPA,.4f); break;
    case 20: fx(); style = 0; set({{tabA,4},{tabB,19},{levB,.5f},{gmix,.85f},{gsize,.11f},{gdens,28},{grev,.4f},{ftype,6},{cut,1200},{stut,.25f}}); mod(RND,GPIT,.3f); mod(RND,CUT,.6f); break;
    case 21: fx(); style = 4; set({{tabA,float(8 + var)},{rate,2},{sus,.8f},{rel,1},{smode,var == 0 ? 1.f : var == 1 ? 3.f : var == 2 ? 6.f : 2.f},{samt,.6f},{smix,.95f},{spA,2},{saA,.5f},{rvb,.3f}}); mod(LFO1,SPA,.6f); p[l1r] = .2f; break;
    case 22: atmos(); set({{tabA,0},{tabB,17},{tuneA,-12},{tuneB,-12},{sub,.5f},{cut,R(300,700)},{res,.4f},{rate,6}}); mod(LFO1,CUT,.3f); mod(LFO2,POSA,.5f); break;
    case 23: atmos(); set({{tabA,19},{tabB,7},{fm,.15f},{ftype,2},{cut,1400},{res,.6f}}); mod(LFO1,CUT,.6f); mod(LFO3,PITCH,.03f); mod(LFO2,WARPB,.7f); set({{w1B,3},{l3r,.7f}}); break;
    case 24: atmos(); set({{tabA,9},{tabB,22},{dmix,.4f},{gmix,.5f},{gsize,.3f},{gdens,15},{gpitch,12},{gsrc,0}}); mod(LFO1,PAN,.8f); mod(LFO2,POSA,.6f); break;
    case 25: atmos(); style = 1; set({{rate,1},{tabA,15},{tabB,9},{levB,.4f},{att,.1f},{noise,.03f},{ftype,5},{cut,500},{res,.6f}}); mod(LFO1,CUT,.4f); mod(LFO3,POSB,.5f); p[l3r] = 1.5f; break;
    case 26: atmos(); set({{tabA,15},{tabB,4},{uni,5},{spB,5},{saB,.2f}}); mod(LFO1,POSA,.8f); mod(LFO2,POSB,.8f); mod(LFO1,CUT,.3f); break;
    case 27: atmos(); set({{tabA,16},{tabB,6},{chord,5},{rm,.25f},{spA,2},{saA,.35f},{tuneB,6}}); mod(LFO1,PITCH,.02f); mod(LFO2,SPA,.4f); break;
    case 28: atmos(); set({{att,R(1.5f,2.5f)},{rel,.05f},{glen,1},{sus,1},{tabA,10},{tabB,19},{srev,1},{gmix,.6f},{grev,1},{gsize,.35f},{gdens,12}}); mod(ENV,CUT,.5f); break;
    case 29: atmos(); style = 7; set({{len,4},{rate,6},{glen,1},{att,3},{rise,R(24,36)},{tabA,0},{tabB,20},{levB,.4f},{noise,.15f},{cut,300},{res,.4f}}); mod(RAMP,CUT,1); mod(RAMP,POSA,1); mod(RAMP,FMD,.3f); break;
    case 30: atmos(); set({{tabA,13},{tabB,16},{chord,4},{fm,.25f},{smode,1},{smix,.4f},{rm,.3f},{tuneB,13}}); mod(LFO3,PITCH,.04f); mod(LFO1,CUT,.5f); mod(LFO2,RMD,.5f); p[l3r] = R(4,7); break;
    case 31: atmos(); set({{tabA,4},{tabB,5},{chord,3},{ftype,6},{cut,900},{res,.3f},{noise,.02f}}); mod(LFO1,CUT,.4f); mod(LFO2,POSA,.8f); break;
    case 32: perc(); set({{tabA,6},{tabB,7},{levB,.6f},{tuneA,12},{tuneB,19},{rm,.7f},{rmix,.3f},{rtune,19},{dec,.2f}}); break;
    case 33: perc(); style = 6; set({{tabA,18},{penv,36},{ptime,.01f},{dec,.035f},{ftype,2},{res,.7f},{cut,R(1500,5000)},{dmix,.3f}}); mod(RND,CUT,.6f); mod(RND,PAN,.9f); break;
    case 34: perc(); set({{tabA,14},{noise,.3f},{stut,.6f},{bits,6},{rate,5},{penv,24},{ptime,.03f}}); mod(RND,PITCH,1); mod(RND,WARPA,.8f); p[w1A] = 6; break;
    case 35: perc(); style = 6; set({{tabA,1},{tuneA,36},{dec,.012f},{ftype,3},{cut,4000},{srate,3}}); mod(RND,PITCH,.2f); break;
    case 36: perc(); set({{tabA,22},{tabB,22},{fm,.3f},{tuneA,-12},{tuneB,-5},{penv,18},{ptime,.12f},{dec,.3f}}); break;
    case 37: perc(); set({{tabA,6},{tabB,20},{levB,.6f},{noise,.4f},{drive,.8f},{dtype,1},{tuneA,-24},{fm,.4f},{penv,24},{dec,.22f},{rvb,.3f},{rate,2}}); break;
    case 38: perc(); style = 4; set({{levA,.25f},{tabA,20},{tuneA,24},{noise,.8f},{ftype,3},{cut,5000},{att,R(.5f,1)},{dec,.02f},{sus,1},{rel,.01f},{glen,1},{rate,1},{rmix,.25f},{rtune,31}}); mod(ENV,CUT,.2f); break;
    case 39: perc(); style = 6; set({{levA,0},{noise,1},{ftype,3},{cut,R(6000,9000)},{res,.3f},{att,.008f},{dec,.05f},{swing,.12f}}); mod(LANE,CUT,.15f); break;
    case 40: perc(); set({{tabA,20},{tabB,22},{levB,.6f},{noise,.8f},{tuneB,-5},{drive,.7f},{dtype,1},{penv,12},{ptime,.04f},{dec,.16f},{ftype,2},{cut,2200},{res,.15f},{rate,2}}); break;
    case 41: perc(); style = 2; set({{tabA,22},{posA,.2f},{tabB,6},{levB,.2f},{tuneA,-12},{penv,10},{ptime,.05f},{dec,.14f},{rmix,.35f},{rtune,0},{rfb,.5f},{rvb,.2f},{swing,.1f}}); mod(LANE,PITCH,.2f); break;
    case 42: lead(); style = 1; set({{tabA,7},{tabB,22},{fm,.4f},{tuneB,19},{dec,.18f},{sus,0},{rel,.2f},{dmix,.3f},{cut,8000},{rvb,.2f}}); mod(ENV,FMD,.35f); break;
    case 43: fx(); style = 0; set({{tabA,19},{gmix,1},{gsize,R(.04f,.2f)},{gdens,45},{grand,.4f},{sus,.8f},{rvb,.3f}}); mod(LFO1,GPOS,.6f); mod(LANE,GPIT,.4f); break;
    case 44: lead(); set({{tabA,float(var * 4)},{tabB,15},{levB,.5f},{sus,.8f}}); mod(LFO1,POSA,1); mod(LFO2,POSB,1); set({{l1r,R(.3f,2)},{l2r,R(.1f,.6f)},{l1s,1}}); break;
    case 45: lead(); set({{tabA,22},{tabB,22},{rm,1},{tuneB,R(5,19)},{dmix,.25f}}); mod(LFO1,PITCH,.15f); mod(LANE,RMD,.3f); break;
    case 46: fx(); set({{tabA,22},{tabB,8},{levB,.3f},{fm,.8f},{w1B,7},{a1B,.6f},{tuneB,17}}); mod(RND,FMD,.6f); mod(LFO3,PITCH,.5f); mod(LFO1,WARPB,.6f); break;
    case 47: fx(); style = 0; set({{tabA,0},{bits,R(3,5)},{srate,5},{drive,.3f},{sus,.7f}}); mod(LFO1,CUT,.5f); mod(LANE,POSA,.6f); break;
    case 48: fx(); style = 1; set({{tabA,2},{srate,R(10,28)},{sus,.6f},{res,.4f}}); mod(LFO1,POSA,.8f); mod(LANE,PITCH,.2f); break;
    case 49: atmos(); set({{att,.2f},{tabA,8},{spA,2},{spB,7},{smode,1},{samt,.4f},{smix,.5f}}); mod(LFO1,SPA,.8f); mod(LFO2,SPB,.8f); mod(LFO1,POSA,.6f); break;
    case 50: lead(); style = 0; set({{levA,.15f},{noise,.5f},{att,.001f},{dec,.02f},{sus,0},{rmix,1},{rtune,float(var * 5)},{rfb,.85f},{rdamp,.35f},{cut,7000},{fenv,0},{glen,.2f}}); break;
    case 51: fx(); style = 0; set({{tabA,5},{sus,.7f}}); p[l1s] = 4; p[l2s] = 5; p[l3s] = 4; set({{l1r,R(6,12)},{l2r,R(1,4)},{l3r,R(3,16)}}); mod(LFO1,CUT,.7f); mod(LFO2,POSA,.9f); mod(LFO3,PITCH,.2f); mod(LFO2,WARPA,.6f); p[w1A] = 3; break;
    case 52: atmos(); set({{att,.05f},{ftype,5},{cut,R(150,600)},{res,.97f},{rmix,.8f},{rfb,1},{rtune,7},{levA,.2f},{noise,.08f},{levB,0},{uni,1},{rvb,.3f}}); mod(LFO1,CUT,.2f); break;
    case 53: lead(); set({{tabA,0},{tabB,5},{levB,.5f},{ftype,6},{cut,600},{res,.6f},{glide,.06f}}); mod(LANE,CUT,.5f); mod(LFO1,POSB,.6f); break;
    case 54: fx(); style = 0; set({{tabA,4},{ftype,6},{cut,900},{res,.7f},{sus,.8f},{glide,.12f},{fm,.15f}}); mod(LFO3,CUT,.5f); mod(LFO1,PITCH,.25f); p[l3s] = 5; p[l3r] = R(5,10); break;
    case 55: lead(); set({{tabA,1},{smode,4},{smix,1},{ftype,6},{cut,1100},{bits,9},{sus,.9f},{glen,.9f}}); mod(LANE,CUT,.4f); break;
    case 56: fx(); style = 5; set({{tabA,18},{tabB,0},{levB,.3f},{penv,48},{ptime,R(.08f,.2f)},{dec,.25f},{sus,0},{res,.6f},{dmix,.4f},{w1A,1},{a1A,.4f}}); mod(ENV,WARPA,.5f); break;
    case 57: fx(); style = 6; set({{tabA,22},{penv,-19},{ptime,.04f},{dec,.05f},{sus,0},{res,.75f},{cut,1400},{dmix,.3f},{rate,5}}); mod(RND,PITCH,.7f); mod(RND,CUT,.4f); mod(RND,PAN,.8f); break;
    case 58: lead(); set({{tabA,0},{penv,var % 2 ? -12.f : 12.f},{ptime,.12f},{glide,.15f},{drive,.3f}}); mod(LFO1,PITCH,.35f); p[l1r] = R(7,18); break;
    case 59: fx(); style = 6; set({{tabA,1},{tuneA,19},{stut,.7f},{srate,8},{bits,5},{sus,.8f},{glen,.5f}}); mod(RND,PITCH,.6f); p[rate] = 3; break;
    case 60: lead(); set({{tabA,6},{tabB,7},{levB,.5f},{rm,.4f},{smode,3},{samt,.15f},{smix,.4f},{rmix,.4f}}); mod(LFO2,POSA,1); mod(LFO1,SPA,.8f); mod(RAMP,RMD,.5f); p[spA] = 2; p[l2r] = .25f; break;
    case 61: fx(); style = 1; set({{tabA,22},{ftype,1},{cut,500},{res,.85f},{fenv,.8f},{dec,.08f},{sus,0},{glide,.04f},{rate,5},{rvb,.3f}}); mod(LFO3,CUT,.6f); mod(LFO1,PITCH,.2f); p[l3s] = 4; p[l3r] = 14; break;
    case 62: fx(); style = 2; set({{tabA,14},{tabB,8},{levB,.5f},{tuneA,-12},{am,.7f},{ftype,5},{cut,350},{res,.6f},{sus,.7f},{glen,.8f}}); mod(LFO1,CUT,.3f); mod(LANE,POSB,.8f); break;
    default: lead(); set({{tabA,13},{tabB,0},{fm,.55f},{w1A,1},{a1A,.5f},{uni,3},{drive,.55f},{dtype,2},{glide,.1f},{rvb,.2f},{dmix,.3f}}); mod(LFO1,WARPA,.5f); mod(LFO2,CUT,.4f); mod(LFO3,PITCH,.1f); set({{l1r,R(.3f,2)},{l2r,R(2,6)},{l3s,5}}); break;
  }
  // per-variation character
  if (var > 0) {
    p[posA] = R(0, .8f); p[cut] = juce::jlimit(30.f, 18000.f, p[cut] * R(.7f, 1.4f));
    if (var == 2 && p[w2A] == 0) { p[w2A] = float(1 + r.nextInt(6)); p[a2A] = R(.1f, .35f); }
    if (var == 3) { p[tgate] = style == 4 || style == 7 ? .6f : 0; p[dtime] = float(1 + r.nextInt(5)); }
  }
  makeSeq(s, style, r);
  static const std::pair<int, float> gains[] { {12,2.f}, {19,2.f}, {28,2.5f}, {33,3.f}, {35,3.f}, {55,3.5f}, {21,1.5f} };
  for (auto& g : gains) if (g.first == cat) p[trim] = g.second;
  if (cat == 29) for (int i = 0; i < STEPS; ++i) s.lane[2][i] = 0;
  return s;
}
