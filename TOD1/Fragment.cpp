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

    if (!fragmentname)
    {
        m_Name = nullptr;
        return;
    }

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
        //  by 8 ([owner+0x14] >> 8 there). With the native EntityId layout
        //  (Entity.h: Id at bits 8..27, BlockId at bits 28..30) that yields
        //  the 20-bit Id in bits 0..19 and BlockId in bits 20..22; the
        //  consumer masks only those Id/BlockId fields.
        const uint32_t ownerIdShifted = *reinterpret_cast<const uint32_t*>(&m_Owner->m_Id) >> 8;
        m_FragmentRes.GetAsset<FragmentAsset>()->ApplyFragmentResource((int32_t)ownerIdShifted, true);
        g_AssetManager->m_LoadedAssetsNames.pop_back();
    }
}