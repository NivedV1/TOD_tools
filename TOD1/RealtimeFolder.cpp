#include "RealtimeFolder.h"
#include "LogDump.h"
#include "ScriptThread.h"

RealtimeFolder* RealtimeFolder::Instance;
EntityType* tRealtimeFolder;

RealtimeFolder* RealtimeFolder::Create(AllocatorIndex)
{
    return new RealtimeFolder;
}

void RealtimeFolder::Register()
{
    tRealtimeFolder = new EntityType("RealtimeFolder");
    tRealtimeFolder->InheritFrom(tFolder);
    tRealtimeFolder->SetCreator((CREATOR)Create);

    tRealtimeFolder->PropagateProperties();
}

//  Purpose: realtime folder walk (@0x892B10, __thiscall, no
//  args; called from Scene::Update on RealtimeFolder::Instance).
//  Walks the folder's children (m_FirstChild/m_NextSibling):
//  children with Disable (bit 0) or bit 16 set in their flags
//  word (tested as flags | flags>>16) are skipped, as are
//  DisabledOnCutscene children while Script::
//  CutsceneDisableAware is set (the @A3D891 cutscene-active
//  byte is not declared in this port, Navigator precedent, so
//  only the second half of the native condition is
//  reproduced). Remaining children get the recursive realtime
//  update Node::_88E1E0 (@0x88E1E0).
void RealtimeFolder::_892B10()
{
    //  Port-only diagnostic (TOD_REALTIME_TRACE): this walk is the one script
    //  service that still runs while the scene is MODE_PAUSED, so it decides
    //  whether a master-control script (LoadCtrl, RealTimeInputCtrl) can ever
    //  deliver the setpausemode(0) that would unfreeze the pump. Print each
    //  serviced child with its thread state, once per N calls, to see who is
    //  being ticked and in which state they sit.
    static const char* const realtimeTrace = std::getenv("TOD_REALTIME_TRACE");
    static const int traceEvery = [] {
        const char* env = std::getenv("TOD_REALTIME_TRACE");
        const int value = env ? atoi(env) : 0;
        return value > 0 ? value : 300;
    }();
    static int traceCalls = 0;
    const bool traceDue = realtimeTrace && (++traceCalls % traceEvery) == 0;

    for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
    {
        const uint32_t flags = child->m_Flags.m_Flags;
        if ((flags | (flags >> 16)) & 1)
        {
            if (traceDue)
                LogDump::LogA((char*)"REALTIME skip=flags name=%s flags=0x%08X\n",
                              child->GetName() ? child->GetName() : "?", flags);
            continue;
        }
        if ((flags & 0x10000000) && Script::CutsceneDisableAware)
        {
            if (traceDue)
                LogDump::LogA((char*)"REALTIME skip=cutscene name=%s\n",
                              child->GetName() ? child->GetName() : "?");
            continue;
        }
        if (traceDue)
        {
            ScriptThread* const thread = child->m_ScriptData ? child->m_ScriptData->m_ScriptThread : nullptr;
            LogDump::LogA((char*)"REALTIME tick name=%s flags=0x%08X thread=%p depth=%d "
                          "state=%d sleeping=%d realSleep=%d until=%d\n",
                          child->GetName() ? child->GetName() : "?", flags, (void*)thread,
                          thread ? thread->CallStackDepth() : -1,
                          thread ? thread->CurrentStackState() : -1,
                          thread ? (int)thread->IsSleeping() : -1,
                          thread ? (int)thread->IsSleepRealTime() : -1,
                          thread ? thread->SleepUntil() : -1);
        }
        child->_88E1E0();
    }
}
