#pragma once
struct Preset { const char* name; float in, th, att, rel, out, sat, harm, mix, tone; bool limit; };
static const Preset presets[] = {
 {"Vocal Smooth",0,-20,5,250,3,.8f,.4f,100,0,0},   {"Vocal Warm",1,-18,4,300,2,1.2f,.6f,100,-.4f,0},
 {"Vocal Presence",1,-18,6,150,2,1,.4f,100,.5f,0}, {"Vocal Thick",3,-22,3,200,2,1.4f,.7f,100,-.2f,0},
 {"Vocal Control",0,-26,1,120,5,.6f,.3f,100,0,0},  {"Vocal Vintage",2,-20,8,400,2,1.6f,.7f,100,-.5f,0},
 {"Vocal Modern",1,-24,2,80,4,.7f,.3f,100,.3f,0},  {"Vocal Air",0,-18,7,180,2,.5f,.3f,100,.8f,0},
 {"Deep Bass",1,-20,10,300,3,1,.5f,100,-.6f,0},    {"Warm 808",2,-16,10,250,1,1.4f,.6f,100,-.5f,0},
 {"Analog Bass",3,-20,6,200,1,1.5f,.7f,100,-.2f,0},{"Bass Control",0,-24,3,180,4,.6f,.3f,100,0,0},
 {"Heavy Low End",4,-22,8,220,1,1.7f,.8f,100,-.7f,0},{"Smooth Sub",0,-18,10,500,2,.4f,.2f,100,-.8f,0},
 {"Drum Punch",2,-18,10,90,2,1,.5f,100,.2f,0},     {"Drum Glue",0,-16,10,200,2,.8f,.4f,100,0,0},
 {"Vintage Drums",3,-20,5,160,1,1.7f,.8f,100,-.4f,0},{"Parallel Drums",6,-32,.3f,70,4,1.5f,.6f,45,.2f,0},
 {"Punchy Kick",2,-18,10,70,2,.9f,.5f,100,-.2f,0}, {"Snare Control",1,-20,4,110,3,1,.5f,100,.2f,0},
 {"Analog Glue",0,-14,10,300,1,.9f,.5f,100,0,0},   {"Studio Bus",0,-16,8,200,1.5f,.6f,.4f,100,0,0},
 {"Warm Mix",0,-14,9,350,1,1.1f,.6f,100,-.3f,0},   {"Vintage Bus",1,-16,10,500,1,1.4f,.7f,100,-.4f,0},
 {"Modern Mix",0,-14,6,100,1,.4f,.2f,100,.3f,0},   {"Gentle Compression",0,-10,10,400,.5f,.2f,.2f,100,0,0},
 {"Master Bus Color",0,-8,10,300,0,.8f,.5f,100,0,0},{"Tube Warmth",2,-8,10,300,-1,1.4f,.8f,100,-.3f,0},
 {"Analog Drive",8,-10,5,200,-6,2,.7f,100,0,0},    {"Harmonic Color",3,-6,10,250,-2,1.3f,1,100,.1f,0},
 {"Smooth Limiting",3,-8,.5f,200,1,.4f,.3f,100,0,1},{"Vintage Saturation",6,-10,8,400,-4,1.8f,.9f,100,-.5f,0}
};
