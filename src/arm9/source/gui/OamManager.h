#pragma once
#include <libtwl/gfx/gfxOam.h>
#include <libtwl/dma/dmaNitro.h>
#include <string.h>

/// @brief Class for managing oams and affine matrices.
class alignas(32) OamManager
{
  public:
    OamManager()
    {
        Clear();
    }

    gfx_oam_entry_t* AllocOams(u32 count)
    {
        u32 available = (u32)(_oamPtr - _oamTable.objs);
        if (count > available)
            return _overflow;
        _oamPtr -= count;
        return _oamPtr;
    }

    gfx_oam_mtx_t* AllocMatrices(u32 count, u32& mtxId)
    {
        mtxId = _mtxIdx;
        gfx_oam_mtx_t* result = &_oamTable.mtxs[_mtxIdx];
        _mtxIdx += count;
        return result;
    }

    void Apply(vu16* dst);

    void Clear();

private:
    gfx_oam_table_t _oamTable alignas(32);
    /// @brief Safe sink when a frame asks for more oams than exist; those
    ///        sprites are simply not shown instead of corrupting memory.
    gfx_oam_entry_t _overflow[256];
    gfx_oam_entry_t* _oamPtr;
    u32 _mtxIdx;
};
