#pragma once
#include <array>
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "romBrowser/IRomBrowserController.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief Speedrun confirmation, or the owner's Manage Speedrun sheet. The
///        confirmation explains the separate save and offers Yes/No; Manage
///        offers Erase Save.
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

    enum ManageItem
    {
        MANAGE_ERASE = 0,
    };

    static constexpr int kLineCount = 3;

    IRomBrowserController* _romBrowserController;
    bool _manage;
    std::array<SharedPtr<Label2DView>, kLineCount> _lines;

    SpeedrunBottomSheetView(IRomBrowserController* romBrowserController, bool manage,
        const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};
