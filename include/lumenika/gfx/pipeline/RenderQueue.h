#pragma once

/**
 * \file RenderQueue.h
 * \brief Declares the backend-neutral container of RenderCommand submissions for one frame.
 */

#include "lumenika/gfx/pipeline/RenderCommand.h"

#include <GfxExport.h>

#include <cstddef>
#include <vector>

namespace lmnk::gfx
{
    /**
     * \brief Accumulates RenderCommand submissions for one frame and sorts them for submission.
     *
     * RenderQueue never resolves handles against any cache. It only orders opaque RenderCommand
     * values. Resolution happens in the backend-specific executor consuming the sorted queue.
     */
    class RenderQueue final
    {
    public:
        /**
         * \brief Appends one draw submission to the queue.
         * \param command Command to append.
         */
        LUMENIKA_GFX_API void submit(const RenderCommand& command);

        /**
         * \brief Sorts queued commands by material handle, then by mesh handle.
         *
         * Grouping by material first minimizes shader/texture/state changes when the backend
         * executes the queue in order. The sort is stable so commands sharing the same material
         * and mesh keep their submission order.
         */
        LUMENIKA_GFX_API void sort();

        /**
         * \brief Removes all queued commands, keeping any reserved capacity.
         */
        void clear() noexcept { m_commands.clear(); }

        /**
         * \brief Returns the number of queued commands.
         */
        [[nodiscard]] std::size_t size() const noexcept { return m_commands.size(); }

        /**
         * \brief Returns whether the queue has no commands.
         */
        [[nodiscard]] bool empty() const noexcept { return m_commands.empty(); }

        /**
         * \brief Returns the queued commands in their current order.
         */
        [[nodiscard]] const std::vector<RenderCommand>& commands() const noexcept { return m_commands; }

    private:
        std::vector<RenderCommand> m_commands;
    };
} // namespace lmnk::gfx
