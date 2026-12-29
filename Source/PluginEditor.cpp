#include "PluginEditor.h"
#include <BinaryData.h>

namespace {
const juce::Colour pink(0xffff4fc3), dark(0xff2a0620);
struct KnobSpec { const char* id; int x,y,r,valueY; };
const KnobSpec specs[8]={{"mix",203,398,82,515},{"decay",1188,398,80,514},{"predelay",1397,410,61,509},
 {"highcut",191,661,51,746},{"lowcut",428,661,51,746},{"damping",661,661,51,746},
 {"width",888,661,51,746},{"brightness",1110,661,51,746}};
const juce::Point<int> radios[9]={{99,868},{273,868},{99,908},{273,908},{99,948},{273,948},
 {1085,869},{1085,909},{1085,949}};
const int typeOfRadio[6]={0,1,2,3,4,5}; // Hall, Church, Room, Spring, Plate, Ambient
}

void VazzCanvas::Knob::paint(juce::Graphics& g){
    auto b=getLocalBounds().toFloat().reduced(2);
    auto c=b.getCentre(); float r=b.getWidth()*0.5f;
    g.setGradientFill({juce::Colour(0xffa0648c),c.x-r*0.5f,c.y-r,dark,c.x+r*0.4f,c.y+r,false});
    g.fillEllipse(b);
    g.setColour(pink.withAlpha(isMouseOverOrDragging()?0.95f:0.45f)); g.drawEllipse(b,2.5f);
    float a=juce::jmap((float)valueToProportionOfLength(getValue()),-2.35f,2.35f);
    juce::Point<float> d(std::sin(a),-std::cos(a));
    g.setColour(juce::Colours::white);
    g.drawLine({c+d*(r*0.2f),c+d*(r*0.9f)},5.0f);
}

VazzCanvas::VazzCanvas(VazzProcessor& p):proc(p){
    background=juce::ImageCache::getFromMemory(BinaryData::bg_png,BinaryData::bg_pngSize);
    for(int i=0;i<8;++i){
        auto& k=knobs[(size_t)i]; const auto& s=specs[i];
        k.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
        k.setBounds(s.x-s.r,s.y-s.r,s.r*2,s.r*2); addAndMakeVisible(k);
        links[(size_t)i]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts,s.id,k);
        auto* prm=proc.apvts.getParameter(s.id);
        k.setDoubleClickReturnValue(true,prm->convertFrom0to1(prm->getDefaultValue()));
    }
    auto hit=[this](int i,juce::Rectangle<int> r,std::function<void()> f){
        auto& b=hits[(size_t)i]; b.setBounds(r); b.setAlpha(0.0f); b.onClick=std::move(f);
        b.setMouseCursor(juce::MouseCursor::PointingHandCursor); addAndMakeVisible(b);
    };
    auto choose=[this](const char* id,int v){
        auto* q=proc.apvts.getParameter(id);
        q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1((float)v)); q->endChangeGesture();
    };
    for(int i=0;i<9;++i)
        hit(i,{radios[i].x-18,radios[i].y-18,140,36},[=]{ if(i<6) choose("type",typeOfRadio[i]); else choose("quality",i-6); });
    hit(9,{548,74,48,46},[this]{ proc.presets.step(-1); });
    hit(10,{960,74,48,46},[this]{ proc.presets.step(1); });
    hit(11,{1117,40,70,86},[this]{
        chooser=std::make_unique<juce::FileChooser>("Save preset",PresetManager::folder(),"*.vazz");
        chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::warnAboutOverwriting,
            [this](const juce::FileChooser& c){ auto f=c.getResult(); if(f!=juce::File()) proc.presets.save(f.withFileExtension("vazz")); });
    });
    hit(12,{1214,40,70,86},[this]{
        chooser=std::make_unique<juce::FileChooser>("Load preset",PresetManager::folder(),"*.vazz");
        chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& c){ if(c.getResult().existsAsFile()) proc.presets.loadFile(c.getResult()); });
    });
    hit(13,{1311,40,70,86},[this]{ proc.presets.randomise(); });
    hit(14,{1406,40,70,86},[this]{
        juce::PopupMenu m; m.addItem("Restore preset values",[this]{ proc.presets.restore(); });
        for(int pct:{50,65,80,100})
            m.addItem("Size "+juce::String(pct)+"%",[this,pct]{
                if(auto* e=findParentComponentOfClass<juce::AudioProcessorEditor>()) e->setSize(1536*pct/100,1024*pct/100); });
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(hits[14]));
    });
    hit(15,{600,74,344,46},[this]{
        juce::PopupMenu m; auto n=PresetManager::names();
        for(int i=0;i<n.size();++i) m.addItem(n[i],[this,i]{ proc.presets.load(i); });
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(hits[15]));
    });
    setSize(1536,1024); startTimerHz(30);
}

float VazzCanvas::value(const char* id) const { return proc.apvts.getRawParameterValue(id)->load(); }

void VazzCanvas::timerCallback(){
    const float now[3]={proc.inPeak.load(),proc.outL.load(),proc.outR.load()};
    for(int i=0;i<3;++i) meter[i]=juce::jmax(now[i],meter[i]*0.85f);
    std::rotate(history.begin(),history.begin()+1,history.end()); history.back()=juce::jmax(meter[1],meter[2]);
    repaint();
}

void VazzCanvas::paint(juce::Graphics& g){
    g.drawImageWithin(background,0,0,1536,1024,juce::RectanglePlacement::stretchToFit);
    auto box=[&g](juce::Rectangle<int> r,const juce::String& t,float size){
        g.setColour(dark); g.fillRoundedRectangle(r.toFloat(),14);
        g.setColour(juce::Colours::white); g.setFont(size); g.drawText(t,r,juce::Justification::centred);
    };
    const float decay=value("decay"), hc=value("highcut");
    const juce::String text[8]={
        juce::String(value("mix"),1)+" %", juce::String(decay,1)+" s", juce::String(value("predelay"),1)+" ms",
        hc>=1000?juce::String(hc/1000,1)+" kHz":juce::String((int)hc)+" Hz", juce::String((int)value("lowcut"))+" Hz",
        juce::String((int)value("damping"))+" %", juce::String((int)value("width"))+" %", juce::String((int)value("brightness"))+" %"};
    for(int i=0;i<8;++i) box({specs[i].x-65,specs[i].valueY-19,130,38},text[i],27);
    box({600,77,344,40},proc.presets.currentName(),30);

    // decay display: theoretical curve plus the live wet/output level history
    juce::Rectangle<float> d(388,258,654,246);
    g.setColour(dark.withAlpha(0.82f)); g.fillRoundedRectangle(d,14);
    g.setColour(juce::Colours::white); g.setFont(24);
    g.drawText("Reverb Time:  "+text[1],408,264,320,30,juce::Justification::left);
    g.drawText("Level",820,264,200,30,juce::Justification::right);
    juce::Path curve;
    const float span=juce::jmax(1.0f,decay*1.2f), pre=value("predelay")*0.001f;
    for(int x=0;x<=630;x+=5){
        float t=span*(float)x/630.f, a=t<pre?0.f:std::pow(10.f,-1.5f*(t-pre)/decay);
        float y=496-190*a;
        if(x==0) curve.startNewSubPath(400,y); else curve.lineTo(400+(float)x,y);
    }
    for(int i=0;i<60;++i){
        float h=190*juce::jlimit(0.f,1.f,juce::jmap(juce::Decibels::gainToDecibels(history[(size_t)i]),-60.f,0.f,0.f,1.f));
        g.setColour(pink.withAlpha(0.5f)); g.fillRect(400+(float)i*10.5f,496-h,7.f,h);
    }
    g.setColour(juce::Colours::white); g.strokePath(curve,juce::PathStrokeType(3));

    // meters: input, output L, output R
    g.setColour(dark); g.fillRect(1320,604,148,170);
    const char* names[3]={"IN","L","R"};
    for(int c=0;c<3;++c){
        float db=juce::Decibels::gainToDecibels(meter[c]);
        int lit=juce::roundToInt(juce::jlimit(0.f,1.f,(db+48)/48)*16);
        for(int s=0;s<16;++s){
            auto col=s>13?pink:juce::Colour(0xff52e06a);
            g.setColour(col.withAlpha(s<lit?1.0f:0.15f)); g.fillRect(1346+c*33,718-s*7,24,5);
        }
        g.setColour(juce::Colours::white); g.setFont(18);
        g.drawText(names[c],1340+c*33,725,36,18,juce::Justification::centred);
    }
    box({1335,748,120,26},juce::String(juce::Decibels::gainToDecibels(juce::jmax(meter[1],meter[2])),1)+" dB",22);

    for(int i=0;i<9;++i){
        bool on=i<6?(int)value("type")==typeOfRadio[i]:(int)value("quality")==i-6;
        juce::Rectangle<float> r((float)radios[i].x-12,(float)radios[i].y-12,24,24);
        g.setColour(dark); g.fillEllipse(r); g.setColour(pink); g.drawEllipse(r,2.5f);
        if(on){ g.setColour(juce::Colours::white); g.fillEllipse(r.reduced(6)); }
    }
}

VazzEditor::VazzEditor(VazzProcessor& p):AudioProcessorEditor(p),canvas(p){
    addAndMakeVisible(canvas);
    setResizable(true,true);
    getConstrainer()->setFixedAspectRatio(1.5);
    setResizeLimits(768,512,2304,1536);
    setSize(1152,768);
}
void VazzEditor::resized(){ canvas.setTransform(juce::AffineTransform::scale((float)getWidth()/1536.f)); }
