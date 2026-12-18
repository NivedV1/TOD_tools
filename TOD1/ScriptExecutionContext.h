#pragma once

#include "ScriptThread.h"

// Preserve the running script's node and stack offsets across synchronous
// nested dispatch. The caller resumes using its own locals after a send.
class ScriptExecutionContext
{
    int localOffset = ScriptThread::CurrentLocalOffset;
    int parameterOffset = ScriptThread::CurrentParameterOffset;
    Node* node = ScriptThread::CurrentScriptNode;

public:
    ~ScriptExecutionContext()
    {
        ScriptThread::CurrentLocalOffset = localOffset;
        ScriptThread::CurrentParameterOffset = parameterOffset;
        ScriptThread::CurrentScriptNode = node;
    }
};
