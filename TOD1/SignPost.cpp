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

#pragma message(TODO_IMPLEMENTATION)
void SignPost::SetConnections(void* args)
{
}

void SignPost::Register()
{
    tSignPost = new EntityType("SignPost");
    tSignPost->InheritFrom(tNode);
    tSignPost->SetCreator((CREATOR)Create);

    tSignPost->RegisterProperty(DataType::LoadScript("list(entity)"), "connections", (EntityGetterFunction)&GetConnections, (EntitySetterFunction)&SetConnections, nullptr);

    tSignPost->PropagateProperties();
}