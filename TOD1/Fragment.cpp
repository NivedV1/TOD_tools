#include "Fragment.h"
#include "AssetManager.h"
#include "Node.h"

Fragment::Fragment(Node* owner)
{
    MESSAGE_CLASS_CREATED(Fragment);

    m_UniqueId = {};
    m_Owner = owner;
    m_Name = nullptr;
}

void Fragment::SetFragmentName(const char* fragmentname)
{
    if (m_Name)
        delete[] m_Name;

    m_Name = new char[strlen(fragmentname) + 1];
    strcpy(m_Name, fragmentname);
}


void Fragment::LoadResourceFile(const char* fname)
{
    m_FragmentRes = AssetLoader(fname);
}

void Fragment::ApplyFragment() const
{
    if (static const bool fragmentTrace = std::getenv("TOD_FRAGMENT_TRACE") != nullptr; fragmentTrace)
    {
        FragmentAsset* asset = m_FragmentRes.GetAsset<FragmentAsset>();
        LogDump::LogA("[fragtrace] ApplyFragment name='%s' asset=%p timestamp=%u FragmentData=%p\n",
                      m_Name ? m_Name : "(immediate)", (void*)asset,
                      asset ? asset->m_ResourceTimestamp : 0u,
                      asset ? (void*)asset->FragmentData : nullptr);
    }

    if (m_FragmentRes && m_FragmentRes.GetAsset<FragmentAsset>()->m_ResourceTimestamp)
    {
        g_AssetManager->AddLoadedAssetName(m_FragmentRes.GetAsset<FragmentAsset>()->m_ResourcePath);
        //  @87F190: the binary passes the raw EntityId word shifted right
        //  by 8 ([owner+0x14] >> 8 there), preserving BlockId in bits
        //  15..17, not the 15-bit Id field alone. REA could not be
        //  re-queried in this session (Ghidra startup timeout), so this
        //  follows the EntityId bitfield layout in Entity.h instead of
        //  any pseudocode. The consumer masks only Id/BlockId fields.
        const uint32_t ownerIdShifted = *reinterpret_cast<const uint32_t*>(&m_Owner->m_Id) >> 8;
        m_FragmentRes.GetAsset<FragmentAsset>()->ApplyFragmentResource((int32_t)ownerIdShifted, true);
        g_AssetManager->m_LoadedAssetsNames.pop_back();
    }
}