#pragma once
#include <array>
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "romBrowser/IRomBrowserController.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief The Speedrun confirmation. The text and buttons are visual only:
///        its backend was removed, so Yes/No do nothing.
class SpeedrunBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(SpeedrunBottomSheetView)

public:
    void Update() override;
    void Activate(int index) override;

protected:
    void Close() override;

private:
    enum ConfirmItem
    {
        CONFIRM_YES = 0,
        CONFIRM_NO,
    };

    static constexpr int kLineCount = 3;

    IRomBrowserController* _romBrowserController;
    std::array<SharedPtr<Label2DView>, kLineCount> _lines;

    SpeedrunBottomSheetView(IRomBrowserController* romBrowserController,
        const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};
