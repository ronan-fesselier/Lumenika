#include "lumenika/gfx/pipeline/RenderQueue.h"

#include <algorithm>

namespace lmnk::gfx
{
    void RenderQueue::submit(const RenderCommand& command)
    {
        m_commands.push_back(command);
    }

    void RenderQueue::sort()
    {
        std::stable_sort(m_commands.begin(), m_commands.end(), [](const RenderCommand& a, const RenderCommand& b) {
            if (a.material.id != b.material.id)
            {
                return a.material.id < b.material.id;
            }
            return a.mesh.id < b.mesh.id;
        });
    }
} // namespace lmnk::gfx
