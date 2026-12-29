#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

namespace ink {
// Only these Ctrl chords are of interest. Nothing here needs characters,
// keyboard layouts, a keyboard hook, the clipboard or the foreground app.
enum class Shortcut : std::uint8_t { None,Copy,Paste,Cut,Save,Undo,Redo,SelectAll,Find };
struct Binding {
    Shortcut action;
    int key;
    const wchar_t* name;
    const wchar_t* label;
};
inline constexpr std::array<Binding,8> shortcuts{{
    {Shortcut::Copy,'C',L"复制",L"Ctrl + C"},
    {Shortcut::Paste,'V',L"粘贴",L"Ctrl + V"},
    {Shortcut::Cut,'X',L"剪切",L"Ctrl + X"},
    {Shortcut::Save,'S',L"保存",L"Ctrl + S"},
    {Shortcut::Undo,'Z',L"撤销",L"Ctrl + Z"},
    {Shortcut::Redo,'Y',L"重做",L"Ctrl + Y"},
    {Shortcut::SelectAll,'A',L"全选",L"Ctrl + A"},
    {Shortcut::Find,'F',L"查找",L"Ctrl + F"}
}};

struct ShortcutKeys {
    unsigned held=0;
    template<class Down>
    Shortcut update(bool ctrl,bool shift,bool excluded,Down down,unsigned disabled=0){
        if(!ctrl){held=0;return Shortcut::None;}
        unsigned mask=0;
        constexpr unsigned redo=1u<<5;
        static_assert(shortcuts[5].action==Shortcut::Redo);
        for(unsigned i=0;i<shortcuts.size();++i){
            // Redo also uses Shift+Z. Latch Z even when only Redo is enabled.
            bool shared=shortcuts[i].action==Shortcut::Undo&&!(disabled&redo);
            if((shared||!(disabled&(1u<<i)))&&down(shortcuts[i].key))mask|=1u<<i;
        }
        unsigned pressed=mask&~held;
        held=mask;
        // Latch ignored chords too, so releasing Alt or Shift cannot
        // turn them into a fresh shortcut. Ignore ambiguous simultaneous keys.
        if(!pressed||excluded||(pressed&(pressed-1)))return Shortcut::None;
        for(unsigned i=0;i<shortcuts.size();++i)if(pressed&(1u<<i)){
            auto key=shortcuts[i].action;
            if(shift)return key==Shortcut::Undo&&!(disabled&redo)?Shortcut::Redo:Shortcut::None;
            return disabled&(1u<<i)?Shortcut::None:key;
        }
        return Shortcut::None;
    }
};

// Only the phase and visibility of a drawn sheet survive a copy. No
// application identity, text, or clipboard data is needed for a handoff.
struct PaperCue {
    float origin=-1,opacity=0;
};
struct KeyCue {
    Shortcut action=Shortcut::None;
    float u=0,side=1,weight=0;
    PaperCue paper{};
    bool quick=false;
    bool visible()const{return weight>0||paper.opacity>0;}
};
struct KeyFrame {
    KeyCue current{},previous{};
    bool visible()const{return current.visible()||previous.visible();}
};
struct ShortcutPlayer {
    static constexpr float duration=.72f;
    static constexpr float carry=2.8f,repeat=.45f;
    static constexpr float loop=1.22f;
    static constexpr int frames=60;
    double begin=-100,holdUntil=-100,holdAge=0;
    double age(double t)const{
        if(t<begin)return t-begin;
        return std::min(t-begin,holdAge+std::max(0.,t-holdUntil));
    }
    Shortcut action=Shortcut::None;
    KeyCue outgoing{};
    PaperCue handoff{};
    float side=1;
    bool quick=false;
    static float smooth(float v){
        float f=std::clamp(v,0.f,1.f);
        return f*f*(3.f-2.f*f);
    }
    static KeyCue sample(Shortcut cmd,float elapsed,float direction){
        if(cmd==Shortcut::None||elapsed<0||elapsed>=duration)return {};
        float u=elapsed/duration;
        return {cmd,u,direction,smooth(u/.13f)*smooth((1-u)/.26f)};
    }
    bool active(double t)const{
        return action!=Shortcut::None&&t>=begin&&age(t)<(action==Shortcut::Copy?carry:quick?repeat:duration);
    }
    bool animating(double t)const{
        return active(t)&&(action!=Shortcut::Copy||t-begin<duration||t-begin>carry-.24f);
    }
    KeyFrame frame(double t)const{
        if(!active(t))return {};
        float age=float(this->age(t));
        float elapsed=quick?age*(duration/repeat):age;
        KeyFrame result{sample(action,elapsed,side),outgoing};
        float fade=1-smooth(elapsed/(duration*.13f));
        result.previous.weight*=fade;
        result.previous.paper.opacity*=fade;
        auto& c=result.current;
        c.quick=quick;
        if(action==Shortcut::Copy){
            c.action=action;c.side=side;c.u=std::min(1.f,elapsed/duration);
            float keep=(1-fade)*(1-smooth((age-carry+.24f)/.24f));
            c.paper={c.u,keep*(1-.22f*smooth((c.u-.64f)/.36f))};
        }else if(handoff.origin>=0){
            c.paper={handoff.origin,fade*handoff.opacity+c.weight};
        }
        return result;
    }
    void play(Shortcut cmd,double t,float direction,bool asleep=false){
        if(cmd==Shortcut::None)return;
        // Repeated Find during a sleeping glance holds the magnifier at
        // its current phase rather than reopening the eyes on every press.
        if(asleep&&cmd==Shortcut::Find&&cmd==action&&active(t)&&age(t)<.47){
            holdAge=std::max(.26,age(t));
            holdUntil=t+.26;
            return;
        }
        // Fade out the visible gesture rather than queueing a long series
        // of animations when the user copies and pastes in quick succession.
        KeyFrame prior=frame(t);
        auto visible=[](const KeyCue& q){return std::max(q.weight,q.paper.opacity);};
        outgoing=visible(prior.current)>=visible(prior.previous)?prior.current:prior.previous;
        bool link=cmd==Shortcut::Paste&&prior.current.action==Shortcut::Copy&&
                  prior.current.paper.opacity>.002f;
        quick=cmd==Shortcut::Paste&&action==Shortcut::Paste&&t>=begin&&t-begin<.58;
        handoff=link?prior.current.paper:PaperCue{};
        if(link&&outgoing.action==Shortcut::Copy)outgoing.paper.opacity=0;
        if(!link&&!quick)side=direction<-.16f?-1.f:1.f;
        begin=holdUntil=t;holdAge=0;action=cmd;
    }
};
} // namespace ink
