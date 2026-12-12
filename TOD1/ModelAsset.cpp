#include "ModelAsset.h"
#include "AssetManager.h"
#include "SkinnedMeshBuffer.h"
#include "Mesh.h"
#include "GfxInternal.h"

#ifdef PLATFORM_LINUX
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <new>
#include <string>
#include <utility>
#include <vector>
#include "MeshBuffer_Dx9.h"

namespace
{
    //  Port-side lazy texture resolution paths, keyed by
    //  (owning ModelAsset, TextureSet index): LoadTexture runs
    //  while the block's texture assets may not be instantiated
    //  yet (LoadNativeResource returns null for block-resident
    //  resources), leaving m_TextureResource null. Native
    //  resolves the pending instance at draw time; here
    //  GetPivotMeshTexture retries FindLoadedAsset by the path
    //  recorded at LoadTexture time and caches the result.
    std::map<std::pair<const ModelAsset*, unsigned int>, String> s_TextureFallbackPaths;
    size_t ModelRecordEnd(const ModelAsset* asset)
    {
        const auto* base = reinterpret_cast<const uint8_t*>(asset);
        size_t end = sizeof(ModelAsset);

        const auto* path = asset->m_ResourcePath;
        const uintptr_t pathAddress = reinterpret_cast<uintptr_t>(path);
        const uintptr_t baseAddress = reinterpret_cast<uintptr_t>(base);
        if (path && pathAddress >= baseAddress && pathAddress - baseAddress < kMaxAssetRecordOffset)
            end = std::max(end, static_cast<size_t>(pathAddress - baseAddress) +
                                     strnlen(path, kMaxAssetRecordOffset) + 1);

        const auto relativeTarget = [base](const size_t fieldOffset) -> size_t
        {
            int32_t relative = 0;
            std::memcpy(&relative, base + fieldOffset, sizeof(relative));
            if (!relative || relative == INT32_MIN)
                return 0;

            const int64_t target = static_cast<int64_t>(fieldOffset) + relative;
            return target > 0 && target < kMaxAssetRecordOffset ? static_cast<size_t>(target) : 0;
        };

        // Source-derived from AssetBlockReader::CompiledModelAsset::SkipSpecificData.
        const size_t field54 = relativeTarget(0x54);
        const size_t field58 = relativeTarget(0x58);
        if (field58 > field54)
        {
            uint32_t tailSize = 0;
            std::memcpy(&tailSize, base + field58, sizeof(tailSize));
            if (tailSize <= kMaxAssetRecordOffset && field58 + tailSize <= kMaxAssetRecordOffset)
                end = std::max(end, field58 + tailSize);
        }
        else
        {
            end = std::max(end, field54);
        }

        return end;
    }

    //  Compiled model record layout (restools/AssetBlockReader.h
    //  CompiledModelAsset; the sibling port's ModelAsset::ApplyAssetData
    //  @0x857960 walk, PORT_NOTES section 48). All list/string links are
    //  self-relative int32 fields: target = field address + value.
    //  Header: +0x20 texture-reference list (ptr, count +0x24; entries are
    //  8-byte TextureReference {TextureAsset* slot, Name}), +0x30 pivot list
    //  (ptr, count +0x34; pivots are 0x7C bytes), +0x40 phys-attachments
    //  pointer, +0x44 bounding radius (vec4), +0x5C phys lists total (u8).
    //  Pivot: +0x00 position (vec3), +0x0C orientation (vec4), +0x1C name,
    //  +0x20 field_20, +0x24 skinned list (ptr, count +0x28; entries 0x3C),
    //  +0x34 surface properties, +0x44 field_44 pointer, +0x48 faces to
    //  split, +0x58 parent index, then scalars to +0x78.
    //  Skinned mesh: +0x00 MeshBuffer ptr, +0x04 Mesh ptr, +0x08 texture
    //  references list (ptr, count +0x0C), +0x18 texture sets list
    //  (ptr, count +0x1C), +0x28 env-map coefficients (ptr, count +0x2C),
    //  +0x38 flags.
    //  MeshBuffer sub-record (restools CompiledModelAsset::MeshBuffer):
    //  +0x00 BaseMesh ptr, +0x0C VertexBuffer ptr, +0x10 IndexBuffer ptr.
    //  VertexBuffer: count +0x00, FVF +0x08, length +0x0C, buffer ptr
    //  +0x10, stride (u16) +0x14, FVFIndex +0x18. IndexBuffer: count +0x00,
    //  primitive-type index +0x04, primitive type +0x08, buffer ptr +0x0C
    //  (16-bit indices). In compiled files both BaseMesh pointers
    //  (skinned +0x04 and MeshBuffer +0x00) are null: the vertex/index
    //  buffers are the only serialized geometry (verified over all 337
    //  skinned meshes of overdose.main; see BuildRecordMesh).
    //  The Linux engine object's std::vector members are 12 bytes while the
    //  file lists carry ptr+count+2 spare words (16 bytes), so engine and
    //  record offsets diverge after the first list (measured with the
    //  step8 build flags: m_PivotsList at engine +0x2C vs file +0x30).
    //  The parse therefore snapshots every header field it needs and builds
    //  the side tables in heap locals first, then placement-constructs the
    //  engine vectors over the header words. Nothing in the record beyond
    //  the header is written; the block bytes that follow stay intact for
    //  the AssetManager record walk (whose extent is computed before the
    //  commit, in ApplyAssetData).
    struct BlockWindow
    {
        const uint8_t* base;
        size_t         size;

        bool Contains(const void* pointer, size_t bytes) const
        {
            if (!pointer || !base)
                return false;
            const uintptr_t p = reinterpret_cast<uintptr_t>(pointer);
            const uintptr_t begin = reinterpret_cast<uintptr_t>(base);
            return p >= begin && p - begin <= size && bytes <= size - (p - begin);
        }
    };

    const uint8_t* ResolveSelfRelative(const uint8_t* field, const BlockWindow& window)
    {
        int32_t relative = 0;
        if (!window.Contains(field, sizeof(relative)))
            return nullptr;
        std::memcpy(&relative, field, sizeof(relative));
        if (relative <= 0 || static_cast<size_t>(relative) > window.size)
            return nullptr;
        const uint8_t* target = field + relative;
        return window.Contains(target, 1) ? target : nullptr;
    }

    uint32_t ReadU32(const uint8_t* field)
    {
        uint32_t value = 0;
        std::memcpy(&value, field, sizeof(value));
        return value;
    }

    int32_t ReadI32(const uint8_t* field)
    {
        int32_t value = 0;
        std::memcpy(&value, field, sizeof(value));
        return value;
    }

    uint16_t ReadU16(const uint8_t* field)
    {
        uint16_t value = 0;
        std::memcpy(&value, field, sizeof(value));
        return value;
    }

    //  Bounded in-window string read; empty when the pointer does not
    //  resolve or no terminator fits inside the record window.
    std::string ReadRecordString(const uint8_t* str, const BlockWindow& window)
    {
        if (!window.Contains(str, 1))
            return {};
        const size_t remaining = window.size - static_cast<size_t>(str - window.base);
        const size_t length = strnlen(reinterpret_cast<const char*>(str), remaining);
        if (length >= remaining)
            return {};
        return std::string(reinterpret_cast<const char*>(str), length);
    }

    char* CopyRecordString(const uint8_t* str, const BlockWindow& window)
    {
        const std::string value = ReadRecordString(str, window);
        char* copy = new char[value.size() + 1];
        std::memcpy(copy, value.c_str(), value.size() + 1);
        return copy;
    }

    bool IsInvisibleTextureName(const std::string& name)
    {
        //  LoadTexture's own rule (ModelAsset.cpp below): an invisible
        //  texture resolves to index -1 and is never added.
        return name.find("nvisible") != std::string::npos ||
               name.find("NVISIBLE") != std::string::npos;
    }

    TextureAsset* ResolveTextureAsset(const std::string& name)
    {
        if (name.empty() || IsInvisibleTextureName(name) || !g_AssetManager)
            return nullptr;
        AssetLoader loader(name.c_str());
        TextureAsset* texture = static_cast<TextureAsset*>(loader.m_AssetPtr);
        if (texture)
            g_AssetManager->IncreaseResourceReferenceCount(texture);
        return texture;
    }

    std::vector<int> ReadIntList(const uint8_t* listField, const uint32_t count, const BlockWindow& window)
    {
        std::vector<int> result;
        const uint8_t* list = ResolveSelfRelative(listField, window);
        if (!list || !count || count > window.size / sizeof(uint32_t) ||
            !window.Contains(list, static_cast<size_t>(count) * sizeof(uint32_t)))
            return result;
        result.reserve(count);
        for (uint32_t i = 0; i < count; ++i)
            result.push_back(static_cast<int>(ReadI32(list + static_cast<size_t>(i) * sizeof(int32_t))));
        return result;
    }

    std::vector<float> ReadFloatList(const uint8_t* listField, const uint32_t count, const BlockWindow& window)
    {
        std::vector<float> result;
        const uint8_t* list = ResolveSelfRelative(listField, window);
        if (!list || !count || count > window.size / sizeof(float) ||
            !window.Contains(list, static_cast<size_t>(count) * sizeof(float)))
            return result;
        result.resize(count);
        std::memcpy(result.data(), list, static_cast<size_t>(count) * sizeof(float));
        return result;
    }

    //  BuildRecordMesh: builds a heap ::Mesh for one skinned-mesh record
    //  from its serialized VertexBuffer/IndexBuffer sub-records, for the
    //  consumers that take a live mesh (MeshBuffer::FillFromMesh via
    //  MeshBuffer_Dx9(SkinnedMeshBuffer*, int) in Cloth::SetModelRes, and
    //  ModelAsset::CalculateBounds). Runs at parse time (ZERO ApplyAssetData
    //  call) over the record window; returns nullptr (geometry stays
    //  deferred for this mesh) when any sub-record fails validation.
    //
    //  Evidence for the layout: restools CompiledModelAsset
    //  MeshBuffer/VertexBuffer/IndexBuffer above, cross-checked against
    //  overdose.main in /tmp/opencode/real_geo_probe2.py (198 models, 337
    //  skinned meshes): skinned+0x04 and MeshBuffer+0x00 BaseMesh pointers
    //  are null in every mesh, so there is no serialized BaseMesh face
    //  list to copy; only the VB/IB pair exists. Every VB there is
    //  declaration 6 (FVF 0x112, stride 32: XYZ|NORMAL|TEX1, 328 meshes)
    //  or 9 (FVF 0x152, stride 36: XYZ|NORMAL|DIFFUSE|TEX1, 9 meshes),
    //  its length field equals count*stride, and every IB is
    //  TRIANGLESTRIP (335) or TRIANGLELIST (2) with all indices below the
    //  vertex count. Declaration 7 (FVF 0x212, stride 40, TEX2) is the
    //  third layout MeshBuffer::FillFromMesh can emit and is accepted;
    //  any other FVF/stride pair is FillFromMesh-unrepresentable and the
    //  mesh is left null rather than approximated.
    //
    //  Deferred sub-fields, precisely: the MeshBuffer+0x44 skin arrays
    //  (per-vertex bone indices/weights that follow the index data in the
    //  file) are not copied - MeshBuffer_Dx9's ctor leaves its skinning
    //  arrays null in this tree and the Linux SWSkin pass is a no-op;
    //  BaseMesh Flags/IsTrianglesList words do not exist in the file
    //  (see above), so HasDiffuse/TexCoordsLevel and the triangles flag
    //  are derived from the VB FVF/stride and the IB primitive type
    //  instead of the undocumented Flags word. ::Mesh's IsBGRColor bit
    //  has no setter (the ctor sets only HasDiffuse/TexCoordsLevel) and
    //  stays whatever the allocator memory holds, as for every other
    //  ctor-created mesh in this tree.
    ::Mesh* BuildRecordMesh(const uint8_t* skinned, const BlockWindow& window)
    {
        const uint8_t* const meshBuffer = ResolveSelfRelative(skinned, window);
        if (!meshBuffer || !window.Contains(meshBuffer, 0x14))
            return nullptr;
        const uint8_t* const vertexBuffer = ResolveSelfRelative(meshBuffer + 0x0C, window);
        const uint8_t* const indexBuffer = ResolveSelfRelative(meshBuffer + 0x10, window);
        if (!vertexBuffer || !window.Contains(vertexBuffer, 0x16) ||
            !indexBuffer || !window.Contains(indexBuffer, 0x10))
            return nullptr;

        const uint32_t vertexCount = ReadU32(vertexBuffer);
        const uint32_t fvf = ReadU32(vertexBuffer + 0x08);
        const uint16_t stride = ReadU16(vertexBuffer + 0x14);
        const uint8_t* const vertices = ResolveSelfRelative(vertexBuffer + 0x10, window);
        if (!vertices || !vertexCount || vertexCount > 2000000 ||
            !window.Contains(vertices, static_cast<size_t>(vertexCount) * stride))
            return nullptr;

        //  VertexDeclarations has 12 entries (VertexBuffer.cpp); only
        //  6/7/9 are layouts FillFromMesh generates (see header comment).
        int declaration = -1;
        for (int i = 0; i < 12; ++i)
        {
            if (VertexBuffer::VertexDeclarations[i].m_FVF == fvf &&
                VertexBuffer::VertexDeclarations[i].m_Stride == stride)
            {
                declaration = i;
                break;
            }
        }
        if (declaration != 6 && declaration != 7 && declaration != 9)
            return nullptr;

        const uint32_t indexCount = ReadU32(indexBuffer);
        const uint32_t primitiveType = ReadU32(indexBuffer + 0x08);
        const uint8_t* const indices = ResolveSelfRelative(indexBuffer + 0x0C, window);
        if (!indices || indexCount < 3 || indexCount > 10000000 ||
            !window.Contains(indices, static_cast<size_t>(indexCount) * sizeof(uint16_t)))
            return nullptr;
        //  D3DPT_TRIANGLELIST=4, D3DPT_TRIANGLESTRIP=5 (the only primitive
        //  types in compiled model files, per the probe above).
        if (primitiveType != 4 && primitiveType != 5)
            return nullptr;
        for (uint32_t i = 0; i < indexCount; ++i)
        {
            if (ReadU16(indices + static_cast<size_t>(i) * sizeof(uint16_t)) >= vertexCount)
                return nullptr;
        }

        const bool hasDiffuse = declaration == 9;
        const char texCoordsLevel = declaration == 7 ? 2 : 1;
        ::Mesh* mesh = new ::Mesh(primitiveType == 4 ? 1u : 0u, hasDiffuse, texCoordsLevel);

        //  Per-vertex layout by declaration (XYZ,NORMAL always first):
        //  6/32: uv+24. 9/36: diffuse dword+24, uv+28. 7/40: uv0+24, uv1+32.
        for (uint32_t i = 0; i < vertexCount; ++i)
        {
            const uint8_t* const vertex = vertices + static_cast<size_t>(i) * stride;
            Vector3f position{};
            Vector3f normal{};
            Vector2f texCoord{};
            std::memcpy(&position, vertex, sizeof(position));
            std::memcpy(&normal, vertex + 12, sizeof(normal));
            const uint8_t* const uv = vertex + (hasDiffuse ? 28 : 24);
            std::memcpy(&texCoord, uv, sizeof(texCoord));
            mesh->AddVertex(i, position, normal, texCoord);
        }
        for (uint32_t i = 0; i < indexCount; ++i)
            mesh->SetVertexIndex(i, ReadU16(indices + static_cast<size_t>(i) * sizeof(uint16_t)));

        //  ::Mesh's public API cannot set the diffuse colour or the
        //  second UV set. Fill them through the faces vector the same
        //  layout cast CalculateBounds already uses to read it (first
        //  member; MeshFace itself is the engine's own struct).
        if (hasDiffuse || declaration == 7)
        {
            std::vector<MeshFace>& faces =
                *reinterpret_cast<std::vector<MeshFace>*>(mesh);
            if (faces.size() == vertexCount)
            {
                for (uint32_t i = 0; i < vertexCount; ++i)
                {
                    const uint8_t* const vertex = vertices + static_cast<size_t>(i) * stride;
                    if (hasDiffuse)
                    {
                        uint32_t color = 0;
                        std::memcpy(&color, vertex + 24, sizeof(color));
                        faces[i].m_Color = {
                            ((color >> 16) & 0xFF) / 255.f,
                            ((color >> 8) & 0xFF) / 255.f,
                            (color & 0xFF) / 255.f,
                            ((color >> 24) & 0xFF) / 255.f,
                        };
                    }
                    if (declaration == 7)
                        std::memcpy(&faces[i].m_TexCoord[1], vertex + 32, sizeof(Vector2f));
                }
            }
        }
        return mesh;
    }

    //  Fills the ModelAsset side tables from the compiled record. Returns
    //  false (record untouched) when the header/pivot array do not validate
    //  against the record window; individual bad sub-lists degrade to
    //  empty/-1 entries instead of aborting the whole model.
    bool ParseModelRecord(ModelAsset* asset, const size_t extent)
    {
        const BlockWindow window{ reinterpret_cast<const uint8_t*>(asset), extent };
        const uint8_t* const base = window.base;

        //  Snapshot the header before anything overwrites it. The pivot
        //  array must validate up front: it is what distinguishes a real
        //  compiled record from a ctor-created placeholder asset, whose
        //  heap object holds live vectors where the header words sit.
        if (!window.Contains(base + 0x30, 8))
            return false;
        const uint32_t pivotCount = ReadU32(base + 0x34);
        if (!pivotCount || pivotCount > 4096 || pivotCount > window.size / 0x7C)
            return false;
        const uint8_t* const pivots = ResolveSelfRelative(base + 0x30, window);
        if (!pivots || !window.Contains(pivots, static_cast<size_t>(pivotCount) * 0x7C))
            return false;

        const uint32_t texRefCount = window.Contains(base + 0x24, 4) ? ReadU32(base + 0x24) : 0;
        Vector4f boundingRadius{};
        if (window.Contains(base + 0x44, sizeof(boundingRadius)))
            std::memcpy(&boundingRadius, base + 0x44, sizeof(boundingRadius));
        const uint8_t physListsTotal = window.Contains(base + 0x5C, 1) ? base[0x5C] : 47;

        //  Top-level texture references, in record order. Order matters:
        //  per-skinned texture-set indices address this table, so an
        //  unresolved (or invisible) entry still occupies its slot.
        std::vector<ModelAsset::TextureSet> textures;
        std::vector<std::string> textureNames;
        if (texRefCount && texRefCount <= 4096 && texRefCount <= window.size / 8)
        {
            const uint8_t* const texRefs = ResolveSelfRelative(base + 0x20, window);
            if (texRefs && window.Contains(texRefs, static_cast<size_t>(texRefCount) * 8))
            {
                textures.reserve(texRefCount);
                textureNames.reserve(texRefCount);
                for (uint32_t t = 0; t < texRefCount; ++t)
                {
                    const uint8_t* const entry = texRefs + static_cast<size_t>(t) * 8;
                    std::string name = ReadRecordString(ResolveSelfRelative(entry + 4, window), window);
                    textures.push_back({ ResolveTextureAsset(name), 0, name });
                    textureNames.push_back(std::move(name));
                }
            }
        }

        std::vector<ModelAsset::Mesh> parsedPivots;
        parsedPivots.reserve(pivotCount);
        for (uint32_t p = 0; p < pivotCount; ++p)
        {
            const uint8_t* const pivot = pivots + static_cast<size_t>(p) * 0x7C;
            ModelAsset::Mesh mesh;
            std::memcpy(&mesh.m_Position, pivot, sizeof(mesh.m_Position));
            std::memcpy(&mesh.m_Orientation, pivot + 0x0C, sizeof(mesh.m_Orientation));
            mesh.m_Name = CopyRecordString(ResolveSelfRelative(pivot + 0x1C, window), window);
            mesh.field_20 = CopyRecordString(ResolveSelfRelative(pivot + 0x20, window), window);
            mesh.m_SurfaceProperties = ReadIntList(pivot + 0x34,
                                                   window.Contains(pivot + 0x38, 4) ? ReadU32(pivot + 0x38) : 0,
                                                   window);
            mesh.m_FacesToSplit = ReadIntList(pivot + 0x48,
                                              window.Contains(pivot + 0x4C, 4) ? ReadU32(pivot + 0x4C) : 0,
                                              window);
            //  field_44 (engine vector<int>*): the record carries a bare
            //  int32* at +0x44 with no adjacent count, so its length and
            //  semantics cannot be recovered from the layout documents.
            //  Left null (the ctor default); no port consumer reads it.
            mesh.field_44 = nullptr;

            const int32_t parentIndex = ReadI32(pivot + 0x58);
            mesh.m_ParentIndex = (parentIndex >= 0 && static_cast<uint32_t>(parentIndex) < pivotCount)
                                     ? parentIndex
                                     : -1;
            mesh.field_5C = ReadI32(pivot + 0x5C);
            mesh.field_60 = ReadI32(pivot + 0x60);
            std::memcpy(&mesh.field_64, pivot + 0x64, sizeof(mesh.field_64));
            std::memcpy(&mesh.field_68, pivot + 0x68, sizeof(mesh.field_68));
            std::memcpy(&mesh.field_6C, pivot + 0x6C, sizeof(mesh.field_6C));
            mesh.field_70 = ReadI32(pivot + 0x70);
            mesh.field_74 = ReadI32(pivot + 0x74);
            mesh.field_78 = ReadI32(pivot + 0x78);

            const uint32_t skinnedCount = window.Contains(pivot + 0x28, 4) ? ReadU32(pivot + 0x28) : 0;
            if (skinnedCount && skinnedCount <= 4096 && skinnedCount <= window.size / 0x3C)
            {
                const uint8_t* const skinnedList = ResolveSelfRelative(pivot + 0x24, window);
                if (skinnedList && window.Contains(skinnedList, static_cast<size_t>(skinnedCount) * 0x3C))
                {
                    for (uint32_t s = 0; s < skinnedCount; ++s)
                    {
                        const uint8_t* const skinned = skinnedList + static_cast<size_t>(s) * 0x3C;
                        SkinnedMeshBuffer* skinnedMesh = new SkinnedMeshBuffer();
                        //  Skinned geometry: build the heap ::Mesh from the
                        //  record's VertexBuffer/IndexBuffer (see
                        //  BuildRecordMesh; the BaseMesh pointer at +0x04
                        //  is null in compiled files). Null (not the ctor's
                        //  (Mesh*)1 sentinel) when the sub-records do not
                        //  validate, so CalculateBounds skips the mesh
                        //  instead of dereferencing address 1; Cloth's
                        //  MeshBuffer_Dx9 path still needs a valid mesh
                        //  and remains the known consumer risk for any
                        //  mesh BuildRecordMesh rejects. With a mesh in
                        //  place, also build m_MeshBuffer through the
                        //  existing MeshBuffer_Dx9(SkinnedMeshBuffer*, int)
                        //  ctor (the one Cloth uses), gated on the VB/IB
                        //  registries existing - they are created at
                        //  engine init, before block loading; without them
                        //  VertexBuffer/IndexBuffer ctors would deref null
                        //  maps, so the buffer stays null (no current
                        //  consumer reads it) while m_Mesh still serves
                        //  CalculateBounds and a later Cloth construction.
                        skinnedMesh->m_Mesh = BuildRecordMesh(skinned, window);
                        skinnedMesh->m_MeshBuffer = nullptr;
                        if (skinnedMesh->m_Mesh && VertexBuffer::VertexBufferMap &&
                            IndexBuffer::IndexBufferMap)
                            skinnedMesh->m_MeshBuffer = new MeshBuffer_Dx9(skinnedMesh, 1);

                        //  Texture references (+0x08): TextureReference
                        //  entries whose Name resolves against the
                        //  top-level table (appended when absent).
                        //  Consumers only take this vector's size
                        //  (Model::GetNumberOfTextureSets), so every
                        //  entry pushes, with -1 for invisible/unreadable.
                        const uint32_t refCount = window.Contains(skinned + 0x0C, 4) ? ReadU32(skinned + 0x0C) : 0;
                        if (refCount && refCount <= 4096 && refCount <= window.size / 8)
                        {
                            const uint8_t* const refs = ResolveSelfRelative(skinned + 0x08, window);
                            if (refs && window.Contains(refs, static_cast<size_t>(refCount) * 8))
                            {
                                for (uint32_t r = 0; r < refCount; ++r)
                                {
                                    const uint8_t* const entry = refs + static_cast<size_t>(r) * 8;
                                    const std::string name = ReadRecordString(ResolveSelfRelative(entry + 4, window), window);
                                    int index = -1;
                                    if (name.empty())
                                    {
                                        //  Empty-name entries carry a direct table index
                                        //  in word 0 (observed live: sequential index
                                        //  pairs (0,1),(2,3),(4,5) with no string at +4).
                                        const int32_t directIndex = ReadI32(entry);
                                        if (directIndex >= 0 && static_cast<size_t>(directIndex) < textures.size())
                                            index = directIndex;
                                    }
                                    else if (!IsInvisibleTextureName(name))
                                    {
                                        const auto it = std::find(textureNames.begin(), textureNames.end(), name);
                                        if (it != textureNames.end())
                                            index = static_cast<int>(it - textureNames.begin());
                                        else if (textures.size() < 4096)
                                        {
                                            textures.push_back({ ResolveTextureAsset(name), 0, name });
                                            textureNames.push_back(name);
                                            index = static_cast<int>(textures.size() - 1);
                                        }
                                    }
                                    skinnedMesh->m_TextureReferences.push_back({ index });
                                }
                            }
                        }

                        //  Texture sets (+0x18): uint32 indices into
                        //  m_TextureResources. Out-of-range values become
                        //  -1, which GetPivotMeshTexture already treats
                        //  as "no texture".
                        const uint32_t setCount = window.Contains(skinned + 0x1C, 4) ? ReadU32(skinned + 0x1C) : 0;
                        if (setCount && setCount <= 4096 && setCount <= window.size / sizeof(uint32_t))
                        {
                            const uint8_t* const sets = ResolveSelfRelative(skinned + 0x18, window);
                            if (sets && window.Contains(sets, static_cast<size_t>(setCount) * sizeof(uint32_t)))
                            {
                                for (uint32_t t = 0; t < setCount; ++t)
                                {
                                    const int32_t raw = ReadI32(sets + static_cast<size_t>(t) * sizeof(int32_t));
                                    const bool valid = raw >= 0 && static_cast<size_t>(raw) < textures.size();
                                    skinnedMesh->m_TextureSets.push_back(valid ? raw : -1);
                                }
                            }
                        }

                        skinnedMesh->m_EnvMapCoefficients = ReadFloatList(skinned + 0x28,
                            window.Contains(skinned + 0x2C, 4) ? ReadU32(skinned + 0x2C) : 0, window);
                        //  Skinned Flags at +0x38 stay at the ctor defaults:
                        //  the file word's bit semantics are undocumented
                        //  and no port consumer reads them.

                        mesh.m_SkinnedMeshesList.push_back(skinnedMesh);
                    }
                }
            }

            parsedPivots.push_back(std::move(mesh));
        }

        //  Commit: placement-construct the engine vectors over the header
        //  words (their previous contents were raw record bytes, never
        //  live objects, so no destructor runs on them). The phys
        //  attachment vector is a fresh heap object (the file's +0x40
        //  uint32* has no adjacent count; its contents are deferred) so
        //  Character::Instantiate's AddPhysAttachmentRef path operates on
        //  a real vector. field_54/field_58 return to their ctor values:
        //  the file words are record-relative quad-tree tail pointers,
        //  which this port never fixes up (see _856E60). Side tables are
        //  leaked at teardown for record-cast assets (Asset::Destroy
        //  skips derived dtors for assets whose ctor never ran), matching
        //  the existing CtorCreatedAssets policy in BaseAsset.cpp.
        new (&asset->m_TextureResources) std::vector<ModelAsset::TextureSet>(std::move(textures));
        new (&asset->m_PivotsList) std::vector<ModelAsset::Mesh>(std::move(parsedPivots));
        asset->m_PhysAttachmentsList = new std::vector<ModelAsset::PhysAttachmentRef>();
        asset->m_BoundingRadius = boundingRadius;
        asset->field_54 = nullptr;
        asset->field_58 = (int*)1;
        asset->m_PhysAttachmentsListsTotal = physListsTotal;
        return true;
    }
}
#endif

AssetInstance* ModelAsset::Instance;

int ModelAsset::PivotIndexByName(const char* const pivotname) const
{
    if (m_PivotsList.size() <= 0)
        return -1;

    for (unsigned int i = 0; i < m_PivotsList.size(); ++i)
        if (m_PivotsList[i].m_Name && _stricmp(m_PivotsList[i].m_Name, pivotname) == NULL)
            return i;

    return -1;
}

void ModelAsset::GetPivotMatrix(DirectX::XMMATRIX& outMat, const int pivotIndex) const
{
    //  @8543F0: the entry is a hot-patch thunk into .securom; its first six
    //  bytes ('sub esp, 0x11c') were overwritten and the body follows at
    //  0x8543F6. The body builds the pivot transform from the pivot's
    //  orientation quaternion and position, the position going into the
    //  translation row. It then re-enters itself for Mesh::field_64, but the
    //  re-entered pass does not change the returned matrix.
    if (pivotIndex < 0)
    {
        outMat = DirectX::XMMatrixIdentity();
        return;
    }

    const Mesh& pivot = m_PivotsList[pivotIndex];
    const DirectX::XMVECTOR quat = DirectX::XMVectorSet(
        pivot.m_Orientation.x, pivot.m_Orientation.y,
        pivot.m_Orientation.z, pivot.m_Orientation.w);

    //  The former (I + transpose(R)) * 0.5 form collapses to a
    //  singular matrix for 180-degree pivots (diag(0,0,1) for a
    //  z-flip quaternion, observed live), flattening every such
    //  model; the native body (@8543F6) builds the rotation
    //  directly from the quaternion components.
    outMat = DirectX::XMMatrixRotationQuaternion(quat);
    outMat.r[3] = DirectX::XMVectorSet(pivot.m_Position.x, pivot.m_Position.y, pivot.m_Position.z, 1.f);
}

Vector4f& ModelAsset::GetBoundingRadius(Vector4f& outBoundings) const
{
    outBoundings = m_BoundingRadius;
    return outBoundings;
}

void ModelAsset::CalculateBounds()
{
    //  @855FA0: transform every face position of every skinned mesh with its
    //  pivot matrix, then keep the bounding box centre and the largest
    //  distance from that centre as the bounding sphere radius.
    const auto visitFacePositions = [this](auto&& visitor)
    {
        DirectX::XMMATRIX pivotMatrix;
        for (unsigned int pivotIndex = 0; pivotIndex < m_PivotsList.size(); ++pivotIndex)
        {
            const Mesh& pivot = m_PivotsList[pivotIndex];
            GetPivotMatrix(pivotMatrix, (int)pivotIndex);

            for (unsigned int skinnedMeshIndex = 0; skinnedMeshIndex < pivot.m_SkinnedMeshesList.size(); ++skinnedMeshIndex)
            {
                const SkinnedMeshBuffer* skinnedMesh = pivot.m_SkinnedMeshesList[skinnedMeshIndex];
                if (!skinnedMesh || !skinnedMesh->m_Mesh)
                    continue;

                const ::Mesh* mesh = skinnedMesh->m_Mesh;
                //  Mesh::m_FacesList is protected and has no public face-count
                //  accessor; it is the first member, so index it by layout.
                const std::vector<MeshFace>& faces = *reinterpret_cast<const std::vector<MeshFace>*>(mesh);
                for (unsigned int faceIndex = 0; faceIndex < faces.size(); ++faceIndex)
                {
                    Vector4f facePosition;
                    mesh->GetFacePositionByIndex(facePosition, faceIndex);

                    visitor(DirectX::XMVector3Transform(
                        DirectX::XMVectorSet(facePosition.x, facePosition.y, facePosition.z, facePosition.a),
                        pivotMatrix));
                }
            }
        }
    };

    Vector4f minBounds = { FLT_MAX, FLT_MAX, FLT_MAX, 0.f };
    Vector4f maxBounds = { -FLT_MAX, -FLT_MAX, -FLT_MAX, 0.f };
    visitFacePositions([&minBounds, &maxBounds](DirectX::FXMVECTOR transformed)
    {
        DirectX::XMFLOAT4 position;
        DirectX::XMStoreFloat4(&position, transformed);

        if (position.x < minBounds.x) minBounds.x = position.x;
        if (position.y < minBounds.y) minBounds.y = position.y;
        if (position.z < minBounds.z) minBounds.z = position.z;
        if (position.x > maxBounds.x) maxBounds.x = position.x;
        if (position.y > maxBounds.y) maxBounds.y = position.y;
        if (position.z > maxBounds.z) maxBounds.z = position.z;
    });

    const Vector4f center =
    {
        minBounds.x + (maxBounds.x - minBounds.x) * 0.5f,
        minBounds.y + (maxBounds.y - minBounds.y) * 0.5f,
        minBounds.z + (maxBounds.z - minBounds.z) * 0.5f,
        0.f
    };

    float maxDistanceSquared = 0.f;
    visitFacePositions([&center, &maxDistanceSquared](DirectX::FXMVECTOR transformed)
    {
        DirectX::XMFLOAT4 position;
        DirectX::XMStoreFloat4(&position, transformed);

        const float dx = position.x - center.x;
        const float dy = position.y - center.y;
        const float dz = position.z - center.z;
        const float distanceSquared = dx * dx + dy * dy + dz * dz;
        if (distanceSquared > maxDistanceSquared)
            maxDistanceSquared = distanceSquared;
    });

    m_BoundingRadius = { center.x, center.y, center.z, sqrtf(maxDistanceSquared) };
}

void ModelAsset::AddPhysAttachmentRef(const int listIndex, const int physAttachmentIndex)
{
    if (physAttachmentIndex == -1)
        return;

    auto& attlist = *m_PhysAttachmentsList;

    attlist.resize(listIndex + 1);
    if (!attlist[listIndex].m_Attachments.size())
        attlist[listIndex].m_Attachments.resize(64);

    if (m_PivotsList[physAttachmentIndex].m_ParentIndex != -1)
        AddPhysAttachmentRef(listIndex, m_PivotsList[physAttachmentIndex].m_ParentIndex);
    attlist[listIndex].m_Attachments[physAttachmentIndex] = 1;
}

Texture* ModelAsset::GetPivotMeshTexture(const unsigned int pivotIndex, const unsigned int skinnedMeshIndex, const unsigned int textureSetIndex) const
{
    //  Bounds/null guards: record-parsed texture slots can hold a null
    //  TextureAsset* when the named texture record had not been
    //  instantiated yet at parse time (AssetLoader then returns null);
    //  previously this dereferenced it unchecked.
    if (pivotIndex >= m_PivotsList.size())
        return nullptr;
    const auto& skinnedMeshes = m_PivotsList[pivotIndex].m_SkinnedMeshesList;
    if (skinnedMeshIndex >= skinnedMeshes.size() || !skinnedMeshes[skinnedMeshIndex])
        return nullptr;
    const SkinnedMeshBuffer* skMesh = skinnedMeshes[skinnedMeshIndex];

    //  Texture-set indices normally come from the +0x18 sets
    //  list; when that list parsed empty (record layout puts the
    //  per-set indices in the +0x08 references instead --
    //  observed live: sets=0 refs=1), fall back to the
    //  references' table indices, which GetNumberOfTextureSets
    //  also counts.
    int textureIndex;
    if (textureSetIndex < skMesh->m_TextureSets.size())
        textureIndex = skMesh->m_TextureSets[textureSetIndex];
    else if (textureSetIndex < skMesh->m_TextureReferences.size())
        textureIndex = skMesh->m_TextureReferences[textureSetIndex].m_Index;
    else
        return nullptr;
    if (textureIndex < 0 || static_cast<size_t>(textureIndex) >= m_TextureResources.size())
        return nullptr;

    TextureAsset* textureResource = m_TextureResources[textureIndex].m_TextureResource;
    if (!textureResource || !textureResource->m_Texture_1)
    {
        //  Lazy resolve (see s_TextureFallbackPaths): the block
        //  texture asset has been instantiated since LoadTexture
        //  cached null; find it by recorded path and cache it.
        const auto fallback = s_TextureFallbackPaths.find({ this, textureIndex });
        if (fallback != s_TextureFallbackPaths.end())
        {
            if (Asset* found = g_AssetManager->FindLoadedAsset(fallback->second.m_Str))
            {
                textureResource = (TextureAsset*)found;
                const_cast<ModelAsset*>(this)->m_TextureResources[textureIndex].m_TextureResource = textureResource;
                g_AssetManager->IncreaseResourceReferenceCount(found);
            }
        }
        //  The parse-time AssetLoader twin may shadow the applied
        //  block instance in the loaded list (duplicate instances
        //  for one resource path, only one of them applied);
        //  prefer any loaded instance whose texture was created.
        TextureSet& slot = const_cast<TextureSet&>(m_TextureResources[textureIndex]);
        if ((!textureResource || !textureResource->m_Texture_1) && !slot.m_Name.empty())
        {
            for (Asset* candidate : g_AssetManager->m_ResourcesInstancesList)
            {
                if (!candidate || !candidate->m_ResourcePath)
                    continue;
                if (strcasecmp(candidate->m_ResourcePath, slot.m_Name.c_str()) != 0)
                    continue;
                TextureAsset* texAsset = static_cast<TextureAsset*>(candidate);
                if (texAsset->m_Texture_1)
                {
                    slot.m_TextureResource = texAsset;
                    textureResource = texAsset;
                    break;
                }
            }
        }
    }
    return textureResource ? textureResource->m_Texture_1 : nullptr;
}

const float ModelAsset::GetPivotMeshEnvMapCoefficient(const unsigned int pivotIndex, const unsigned int skinnedMeshIndex, const unsigned int textureSetIndex) const
{
    if (pivotIndex >= m_PivotsList.size())
        return 0.5f;
    const auto& skinnedMeshes = m_PivotsList[pivotIndex].m_SkinnedMeshesList;
    if (skinnedMeshIndex >= skinnedMeshes.size() || !skinnedMeshes[skinnedMeshIndex])
        return 0.5f;
    const SkinnedMeshBuffer* skMesh = skinnedMeshes[skinnedMeshIndex];
    if (textureSetIndex >= skMesh->m_EnvMapCoefficients.size())
        return 0.5f;
    else
        return skMesh->m_EnvMapCoefficients[textureSetIndex];
}

void ModelAsset::CreateInstance()
{
    Instance = new AssetInstance("modelres", (CREATOR)Create);

    Instance->m_FileExtensions.push_back("model");
    Instance->SetAlignment(16, 1);
    Instance->SetAlignment(16, 2);
    Instance->SetAlignment(16, 0);
}

ModelAsset* ModelAsset::Create()
{
    return new ModelAsset;
}

ModelAsset::ModelAsset() : Asset(false)
{
    MESSAGE_CLASS_CREATED(ModelAsset);

    m_PhysAttachmentsList = 0;
    field_54 = 0;
    field_58 = (int*)1;
    m_BoundingRadius = {};
    SetReferenceCount(1);
    m_PhysAttachmentsListsTotal = 47;
}

int ModelAsset::LoadTexture(const char* const texname)
{
    String fname;
    FileBuffer::ExtractFileName(fname, texname);

    if (strstr(fname.m_Str, "nvisible") || strstr(fname.m_Str, "NVISIBLE"))
        return -1;

    String respath;
    String existrespath;
    unsigned int i = 0;
    g_AssetManager->GetResourcePath(respath, texname);
    if (m_TextureResources.size())
    {
        while (true)
        {
            g_AssetManager->GetResourcePath(existrespath, m_TextureResources[i].m_TextureResource->m_ResourcePath);
            if (strncmp(existrespath.m_Str, respath.m_Str, existrespath.m_Length) == NULL)
                return i;
        }
    }

    AssetLoader assload(texname);
    m_TextureResources.push_back(
        { (TextureAsset*)assload.m_AssetPtr, 0, texname ? texname : "" }
    );
    if (!assload.m_AssetPtr)
        s_TextureFallbackPaths[{ this, (unsigned int)(m_TextureResources.size() - 1) }] = respath;
    g_AssetManager->IncreaseResourceReferenceCount(assload.m_AssetPtr); //  NOTE: why? destructor will set this value back.

    return m_TextureResources.size() - 1;
}

AssetInstance* ModelAsset::GetInstancePtr() const
{
    return Instance;
}

void ModelAsset::ApplyAssetData(CompiledAssetInfo* assetInfoPtr)
{
#ifdef PLATFORM_LINUX
    //  Asset::Instantiate calls this with the THREE info first and
    //  AssetManager::LoadResourceBlock then calls it once more with a
    //  ZERO info to size the record; the later FOUR call from
    //  InstantiateAssetsAndClearAssetsList is a no-op here. Parsing is
    //  therefore gated to the ZERO call (as the extent computation
    //  already was): the extent must be read from the pristine record
    //  header before the parse placement-constructs the engine vectors
    //  over it, and the ZERO call is the single parse point for
    //  block-loaded models in this flow.
    if (assetInfoPtr && assetInfoPtr->AssetType == CompiledAssetInfo::tAssetType::ZERO)
    {
        const size_t extent = ModelRecordEnd(this);
        const unsigned int alignment = AssetInstance::AssetAlignment[0]
                                           ? AssetInstance::AssetAlignment[0]
                                           : 16;
        const size_t alignedExtent = (extent + alignment - 1) & ~(alignment - 1);
        assetInfoPtr->InstanceDataSize = std::max(assetInfoPtr->InstanceDataSize,
                                                  static_cast<int>(alignedExtent));

        ParseModelRecord(this, extent);
    }
#else
    (void)assetInfoPtr;
#endif
}

char ModelAsset::SetResourcePlaceholder()
{
    Mesh mesh;
    SkinnedMeshBuffer skinnedmeshbuffer;

    skinnedmeshbuffer.m_Mesh = g_GfxInternal->m_Mesh;
    skinnedmeshbuffer.m_MeshBuffer = g_GfxInternal->m_MeshBuffer;

    skinnedmeshbuffer.m_TextureReferences.push_back(
        { LoadTexture("pinkyellowcheckers.bmp") }
    );

    mesh.m_SkinnedMeshesList.push_back(&skinnedmeshbuffer);
    m_PivotsList.push_back(mesh);

    CalculateBounds();

    return 1;
}

void ModelAsset::_856E60()
{
    //  @856E60: SecuROM hot-patch thunk (`jmp *[0x12AFD6C]`, slot in
    //  .securom -> @1315830). Re-checked against the complete reference image:
    //  the six entry bytes are still patched, but the .securom dispatcher
    //  resolves to a relocated plaintext body at @858840 (verified by
    //  emulating the dispatcher; the same method lands on the documented
    //  GetPivotMatrix continuation @8543F6). That body releases the
    //  auxiliary-quad-tree reference held by field_54: the tagged pointer's
    //  payload owns a heap node-index holder at +0x10; the node and its four
    //  child nodes go back to the AuxQuadTreeNodes pool (@A3BE38, free list
    //  @A11064), the holder is released via @4778D0, the slot is cleared and
    //  the pool's allocated counter (@A3BE44) is decremented.
    //
    //  This is not applied here: the port only reads field_54 as a
    //  record-relative offset (ModelRecordEnd) and never fixes it up into a
    //  tagged resource pointer, it does not model the per-node pool free list
    //  (Scene::ReleaseQuadTrees deletes the pool wholesale), and nothing
    //  allocates individual auxiliary nodes. Dereferencing field_54 would be
    //  unsafe, so the release has no port equivalent.
}

void ModelAsset::_856830()
{
    //  REA: 0x856830 (FUN_00856830; plaintext body, not a thunk). Observed:
    //  gated on the tagged field_54 pool pointer ((field_54 & ~3) != 0), its
    //  +0x10 slot being empty and the global @A3DCE8 flag; it then derives a
    //  bounding sphere over the pivots (FUN_00854130 per pivot), allocates the
    //  pool node via the tagged allocator (@8591A0 through the @A3AFC0 vtable,
    //  gated on @A3AFBC) and builds per-mesh quad-tree entries through
    //  vtable+0xC calls and FUN_00859310(mesh, centre, radii).
    //
    //  This is not applied here: the port only reads field_54 as a
    //  record-relative offset (ModelRecordEnd) and never fixes it up into a
    //  tagged resource pointer, it does not model the per-asset quad-tree
    //  pool or the @8591A0/@859310 allocator pair (the same limitation as
    //  _856E60 below), and dereferencing field_54 would be unsafe. The
    //  rebuild has no port equivalent until that pool exists.
}

ModelAsset::Mesh::Mesh() :
    m_Position{}, m_Orientation{}, m_Name(nullptr), field_20(nullptr),
    field_44(nullptr), m_ParentIndex(0), field_5C(0), field_60(0),
    field_64(0.f), field_68(0.f), field_6C(0.f), field_70(0), field_74(0), field_78(0)
{
    MESSAGE_CLASS_CREATED(Mesh);
}

ModelAsset::Mesh::Mesh(const Mesh& rhs)
{
    MESSAGE_CLASS_CREATED(Mesh);
    *this = rhs;
}

ModelAsset::Mesh::~Mesh()
{
    MESSAGE_CLASS_DESTROYED(Mesh);
    m_SkinnedMeshesList.clear();
    m_SurfaceProperties.clear();
    m_FacesToSplit.clear();
}
