#pragma once
#include <thread>

// In-memory substitute only. A successful noop is different from an API call
// that actually restores the cursor. No global cursor state is accessed.
struct SimulatedPointer {
    bool ready=true,allowHide=true,hidden=false,systemHidden=false;
    int failures=0,shows=0,prepares=0;
    CursorState* shared=nullptr;
    bool markedBeforeHide=false;
    bool prepare(){++prepares;return ready;}
    bool conceal(bool hide){
        if(hidden==hide)return true;
        if(hide){
            markedBeforeHide=shared&&shared->actual==CursorState::Hiding;
            if(!allowHide)return false;
        }else if(++shows<=failures)return false;
        systemHidden=hidden=hide;
        return true;
    }
};

static int testPointerRecovery(){
    auto wait=[](CursorState& state,LONG expected){
        auto start=GetTickCount64();
        while(InterlockedCompareExchange(&state.actual,0,0)!=expected){
            if(GetTickCount64()-start>1500)return false;
            ::Sleep(1);
        }
        return true;
    };
    enum Path { ShowRequest, StaleHeartbeat, ParentExit, Stop };
    for(auto path:{ShowRequest,StaleHeartbeat,ParentExit,Stop})for(int failures:{0,1,2,100}){
        HANDLE parent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        HANDLE change=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        CHECK(parent&&change);
        CursorState state{};
        SimulatedPointer cursor;cursor.failures=failures;cursor.shared=&state;
        state.wantHidden=1;state.beat=LONG64(GetTickCount64());
        std::thread worker([&]{cursorLoop(cursor,parent,change,&state);});
        SetEvent(change);
        bool hid=wait(state,CursorState::Hidden);
        if(path==ParentExit)SetEvent(parent);
        else{
            if(path==ShowRequest)InterlockedExchange(&state.wantHidden,0);
            if(path==StaleHeartbeat)InterlockedExchange64(&state.beat,LONG64(GetTickCount64())-5000);
            if(path==Stop)InterlockedExchange(&state.stop,1);
            SetEvent(change);
        }
        bool success=failures<3;
        LONG expected=success?CursorState::Visible:CursorState::RestoreFailed;
        bool reported=wait(state,expected);
        SetEvent(parent);worker.join();
        CloseHandle(parent);CloseHandle(change);
        CHECK(hid&&cursor.markedBeforeHide&&reported&&state.actual==expected);
        CHECK(cursor.shows==std::min(failures+1,3));
        CHECK(cursor.hidden==!success&&cursor.systemHidden==!success);
    }
    // Failed initialization and failed hiding must never fall through to
    // "visible" cleanup or trigger an unsolicited show.
    for(bool ready:{false,true}){
        HANDLE parent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
        HANDLE change=CreateEventW(nullptr,FALSE,TRUE,nullptr);
        CHECK(parent&&change);
        CursorState state{};state.wantHidden=1;state.beat=LONG64(GetTickCount64());
        SimulatedPointer cursor;cursor.ready=ready;cursor.allowHide=false;cursor.shared=&state;
        std::thread worker([&]{cursorLoop(cursor,parent,change,&state);});
        bool failed=wait(state,CursorState::Failed);
        SetEvent(parent);worker.join();
        CloseHandle(parent);CloseHandle(change);
        CHECK(failed&&state.actual==CursorState::Failed&&!cursor.shows&&!cursor.systemHidden);
    }
    // Simulate a helper that already exited. Clear the request as happens
    // on pause/quit. Its final acknowledgement must still drive recovery.
    for(LONG state:{CursorState::Starting,CursorState::Visible,CursorState::Failed,
                    CursorState::Hiding,CursorState::Hidden,CursorState::RestoreFailed})
    for(int failures:{0,2,100}){
        PointerGuard g;
        g.memory=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(CursorState),nullptr);
        CHECK(g.memory);
        g.data=static_cast<CursorState*>(MapViewOfFile(g.memory,FILE_MAP_WRITE,0,0,sizeof(CursorState)));
        CHECK(g.data);
        g.child=CreateEventW(nullptr,TRUE,TRUE,nullptr);
        CHECK(g.child);
        g.data->actual=state;g.data->wantHidden=0;
        SimulatedPointer first;
        bool owed=state==CursorState::Hiding||state==CursorState::Hidden||state==CursorState::RestoreFailed;
        first.systemHidden=owed;first.failures=failures;
        bool pending=owed&&failures>=3;
        g.closeWith(first);
        CHECK(!g.data&&!g.child&&!g.memory&&first.prepares==int(owed));
        CHECK(first.shows==(owed?std::min(failures+1,3):0)&&first.systemHidden==pending);
        CHECK(g.failed==pending&&g.restorePending==pending);
        CHECK(g.request(false)==!pending);
        if(pending){
            SimulatedPointer unavailable;unavailable.ready=false;
            CHECK(!g.recover(unavailable)&&g.restorePending&&!unavailable.shows);
            SimulatedPointer retry;retry.systemHidden=true;retry.failures=2;
            CHECK(g.recover(retry)&&!g.restorePending&&!retry.systemHidden&&retry.shows==3);
            CHECK(g.recover(retry)&&retry.shows==3);
        }
    }
    std::puts("PASS: 16 simulated pointer restores, initialization/hide failure, 6 helper exit states and emergency retry.");
    return 0;
}
