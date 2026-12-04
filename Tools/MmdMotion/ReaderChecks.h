#pragma once
#include <Saba/Base/File.h>
#include <Saba/Model/MMD/PMXFile.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <vector>

namespace mmdtool
{
    // Check the file's remaining bytes before upstream readers resize their arrays.
    inline bool Fits(saba::File& file, int64_t count, int64_t minimumBytesPerItem)
    {
        const int64_t offset = file.Tell();
        return offset >= 0 && count >= 0 && count <= (file.GetSize() - offset) / minimumBytesPerItem;
    }

    inline bool ValidHeader(const saba::PMXHeader& header)
    {
        const std::uint8_t widths[] = {header.m_vertexIndexSize, header.m_textureIndexSize,
            header.m_materialIndexSize, header.m_boneIndexSize, header.m_morphIndexSize, header.m_rigidbodyIndexSize};
        for (const std::uint8_t width : widths) { if (width != 1 && width != 2 && width != 4) { return false; } }
        return !std::memcmp(header.m_magic.ToCString(), "PMX ", 4) && (header.m_version == 2.f || header.m_version == 2.1f) &&
            header.m_dataSize == 8 && header.m_encode <= 1 && header.m_addUVNum <= 4;
    }

    inline bool FinishRig(saba::PMXFile& pmx)
    {
        // The skeletal bake only consumes bones and their constraints. Do not instantiate
        // GPU mesh inputs, morphs or Bullet bodies from sections that the clip cannot store.
        pmx.m_vertices.clear();
        pmx.m_faces.clear();
        pmx.m_materials.clear();
        pmx.m_textures.clear();
        const int count = static_cast<int>(pmx.m_bones.size());
        const auto valid = [count](int index) { return index >= 0 && index < count; };
        for (const saba::PMXBone& bone : pmx.m_bones)
        {
            const unsigned flags = static_cast<unsigned>(bone.m_boneFlag);
            if (!std::isfinite(glm::length(bone.m_position)) || (bone.m_parentBoneIndex != -1 && !valid(bone.m_parentBoneIndex)))
            { return false; }
            if (flags & (unsigned(saba::PMXBoneFlags::AppendRotate) | unsigned(saba::PMXBoneFlags::AppendTranslate)))
            {
                if (!valid(bone.m_appendBoneIndex) || !std::isfinite(bone.m_appendWeight)) { return false; }
            }
            if (flags & unsigned(saba::PMXBoneFlags::IK))
            {
                if (!valid(bone.m_ikTargetBoneIndex) || bone.m_ikIterationCount < 0 || !std::isfinite(bone.m_ikLimit))
                { return false; }
                for (const saba::PMXIKLink& link : bone.m_ikLinks)
                {
                    if (!valid(link.m_ikBoneIndex) || (link.m_enableLimit &&
                        (!std::isfinite(glm::length(link.m_limitMin)) || !std::isfinite(glm::length(link.m_limitMax)))))
                    { return false; }
                }
            }
        }
        // All parent indices are known-valid here. Reject cycles before recursing through Saba's node tree.
        std::vector<unsigned char> state(pmx.m_bones.size(), 0);
        for (int i = 0; i < count; ++i)
        {
            int joint = i;
            while (joint >= 0 && !state[joint]) { state[joint] = 1; joint = pmx.m_bones[joint].m_parentBoneIndex; }
            if (joint >= 0 && state[joint] == 1) { return false; }
            joint = i;
            while (joint >= 0 && state[joint] == 1) { state[joint] = 2; joint = pmx.m_bones[joint].m_parentBoneIndex; }
        }
        return count > 0;
    }
}
