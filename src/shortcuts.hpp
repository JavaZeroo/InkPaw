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
    Shortcut update(bool ctrl,bool shift,bool excluded,Down down){
        if(!ctrl){held=0;return Shortcut::None;}
        unsigned mask=0;
        for(unsigned i=0;i<shortcuts.size();++i)
            if(down(shortcuts[i].key))mask|=1u<<i;
        unsigned pressed=mask&~held;
        held=mask;
        // Latch ignored chords too, so releasing Alt or Shift cannot
        // turn them into a fresh shortcut. Ignore ambiguous simultaneous keys.
        if(!pressed||excluded||(pressed&(pressed-1)))return Shortcut::None;
        for(unsigned i=0;i<shortcuts.size();++i)if(pressed&(1u<<i)){
            auto key=shortcuts[i].action;
            if(shift)return key==Shortcut::Undo?Shortcut::Redo:Shortcut::None;
            return key;
        }
        return Shortcut::None;
    }
};

struct KeyCue {
    Shortcut action=Shortcut::None;
    float u=0,side=1,weight=0;
};
struct KeyFrame {KeyCue current{},previous{};};
struct ShortcutPlayer {
    static constexpr float duration=.72f;
    static constexpr float loop=1.22f;
    static constexpr int frames=60;
    double begin=-100;
    Shortcut action=Shortcut::None;
    KeyCue outgoing{};
    float side=1;
    static float smooth(float v){
        float f=std::clamp(v,0.f,1.f);
        return f*f*(3.f-2.f*f);
    }
    static KeyCue sample(Shortcut cmd,float elapsed,float direction){
        if(cmd==Shortcut::None||elapsed<0||elapsed>=duration)return {};
        float u=elapsed/duration;
        return {cmd,u,direction,smooth(u/.13f)*smooth((1-u)/.26f)};
    }
    bool active(double t)const{return action!=Shortcut::None&&t-begin<duration;}
    KeyFrame frame(double t)const{
        if(!active(t))return {};
        float elapsed=float(t-begin);
        KeyFrame result{sample(action,elapsed,side),outgoing};
        result.previous.weight*=1-smooth(elapsed/(duration*.13f));
        return result;
    }
    void play(Shortcut cmd,double t,float direction){
        if(cmd==Shortcut::None)return;
        // Fade out the visible gesture rather than queueing a long series
        // of animations when the user copies and pastes in quick succession.
        KeyFrame prior=frame(t);
        outgoing=prior.current.weight>=prior.previous.weight?prior.current:prior.previous;
        begin=t;action=cmd;side=direction<-.16f?-1.f:1.f;
    }
};
} // namespace ink
