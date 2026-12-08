#include "SignPost.h"
#include <algorithm>

EntityType* tSignPost;
std::vector<SignPost*> SignPost::SignPostList;

SignPost* SignPost::Create(AllocatorIndex)
{
    return new SignPost;
}

SignPost::SignPost() : Node(NODE_MASK_POSITION | NODE_MASK_QUADTREE)
{
    MESSAGE_CLASS_CREATED(SignPost);

    //  @920EC2: the native connection list keeps its header at 0x50 and its
    //  element storage at 0x54. The port stores the elements in field_54 and
    //  exposes that vector through m_ConnectionsList (same convention as the
    //  StreamedSoundBuffers *_Ptr members).
    m_ConnectionsList = &field_54;

    field_74 = 1;

    SignPostList.push_back(this);
}

SignPost::~SignPost()
{
    MESSAGE_CLASS_DESTROYED(SignPost);

    //  @920F60: unregister from the global sign-post list before the base destructor runs.
    auto it = std::find(SignPostList.begin(), SignPostList.end(), this);
    if (it != SignPostList.end())
        SignPostList.erase(it);
}

std::vector<int>* SignPost::GetConnections() const
{
    return m_ConnectionsList;
}

void SignPost::SetConnections(void* args)
{
    if (!args || !m_ConnectionsList)
        return;

    std::vector<int>& newConnections = *reinterpret_cast<std::vector<int>*>(args);
    std::vector<int>& connections = *m_ConnectionsList;

    //  @921370-@9213DC: detach this sign post from every previous connection.
    //  For each linked entity the native code scans its list and erases all
    //  entries equal to this (the index is not advanced after an erase).
    for (size_t i = 0; i < connections.size(); ++i)
    {
        SignPost* connection = (SignPost*)connections[i];
        if (!connection || !connection->m_ConnectionsList)
            continue;

        std::vector<int>& connectionList = *connection->m_ConnectionsList;
        for (size_t j = 0; j < connectionList.size(); )
        {
            if ((SignPost*)connectionList[j] == this)
                connectionList.erase(connectionList.begin() + j);
            else
                ++j;
        }
    }

    //  @9213E7: assign the incoming list (native list assignment @921BC0).
    connections = newConnections;

    //  @9213F3.
    field_74 = 0;

    //  @92140A: each new connection is notified through @9212A0, a jump thunk
    //  into the SecuROM-protected function table (slot @12B05F4 -> @1316940 in
    //  the reference image). The imported body is not recoverable from the
    //  dumps, so the notification is not reproduced here.
}

void SignPost::Register()
{
    tSignPost = new EntityType("SignPost");
    tSignPost->InheritFrom(tNode);
    tSignPost->SetCreator((CREATOR)Create);

    tSignPost->RegisterProperty(DataType::LoadScript("list(entity)"), "connections", (EntityGetterFunction)&GetConnections, (EntitySetterFunction)&SetConnections, nullptr);

    tSignPost->PropagateProperties();
}