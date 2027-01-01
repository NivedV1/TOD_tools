#pragma once
#include "Globals.h"
#include "FragmentAsset.h"
#include "AssetManager.h"

class Fragment
{
public:
    Node           *m_Owner;
    AssetLoader     m_FragmentRes;
    char           *m_Name;
    Utils::UniqueId m_UniqueId;

public:
    Fragment(class Node* owner); // @87F1E0
    ~Fragment()
    {
        MESSAGE_CLASS_DESTROYED(Fragment);

        //  m_Name is only ever written by SetFragmentName / Folder_'s
        //  UnloadBlocks, both with new char[] (see the FREED-BY note there),
        //  so delete[] is the matching release.
        delete[] m_Name;
        m_Name = nullptr;
    };

    void   SetFragmentName(const char* fragmentname); // @87F090
    void   LoadResourceFile(const char* fname); // @87F130
    void   ApplyFragment() const; // @87F190
};

ASSERT_CLASS_SIZE(Fragment, 24);