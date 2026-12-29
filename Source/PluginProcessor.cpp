#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout VazzProcessor::layout(){
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto add=[&l](const char* id,const char* name,float lo,float hi,float def,float centre){
        juce::NormalisableRange<float> r(lo,hi); if(centre>lo) r.setSkewForCentre(centre);
        l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},name,r,def));
    };
    add("mix","Mix",0,100,70,0); add("decay","Decay",0.1f,20,2.8f,3);
    add("predelay","Pre-Delay",0,250,30,60); add("highcut","High Cut",1000,20000,12000,6000);
    add("lowcut","Low Cut",20,1000,120,150); add("damping","Damping",0,100,50,0);
    add("width","Width",0,200,100,0); add("brightness","Brightness",0,100,60,0);
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"type",1},"Reverb Type",
        juce::StringArray{"Hall","Church","Room","Spring","Plate","Ambient"},0));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"quality",1},"Quality",
        juce::StringArray{"Low","Medium","High"},1));
    return l;
}
VazzProcessor::VazzProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true)
                                   .withOutput("Output",juce::AudioChannelSet::stereo(),true)),
   apvts(*this,nullptr,"ReverbVazz",layout()), presets(apvts){
    presets.load(PresetManager::folder().getChildFile("last.txt").loadFileAsString().getIntValue());
}
void VazzProcessor::prepareToPlay(double sr,int block){ engine.prepare(sr); scratch.setSize(1,block); }
bool VazzProcessor::isBusesLayoutSupported(const BusesLayout& b) const {
    auto in=b.getMainInputChannelSet(), out=b.getMainOutputChannelSet();
    if(out==juce::AudioChannelSet::stereo()) return in==out||in==juce::AudioChannelSet::mono();
    return out==juce::AudioChannelSet::mono()&&in==out;
}
void VazzProcessor::processBlock(juce::AudioBuffer<float>& buf,juce::MidiBuffer&){
    juce::ScopedNoDenormals noDenormals;
    const int n=buf.getNumSamples(), chans=buf.getNumChannels();
    if(n==0||chans==0) return;
    auto v=[this](const char* id){ return apvts.getRawParameterValue(id)->load(); };
    ReverbParams p;
    p.mix=v("mix")*0.01f; p.decay=v("decay"); p.preDelayMs=v("predelay"); p.highCut=v("highcut");
    p.lowCut=v("lowcut"); p.damping=v("damping")*0.01f; p.width=v("width")*0.01f;
    p.brightness=v("brightness")*0.01f; p.mode=(int)v("type"); p.quality=(int)v("quality");

    if(getTotalNumInputChannels()==1&&chans>1) buf.copyFrom(1,0,buf,0,0,n);
    inPeak=buf.getMagnitude(0,n);
    if(chans>1) engine.process(buf.getWritePointer(0),buf.getWritePointer(1),n,p);
    else { // mono: process a duplicate, never allocate in normal block sizes
        for(int pos=0;pos<n;){
            int c=juce::jmin(n-pos,scratch.getNumSamples()); if(c<=0) break;
            scratch.copyFrom(0,0,buf,0,pos,c);
            engine.process(buf.getWritePointer(0)+pos,scratch.getWritePointer(0),c,p);
            pos+=c;
        }
    }
    outL=buf.getMagnitude(0,0,n); outR=buf.getMagnitude(chans>1?1:0,0,n);
}
void VazzProcessor::getStateInformation(juce::MemoryBlock& d){
    if(auto xml=apvts.copyState().createXml()) copyXmlToBinary(*xml,d);
}
void VazzProcessor::setStateInformation(const void* data,int size){
    if(auto xml=getXmlFromBinary(data,size))
        if(xml->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessorEditor* VazzProcessor::createEditor(){ return new VazzEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new VazzProcessor(); }
