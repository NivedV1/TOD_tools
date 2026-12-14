#include "RealtimeFolder.h"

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
    for (Node* child = m_FirstChild; child; child = child->m_NextSibling)
    {
        const uint32_t flags = child->m_Flags.m_Flags;
        if ((flags | (flags >> 16)) & 1)
            continue;
        if ((flags & 0x10000000) && Script::CutsceneDisableAware)
            continue;
        child->_88E1E0();
    }
}
