#include "Processor.h"
#include "PresetStore.h"
#include "Routing.h"

using namespace juce;
namespace {
using P=Pulse;
using R=Rectangle<float>;
constexpr int W=1060,H=702;
const Colour ink(0xff070708),face(0xff131314),edge(0xff383839),paper(0xfff9f9fa),
    dull(0xffb4b4b7),ice(0xffff3346),flame(0xffff6270),violet(0xffffacb1),slate(0xff212122);
Font type(float h,bool bold=false,bool mono=false){
   #if JUCE_MAC
    return Font(FontOptions(mono?"Menlo":"Helvetica Neue",h,bold?Font::bold:Font::plain));
   #else
    return Font(FontOptions(mono?"Consolas":"Segoe UI",h,bold?Font::bold:Font::plain));
   #endif
}
void bloom(Graphics& g,R rect,Colour c,float power=1.f){
    for(int i=1;i<=4;i++){
        g.setColour(c.withAlpha(power*.065f*(5-i)/4.f));
        g.fillRoundedRectangle(rect.expanded(1.9f*i),3+i*1.7f);
    }
}
void box(Graphics& g,R rect,Colour col,float r=5.f,Colour border=Colours::transparentBlack){
    g.setColour(col);
    if(col==face){
        g.setGradientFill(ColourGradient(Colour(0xff1b1b1c),0,rect.getY(),Colour(0xff101011),0,rect.getBottom(),false));
    }else if(col==slate){
        g.setGradientFill(ColourGradient(Colour(0xff303031),0,rect.getY(),Colour(0xff1a1a1b),0,rect.getBottom(),false));
    }
    g.fillRoundedRectangle(rect,r);
    if(!border.isTransparent()){g.setColour(border);g.drawRoundedRectangle(rect.reduced(.5f),r,1);}
}
void label(Graphics& g,const String& s,R rect,float size,Colour colour=paper,bool bold=false,int align=Justification::centred,bool mono=false){
    g.setColour(colour);g.setFont(type(size,bold,mono));g.drawText(s,rect,Justification(align),false);
}
String noteText(int n){return MidiMessage::getMidiNoteName(n,true,true,3);}
#include "Library.h"
class Panel final:public Component,private Timer {
    Pulse& p;
    enum Action { Prev=100,Next,Save,Load,Play,Follow,Pattern,Page,Clear,Randomize,Panic,Tab0,Tab1,Tab2,XY,Down,Up,XYMode,XYPerform,ArmRecord,Triplet,ActionEnd };
    struct Zone{R bounds;int id;};
    std::vector<Zone> zones;
    int tab=0,page=0,base=36,mouseKey=-1,held=-1,dragInitial=0,hover=-1,padX=P::Cut,padY=P::Res;
    int typing[17]{};
    float start=0;
    bool moved=false,touchAlt=false,perform=false;
    float padPos=.5f,padGain=.65f;
    String notice;
    int ticks=0;
    Library library;
    static constexpr const char* keys="AWSEDFTGYHUJKOLP;";
    const R pad{773,93,254,113};
    void toast(String s){notice=s;ticks=88;}
    void timerCallback() override {if(ticks>0)--ticks;repaint();}
    void zone(R b,int id){zones.push_back({b,id});}
    int hit(Point<float> pt)const{
        for(auto& z:zones)if(z.bounds.contains(pt))return z.id;
        return -1;
    }

    bool hot(int id)const{return hover==id||held==id;}
    void button(Graphics& g,R b,int id,String text,bool active=false,Colour tint=ice,float fs=14){
        zone(b,id);
        const bool mainKey=id==Play||id==ArmRecord;
        if(active)bloom(g,b,tint,.90f);
        auto f=active?tint:(hot(id)?edge:mainKey?Colour(0xff240a0e):slate);
        box(g,b,f,4,active?tint:mainKey?Colour(0xff9a2631):edge);
        if(id==Play || id==ArmRecord){
            float cy=b.getCentreY(), x=b.getX()+11;
            g.setColour(active?ink:ice);
            if(id==ArmRecord)g.fillEllipse(x-2,cy-3,6,6);
            else if(active)g.fillRect(x,cy-4,8.f,8.f);
            else{Path t;t.addTriangle(x,cy-5.5f,x+9,cy,x,cy+5.5f);g.fillPath(t);}
            b=b.withTrimmedLeft(id==Play?14.f:active?7.f:10.f);
        }
        label(g,text,b,fs,active?ink:(hot(id)?tint:paper),true);
    }
    void menu(Graphics& g,R b,int id,String text,Colour c=paper){
        zone(b,id);
        const bool sound=id==P::Sound;
        box(g,b,sound?Colour(0xff180507):ink,4,sound?Colour(0xff75222b):hot(id)?c:edge);
        if(sound){
            for(int y=17;y<50;y+=3){g.setColour(Colour(0x16ff162e));g.drawHorizontalLine(y,395.f,607.f);}
            c=Colour(0xffff5865);
        }
        label(g,text,b.withTrimmedLeft(12).withTrimmedRight(23),sound?19.f:15.f,c,true,Justification::centredLeft,sound);
        float x=b.getRight()-14,y=b.getCentreY();
        g.setColour(dull);g.drawLine(x-4,y-2,x,y+2,1.6f);g.drawLine(x,y+2,x+4,y-2,1.6f);
    }
    String val(int id){
        float f=p.value(id);
        switch(id){
            case P::Tune:return String(std::abs(f)<.005f?0.f:f,2)+" st";
            case P::Shape:return std::abs(f)<.0005f?"Model":String(f<0?"Saw ":"Pulse ")+String(roundToInt(std::abs(f)*100));
            case P::Pink:return f<.01f?"White":f>.99f?"Pink":String(roundToInt(f*100));
            case P::LfoHz:return String(f,2)+" Hz";
            case P::Tempo:return String(p.value(P::Sync)>.5f?p.shownTempo.load():f,1);
            case P::Length:case P::Trans:return String(int(f));
            case P::Glide:return String(roundToInt(.6f+210*f*f))+" ms";
            case P::Attack:return String(roundToInt(.78f+400*f*f))+" ms";
            case P::Release:return String(roundToInt(5.6f+720*f*f))+" ms";
            case P::Level:return f<.001f?"-inf dB":String(20*std::log10(f),1)+" dB";
            default:return String(roundToInt(f*100))+"%";
        }
    }
    void dial(Graphics& g,int id,const String& name,float x,float y,float radius,Colour tint,bool main=false){
        float w=main?96.f:81.f;
        R b(x-w/2,y-radius-23,w,2*radius+46);zone(b,id);
        bool highlight=hot(id);
        float n=p.params.getParameter(P::ids[id])->convertTo0to1(p.value(id));
        float a=-2.42f,z=2.42f,end=a+(z-a)*n;
        float from=(id==P::Tune||id==P::Shape)?0:a;
        auto arc=[&](float lo,float hi,Colour c,float width){
            Path path;path.addCentredArc(x,y,radius,radius,0,lo,hi,true);
            g.setColour(c);g.strokePath(path,PathStrokeType(width,PathStrokeType::curved,PathStrokeType::rounded));};
        if(main){
            for(int i=0;i<=20;i++){
                float angle=a+i*(z-a)/20;
                float ux=std::sin(angle),uy=-std::cos(angle);
                float d=i%5?3.5f:5.5f;
                g.setColour(i%5?edge:dull.darker(.3f));g.drawLine(x+ux*(radius+4),y+uy*(radius+4),x+ux*(radius+4+d),y+uy*(radius+4+d),1);
            }
        }
        arc(a,z,Colour(0xff37373a),main?3.7f:3.0f);
        if(std::abs(end-from)>.005f){
            auto lo=std::min(from,end),hi=std::max(from,end);
            arc(lo,hi,tint.withAlpha(.055f),main?13.f:8.f);
            arc(lo,hi,tint.withAlpha(.16f),main?7.f:5.f);
            arc(lo,hi,tint,main?3.35f:2.25f);
            arc(lo,hi,paper.withAlpha(.21f),.8f);
        }
        auto cap=R(x-radius,y-radius,2*radius,2*radius).reduced(main?5.5f:4.f);
        g.setColour(Colours::black.withAlpha(.5f));g.fillEllipse(cap.translated(0,2).expanded(1));
        g.setGradientFill(ColourGradient(highlight?Colour(0xff505053):Colour(0xff39393b),x,y-radius,Colour(0xff101011),x,y+radius,false));
        g.fillEllipse(cap);g.setColour(Colour(0xff606063));g.drawEllipse(cap,.8f);
        g.setColour(Colour(0xff060606));g.drawEllipse(cap.reduced(1.35f),1.5f);
        for(int j=0;j<(main?5:2);++j){
            g.setColour(Colours::white.withAlpha(.027f));g.drawEllipse(cap.reduced(3.7f+1.7f*j),.65f);
        }
        g.setColour(Colour(0x2cffffff));g.drawEllipse(cap.reduced(main?11.5f:6.8f),.5f);
        float nx=std::sin(end),ny=-std::cos(end);
        g.setColour(paper);g.drawLine(x+nx*radius*.33f,y+ny*radius*.33f,x+nx*(radius-7),y+ny*(radius-7),main?2.8f:2.2f);
        label(g,main?name.toUpperCase():name,{b.getX()-3,b.getY()-(main?7.f:0.f),w+6,17},main?13.5f:13.5f,highlight?tint:paper,true);
        label(g,val(id),{b.getX(),y+radius+(main?2.f:0.f),w,19},main?14.5f:13.5f,tint,false,Justification::centred,true);
    }
    void field(Graphics& g,float x,int id,const String& name,Colour colour=paper){
        R b(x,389,81,40);zone(b,id);
        box(g,b,hot(id)?slate:ink,4,hot(id)?colour:edge);
        label(g,name,{x,390,81,15},11.5f,dull,true);
        label(g,val(id),{x,404,81,22},16,colour,true,Justification::centred,true);
    }
    void paintPad(Graphics& g){
        zone(pad,XY);box(g,pad,Colour(0xff0e0608),6,hot(XY)?ice:Colour(0xff5e242b));
        for(int i=1;i<8;++i){g.setColour(Colour(0xff341418));
            g.drawVerticalLine(int(pad.getX()+pad.getWidth()*i/8),95,204);
            if(i%2==0)g.drawHorizontalLine(int(pad.getY()+pad.getHeight()*i/8),775,1025);}
        Path line;
        unsigned count=p.trace.load();
        for(int j=0;j<256;++j){
            float v=p.scope[(count+j)&255].load();
            float x=775+250.f*j/255,y=149-47*v;
            if(j==0)line.startNewSubPath(x,y);else line.lineTo(x,y);
        }
        g.setColour(ice.withAlpha(.12f));g.strokePath(line,PathStrokeType(6.f));
        g.setColour(flame.withAlpha(.85f));g.strokePath(line,PathStrokeType(1.45f));
        bool mapped=p.value(P::Mapped)>.5f;
        bool alt=held==XY?touchAlt:mapped;
        auto col=alt?violet:ice;
        int axisX=held==XY?padX:mapped?p.padTarget(1):P::Cut,axisY=held==XY?padY:mapped?p.padTarget(2):P::Res;
        auto param=[&](int n){return p.params.getParameter(P::ids[n]);};
        float x=782+param(axisX)->convertTo0to1(p.value(axisX))*235,y=197-param(axisY)->convertTo0to1(p.value(axisY))*95;
        if(perform){x=782+padPos*235;y=197-padGain*95;col=flame;}
        g.setColour(col.withAlpha(.34f));g.drawLine(x,95,x,204,1);g.drawLine(775,y,1025,y,1);
        g.setColour(col.withAlpha(.17f));g.fillEllipse(x-12,y-12,24,24);
        g.setColour(col);g.fillEllipse(x-4,y-4,8,8);g.drawEllipse(x-8,y-8,16,16,1);
        label(g,perform?String("PITCH  /  VOLUME"):(param(axisX)->getName(20)+"  /  "+param(axisY)->getName(20)).toUpperCase(),{783,98,238,17},11.5f,col,true,Justification::centredLeft);
        label(g,perform?String(noteText(base)+"  -  "+noteText(base+24)):String("XY"),
                {895,180,121,18},12,dull,true,Justification::centredRight);
        button(g,{773,70,85,21},XYMode,"XY Play",perform,flame,12);
        label(g,perform?"Drag to play":mapped?"Sound map":"Filter pad",{868,70,155,21},12,dull,false,Justification::centredRight);
        int t=p.effectTarget();
        zone({774,207,183,23},t);
        label(g,"Effect   /   "+param(t)->getName(20)+"   "+val(t),{775,207,186,22},12,hot(t)?ice:dull,true,Justification::centredLeft);
        button(g,{962,208,64,20},352,"Map",mapped&&!perform,violet,12);
    }
    void paintKeyboard(Graphics& g){
        button(g,{30,606,38,31},Down,"-");button(g,{73,606,38,31},Up,"+");
        label(g,noteText(base),{30,641,81,23},16,ice,true);
        label(g,"OCTAVE",{30,664,81,17},11,dull,true);
        for(int pass=0;pass<2;++pass){
            int idx=0;
            for(int n=0;n<36;++n){
                bool black=MidiMessage::isMidiNoteBlack(n);
                if(int(black)==pass){
                    float w=42.7f,x=128+idx*w;
                    R rect=black?R(x-13,603,26,45):R(x,603,w-2,78);
                    bool on=p.key.load()==base+n||mouseKey==base+n;
                    if(!on){
                        if(black){g.setColour(Colour(0x75000000));g.fillRoundedRectangle(rect.translated(1,3),3);}
                        g.setGradientFill(ColourGradient(black?Colour(0xff070708):Colour(0xffcdcdce),x,603,
                            black?Colour(0xff252526):paper,x,black?644:631,false));
                        g.fillRoundedRectangle(rect,3);
                        g.setColour(black?Colour(0xff050506):Colour(0xffb2b2b3));
                        g.fillRoundedRectangle(rect.withTop(rect.getBottom()-3),1.5f);
                    }else{bloom(g,rect,ice,1.f);box(g,rect,ice,3,flame);}
                    if(black){g.setColour(Colour(0x33ffffff));g.drawHorizontalLine(643,x-9,x+9);}
                    if(n%12==0)label(g,noteText(base+n),rect.removeFromBottom(22),13,ink,true);
                    if(n<17&&n%12)label(g,String::charToString(keys[n]),rect.removeFromBottom(black?20.f:21.f),11,black&&!on?dull:Colour(0xff535356),true);
                }
                if(!black)++idx;
            }
        }
    }
    int kbd(Point<float> pt){
        for(int pass=1;pass>=0;--pass){
            int idx=0;
            for(int n=0;n<36;++n){
                bool black=MidiMessage::isMidiNoteBlack(n);
                float x=128+idx*42.7f;
                if(int(black)==pass&&(black?R(x-13,603,26,45):R(x,603,42.7f,78)).contains(pt))return base+n;
                if(!black)++idx;
            }
        }
        return -1;
    }
    void press(int n,bool accent){
        if(n==mouseKey)return;
        if(n>=0)p.keyboard.noteOn(1,n,accent?1.f:.55f);
        if(mouseKey>=0)p.keyboard.noteOff(1,mouseKey,0);
        mouseKey=n;
    }
    void performTouch(Point<float> pos){
        padPos=jlimit(0.f,1.f,(pos.x-782)/235);
        padGain=jlimit(0.f,1.f,(197-pos.y)/95);
        p.touchOffset=24.f*padPos-12.f;
        p.touchVolume=padGain;
        p.padActive=true;
    }
    void grid(Graphics& g){
        auto len=int(p.value(P::Length));
        for(int j=0;j<16;++j){
            int ix=j+page*16;auto step=P::unpack(p.cells[ix]);
            float x=101+j*58.1f;
            bool active=p.active==ix,enabled=ix<len;
            auto col=enabled?ice:dull;
            auto fade=enabled?1.f:.37f;
            g.setOpacity(1);
            if(active){bloom(g,{x,437,53,4},ice);box(g,{x,437,53,4},ice,2);}
            label(g,String(ix+1).paddedLeft('0',2),{x,440,53,20},13.5f,(active?ice:j%4?dull:paper).withAlpha(fade),true,Justification::centred,true);
            for(int r=0;r<3;++r){
                int id=200+32*r+ix;
                R b(x,r?474.f+25*r:461.f,53,r?20.f:33.f);
                zone(b,id);
                bool lit=r==0?step.on:r==1?step.accent:step.slide;
                auto c=r==0?col:r==1?paper:flame;
                if(lit&&enabled&&r==0)bloom(g,b,ice,active?1.6f:.6f);
                if(active&&r==0)c=paper;
                auto bg=r==0?(j/4%2?Colour(0xff29292b):Colour(0xff222223)):Colour(0xff1f1f21);
                box(g,b,(lit?c:bg).withAlpha(fade),4,hot(id)||active?paper.withAlpha(.82f):Colours::transparentBlack);
                if(r==0)label(g,noteText(step.note),b,16,(lit?ink:dull).withAlpha(fade),true,Justification::centred,true);
                else if(!lit)box(g,{x+22,b.getY()+9,9,2},edge,1);
                else if(r==1)label(g,">",b,16,ink,true);
                else g.setColour(ink),g.drawLine(x+18,b.getBottom()-6,x+35,b.getY()+6,2);
            }
        }
        label(g,"NOTE",{34,461,60,33},13,paper,true,Justification::centredLeft);
        label(g,"ACCENT",{34,499,60,20},12.5f,paper,true,Justification::centredLeft);
        label(g,"SLIDE",{34,524,60,20},12.5f,violet,true,Justification::centredLeft);
    }
public:
    explicit Panel(Pulse& proc):p(proc),library(proc,[this](String msg){
            library.setVisible(false);
            if(msg.isNotEmpty())toast(msg);
            if(isShowing())grabKeyboardFocus();
        }){
        addChildComponent(library);library.setBounds(0,0,W,H);
        setOpaque(true);setWantsKeyboardFocus(true);setSize(W,H);startTimerHz(25);zones.reserve(128);
    }
    ~Panel()override{stopTimer();releaseKeys();}
    void paint(Graphics& g)override{
        zones.clear();g.fillAll(ink);
        // Stencilled BH_3 wordmark. Render paths at the editor's native scale.
        g.setColour(Colour(0xff252526));g.drawHorizontalLine(0,0,W);
        g.setGradientFill(ColourGradient(Colour(0x3dff0a27),36,15,Colour(0x00ff0a27),235,55,true));
        g.fillRect(0,0,290,65);
        {
            Graphics::ScopedSaveState state(g);
            g.addTransform(AffineTransform::shear(-.13f,0).translated(32.f,15.f));
            Path b;
            b.setUsingNonZeroWinding(false);
            b.addRoundedRectangle(0,0,32,36,4);
            b.addRectangle(9.f,7.f,14.f,7.f);
            b.addRectangle(9.f,21.f,14.f,8.f);
            b.addTriangle(27.f,17.f,33.f,14.f,33.f,20.f);
            g.setColour(paper);g.fillPath(b);
            g.fillRect(37,0,9,36);g.fillRect(60,0,9,36);g.fillRect(46,14,14,8);
            bloom(g,{74,29,26,7},ice,1.5f);
            g.setColour(ice);g.fillRect(74,29,26,7);
            g.fillRect(105,0,31,7);g.fillRect(127,7,9,22);
            g.fillRect(110,14,17,7);g.fillRect(105,29,31,7);
        }
        g.setColour(edge);g.drawVerticalLine(184,15.f,51.f);
        label(g,"B R A I N H E R T Z",{200,14,141,19},13.5f,paper,true,Justification::centredLeft);
        label(g,"TOUCH BASS   /   1.2",{200,33,143,19},12.5f,flame,true,Justification::centredLeft,true);
        button(g,{349,15,38,36},Prev,"<",false,ice,18);
        menu(g,{392,15,218,36},P::Sound,P::patchName(p.getCurrentProgram()),ice);
        button(g,{615,15,38,36},Next,">",false,ice,18);
        auto title=p.presetName();
        if(title.isNotEmpty()){
            g.setColour(paper);g.setFont(type(12.5f,true));
            g.drawText(title,392,51,218,16,Justification::centred,true);
        }
        button(g,{666,15,78,36},Load,"Presets");button(g,{749,15,56,36},Save,"Save");
        button(g,{810,15,65,36},Panic,"Panic",false,flame);
        float level=p.peak.load();
        label(g,"OUT",{903,9,58,14},10.5f,dull,true,Justification::centredLeft);
        label(g,level<.00001f?String("-inf dB"):String(20.f*std::log10(level),1)+" dB",
            {947,9,86,14},11.5f,flame,true,Justification::centredRight,true);
        for(int i=0;i<19;++i){
            float t=(i+1)/19.f;
            const bool lit=std::sqrt(level)>t;
            auto bar=R(903+7.f*i,27,4.5f,17);
            if(lit)bloom(g,bar,ice,.55f);
            box(g,bar,lit?(i>15?paper:ice):Colour(0xff392024),1);
        }
        box(g,{16,67,1028,164},face,9,edge);
        StringArray main{"Cutoff","Resonance","Env Mod","Decay","Accent","Glide","Output"};
        for(int i=0;i<7;++i)dial(g,i+1,main[i],80+i*104,152,33,i==4?flame:i==6?paper:ice,true);
        paintPad(g);
        box(g,{16,241,1028,126},face,9,edge);
        button(g,{29,251,108,31},Tab0,"Voice",tab==0);
        button(g,{29,288,108,31},Tab1,"Motion",tab==1,violet);
        button(g,{29,325,108,31},Tab2,"Effects",tab==2,flame);
        if(tab==0){
            constexpr int ids[]={P::Tune,P::Shape,P::Sub,P::Noise,P::Pink,P::Drive,P::Attack,P::Release};
            StringArray names{"Tune","Blend","Sub","Noise","Colour","Drive","Attack","Release"};
            for(int q=0;q<8;++q)dial(g,ids[q],names[q],204.f+q*110,307,23,q==5?flame:ice);
        }else if(tab==1){
            dial(g,P::LfoHz,"LFO Rate",218,307,23,violet);dial(g,P::LfoCut,"Filter",328,307,23,violet);
            dial(g,P::LfoTune,"Vibrato",438,307,23,violet);
            menu(g,{546,285,206,40},P::ScatterType,Effects::scatterNames[int(p.value(P::ScatterType))],violet);
            dial(g,P::Scatter,"Scatter",823,307,23,violet);
            button(g,{903,284,112,43},350,"Hold FX",held==350,violet);
        }else{
            auto fxName=[this](int id){int n=int(p.value(id));return n==16?String("Auto  /  ")+Effects::names[routes[p.getCurrentProgram()][id==P::Fx?0:1]]:String(Effects::names[n]);};
            menu(g,{170,285,189,40},P::Fx,fxName(P::Fx),flame);
            dial(g,P::Wet,"Mix A",415,307,23,flame);
            menu(g,{488,285,189,40},P::Fx2,fxName(P::Fx2),flame);
            dial(g,P::Wet2,"Mix B",736,307,23,flame);
            dial(g,P::Drive,"Drive",861,307,23,flame);
            button(g,{921,286,101,38},351,"Route",false,flame);
        }
        box(g,{16,377,1028,207},face,9,edge);
        bool play=p.value(P::Run)>.5f;
        button(g,{30,389,80,40},Play,play?"Stop":"Play",play,ice,16);
        button(g,{116,389,70,40},Follow,"Sync",p.value(P::Sync)>.5f);
        const int slot=p.cells.index.load();
        menu(g,{199,389,119,40},Pattern,"PTN  "+String(1+slot/8)+"-"+String(1+slot%8));
        button(g,{324,389,65,40},Randomize,"Mutate");
        button(g,{395,389,61,40},Clear,"Clear");
        field(g,472,P::Tempo,"BPM",ice);field(g,559,P::Length,"STEPS");field(g,646,P::Swing,"SWING");
        field(g,733,P::Gate,"GATE");field(g,820,P::Trans,"SHIFT");
        button(g,{922,389,105,40},Page,page?"17  -  32":"01  -  16",page==1,violet);
        grid(g);
        button(g,{30,551,63,24},ArmRecord,p.recording?"REC ON":"Rec",p.recording.load(),flame,12);
        button(g,{101,551,75,24},Triplet,p.cells.triplets[slot]?"1/8 T":"1/16",p.cells.triplets[slot].load(),violet,12);
        String hint="Drag notes to change pitch. Play keys over the pattern or use XY Play.";
        if(hover==351)hint="Choose the effect types used by the current hardware sound, then raise Mix A or Mix B.";
        if(p.value(P::Mapped)>.5f)hint="The pad follows this sound. Hold Shift to switch back to cutoff and resonance.";
        if(hover==352)hint="Map the XY pad and CC 1, 12 and 13 to the selected sound's controller assignments.";
        if(hover==P::Shape)hint="Blend left for saw or right for pulse. The centre position plays the measured voice.";
        if(hover==Follow)hint="Enable Sync and Play to follow the host transport. Leave Sync off to run freely.";
        if(hover==350)hint="Hold to perform a live beat repeat. Release to return to the previous depth.";
        if(hover==Page)hint="Change page to edit steps 17 to 32. Drag Steps up to extend the loop.";
        if(hover==P::Tempo||hover==P::Trans||hover==P::Length||hover==P::Gate||hover==P::Swing)hint="Drag vertically to adjust. Hold Shift for fine adjustment. Double-click to reset.";
        if(p.value(P::Sync)>.5f&&play&&!p.hostPlaying)hint="Waiting for host playback. Disable Sync to run the pattern here.";
        if(perform)hint="Drag across the pad for pitch and up for volume. Use Octave to change the range.";
        if(hover==Save)hint="Name a sound preset or save a snapshot with all 64 patterns.";
        if(hover==Load)hint="Search the library, choose a folder or open an existing .pulse snapshot.";
        if(hover==Pattern)hint="Choose a pattern in one of eight banks. Edits stay in the current slot.";
        if(hover==XYMode)hint="Play a continuous two-octave pitch sweep with vertical volume control.";
        if(hover==Play)hint="Starts the internal pattern. Held keys and MIDI notes take priority.";
        if(hover==Triplet)hint="Switch this pattern between sixteenths and eighth-note triplets.";
        if(hover==ArmRecord)hint="Overdub notes into the playing pattern. Hold a key across steps to tie it.";
        if(p.recording)hint=play?"Recording into this pattern. Click REC ON to stop recording.":"Record ready. Press Play to start the pattern.";
        if(ticks>0)hint=notice;
        if(p.expressionMuted)hint="MIDI expression is zero. Press Panic to reset CC11.";
        if(p.value(P::Level)==0)hint="Output is at zero. Raise the Output knob to hear notes.";
        label(g,hint,{187,550,750,26},13.5f,p.expressionMuted||p.recording?flame:ticks>0?ice:dull,false,Justification::centredLeft);
        int nn=p.key.load();
        label(g,nn<0?"IDLE":noteText(nn),{945,550,79,26},14,nn<0?dull:ice,true,Justification::centredRight,true);
        paintKeyboard(g);
    }
    void choose(int id){
        PopupMenu m;int index=-1;
        if(id==P::Sound){
            int ix=p.getCurrentProgram();
            int first[]={0,26,77,117,134};
            const char* names[]={"A    Acid","B    Bass","C    Lead","D    FX"};
            for(int j=0;j<4;++j){
                PopupMenu bank;
                for(int k=first[j];k<first[j+1];++k)bank.addItem(k+1,P::patchName(k),true,ix==k);
                m.addSubMenu(names[j],bank,true,nullptr,ix>=first[j]&&ix<first[j+1]);
            }
        }else if(id==Pattern){
            int active=p.cells.index.load();
            for(int b=0;b<8;++b){
                PopupMenu bank;
                for(int j=0;j<8;++j){
                    int slot=b*8+j;
                    bool sounding=false;
                    for(auto& step:p.cells.notes[slot])if(step.load()&128){sounding=true;break;}
                    String title=String(b+1)+"-"+String(j+1)+"     ";
                    title+=!sounding?String("Empty"):b==0?String(Sequencer::names[j]):String("User pattern");
                    bank.addItem(slot+1,title,true,active==slot);
                }
                m.addSubMenu("Bank "+String(b+1),bank,true,nullptr,b==active/8);
            }
            m.addSeparator();
            PopupMenu restore;
            for(int i=0;i<8;++i)restore.addItem(101+i,Sequencer::names[i]);
            m.addSubMenu("Load into this slot",restore);
        }else{
            auto* param=dynamic_cast<AudioParameterChoice*>(p.params.getParameter(P::ids[id]));
            if(!param)return;
            for(auto& s:param->choices){++index;m.addItem(index+1,s,true,index==int(p.value(id)));}
        }
        Component::SafePointer<Panel> safe(this);
        m.showMenuAsync(PopupMenu::Options().withTargetScreenArea({Desktop::getMousePosition().x,Desktop::getMousePosition().y,2,2}).withMinimumWidth(190),
            [safe,id](int result){if(safe==nullptr||result==0)return;
                if(id==Pattern){
                    if(result>=101&&result<=108){
                        safe->p.fill(result-101);safe->toast(Sequencer::names[result-101]);
                    }else if(result<=64){
                        safe->p.selectPattern(result-1);safe->page=0;
                        safe->toast("Pattern  "+String((result-1)/8+1)+"-"+String((result-1)%8+1));
                    }
                }
                else safe->p.put(id,float(result-1));
            });
    }
    void files(bool save){
        releaseKeys();
        library.show(save);
    }
    void changePad(Point<float> q){
        p.put(padX,p.params.getParameter(P::ids[padX])->convertFrom0to1(jlimit(0.f,1.f,(q.x-782)/235)),false);
        p.put(padY,p.params.getParameter(P::ids[padY])->convertFrom0to1(jlimit(0.f,1.f,(197-q.y)/95)),false);
    }
    bool knob(int id)const{return id>0&&id<P::Num&&id!=P::Fx&&id!=P::Fx2&&id!=P::ScatterType;}
    void mouseDown(const MouseEvent& e)override{
        grabKeyboardFocus();
        int note=kbd(e.position);
        if(note>=0){held=360;press(note,e.mods.isShiftDown());return;}
        int id=held=hit(e.position);moved=false;
        if(knob(id)){
            auto* param=p.params.getParameter(P::ids[id]);
            start=param->convertTo0to1(p.value(id));param->beginChangeGesture();return;
        }
        if(id>=200&&id<296){
            int i=(id-200)%32;
            dragInitial=p.cells[i];
            if(id>=232){p.cells[i].fetch_xor(id>=264?512:256);}
            return;
        }
        switch(id){
          case XYMode:perform=!perform;break;
          case ArmRecord:p.recording=!p.recording.load();break;
          case Triplet:{
            auto& gridMode=p.cells.triplets[p.cells.index.load()];
            gridMode=!gridMode.load();
            p.updateHostDisplay(AudioProcessor::ChangeDetails().withNonParameterStateChanged(true));
            break;}
          case XY:
            if(perform){held=XYPerform;performTouch(e.position);press(base+12,e.mods.isShiftDown());break;}
            touchAlt=(e.mods.isShiftDown()||e.mods.isRightButtonDown())!=(p.value(P::Mapped)>.5f);
            padX=touchAlt?(p.value(P::Mapped)>.5f?p.padTarget(1):P::Env):P::Cut;
            padY=touchAlt?(p.value(P::Mapped)>.5f?p.padTarget(2):P::Decay):P::Res;
            p.params.getParameter(P::ids[padX])->beginChangeGesture();
            p.params.getParameter(P::ids[padY])->beginChangeGesture();
            changePad(e.position);break;
          case 352:perform=false;p.put(P::Mapped,1-p.value(P::Mapped));break;
          case Tab0:case Tab1:case Tab2:tab=id-Tab0;break;
          case Prev:case Next:p.put(P::Sound,float((p.getCurrentProgram()+(id==Next?1:133))%134));break;
          case Save:case Load:files(id==Save);break;
          case Page:page=1-page;break;
          case Up:case Down:releaseKeys();base=jlimit(12,84,base+(id==Up?12:-12));break;
          case Play:togglePlay();break;
          case Follow:p.put(P::Sync,1-p.value(P::Sync));break;
          case P::Sound:case Pattern:case P::Fx:case P::Fx2:case P::ScatterType:choose(id);break;
          case Clear:
            for(int i=page*16;i<page*16+16;++i)p.cells[i]=36;
            toast("Cleared the visible 16 steps.");break;
          case Panic:p.recording=false;p.put(P::Run,0);p.put(P::Scatter,0);releaseKeys();p.panic=true;break;
          case Randomize:{
            auto& rng=Random::getSystemRandom();
            constexpr int offsets[]={0,0,0,3,5,7,10,12,15,17};
            for(int i=page*16;i<page*16+16;++i)if(rng.nextFloat()<.45f){
                auto s=P::unpack(p.cells[i]);s.note=36+offsets[rng.nextInt(10)];s.on=rng.nextFloat()<.72f;s.accent=rng.nextFloat()<.32f;s.slide=rng.nextFloat()<.22f;p.cells[i]=P::pack(s);}
            toast("Mutated the visible steps in C minor.");break;}
          case 350:start=p.value(P::Scatter);p.put(P::Scatter,.95f);break;
          case 351:
            p.put(P::Fx,16);p.put(P::Fx2,16);toast("Restored automatic effects routing for this sound.");break;
        }
        repaint();
    }
    void mouseDrag(const MouseEvent& e)override{
        if(held==360)press(kbd(e.position),e.mods.isShiftDown());
        else if(held==XYPerform)performTouch(e.position);
        else if(held==XY)changePad(e.position);
        else if(knob(held)){
            auto* par=p.params.getParameter(P::ids[held]);
            float delta=(e.getDistanceFromDragStartX()-e.getDistanceFromDragStartY())/(e.mods.isShiftDown()?1050.f:165.f);
            p.put(held,par->convertFrom0to1(jlimit(0.f,1.f,start+delta)),false);
        }else if(held>=200&&held<232){
            int k=held-200,d=roundToInt(-e.getDistanceFromDragStartY()/6.f);
            if(d!=0||moved){moved=true;p.cells[k]=(dragInitial&~127)|128|jlimit(12,108,(dragInitial&127)+d);}
        }
    }
    void mouseUp(const MouseEvent&)override{
        if(held==XYPerform){press(-1,false);p.padActive=false;}
        if(held==360)press(-1,false);
        if(held==350)p.put(P::Scatter,start);
        if(held>=200&&held<232&&!moved)p.cells[held-200].fetch_xor(128);
        if(knob(held))p.params.getParameter(P::ids[held])->endChangeGesture();
        if(held==XY){
            p.params.getParameter(P::ids[padX])->endChangeGesture();
            p.params.getParameter(P::ids[padY])->endChangeGesture();}
        held=-1;repaint();
    }
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w)override{
        int id=hit(e.position);
        float step=w.deltaY>0?1.f:-1.f;
        if(knob(id)){
            auto* param=p.params.getParameter(P::ids[id]);
            float v=p.value(id)+step*(id==P::Length||id==P::Trans||id==P::Tempo?1.f:id==P::Tune?.1f:.01f);
            p.put(id,param->convertFrom0to1(jlimit(0.f,1.f,param->convertTo0to1(v))));
        }else if(id>=200&&id<232){
            auto s=P::unpack(p.cells[id-200]);s.note=jlimit(12,108,s.note+int(step));s.on=true;p.cells[id-200]=P::pack(s);}
    }
    void mouseDoubleClick(const MouseEvent& e)override{
        int id=hit(e.position);
        if(knob(id)){auto* param=p.params.getParameter(P::ids[id]);p.put(id,param->convertFrom0to1(param->getDefaultValue()),false);}
    }
    void mouseMove(const MouseEvent& e)override{hover=hit(e.position);}
    void mouseExit(const MouseEvent&)override{hover=-1;}
    void togglePlay(){
        if(p.value(P::Run)>.5f)p.recording=false;
        p.put(P::Run,1-p.value(P::Run));
    }
    bool keyPressed(const KeyPress& k)override{
        if(library.isVisible())return false;
        int c=k.getKeyCode();
        if(k.getModifiers().isCommandDown()||k.getModifiers().isAltDown())return false;
        if(c==KeyPress::spaceKey){
            if(p.wrapperType!=AudioProcessor::wrapperType_Standalone)return false;
            togglePlay();return true;
        }
        for(int i=0;i<17;++i)if(keys[i]==c){
            if(!typing[i]){typing[i]=base+i;p.keyboard.noteOn(1,base+i,k.getModifiers().isShiftDown()?1.f:.52f);}
            return true;
        }
        return false;
    }
    bool keyStateChanged(bool downNow)override{
        if(!downNow)for(int i=0;i<17;++i)if(typing[i]&&!KeyPress::isKeyCurrentlyDown(keys[i])){
            p.keyboard.noteOff(1,typing[i],0);typing[i]=0;}
        return false;
    }
    void focusLost(FocusChangeType)override{releaseKeys();}
    void releaseKeys(){p.padActive=false;press(-1,false);for(int& n:typing)if(n){p.keyboard.noteOff(1,n,0);n=0;}}
};
class View final:public AudioProcessorEditor {
    Panel panel;
public:
    explicit View(Pulse& p):AudioProcessorEditor(p),panel(p){
        addAndMakeVisible(panel);setResizable(true,true);setResizeLimits(742,491,1590,1053);
        if(auto* c=getConstrainer())c->setFixedAspectRatio(double(W)/H);
        setSize(W,H);
    }
    void resized()override{panel.setTransform(AffineTransform::scale(float(getWidth())/W,float(getHeight())/H));}
    void paint(Graphics& g)override{g.fillAll(ink);}
};
}
juce::AudioProcessorEditor* Pulse::createEditor(){return new View(*this);}

