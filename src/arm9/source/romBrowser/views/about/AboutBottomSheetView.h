#pragma once
#include "core/SharedPtr.h"
#include "core/math/Rgb.h"
#include "gui/Alignment.h"
#include "romBrowser/views/MenuSheetView.h"
#include "gui/views/Label2DView.h"
#include "romBrowser/viewModels/AboutViewModel.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief The About sheet: credits/build on top, then Settings and Cheats.
///        Keybinds opens its own sheet.
class AboutBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(AboutBottomSheetView)

public:
    void InitVram(const VramContext& vramContext) override;
    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;

    void Activate(int index) override;

protected:
    void Close() override;

private:
    static constexpr int ITEM_COUNT = 2;

    SharedPtr<AboutViewModel> _viewModel;
    const MaterialColorScheme* _materialColorScheme;
    SharedPtr<Label2DView> _upstreamName;
    SharedPtr<Label2DView> _upstreamBy;
    SharedPtr<Label2DView> _forkName;
    SharedPtr<Label2DView> _forkBy;
    SharedPtr<Label2DView> _buildLabel;
    SharedPtr<Label2DView> _commitLabel;
    SharedPtr<Label2DView> _subtitleLabel;
    char _forkNameText[32] = {};
    char _buildText[96] = {};
    char _commitText[16] = {};
    u32 _logoVramOffset = 0;
    u32 _kefoIconVramOffset = 0;
    u32 _batteryQueryFrames = 0;

    AboutBottomSheetView(SharedPtr<AboutViewModel> viewModel,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);
};
