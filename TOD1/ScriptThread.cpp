#include "ScriptThread.h"
#include "ScriptExecutionContext.h"
#include "Node.h"
#include "Scene.h"

int ScriptThread::CurrentThread;
ScriptThread* ScriptThread::Threads[100];
bool ScriptThread::WarnDelayedException;
int ScriptThread::CallStackIndex;
ScriptThread::MethodStruct *ScriptThread::CallStack[5];
ScriptThread::NodeScriptDataInfo ScriptThread::ScriptDataCache[6];
int ScriptThread::LatestScriptDataCacheIndex;
int ScriptThread::CurrentLocalOffset;
int ScriptThread::CurrentParameterOffset;
Node* ScriptThread::CurrentScriptNode;

ScriptThread::~ScriptThread()
{
    MESSAGE_CLASS_DESTROYED(ScriptThread);
}

int ScriptThread::CopyTo(void* thread)
{
    memcpy(thread, this, sizeof(ScriptThread));

    m_Stack.clear();
    m_StackFlat.clear();
    m_CallStack.clear();
    m_CallStackRef = nullptr;

    return 0;
}

ScriptThread::ScriptThread(Node* node)
{
    MESSAGE_CLASS_CREATED(ScriptThread);

    m_Stack.reserve(9);
    m_CallStack.reserve(9);
    m_ScriptNode = node;
    m_ThreadFlags.SceneTimeSynced = node->m_Flags._29;
    m_CallStackRef = nullptr;

    Reset();
}

void ScriptThread::PopFromCallstack()
{
    m_CallStack.pop_back();
    const size_t callstackSize = m_CallStack.size();
    m_ThreadFlags.HasScriptNode = true;

    if (callstackSize)
    {
        //  Was m_CallStack[m_CallStack.size()] (one past the end - STL
        //  bounds assertion / UB); the new top is size()-1.
        m_CurrentStackElement = &m_CallStack[m_CallStack.size() - 1];
    }
    else
    {
        m_CurrentStackElement = nullptr;
        if (m_CallStackRef)
        {
            if ((unsigned)CallStackIndex >= 5u)
            {
                delete m_CallStackRef;
                m_CallStackRef = nullptr;
                return;
            }

            CallStack[CallStackIndex++] = m_CallStackRef;
        }
        m_CallStackRef = nullptr;
    }
}

const int ScriptThread::RestoreFromBuffer(int* buffer)
{
    Reset();

    m_CallStack.resize(buffer[1]);

    auto entityScript = m_ScriptNode->m_ScriptEntity->Script;
    uint32_t* buffDup = (uint32_t*)buffer + 2;

    if (m_CallStack.size() > 0)
    {
        for (uint32_t i = 0; i < m_CallStack.size(); i++)
        {
            auto& callStackElementRef = m_CallStack[i];

            callStackElementRef.m_NodePtr = m_ScriptNode;
            callStackElementRef.m_FuncPtr = entityScript->GetParameterProcedure(buffDup[0]);
            callStackElementRef.m_Current = buffDup[1];
            callStackElementRef.m_ParameterOffset = (uint16_t)(buffDup[2] & 0x00FF);
            callStackElementRef.m_LocalOffset = (uint16_t)( (buffDup[2] & 0xFF00) >> 2 );
            callStackElementRef.m_OnParameterOffset = -2;

            buffDup = buffDup + 3;
        }
    }

    const auto stackSize = buffDup[0];
    EnsureStackCapacity(stackSize);

    std::vector<DataType*> tempMethodParamsList{};
    buffDup += 1;
    const auto maxCallStackSize = 4 * m_CallStack.size() + 2;
    auto newCallStackSize = maxCallStackSize;

    if (m_CallStack.size() > 0)
    {

        for (uint32_t i = 0; i < m_CallStack.size(); i++)
        {
            tempMethodParamsList.clear();

            entityScript->GetMethodParams(m_CallStack[i].m_FuncPtr, tempMethodParamsList);

            for (uint32_t j = 0; j < tempMethodParamsList.size(); j++)
            {
                const auto allocatedSize = tempMethodParamsList[j]->CopyAndAllocate((const char*)buffDup, (char*)m_Stack[m_StackSize].m_Contents);
                newCallStackSize += allocatedSize;
                buffDup += allocatedSize;
                m_StackSize += tempMethodParamsList[j]->GetSize(nullptr, nullptr);
            }
        }
    }

    m_SleepUntil = buffDup[0];
    m_WaitForFrame = buffDup[1];

    m_ThreadFlags.Sleeping = buffDup[2];
    m_ThreadFlags.SleepRealTime = buffDup[3];
    m_ThreadFlags.Priority = buffDup[4];
    m_ThreadFlags.Suspended = buffDup[5];
    m_ThreadFlags.MarkedForSuspend = false;
    m_StateMessageCount = 0;

    m_CurrentStackElement = m_CallStack.size() ? &m_CallStack[m_CallStack.size() - 1] : nullptr;

    return *(buffDup + 6);
}

void ScriptThread::StoreMethodInformation(void(*a1)(ScriptThread*), int a2, void(*a3)(ScriptThread*), Node* a4, Scriptbaked* a5)
{
    if (!m_CallStackRef)
    {
        //  Native 0x48CD70 pops from the 5-entry pool only while
        //  CallStackIndex is nonzero; the port additionally clamps a
        //  drifted index so the pop can never read outside CallStack[5]
        //  and make the index negative.
        if (CallStackIndex < 0 || CallStackIndex > 5)
            CallStackIndex = 0;
        if (CallStackIndex)
            m_CallStackRef = CallStack[--CallStackIndex];
        else
            m_CallStackRef = new MethodStruct;
    }

    m_CallStackRef->field_0 = a1;
    m_CallStackRef->field_8 = a3;
    m_CallStackRef->field_C = a4;
    m_CallStackRef->field_10 = a5;
    m_CallStackRef->field_4 = a2;
    m_CallStackRef->m_Synthetic = false;
}

void ScriptThread::Reset()
{
    if (m_CallStack.size())
    {
        m_ThreadFlags.Suspended = false;
        m_ThreadFlags.MarkedForSuspend = false;
        _48E8A0();
    }

    if (m_CallStackRef)
    {
        if ((unsigned)CallStackIndex >= 5u)
            delete m_CallStackRef;
        else
            CallStack[CallStackIndex++] = m_CallStackRef;
    }

    m_CallStackRef = nullptr;
    m_Stack.clear();
    m_StackFlat.clear();
    m_CallStack.clear();

    m_StackSize = 0;
    m_ThreadFlags.Sleeping = false;
    m_ThreadFlags.SleepRealTime = false;
    m_StateMessageCount = 0;
    m_ThreadFlags.Suspended = false;
    m_ThreadFlags.MarkedForSuspend = false;
    m_ThreadFlags.Priority = true;

    m_CurrentStackElement = nullptr;
    m_WaitForFrame = -1;
    m_SleepUntil = 0;

    if (m_ScriptNode)
        m_ThreadFlags.HasScriptNode = true;
}

//  Port-only diagnostic: number of handler bodies this thread has invoked,
//  read by the Scene script census (TOD_SCRIPT_CENSUS) to tell "never ran"
//  apart from "ran and parked". Native has no equivalent field.
unsigned int g_ScriptHandlerInvocations = 0;

void ScriptThread::RunActiveThreadFunction()
{
    const ScriptExecutionContext callerContext;
    if (m_ThreadFlags.Suspended)
        return;

    //  Purpose: run the top callstack handler with this frame's local and
    //  parameter offsets published in the thread globals, as the native
    //  dispatcher (@48E390) does on entry. The _48A7E0/_48A1B0 dispatch
    //  paths set the globals before calling a paired state directly, but
    //  handlers pumped from here (NodeTick wakeups, RunRestAndReset after
    //  EnqueueScriptMethod pushes a frame) previously inherited whatever
    //  offset the last dispatch left behind -- e.g. Proc_74BE10 state 0
    //  initialized its s_blockload locals at offset 0 (the field_60
    //  frame's words) instead of its own frame offset, so later paired
    //  states read garbage heap pointers out of the flat stack.
    const auto invokeCurrent = [this]() {
        if (m_CurrentStackElement)
        {
            CurrentLocalOffset = m_CurrentStackElement->m_LocalOffset;
            CurrentParameterOffset = m_CurrentStackElement->m_ParameterOffset;
            CurrentScriptNode = m_CurrentStackElement->m_NodePtr;
        }
        ++m_HandlerRunCount;
        ++g_ScriptHandlerInvocations;

        //  Port-only diagnostic (TOD_THREAD_RUN): while the scene sits in
        //  MODE_PAUSED Scene::Update zeroes TimePassed, which skips the whole
        //  script pump (@896180) -- so the only handlers that can still run
        //  are the ones reached through the realtime folder walk (@892B10 ->
        //  @88E1E0). Listing every invocation made during a pause shows which
        //  scripts stay live and whether the setpausemode(0) senders
        //  (LoadCtrl, RealTimeInputCtrl, cutscene_ctrl) are among them, which
        //  is what decides if the pause can ever be released. Read-only.
        static const char* const threadRunTrace = std::getenv("TOD_THREAD_RUN");
        if (threadRunTrace && Scene::SceneInstance &&
            Scene::SceneInstance->GetPlaymode() == 2)
        {
            Node* const frameNode = m_CurrentStackElement ? m_CurrentStackElement->m_NodePtr : nullptr;
            LogDump::LogA((char*)"THREADRUN paused node=%s type=%s state=%d depth=%d handler=%p\n",
                          m_ScriptNode && m_ScriptNode->GetName() ? m_ScriptNode->GetName() : "?",
                          frameNode && frameNode->GetTypename() ? frameNode->GetTypename() : "?",
                          m_CurrentStackElement ? (int)m_CurrentStackElement->m_Current : -1,
                          (int)m_CallStack.size(),
                          m_CurrentStackElement ? (const void*)m_CurrentStackElement->m_FuncPtr : nullptr);
        }

        m_CurrentStackElement->m_FuncPtr(this);
    };

    //  Port-side safety cap for the handler chain run by one wakeup.
    //  Several mechanically ported script state machines (character_*
    //  batches) re-enter the same handler or re-push a callstack frame
    //  without sleeping or popping; natively those paths terminate in
    //  a state transition. A broken handler previously spun forever
    //  inside Scene::Start's 0x13B broadcast, freezing the title/menu.
    //  After the cap, park the thread (SleepUntil -1 is an unsigned
    //  never-wake sentinel) instead of spinning; document the handler
    //  in the log so the specific port can be corrected later.
    const int kMaxHandlerInvocations = 4096;
    int invocationCount = 0;
    const auto invocationCapReached = [&]() -> bool {
        if (++invocationCount <= kMaxHandlerInvocations)
            return false;
        LogDump::LogA("ScriptThread handler spin capped at %d (node=%s)\n",
                      kMaxHandlerInvocations,
                      m_ScriptNode && m_ScriptNode->GetName() ? m_ScriptNode->GetName() : "?");
        m_ThreadFlags.Sleeping = true;
        m_SleepUntil = -1;
        m_WaitForFrame = -1;
        return true;
    };

    if (m_ThreadFlags.Sleeping)
    {
        int nextWakeTimeMs;
        if (m_ThreadFlags.SleepRealTime)
            nextWakeTimeMs = Scene::RealTimeMs;
        else
            if (m_ThreadFlags.SceneTimeSynced)
                nextWakeTimeMs = Scene::NextUpdateTime;
            else
                nextWakeTimeMs = Scene::GameTimeMs;

        //  Native compares unsigned (cmp [esi+0x2C],eax / ja): the -1
        //  sentinel (0xFFFFFFFF) therefore parks forever until a trigger
        //  resumes the thread, instead of waking immediately.
        if ((uint32_t)m_SleepUntil <= (uint32_t)nextWakeTimeMs)
        {
            m_CurrentStackElement = &m_CallStack[m_CallStack.size() - 1];
            m_ScriptNode->StoreScriptData();
            m_WaitForFrame = -1;
            m_ThreadFlags.Sleeping = false;
            Threads[CurrentThread++] = this;
            invokeCurrent();

            while (m_CallStack.size())
            {
                if (m_ThreadFlags.Sleeping || m_WaitForFrame != -1)
                    break;
                if (invocationCapReached())
                    break;

                invokeCurrent();
            }

            --CurrentThread;
        }
    }
    else
    {
        int nextWakeFrame = m_ThreadFlags.SceneTimeSynced ? Scene::TotalFrames : Scene::NewFrameNumber;
        //  Native @48E3D2-48E3ED (observed): frame-wait wakes when
        //  m_WaitForFrame == -1 or m_WaitForFrame <= nextWakeFrame
        //  (signed compare, exit while wait > now). The previous
        //  `|| nextWakeFrame` term made any nonzero frame number wake
        //  the thread immediately, ignoring the wait entirely.
        if (m_WaitForFrame == -1 || m_WaitForFrame <= nextWakeFrame)
        {
            m_CurrentStackElement = &m_CallStack[m_CallStack.size() - 1];
            m_ScriptNode->StoreScriptData();
            m_WaitForFrame = -1;
            m_ThreadFlags.Sleeping = false;
            Threads[CurrentThread++] = this;
            invokeCurrent();

            while (m_CallStack.size())
            {
                if (m_ThreadFlags.Sleeping || m_WaitForFrame != -1)
                    break;
                if (invocationCapReached())
                    break;

                invokeCurrent();
            }

            --CurrentThread;
        }
    }
}

void ScriptThread::SetSleepTime(const float sleepfor, const bool sleepRealTime)
{
    //  Native @48F2E0 (observed): always sets the Sleeping flag bit
    //  (or $0x1000000 into the flags word at +0x34) alongside
    //  SleepRealTime and the deadline. Without it, parkers such as
    //  @7235F0's epilogue (state=5, SetSleepTime(-1)) never sleep and
    //  the pump re-enters them every iteration (trace40 spin).
    m_ThreadFlags.Sleeping = true;
    m_ThreadFlags.SleepRealTime = sleepRealTime;
    const int sceneTime = sleepRealTime ? Scene::RealTimeMs : GetSceneTime();

    if ((sleepfor * 1000.0f) >= 0.f)
        m_SleepUntil = sceneTime - (int)(sleepfor * -1000.0f);
    else
        m_SleepUntil = -1;
}

int ScriptThread::EnqueueScriptMethod()
{
    if (!m_CallStackRef)
        return 0;

    m_CurrentStackElement = m_CallStack.size() ? &m_CallStack[m_CallStack.size() - 1] : nullptr;

    if (!m_CallStackRef->field_4 && m_CallStackRef->field_0 == m_CurrentStackElement->m_FuncPtr)
        m_CallStackRef->field_4 = 1;

    if (m_CallStackRef->field_4 == 1)
    {
        if (m_CallStackRef->field_8)
        {
            PushToCallStack(m_CallStackRef->field_8, 0, m_CallStackRef->field_C, m_CallStackRef->field_10);
            m_WaitForFrame = -1;
            m_ThreadFlags.Sleeping = false;

            if ((unsigned)CallStackIndex >= 5u)
                delete m_CallStackRef;
            else
                CallStack[CallStackIndex++] = m_CallStackRef;

            m_CallStackRef = nullptr;
            return 1;
        }
        else
        {
            if ((unsigned)CallStackIndex >= 5u)
                delete m_CallStackRef;
            else
                CallStack[CallStackIndex++] = m_CallStackRef;

            m_CallStackRef = nullptr;
            return 0;
        }
    }
    else
    {
        if (m_CallStackRef->field_4 == -1 && m_CallStackRef->field_0 == m_CurrentStackElement->m_FuncPtr)
            m_CallStackRef->field_4 = 1;

        m_ThreadFlags.Sleeping = false;
        m_WaitForFrame = -1;
        return -1;
    }
}

void ScriptThread::_48E8A0()
{
    if (!m_CallStack.size())
        return;

    StoreMethodInformation(nullptr, -1, nullptr, nullptr, nullptr);
    EnqueueScriptMethod();
    RunActiveThreadFunction();

    //  The handler may have emptied the callstack (PopFromCallstack on
    //  completion paths); indexing [0] unguarded aborts on empty stack.
    if (m_CallStack.size() && m_StackSize != m_CallStack[0].m_LocalOffset)
        MemoryManager::AllocatorsList[DEFAULT]->CallMethodAtOffset20();
}

void ScriptThread::ResetCallStack()
{
    if (LatestScriptDataCacheIndex)
    {
        do
        {
            //  Stack pop: entries were pushed at [idx++] (top = idx-1);
            //  read defragmentator and script data from the same entry.
            LatestScriptDataCacheIndex--;
            Defragmentator* defrag = ScriptDataCache[LatestScriptDataCacheIndex].m_Defragmentator;

            unsigned int chunkind = ((uint64_t)(0x2AAAAAAB * ((char*)ScriptDataCache[LatestScriptDataCacheIndex].m_ScriptData - (char*)defrag->m_AllocatedSpace)) >> 32) >> 1;
            defrag->Deallocate(chunkind + (chunkind >> 31));

            ScriptDataCache[LatestScriptDataCacheIndex].m_ScriptData = nullptr;
        } while (LatestScriptDataCacheIndex);
    }

    while (CallStackIndex)
    {
        delete CallStack[CallStackIndex--];
    }
}

const int ScriptThread::GetSceneTime() const
{
    return m_ThreadFlags.SceneTimeSynced ? Scene::NextUpdateTime : Scene::GameTimeMs;
}

void ScriptThread::DecreaseStateMessageCount()
{
    m_StateMessageCount--;
}

void ScriptThread::SetScriptNode(Node* scriptnode)
{
    m_ScriptNode = scriptnode;
    m_ThreadFlags.HasScriptNode = true;
}

void ScriptThread::DumpState(String& outString) const
{
    char buf[256] = {};
    sprintf(buf, " callstack size %d\n", (int)m_CallStack.size());
    outString = buf;

    for (std::vector<CallStackElement>::const_iterator it = m_CallStack.begin(); it != m_CallStack.end(); ++it)
    {
        const CallStackElement& element = *it;
        const int self = element.m_NodePtr ? (int)(element.m_NodePtr->m_Flags.m_Flags >> 8) : -1;

        sprintf(buf, " self = %d,", self);
        outString.Append(buf);
        sprintf(buf, " iCurrent = %d,", element.m_Current);
        outString.Append(buf);
        sprintf(buf, " iLocalOffset = %d,", element.m_LocalOffset);
        outString.Append(buf);
        sprintf(buf, " iOnParameterOffset = %d\n", element.m_OnParameterOffset);
        outString.Append(buf);
    }

#ifdef INCLUDE_FIXES
    sprintf(buf, " stack size %d\n", m_StackSize);
#else
    sprintf(buf, " stack size %d\n", m_ThreadFlags.StackSize);
#endif
    outString.Append(buf);
}

void ScriptThread::EnsureStackCapacity(const size_t count)
{
    if (count <= m_StackFlat.size())
        return;

    //  Grow the flat backing store (value-initialized: native
    //  zeroes the grown stack region) and the element vector,
    //  then re-alias every m_Contents into the flat array.
    m_StackFlat.resize(count);
    m_Stack.resize(count);
    for (size_t i = 0; i < m_Stack.size(); ++i)
        m_Stack[i].m_Contents = &m_StackFlat[i];
}

void ScriptThread::AdjustStackSize(const unsigned int size)
{
    m_StackSize += size;

    if ((size_t)m_StackSize > m_StackFlat.size())
        EnsureStackCapacity(m_StackSize);
}

void ScriptThread::PushToCallStack(void(*funcPtr)(ScriptThread*), const short argNumber, Node* node, void* dummy)
{
    CallStackElement element;
    element.m_FuncPtr = funcPtr;
    element.m_NodePtr = node;
    element.m_LocalOffset = m_StackSize;
    element.m_Current = NULL;
    element.m_ParameterOffset = m_StackSize - argNumber;
    element.m_OnParameterOffset = -2;

    m_CallStack.push_back(element);
    m_CurrentStackElement = &m_CallStack[m_CallStack.size() - 1];
}

void ScriptThread::AdjustAndPopStack()
{
    if ((size_t)m_StackSize > m_StackFlat.size())
        EnsureStackCapacity((size_t)m_StackSize);

    m_CurrentStackElement = m_CallStack.size() ? &m_CallStack[m_CallStack.size() - 1] : nullptr;
}

int ScriptThread::WriteScriptInformation(int* outInformation) const
{
    int* outInformationBasePtr = outInformation;
    Scriptbaked* script = m_ScriptNode->m_ScriptEntity->Script;
    outInformation[1] = m_CallStack.size();
    int* stackInfoPtr = &outInformation[2];

    for (size_t i = 0; i < m_CallStack.size(); ++i)
    {
        const CallStackElement& currentCallStackElement = m_CallStack[i];
        *stackInfoPtr++ = script->GetParameterProcedureIndex(currentCallStackElement.m_FuncPtr);
        *stackInfoPtr++ = currentCallStackElement.m_Current;
        *stackInfoPtr++ = currentCallStackElement.m_ParameterOffset;
        *stackInfoPtr++ = currentCallStackElement.m_LocalOffset;
    }

    outInformation = stackInfoPtr;
    *outInformation = m_StackSize;

    using DataTypesList = std::vector<DataType*>;

    //std::vector<DataType*> argumentsList(100);
    DataTypesList argumentsList(100);
    unsigned int stackOffset = 0;
    unsigned int dataOffset = (m_CallStack.size() * 10) + 3;
    if (m_CallStack.size())
    {
        for (size_t i = 0; i < m_CallStack.size(); ++i)
        {
            argumentsList.clear();
            script->GetMethodParams(m_CallStack[i].m_FuncPtr, argumentsList);
            if (argumentsList.size())
            {
                for (size_t j = 0; j < argumentsList.size(); ++j)
                {
                    //  Port guard: a handler whose case-0 body is still
                    //  a stub can have method params declared but no
                    //  words written into the flat stack. Never read
                    //  past m_Stack when serializing script data.
                    if (!argumentsList[j] || stackOffset + argumentsList[j]->Size > m_Stack.size())
                        continue;
                    int newTypeSize = argumentsList[j]->CopyNoAllocate((const char*)m_Stack[stackOffset].m_Contents, (char*)++outInformation);
                    outInformation += newTypeSize;
                    stackOffset += argumentsList[j]->Size;
                    dataOffset += newTypeSize;
                }
            }
        }
    }

    *outInformation++ = m_SleepUntil;
    *outInformation++ = m_WaitForFrame;
    *outInformation++ = m_ThreadFlags.SleepRealTime;
    *outInformation++ = m_ThreadFlags.Sleeping;
    *outInformation++ = m_ThreadFlags.Priority;
    *outInformation++ = m_ThreadFlags.Suspended;
    dataOffset += 6;
    *outInformationBasePtr = dataOffset;

    return dataOffset;
}

int ScriptThread::PopFromStackAndSetCurrent(const int stackIndex)
{
    if (m_CallStack.size())
    {
        m_CurrentStackElement = &m_CallStack[m_CallStack.size() - 1];
        m_CurrentStackElement->m_Current = stackIndex;
    }
    else
    {
        m_CurrentStackElement = nullptr;
        //  NOTE: null pointer exception will be raised here.
#ifndef INCLUDE_FIXES
        m_CurrentStackElement->m_Current = stackIndex;
#endif
    }

    return EnqueueScriptMethod();
}

void ScriptThread::WakeWithRef()
{
    //  Port-side resume for threads parked at a native VM yield
    //  (e.g. Introcutscene @722970 Case1, whose VM script completion
    //  re-enters the handler with a stack ref). Gives the top handler
    //  a synthetic ref (field_4 = 0, field_0 = its own func ptr, so
    //  EnqueueScriptMethod consumes it as return 0) and runs the
    //  thread to its next park point. No-op unless actually sleeping.
    if (!m_ThreadFlags.Sleeping || !m_CallStack.size())
        return;

    m_ThreadFlags.Sleeping = false;
    StoreMethodInformation(m_CallStack.back().m_FuncPtr, 0, nullptr, m_ScriptNode, nullptr);
    RunRestAndReset();
}

void ScriptThread::WakeAllYielded()
{
    //  Resume every registry thread parked at a VM yield. Used at
    //  movie end-of-stream: the native cutscene advance is driven by
    //  the scene VM script, which the port does not execute; the
    //  observable contract is that the Introcutscene thread (parked
    //  at @722970 case 5) resumes with a ref at EOS. The EOS may fire
    //  on a different MoviePlayer instance than the cutscene's own
    //  (its fragment movie name may not even open), so wake by
    //  registry rather than by node. Other sleeping threads merely
    //  consume the synthetic ref in their popWait and re-park.
    for (size_t i = 0; i < Node::NodesWithUpdateOrBlockingScripts.size(); ++i)
    {
        Node* node = Node::NodesWithUpdateOrBlockingScripts[i].m_Node;
        if (node && node->m_ScriptData && node->m_ScriptData->m_ScriptThread)
            node->m_ScriptData->m_ScriptThread->WakeWithRef();
    }
}

void ScriptThread::RunRestAndReset()
{
    //  Port safety cap: some mechanically ported character_* state
    //  machines re-arm the callstack ref (EnqueueScriptMethod) every
    //  time they run, so this loop never terminates and Scene::Start's
    //  0x13B broadcast hangs before the title/menu. Native state
    //  transitions consume the ref; bound the spin here and park the
    //  thread instead of freezing startup.
    int restIterations = 0;
    while (m_CallStackRef)
    {
        if (++restIterations > 4096)
        {
            LogDump::LogA("ScriptThread RunRestAndReset spin capped at 4096 (node=%s)\n",
                          m_ScriptNode && m_ScriptNode->GetName() ? m_ScriptNode->GetName() : "?");
            m_CallStackRef = nullptr;
            m_ThreadFlags.Sleeping = true;
            m_SleepUntil = -1;
            m_WaitForFrame = -1;
            break;
        }
        m_ThreadFlags.Sleeping = false;
        m_WaitForFrame = -1;
        RunActiveThreadFunction();
    }

    if (m_ThreadFlags.MarkedForSuspend)
    {
        m_ThreadFlags.MarkedForSuspend = false;
        m_ThreadFlags.Suspended = true;
    }

    if (m_CallStack.size() > 1)
        return;

    //  Capture before clearing: the previous order dereferenced
    //  m_ScriptNode->m_ScriptData after SetScriptData(nullptr, nullptr)
    //  had already nulled it (segfault on first thread completion).
    EntityScriptData* scriptData = m_ScriptNode->m_ScriptData;
    Defragmentator* defragmentator = m_ScriptNode->m_Defragmentator;

    m_ScriptNode->SetScriptData(nullptr, nullptr);

    if (!scriptData)
        return;

    if (LatestScriptDataCacheIndex == 6)
    {
        defragmentator->Deallocate(((char*)scriptData - (char*)defragmentator->m_AllocatedSpace) / 12);
    }
    else
    {
        scriptData->m_ScriptThread->Reset();
        scriptData->m_ScriptThread->m_ScriptNode = nullptr;
        ScriptDataCache[LatestScriptDataCacheIndex].m_ScriptData = scriptData;
        ScriptDataCache[LatestScriptDataCacheIndex].m_Defragmentator = defragmentator;
        LatestScriptDataCacheIndex++;
    }
}

const bool ScriptThread::IsReferenced(const bool fixDangling) const
{
    if (!m_CallStack.size())
        return true;

    size_t i = 0;
    size_t argOffset = 0;
    bool referenceFound = true;
    while (true)
    {
        size_t paramInd = 0;
        std::vector<DataType*> params(100);
        if (m_CallStack[i].m_OnParameterOffset < 0)
        {
            m_CallStack[i].m_NodePtr->m_ScriptEntity->Script->GetMethodParams(m_CallStack[i].m_FuncPtr, params);
            if (params.size())
            {
                do
                {
                    if (!params[paramInd]->IsReferenced(m_Stack[argOffset].m_Contents, fixDangling))
                    {
                        LogDump::LogA("param/local %d, in state/method at 0x%x ", paramInd, m_CallStack[i].m_FuncPtr);
                        referenceFound = false;
                    }

                    argOffset += params[paramInd]->Size;
                } while (paramInd < params.size());
            }
        }

        if (++i >= m_CallStack.size())
            break;
    }

    return referenceFound;
}

//  Port-only diagnostic (TOD_SCRIPT_CENSUS): print this thread's call stack,
//  top frame first. `ref` is any code address in the same binary; printing the
//  delta lets the log be symbolised afterwards (base = logged ref address minus
//  its nm address). Read-only.
void ScriptThread::TraceCallStackOffsets(const void* ref, const int maxFrames) const
{
    LogDump::LogA((char*)"SCRIPTCENSUSSTACK depth=%d state=%d ref=%p\n",
                  (int)m_CallStack.size(), CurrentStackState(), ref);
    int printed = 0;
    for (int i = (int)m_CallStack.size() - 1; i >= 0 && printed < maxFrames; --i, ++printed)
    {
        const CallStackElement& e = m_CallStack[i];
        Node* const n = e.m_NodePtr;
        LogDump::LogA((char*)"SCRIPTCENSUSSTACK frame=%d proc=%p delta=%+d state=%u "
                      "node=%p(%s) local=%u param=%u\n",
                      i, (void*)e.m_FuncPtr,
                      (int)((const char*)e.m_FuncPtr - (const char*)ref),
                      e.m_Current, (void*)n, (n && n->m_Name) ? n->m_Name : "",
                      (unsigned)e.m_LocalOffset, (unsigned)e.m_ParameterOffset);
    }
}

bool ScriptThread::IsThreadExists(const ScriptThread* scriptthread)
{
    if (CurrentThread <= NULL)
        return false;

    int i = 0;
    while (Threads[i] != scriptthread)
        if (++i >= CurrentThread)
            return false;

    return true;
}

int ScriptThread::GetCurrentThreadIndex()
{
    return CurrentThread;
}

void ScriptThread::ClearNodePairIfTaggedForUnload(ScriptThread*, uint32_t pair[2])
{
    //  Native @629490: edi = pair (second stack arg), esi = pair[1];
    //  the thread argument (first stack arg) is never read. Null pair
    //  guard is port-side (native dereferences pair unchecked).
    if (!pair)
        return;
    Node* node = (Node*)(uintptr_t)pair[1];
    if (node && node->GetIsTaggedForUnload())
        node = nullptr;
    pair[0] = (uint32_t)(uintptr_t)node;
}

void ScriptThread::FilterListPairEraseTaggedForUnload(ScriptThread*, uint32_t pair[2])
{
    //  Native @62F310: edi = pair (second stack arg); the thread
    //  argument (first stack arg) is never read. The list type is
    //  [0xA3B8A8] (GlobalScriptsArray[65], list(entity)). Null
    //  pair/type guards are port-side (native dereferences both
    //  unchecked).
    if (!pair)
        return;
    DataType* const listType = (DataType*)GlobalScriptsArray[65];
    if (!listType)
        return;

    uint32_t tmp = 0;
    listType->ReturnNew(&tmp); //  @4C8A50 empty temp
    uint32_t working = pair[1];
    //  In-place Clone(&tmp, &tmp) idiom: native Clone reads *from into
    //  a register before storing *to (@8717DA), and the repo Clone
    //  captures src before storing dst (ListType.cpp Clone), so the
    //  same address for both is safe in both.
    listType->Clone((const int*)&working, (int*)&working);
    listType->Delete((char*)&tmp); //  delete the empty temp

    //  Erase loop. Native @871485 (PerformOperation case 4, vtable+0x44)
    //  expects the inline pair {index, list} values, while the repo
    //  PerformOperation convention is an array of pointers to the
    //  values (ListType.cpp case 4; cf. op 9's native params-as-source
    //  at @87161A, already adapted in-repo). The erase therefore adapts
    //  to {&i, &working} here rather than changing the op semantics the
    //  other ports rely on. Count/element reads likewise go through
    //  ops 5/10: repo list storage is a std::vector<char>* (ListType.cpp),
    //  not the native raw layout ([list+8] bytes, [[list+4]+4] data)
    //  the @62F310 loop reads directly. (Through these repo ops the
    //  Linux EntityType::CopyAndAllocate entity-reference remap applies
    //  to list(entity) elements, as in the other list(entity) ports.)
    for (int i = 0;;)
    {
        int count = 0;
        int* sizeParams[2] = { &count, (int*)&working };
        listType->PerformOperation(5, sizeParams); //  size
        if (i >= count)
            break;

        uint32_t elementWord = 0;
        int* indexParams[3] = { (int*)&elementWord, &i, (int*)&working };
        listType->PerformOperation(10, indexParams); //  [](integer)
        Node* const element = (Node*)(uintptr_t)elementWord;
        if (element && element->GetIsTaggedForUnload())
        {
            int* eraseParams[2] = { &i, (int*)&working };
            listType->PerformOperation(4, eraseParams); //  erase(integer)
            //  i is not advanced on erase (native jumps to the loop tail)
        }
        else
            ++i;
    }

    //  Native keeps a second slot holding the (pre-clone) filtered list
    //  pointer, clones working in place over it, deletes the caller's
    //  pair-as-list-value, installs the clone in pair[0], then deletes
    //  the stale slot copy. The working list pointer never changes
    //  during the loop (erase mutates it in place), so one copy taken
    //  here matches the native slot.
    uint32_t staleWorking = working;
    listType->Clone((const int*)&working, (int*)&working);
    listType->Delete((char*)pair);
    pair[0] = working;
    listType->Delete((char*)&staleWorking);
}

IScriptThread::~IScriptThread()
{
    MESSAGE_CLASS_DESTROYED(IScriptThread);
}

int IScriptThread::CopyTo(void*)
{
    return 0;
}
