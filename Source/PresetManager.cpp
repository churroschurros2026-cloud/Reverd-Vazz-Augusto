#include "PresetManager.h"

namespace {
struct Preset { const char* name; int mode; float mix,decay,pre,hc,lc,damp,width,bright; };
// mode: 0 Hall, 1 Church, 2 Room, 3 Spring, 4 Plate, 5 Ambient | mix/damp/width/bright in %
const Preset presets[] = {
 {"Pink Dream Hall",0,70,2.8f,30,12000,120,50,100,60}, {"Vocal Shine",4,25,1.8f,45,14000,200,30,110,75},
 {"Deep Church",1,35,6.0f,40,8000,100,60,130,40},      {"Luxury Plate",4,30,2.4f,20,16000,180,25,120,70},
 {"Warm Room",2,25,0.9f,8,7000,100,65,90,35},          {"Vintage Spring",3,30,2.0f,0,6000,220,45,80,50},
 {"Neo Soul Space",0,28,2.2f,35,9000,160,55,120,45},   {"Piano Dreams",0,32,3.5f,25,11000,90,45,125,55},
 {"Wide Ambient",5,45,7.0f,50,12000,150,40,180,60},    {"Dark Cathedral",1,45,9.0f,60,4500,80,75,140,20},
 {"Vocal Air",4,20,1.5f,60,19000,350,15,130,85},       {"Crystal Hall",0,35,3.2f,30,18000,200,20,135,85},
 {"Massive Space",5,55,12.0f,80,10000,120,45,170,55},  {"Soft Piano",2,22,1.4f,15,8000,110,55,105,40},
 {"Endless Heaven",5,60,18.0f,90,14000,250,25,190,70}, {"Dream Pad",5,65,10.0f,40,9000,180,50,180,50},
 {"Vintage Plate",4,32,2.8f,10,7500,150,50,100,45},    {"Big Studio",0,24,1.9f,22,13000,130,45,115,55},
 {"Golden Room",2,28,1.2f,12,10000,100,40,110,60},     {"Infinite Pink",5,70,20.0f,30,12000,150,30,200,65},
 {"Tight Drum Room",2,20,0.5f,2,12000,150,50,100,55},  {"Snare Plate",4,30,1.3f,15,11000,250,35,100,65},
 {"Surf Spring",3,45,3.0f,5,5000,180,35,70,60},        {"Guitar Tank",3,28,1.6f,0,7000,200,55,60,45},
 {"Choir Nave",1,42,7.5f,45,9000,140,50,150,50},       {"Stone Chapel",1,30,3.8f,25,7000,120,45,110,45},
 {"Lead Vocal Hall",0,22,2.1f,70,10000,220,50,105,55}, {"Slapback Room",2,30,0.7f,95,9000,180,45,100,50},
 {"Cinematic Strings",0,40,5.5f,35,11000,70,40,160,50},{"Velvet Clouds",5,50,8.0f,120,6500,200,60,165,35}
};
const char* const ids[]={"mix","decay","predelay","highcut","lowcut","damping","width","brightness"};
}

PresetManager::PresetManager(juce::AudioProcessorValueTreeState& s):state(s){}
int PresetManager::count(){ return (int)std::size(presets); }
juce::StringArray PresetManager::names(){ juce::StringArray a; for(auto& p:presets) a.add(p.name); return a; }
juce::String PresetManager::currentName() const {
    auto n=state.state.getProperty("presetName").toString();
    return n.isEmpty()?juce::String(presets[0].name):n;
}
void PresetManager::set(const char* id,float v){
    if(auto* p=state.getParameter(id)){
        p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture(); }
}
juce::File PresetManager::folder(){
    auto f=juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("ReverbVazz");
    f.createDirectory(); return f;
}
void PresetManager::load(int i){
    i=((i%count())+count())%count(); const auto& p=presets[i];
    const float v[]={p.mix,p.decay,p.pre,p.hc,p.lc,p.damp,p.width,p.bright};
    for(int k=0;k<8;++k) set(ids[k],v[k]);
    set("type",(float)p.mode);
    state.state.setProperty("presetIndex",i,nullptr); state.state.setProperty("presetName",p.name,nullptr);
    folder().getChildFile("last.txt").replaceWithText(juce::String(i));
}
void PresetManager::step(int d){ load((int)state.state.getProperty("presetIndex",0)+d); }
void PresetManager::restore(){
    auto f=juce::File(state.state.getProperty("presetFile").toString());
    if((int)state.state.getProperty("presetIndex",0)<0 && f.existsAsFile()) loadFile(f);
    else step(0);
}
void PresetManager::randomise(){
    auto& r=juce::Random::getSystemRandom();
    auto in=[&r](float a,float b){ return a+r.nextFloat()*(b-a); };
    set("type",(float)r.nextInt(6));
    const float v[]={in(20,50),in(0.8f,6),in(0,80),in(6000,18000),in(80,300),in(20,70),in(80,160),in(30,75)};
    for(int k=0;k<8;++k) set(ids[k],v[k]);
    state.state.setProperty("presetName","Random",nullptr);
}
void PresetManager::save(const juce::File& f){
    state.state.setProperty("presetName",f.getFileNameWithoutExtension(),nullptr);
    state.state.setProperty("presetIndex",-1,nullptr);
    state.state.setProperty("presetFile",f.getFullPathName(),nullptr);
    if(auto xml=state.copyState().createXml()) xml->writeTo(f);
}
bool PresetManager::loadFile(const juce::File& f){
    auto xml=juce::parseXML(f);
    if(xml==nullptr||!xml->hasTagName(state.state.getType())) return false;
    state.replaceState(juce::ValueTree::fromXml(*xml));
    state.state.setProperty("presetName",f.getFileNameWithoutExtension(),nullptr);
    state.state.setProperty("presetIndex",-1,nullptr);
    state.state.setProperty("presetFile",f.getFullPathName(),nullptr);
    return true;
}
