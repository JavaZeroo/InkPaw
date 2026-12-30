#pragma once
#include "platform.hpp"

namespace ink {
// Try a second Windows ID before releasing a working shortcut. A failed
// change must leave both the active binding and the user's choice intact.
struct PauseKey {
    int key=0;
    int id=1;
    template<class Acquire,class Release>
    bool set(int requested,Acquire acquire,Release release){
        if(requested<0||requested>=keyCount)return false;
        if(requested==key)return true;
        int next=key?3-id:id;
        if(requested&&!acquire(next,requested))return false;
        if(key&&!release(id)){
            if(requested)release(next);
            return false;
        }
        id=next;key=requested;
        return true;
    }
    bool bind(HWND window,int requested){
        return set(requested,[&](int slot,int option){return RegisterHotKey(window,slot,keyMods(option),'P');},
                             [&](int slot){return UnregisterHotKey(window,slot);});
    }
};
} // namespace ink
