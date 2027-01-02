#pragma once
#include "ScriptDatabase.h"
#include "Defragmentator.h"

#include <array>

class Node;
class Scriptbaked;

class IScriptThread
{
public:
    virtual         ~IScriptThread();   //  @48CC00
    virtual int     CopyTo(void*);   //  @47BFD0
};

//  NOTE: possible name 'ScriptInterface'.
class ScriptThread : public IScriptThread
{
    friend class Entity;
    friend class Node;
    friend class Scriptbaked;

    struct StackElement
    {
        unsigned int   field_0;
        int           *m_Contents;
        unsigned int   field_8;
    };

    struct CallStackElement
    {
        Node                   *m_NodePtr;
        void                    (*m_FuncPtr)(ScriptThread*);
        unsigned int            m_Current;
        unsigned short          m_ParameterOffset;
        unsigned short          m_LocalOffset;
        short                   m_OnParameterOffset;
    };

    struct CallStackElements
    {
        int                     field_0;
        CallStackElement        *m_Elements;
    };

    struct MethodStruct
    {
        void                    (*field_0)(ScriptThread*);
        int                     field_4;
        void                    (*field_8)(ScriptThread*);
        Node                   *field_C;
        Scriptbaked            *field_10;
        //  Port shim marker: true when _48A7E0 synthesized this ref for a
        //  nested send that scheduled no continuation frame. A linear script
        //  state can consume it instead of yielding forever.
        bool                    m_Synthetic;
    };

    struct NodeScriptDataInfo
    {
        Defragmentator             *m_Defragmentator;
        EntityScriptData           *m_ScriptData;
    };

protected:
    Defragmentator             *m_StackListAllocator;    //  NOTE: allocator for vector below. Same goes for callstack.
    std::vector<StackElement>   m_Stack;
    //  Flat backing store for the stack words: native locals are
    //  one contiguous int array ([[thread+8]+4][offset]), and
    //  ported bodies index it as &CurrentLocalSlot(0)[i]. The
    //  StackElement.m_Contents pointers alias into this array
    //  (kept in sync by EnsureStackCapacity) so both access
    //  styles observe the same words.
    std::vector<int>            m_StackFlat;

    Defragmentator             *m_CallStackListAllocator;
    std::vector<CallStackElement>m_CallStack;

    int                         m_SleepUntil;
    int                         m_WaitForFrame;
    //  Port-only diagnostic (not in the native layout, appended for the
    //  Scene script census): handler bodies this thread has invoked.
    unsigned int                m_HandlerRunCount = 0;
#ifdef INCLUDE_FIXES
    //  NOTE: this way it looks better & clear, but original code access these from 'threadflags' member.
    unsigned short              m_StackSize;
    unsigned char               m_StateMessageCount;
    union
    {
        struct
        {
            unsigned char       Sleeping : 1;
            unsigned char       SleepRealTime : 1;
            unsigned char       Suspended : 1;
            unsigned char       MarkedForSuspend : 1;
            unsigned char       SceneTimeSynced : 1;
            unsigned char       HasScriptNode : 1;
            unsigned char       Priority : 2;
        };
    }                           m_ThreadFlags;
#else
    union
    {
        struct
        {
            unsigned short      StackSize;
            unsigned char       StateMessageCount : 8;
            unsigned char       Sleeping : 1;   //  24
            unsigned char       SleepRealTime : 1;  //  25
            unsigned char       Suspended : 1;  //  26
            unsigned char       MarkedForSuspend : 1;   //  27
            unsigned char       SceneTimeSynced : 1;    //  28
            unsigned char       HasScriptNode : 1;  //  29
            unsigned char       Priority : 2;   //  30
        };
    }                           m_ThreadFlags;
#endif
    Node                       *m_ScriptNode;
    MethodStruct               *m_CallStackRef;
    CallStackElement           *m_CurrentStackElement;

public:
    virtual                     ~ScriptThread(); // @48ED10
    virtual int                 CopyTo(void*) override;   //  @48F220

    ScriptThread(Node* node); // @48EC70

    void                        PopFromCallstack();  //  @48E470

    // Small accessors for reconstructed script handlers (native code reads
    // [thread+0x40]->+8 for the current state, [thread+0x3c] for the saved
    // callstack and writes the flag word at +0x34 directly; see the ported
    // script headers under scripts/).
    int                         CurrentStackState() const { return m_CurrentStackElement ? (int)m_CurrentStackElement->m_Current : -1; }
    void                        SetCurrentStackState(int state) { if (m_CurrentStackElement) m_CurrentStackElement->m_Current = (unsigned int)state; }
    bool                        HasSavedCallStack() const { return m_CallStackRef != nullptr; }
    //  Port shim: consume a ref that _48A7E0 synthesized for a completed
    //  nested send (no continuation frame). Returns false for a real ref.
    bool                        ConsumeSyntheticCallRef()
    {
        if (!m_CallStackRef || !m_CallStackRef->m_Synthetic)
            return false;
        MethodStruct* const ref = m_CallStackRef;
        m_CallStackRef = nullptr;
        if ((unsigned)CallStackIndex >= 5u)
            delete ref;
        else
            CallStack[CallStackIndex++] = ref;
        return true;
    }
    int                         CallStackDepth() const { return (int)m_CallStack.size(); }
    Node*                       CurrentCallStackNode() const { return m_CurrentStackElement ? m_CurrentStackElement->m_NodePtr : nullptr; }
    // Park tail used by script thread handlers: state=1 (by caller), clear
    // SleepRealTime (bit 25), set Sleeping (bit 24), sleep deadline -1 ([+0x2c]).
    void                        MarkSleepingNoFrameWait()
    {
        m_ThreadFlags.Sleeping = 1;
        m_ThreadFlags.SleepRealTime = 0;
        m_SleepUntil = -1;
    }
    // Inverse park tail written directly by script bodies
    // ([thread+0x34] &= ~bit24, [thread+0x30] = -1): clear Sleeping,
    // frame-wait deadline -1.
    void                        ClearSleepingAndFrameWait()
    {
        m_ThreadFlags.Sleeping = 0;
        m_WaitForFrame = -1;
    }
    // One native script-stack slot. Native bodies address the flat stack
    // as [[thread+8]+4][CurrentLocalOffset + index]; the port backs the
    // words with m_StackFlat (contiguous, like native) and aliases
    // StackElement::m_Contents into it via EnsureStackCapacity.
    void                        EnsureStackCapacity(size_t count);
    int&                        StackSlotAt(const unsigned int offset)
    {
        EnsureStackCapacity(offset + 1);
        return m_StackFlat[offset];
    }
    int&                        CurrentLocalSlot(const int index = 0)
    {
        return StackSlotAt((unsigned int)CurrentLocalOffset + (unsigned int)index);
    }
    const int                   RestoreFromBuffer(int* buffer); //  @48E9E0
    void                        StoreMethodInformation(void (*a1)(ScriptThread*), int a2, void (*a3)(ScriptThread*), Node* a4, Scriptbaked* a5);   //  @48CD70
    void                        Reset();    //  @48E930
    void                        RunActiveThreadFunction();  //  @48E390
    void                        SetSleepTime(const float sleepfor, const bool sleepRealTime);  //  @48F2E0
    const int                   GetSceneTime() const;    //  @48CD00
    void                        DecreaseStateMessageCount();    //  @48CD50
    void                        SetScriptNode(Node* scriptnode);    //  @48CCD0
    //  Port-side accessor: native code clears the script-node field
    //  ([thread+0x38]) after caching a thread (@8AA770, @48EDA0).
    void                        ClearScriptNode() { m_ScriptNode = nullptr; }
    void                        DumpState(String& outString) const; // @48D690
    void                        AdjustStackSize(const unsigned int size);   //  @48E6A0
    void                        PushToCallStack( void (*funcPtr)(ScriptThread*), const short argNumber, Node* node, void* dummy);   //  @48E700
    void                        AdjustAndPopStack();    //  @48E630
    int                         WriteScriptInformation(int* outInformation) const;  //  @48CF00
    int                         PopFromStackAndSetCurrent(const int stackIndex);  //  @48E8F0
    void                        RunRestAndReset();  //  @48EDA0
    void                        WakeWithRef();      //  port-side VM-yield resume (native dispatcher)
    static void                 WakeAllYielded();   //  port-side EOS broadcast resume

    //  Port-side accessors for compiled script handlers (e.g. IntroMain
    //  @723BB0), which in the binary read/write these fields directly at
    //  their native offsets (+0x3C method ref, +0x40 current element,
    //  +0x34 flags word low half = stack size, +0x2C sleep deadline).
    //  Not present in the original binary.
    CallStackElement*           GetCurrentStackElement() { return m_CurrentStackElement; }
    const bool                  HasCallStackRef() const { return m_CallStackRef != nullptr; }
    //  Purpose: native thread-flag word tests used by
    //  Node::_88E1E0's script tail (@88E1E0 reads
    //  [thread+0x34] bits 27/29 directly).
    // Resume a cached resource subtree without changing its sleep deadlines.
    // Used when the resource controller reactivates a suspended layer.
    void                        ClearSuspension()
    {
        m_ThreadFlags.Suspended = 0;
        m_ThreadFlags.MarkedForSuspend = 0;
    }
    bool                        IsMarkedForSuspend() const { return m_ThreadFlags.MarkedForSuspend; }
    bool                        HasScriptNodeFlag() const { return m_ThreadFlags.HasScriptNode; }
    void                        ClearHasScriptNodeFlag() { m_ThreadFlags.HasScriptNode = 0; }
    int                         CallStackSize() const { return (int)m_CallStack.size(); }
    //  Port-only diagnostics for the Scene script census: whether this
    //  thread ever invoked a handler, and why it is idle right now.
    unsigned int                HandlerRunCount() const { return m_HandlerRunCount; }
    //  Port-only diagnostic (TOD_SCRIPT_CENSUS): dump the live call stack of
    //  this thread, top frame first, with each frame's proc pointer expressed
    //  both raw and relative to `ref` (any symbol in the same binary). Used to
    //  attribute a scripted engine-state flip (e.g. setpausemode) to the exact
    //  proc frame that issued it, without a debugger.
    void                        TraceCallStackOffsets(const void* ref, int maxFrames) const;
    bool                        IsPriority() const { return m_ThreadFlags.Priority != 0; }
    int                         PriorityClass() const { return (int)m_ThreadFlags.Priority; }
    bool                        IsSleeping() const { return m_ThreadFlags.Sleeping != 0; }
    bool                        IsSuspended() const { return m_ThreadFlags.Suspended != 0; }
    int                         SleepUntil() const { return m_SleepUntil; }
    int                         WaitForFrame() const { return m_WaitForFrame; }
    //  Port-side accessor: node pointer of callstack element
    //  index (native handlers read frame links directly, e.g.
    //  Trigger_Root_Menu's start helper sender chain).
    Node*                       CallStackNodeAt(const int index) const
    {
        return (index >= 0 && index < (int)m_CallStack.size()) ? m_CallStack[index].m_NodePtr : nullptr;
    }
    void                        DecrementStackSize()
    {
#ifdef INCLUDE_FIXES
        --m_StackSize;
#else
        --m_ThreadFlags.StackSize;
#endif
    }
    void                        SetSleepFlags(const bool sleeping, const bool sleepRealTime)
    {
        m_ThreadFlags.Sleeping = sleeping;
        m_ThreadFlags.SleepRealTime = sleepRealTime;
    }
    void                        SetSleepUntil(const int deadlineMs) { m_SleepUntil = deadlineMs; }
    void                        SetFrameWait(const int frame) { m_WaitForFrame = frame; }
    int*                        GetStackSlotContents(const unsigned int index)
    {
        return index < m_Stack.size() ? m_Stack[index].m_Contents : nullptr;
    }
    const bool                  IsSceneTimeSynced() const { return m_ThreadFlags.SceneTimeSynced != 0; }
    const bool                  IsSleepRealTime() const { return m_ThreadFlags.SleepRealTime != 0; }
    const bool                  IsReferenced(const bool fixDangling) const; //  @48DFF0

private:
    int                         EnqueueScriptMethod();  //  @48E770
    void                        _48E8A0();  //  @48E8A0

public:
    static void                 ResetCallStack();  //  @48CE30
    static bool                 IsThreadExists(const ScriptThread* scriptthread);
    static int                  GetCurrentThreadIndex();    //  @48CC40
    //  Native @629490 script-pair helper (317 call sites): the thread
    //  argument is ignored; pair[0] is set to the Node* in pair[1], or
    //  to null when that node is tagged for unload
    //  (Node::GetIsTaggedForUnload @88D490). pair[1] is left untouched.
    //  Callers journal the params slot next (_86B4B0) and store pair[0]
    //  back, bailing to the DecreaseStateMessageCount tail when the
    //  thread's [thread+0x3C] saved-callstack word is set meanwhile.
    static void                 ClearNodePairIfTaggedForUnload(ScriptThread* thread, uint32_t pair[2]); //  @629490
    //  Native @62F310 script-list helper (42 call sites): filters the
    //  list(entity) value in pair[1] (GlobalScriptsArray[65] @A3B8A8),
    //  erasing elements whose node is tagged for unload, stores a clone
    //  of the filtered list in pair[0], and deletes the list originally
    //  in pair[0] (callers pass 0 there, e.g. sentry State_5C9160, which
    //  then deletes the input params slot itself). The thread argument
    //  is ignored. See the .cpp for the repo-convention adaptation of
    //  the native inline PerformOperation(4) pair.
    static void                 FilterListPairEraseTaggedForUnload(ScriptThread* thread, uint32_t pair[2]); //  @62F310

    static int                  CurrentThread;  //  @A3B758
    static ScriptThread*        Threads[100];   //  @A3B5C8
    static bool                 WarnDelayedException;   //  @A3B770
    static int                  CallStackIndex;    //  @A3B76C
    static NodeScriptDataInfo   ScriptDataCache[6];    //  @A3B774
    static MethodStruct        *CallStack[5];  //  @A3B5B4
    static int                  LatestScriptDataCacheIndex; //  @A3B768
    static int                  CurrentLocalOffset; //  @A3B760
    static int                  CurrentParameterOffset; //  @A3B764
    static Node*                CurrentScriptNode;  //  @A3B75C //  NOTE: used as 'this' for TNT scripts.
};

static void DummyFunction(ScriptThread* pThread)
{
    return;
}

static std::array<void (*)(ScriptThread*), 1> StaticScriptFunctions = {
    DummyFunction
};

#define SCRIPT_ENUM_VALUE v 

ASSERT_CLASS_SIZE(ScriptThread, 68);