#pragma once
#include "common.h"

/// @brief Presents a 256x192 15bpp image on the top screen while a sheet is
///        open. The caller keeps the buffer alive until HideTopPreview().
class ITopPreviewPresenter
{
public:
    virtual void ShowTopPreview(const u16* buffer) = 0;
    /// @brief Shows a short message on the top screen instead of an image.
    virtual void ShowTopMessage(const char* message) = 0;
    virtual void HideTopPreview() = 0;

protected:
    ~ITopPreviewPresenter() = default;
};
