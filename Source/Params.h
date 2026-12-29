#pragma once
// id, label, group, min, max, default, choices ("" = continuous knob)
#define WARPS "Off|Sync|Bend|Phase Dist|PWM|Mirror|Stairs|Self PM|Fold|FM from other|RM from other|AM from other"
#define SPECS "Off|Odd only|Stretch|Shift up|Comb|Tilt|Scramble|Formant"
#define TABLES "Saw|Square|Triangle Fold|PWM Sweep|Vocal A-E|Vocal O-U|Metal Bars|Bell FM|FM Stack|Glass|Organ|Acid Ridge|Neuro Growl|Squawk|Digital Steps|Harmonic Sweep|Prime Cluster|Hollow|Laser|Alien Choir|Noise Spectrum|Sync Saw|Sine Morph|User Sample"
#define PARAMS(X) \
 X(tabA,"Table","A",0,23,0,TABLES) X(posA,"Position","A",0,1,0,"") X(tuneA,"Pitch","A",-36,36,0,"") X(levA,"Level","A",0,1,.8,"") \
 X(w1A,"Warp 1","A",0,11,0,WARPS) X(a1A,"Amount 1","A",0,1,0,"") X(w2A,"Warp 2","A",0,11,0,WARPS) X(a2A,"Amount 2","A",0,1,0,"") X(spA,"Spectral","A",0,7,0,SPECS) X(saA,"Spec Amt","A",0,1,0,"") \
 X(tabB,"Table","B",0,23,1,TABLES) X(posB,"Position","B",0,1,0,"") X(tuneB,"Pitch","B",-36,36,12,"") X(levB,"Level","B",0,1,0,"") \
 X(w1B,"Warp 1","B",0,11,0,WARPS) X(a1B,"Amount 1","B",0,1,0,"") X(w2B,"Warp 2","B",0,11,0,WARPS) X(a2B,"Amount 2","B",0,1,0,"") X(spB,"Spectral","B",0,7,0,SPECS) X(saB,"Spec Amt","B",0,1,0,"") \
 X(fm,"FM","Cross Mod",0,1,0,"") X(rm,"Ring Mod","Cross Mod",0,1,0,"") X(am,"AM","Cross Mod",0,1,0,"") X(sub,"Sub","Cross Mod",0,1,0,"") X(noise,"Noise","Cross Mod",0,1,0,"") X(uni,"Unison","Cross Mod",1,5,1,"") X(det,"Detune","Cross Mod",0,1,.2,"") X(width,"Width","Cross Mod",0,1,.5,"") \
 X(ftype,"Type","Filter",0,6,1,"Low 12|Low 24|Band|High|Notch|Comb|Formant") X(cut,"Cutoff","Filter",30,18000,4000,"") X(res,"Resonance","Filter",0,1,.2,"") X(fenv,"Env Amt","Filter",-1,1,.3,"") X(motion,"Motion","Filter",0,1,.5,"") X(fdrive,"Drive","Filter",0,1,0,"") \
 X(att,"Attack","Envelope",.001,4,.003,"") X(dec,"Decay","Envelope",.005,4,.25,"") X(sus,"Sustain","Envelope",0,1,.5,"") X(rel,"Release","Envelope",.005,8,.15,"") X(penv,"Pitch Env","Envelope",-48,48,0,"") X(ptime,"Pitch Time","Envelope",.005,3,.08,"") X(rise,"Rise/Dive","Envelope",-36,36,0,"") \
 X(l1s,"LFO1 Shape","LFO",0,5,0,"Sine|Triangle|Saw|Square|Random Step|Random Glide") X(l1r,"LFO1 Hz","LFO",.02,40,2,"") X(l2s,"LFO2 Shape","LFO",0,5,1,"Sine|Triangle|Saw|Square|Random Step|Random Glide") X(l2r,"LFO2 Hz","LFO",.02,40,.3,"") X(l3s,"LFO3 Shape","LFO",0,5,4,"Sine|Triangle|Saw|Square|Random Step|Random Glide") X(l3r,"LFO3 Hz","LFO",.02,40,8,"") \
 MODSLOT(X,1) MODSLOT(X,2) MODSLOT(X,3) MODSLOT(X,4) MODSLOT(X,5) MODSLOT(X,6) \
 X(gmix,"Grain Mix","Granular",0,1,0,"") X(gsize,"Grain Size","Granular",.01,.5,.09,"") X(gdens,"Density","Granular",1,80,20,"") X(gpos,"Position","Granular",0,1,.2,"") X(gscan,"Scan","Granular",-1,1,0,"") X(gpitch,"Grain Pitch","Granular",-24,24,0,"") X(grev,"Reverse","Granular",0,1,0,"") X(grand,"Random","Granular",0,1,.2,"") X(gspread,"Stereo","Granular",0,1,.7,"") X(gsrc,"Source","Granular",0,1,0,"Synth|Sample") \
 X(smode,"Spectral FX","Spectral",0,6,0,"Off|Smear|Gate|Shift|Robot|Whisper|Freeze") X(samt,"Amount","Spectral",0,1,.5,"") X(smix,"Mix","Spectral",0,1,0,"") \
 X(dtype,"Dist Type","Destroy",0,4,0,"Warm|Hard Clip|Wavefold|Sine Fold|Rectify") X(drive,"Distortion","Destroy",0,1,0,"") X(bits,"Bit Depth","Destroy",2,16,16,"") X(srate,"Downsample","Destroy",1,40,1,"") X(stut,"Stutter","Destroy",0,1,0,"") X(srev,"Rev Chance","Destroy",0,1,0,"") \
 X(rmix,"Resonator","Resonator",0,1,0,"") X(rtune,"Tune","Resonator",-24,36,0,"") X(rfb,"Feedback","Resonator",0,1,.7,"") X(rdamp,"Damping","Resonator",0,1,.3,"") \
 X(dtime,"Time","Space",0,5,2,"1/32|1/16|1/8T|1/8|3/16|1/4") X(dfb,"Feedback","Space",0,.92,.35,"") X(dmix,"Delay","Space",0,1,.15,"") X(rsize,"Room","Space",0,1,.5,"") X(rvb,"Reverb","Space",0,1,.1,"") X(vol,"Volume","Space",0,1,.7,"") X(trim,"Preset Gain","Space",.25,8,1,"") \
 X(rate,"Rate","Sequencer",0,6,3,"1/2|1/4|1/8|1/16|1/16T|1/32|1 Bar") X(len,"Steps","Sequencer",1,32,16,"") X(glen,"Gate Length","Sequencer",.05,1,.6,"") X(swing,"Swing","Sequencer",0,.6,0,"") X(glide,"Glide","Sequencer",0,.5,0,"") X(chord,"Chord","Sequencer",0,6,0,"Single|Octave|Fifth|Minor|Diminished|Cluster|Sus") X(bpm,"BPM","Sequencer",60,220,148,"") X(tgate,"Trance Gate","Sequencer",0,1,0,"") X(trig,"Trigger","Sequencer",0,1,0,"Notes + DAW Play|Notes only")
#define MODSLOT(X,n) \
 X(ms##n,"Source " #n,"Matrix",0,7,0,"Off|LFO1|LFO2|LFO3|Envelope|Mod Lane|Random|Ramp") \
 X(md##n,"Target " #n,"Matrix",0,15,0,"Cutoff|Resonance|Position A|Position B|Warp A|Warp B|FM|Ring Mod|AM|Pitch|Spec A|Spec B|Grain Pos|Grain Pitch|Distortion|Pan") \
 X(mx##n,"Amount " #n,"Matrix",-1,1,0,"")
enum P {
#define X(id,...) id,
  PARAMS(X)
#undef X
  NUM_P };
struct Def { const char *id, *name, *group; float lo, hi, def; const char* choices; };
inline const Def defs[] = {
#define X(id,n,g,lo,hi,d,c) { #id, n, g, float(lo), float(hi), float(d), c },
  PARAMS(X)
#undef X
};
