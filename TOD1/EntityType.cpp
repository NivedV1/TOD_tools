#include "EntityType.h"
#include "AssetManager.h"
#include "Node.h"
#include "Scene.h"
#include "LogDump.h"

#ifdef PLATFORM_LINUX
#include <cstring>

int EntityType::CopyAndAllocate(const char* from, char* to)
{
    if (!from || !to)
        return 0;

    int reference;
    std::memcpy(&reference, from, sizeof(reference));
    Node* entity = nullptr;
    //  Runtime callers (VM list pushes, script property sets) pass a
    //  live Node* inline; serialized streams pass composite entity
    //  ids (index | block<<20, always < 0x1000000). The previous
    //  resolve-only logic treated pointers as ids: pointer words
    //  are negative as int32, so the >= 0 check skipped resolution
    //  and wrote nullptr -- every runtime list(entity) push stored
    //  zero (observed: Cache+0x450 bridge fill counted 125 with all
    //  elements reading back 0). Pass plausible pointers through.
    if ((uintptr_t)reference >= 0x1000000 && ((uintptr_t)reference & 3) == 0)
    {
        entity = (Node*)(uintptr_t)reference;
    }
    else if (reference >= 0 && g_AssetManager)
    {
        const auto* remap = g_AssetManager->m_EntityIdsMap;
        if (remap && remap->find(reference) != remap->end())
        {
            entity = g_AssetManager->FindEntityById(reference);
        }
        else
        {
            const unsigned int block = (static_cast<unsigned int>(reference) >> 20) & 7;
            const int activeBlock = g_AssetManager->m_ActiveBlockId;
            const int listIndex = block ? static_cast<int>(block) - 1
                                        : (activeBlock == -1 ? 0 : activeBlock);
            if (listIndex >= 0 && listIndex < 6)
            {
                const auto& list = g_AssetManager->m_NodesList[listIndex];
                const auto index = static_cast<unsigned int>(reference) & 0xFF8FFFFF;
                if (index != 0 && index < list.size())
                    entity = static_cast<Node*>(list[index]);
            }
        }
    }

    std::memcpy(to, &entity, sizeof(entity));
    return 1;
}

void EntityType::CallSetterFunction(const void* data, Node* callerNode,
    EntitySetterFunction setter, int thisOffset, int methodOffset,
    int virtualAdjustment) const
{
    // Ordinary entity properties, including parent, use direct member calls.
    if (!data || !callerNode || !setter || thisOffset || methodOffset || virtualAdjustment)
        return;

    Node* value;
    std::memcpy(&value, data, sizeof(value));
    (callerNode->*setter)(value);
}
#endif

EntityType::EntityType(const char* const entityname) : DataType(TYPE_ENTITY, entityname, TYPE_ENTITY_SIZE)
{
    MESSAGE_CLASS_CREATED(EntityType);

    Creator = nullptr;
    Script = nullptr;
    Parent = nullptr;
    TotalLocalProperties = NULL;
    IsBaseEntity = false;
    TotalGlobalProperties = 1;
}

EntityType::~EntityType()
{
    MESSAGE_CLASS_DESTROYED(EntityType);
}

char EntityType::IsReferenced(int* a1, int fixdangling)
{
    if (!a1)
        return true;

    if (Scene::DanglingEntityReferences)
    {
        if (Scene::DanglingEntityReferences->size())
        {
            unsigned int i = 0;
            for (Scene::EntityReference& entref = (*Scene::DanglingEntityReferences)[i]; (int*)*a1 < entref.m_AddressRegionBeginPtr || (int*)*a1 >= entref.m_AddressRegionEndPtr; i++)
                if (i + 1 >= Scene::DanglingEntityReferences->size())
                    return true;

            if (fixdangling)
            {
                LogDump::LogA("FIXED ");
                *a1 = NULL;
            }

            LogDump::LogA("DANGLING ENTITY REF (0x%x) ", *a1);
            return false;
        }
        return true;
    }

    if (Scene::DanglingEntityReferencesMap->find((int*)a1) != Scene::DanglingEntityReferencesMap->end())
        return true;

    if (fixdangling)
    {
        LogDump::LogA("FIXED ");
        *a1 = NULL;
    }

    LogDump::LogA("DANGLING ENTITY REF (0x%x) ", *a1);
    return false;
}

void* EntityType::CreateNode()
{
    Node* newnode = (Node*)Creator(g_AssetManager->GetAllocatorType());
    newnode->SetScript(this);

    return (void*)newnode;
}

void EntityType::InheritFrom(EntityType* from)
{
    TotalLocalProperties = from->IsBaseEntity ? from->Parent->LocalPropertiesList.size() + from->Parent->TotalLocalProperties : from->LocalPropertiesList.size() + from->TotalLocalProperties;
    TotalGlobalProperties = from->IsBaseEntity ? from->Parent->GlobalPropertiesList.size() + from->Parent->TotalGlobalProperties : from->GlobalPropertiesList.size() + from->TotalGlobalProperties;
    Creator = from->Creator;
    Parent = from;
}

void EntityType::RegisterScript(const char* const scriptname, EntityFunctionMember scriptptr, const int a3, const int a4, const int a5, const char* const editorcontrolstr, const char* const a7)
{
    const uint16_t commandId = GetCommand(scriptname, true);

    ScriptsList.insert(std::make_pair(commandId, new ScriptInfo(scriptptr, a3, a4, a5)));
}

void EntityType::RegisterProperty(DataType* returntype, const char* const propertyname, EntityGetterFunction getterptr, const int a4, const int a5, const int a6, EntitySetterFunction setterptr, const int a8, const int a9, const int a10, const char* const editorcontrolstring, const int a12, const int a13, const int propertyind)
{
    char propstr[512] = {};
    sprintf(propstr, "%s:%s", propertyname, returntype->TypeName.m_Str);
    const unsigned short globalIndex = (unsigned short)GetProperty(propstr, true);

    PropertyInfo propinfo(getterptr, a4, a5, a6, setterptr, returntype, a8, a9, a10);
    if (propertyind < 0)
    {
        propinfo.GlobalIndex = globalIndex;
        //  Native @0x86a6c0/@0x86c020 read the mapped index as a SIGNED 16-bit
        //  value: negative selects GlobalPropertiesList, where the resolved
        //  index is (|mapped| - owner->TotalGlobalProperties). Encode globals
        //  negatively; storing the raw list offset made them look like local
        //  properties and indexed past the end of LocalPropertiesList.
        propinfo.LocalIndex = (unsigned short)-(int)(GlobalPropertiesList.size() + TotalGlobalProperties);

        GlobalPropertiesList.push_back(propinfo);
    }
    else
    {
        propinfo.GlobalIndex = globalIndex;
        propinfo.LocalIndex = propertyind;

        if (propertyind - TotalLocalProperties >= (int)LocalPropertiesList.size())
            LocalPropertiesList.resize(propertyind - TotalLocalProperties + 1);

        LocalPropertiesList[propertyind - TotalLocalProperties] = propinfo;
    }
}

void EntityType::GetPropertyValue(const Node* callerNode, uint32_t* nodeParameters, const uint32_t propertyIndex, uint8_t* outPropertyValue) const
{
    *outPropertyValue = 0;

    if (!Script || !Script->GetMappedPropertyValue(nodeParameters, propertyIndex, outPropertyValue))
    {
        //  Native @0x86c020: the mapping VALUE is the property index (signed),
        //  and a failed lookup returns without reading anything.
        const auto& mappings = IsBaseEntity ? Parent->PropertiesMappings : PropertiesMappings;
        const auto it = mappings.find((unsigned short)propertyIndex);
        if (it == mappings.end())
            return;

        EntityType* ent = (EntityType*)this;
        short mappedPropertyId = (short)it->second;

        if (!mappedPropertyId)
            return;

        int propertiesSize;
        std::vector<PropertyInfo>* propertiesList;

        if (mappedPropertyId >= 0)
        {
            while (mappedPropertyId < ent->TotalLocalProperties)
                ent = ent->Parent;

            propertiesSize = ent->TotalLocalProperties;
            propertiesList = &ent->LocalPropertiesList;
        }
        else
        {
            mappedPropertyId = -mappedPropertyId;
            while (mappedPropertyId < (int)ent->TotalGlobalProperties)
                ent = ent->Parent;

            propertiesSize = (int)ent->TotalGlobalProperties;
            propertiesList = &ent->GlobalPropertiesList;
        }

        const int propertyOffset = mappedPropertyId - propertiesSize;
        if (propertyOffset < 0 || propertyOffset >= (int)propertiesList->size())
            return;

        PropertyInfo& propertyElement = (*propertiesList)[propertyOffset];
        propertyElement.ReturnType->CallGetterFunction(callerNode, propertyElement.Getter, propertyElement._fC, propertyElement._f10, propertyElement._f14, outPropertyValue);
    }
}

void EntityType::PropagateProperties()
{
    if (!Parent ||
        !Script ||
        LocalPropertiesList.size() ||
        GlobalPropertiesList.size() ||
        ScriptsList.size() ||
        Parent->IsBaseEntity)
    {

        IsBaseEntity = false;

        std::map<unsigned short, ScriptInfo*> parentScripts;
        if (Parent)
            parentScripts = Parent->ScriptsList;

        if (ScriptsList.size() > 0)
            for (auto it = ScriptsList.begin(); it != ScriptsList.end(); it++)
                parentScripts[it->first] = it->second;

        ScriptsList = parentScripts;

        std::map<unsigned short, unsigned short> parentProperties;
        if (Parent)
            parentProperties = Parent->PropertiesMappings;

        if (LocalPropertiesList.size() > 0)
        {
            for (unsigned int i = 0; i < LocalPropertiesList.size(); i++)
            {
                const short globalpropindex = LocalPropertiesList[i].GlobalIndex;
                if (globalpropindex < 0)
                    continue;

                parentProperties[globalpropindex] = LocalPropertiesList[i].LocalIndex;
            }
        }

        if (GlobalPropertiesList.size() > 0)
        {
            for (unsigned int i = 0; i < GlobalPropertiesList.size(); i++)
            {
                const short globalpropindex = GlobalPropertiesList[i].GlobalIndex;
                if (globalpropindex < 0)
                    continue;

                parentProperties[globalpropindex] = GlobalPropertiesList[i].LocalIndex;
            }
        }

        PropertiesMappings = parentProperties;
    }
    else
        IsBaseEntity = true;
}

bool EntityType::HasPropertyId(const unsigned int propertyId) const
{
    //  Port guard: a stale EntityType (freed/reused during teardown)
    //  has a corrupted PropertiesMappings tree; only walk maps of
    //  types still in the live registry with TYPE_ENTITY id.
    auto usableEntityType = [](const EntityType* entry) -> bool {
        if (!entry || (uintptr_t)entry < 0x1000000 || entry->TypeId != TYPE_ENTITY)
            return false;
        for (DataType* registered : TypesList)
            if ((const DataType*)entry == registered)
                return true;
        return false;
    };

    bool found = false;
    if (!IsBaseEntity)
    {
        if (usableEntityType(this))
            found = PropertiesMappings.find((const unsigned short)propertyId) != PropertiesMappings.end();
    }
    else if (usableEntityType(Parent))
    {
        found = Parent->PropertiesMappings.find((const unsigned short)propertyId) != Parent->PropertiesMappings.end();
    }
    if (found)
        return true;

    return usableEntityType(this) && Script && Script->HasPropertyId(propertyId);
}

DataType* EntityType::PropertyByIndex(const int index) const
{
    const int localPropertiesTotal = IsBaseEntity
        ? Parent->LocalPropertiesList.size() + Parent->TotalLocalProperties
        : LocalPropertiesList.size() + TotalLocalProperties;

    if (index >= localPropertiesTotal)
    {
        return Script->m_PropertiesList[index - localPropertiesTotal].m_Info->m_PropertyType;
    }
    else
    {
        EntityType* parentEntity = Parent;
        if (index >= 0)
        {
            while (index < parentEntity->TotalLocalProperties)
                parentEntity = parentEntity->Parent;

            return parentEntity->LocalPropertiesList[index - parentEntity->TotalLocalProperties].ReturnType;
        }
        else
        {
            int i = -index;
            while (i < parentEntity->TotalLocalProperties)
                parentEntity = parentEntity->Parent;

            return parentEntity->GlobalPropertiesList[i - parentEntity->TotalGlobalProperties].ReturnType;
        }
    }
}

void EntityType::SaveData(Node* node) const
{
    uint32_t localPropertiesTotal = IsBaseEntity ? Parent->LocalPropertiesList.size() + Parent->TotalLocalProperties : LocalPropertiesList.size() + TotalLocalProperties;
    localPropertiesTotal = clamp(localPropertiesTotal, (uint32_t)0, (uint32_t)40);

    if (localPropertiesTotal > 1)
    {
        int32_t propertyIndex = -1;
        for (uint32_t i = 1; i < localPropertiesTotal; i++, propertyIndex--)
        {
            const bool propertyUsed = (node->m_PropertiesSlots[i / 8] & (1 << (i & 7))) != 0;
            if (!propertyUsed)
                continue;

            EntityType* parent = const_cast<EntityType*>(this);
            EntityType::PropertyInfo* propertyInfo = nullptr;
            if (propertyIndex <= 0)
            {
                if (i < TotalLocalProperties)
                {
                    do
                    {
                        parent = parent->Parent;
                    } while (i < parent->TotalLocalProperties);
                }

                propertyInfo = &(parent->LocalPropertiesList[i - parent->TotalLocalProperties]);
            }
            else
            {
                if (propertyIndex < TotalGlobalProperties)
                {
                    do
                    {
                        parent = parent->Parent;
                    } while (i < parent->TotalGlobalProperties);
                }

                propertyInfo = &(parent->GlobalPropertiesList[propertyIndex - parent->TotalGlobalProperties]);
            }

            uint8_t getterResult[4] = {};
            propertyInfo->ReturnType->CallGetterFunction(node, propertyInfo->Getter, propertyInfo->_fC, propertyInfo->_f10, propertyInfo->_f14, getterResult);
            node->StorePropertyData(i, (uint32_t*)getterResult, propertyInfo->ReturnType);
        }
    }

    if (Script)
        Script->SaveNodeProperties(node);
}

//  GetPropertyAdjustedValue ?
const uint32_t EntityType::_86CAC0(const uint16_t propertyIndex) const
{
    const auto propertiesMappings = IsBaseEntity ? Parent->PropertiesMappings : PropertiesMappings;
    const auto mappedPropertyIndex = propertiesMappings.find(propertyIndex);
    if (mappedPropertyIndex != propertiesMappings.cend())
        return mappedPropertyIndex->first;

    const uint32_t localPropertiesTotal = IsBaseEntity ? Parent->LocalPropertiesList.size() + Parent->TotalLocalProperties : LocalPropertiesList.size() + TotalLocalProperties;
    return localPropertiesTotal + Script->GetPropertyValueByIndex(propertyIndex);
}

//  Port guard: a node's script-entity link (or one of its Parent links)
//  can point at freed memory that was reused for other data (observed:
//  a texture-path String during the first mission load). Registry
//  membership is checked by pointer comparison only, before any field
//  is read from the candidate.
bool EntityType::IsLiveType(const EntityType* type)
{
    if (!type || (uintptr_t)type < 0x1000000 || ((uintptr_t)type & 3) != 0)
        return false;
    for (DataType* registered : TypesList)
        if (static_cast<EntityType*>(registered) == type)
            return true;
    return false;
}

Entity* EntityType::IsParentOf(EntityType* ett, Entity* ent)
{
    if (!ent)
        return nullptr;

    if (!ent->m_ScriptEntity)
        return nullptr;

    EntityType* entscript = ent->m_ScriptEntity;
    //  Port guard: a stale Parent chain (observed after mission
    //  teardown freed/reused type objects) must not walk forever
    //  or dereference a garbage intermediate link. Real type
    //  hierarchies are shallow; bound the walk.
    for (int walkGuard = 0; ett != entscript && walkGuard < 64; ++walkGuard)
    {
        if (!IsLiveType(entscript))
        {
            static bool logged = false;
            if (!logged)
            {
                logged = true;
                LogDump::LogA("IsParentOf: unregistered type link %p on node %p (skipped)\n",
                              (void*)entscript, (void*)ent);
            }
            return nullptr;
        }
        entscript = entscript->Parent;
        if (!entscript)
            return nullptr;
    }
    if (ett != entscript)
        return nullptr;

    return ent;
}
