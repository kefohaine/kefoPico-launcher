#pragma once
#include "core/SharedPtr.h"
#include "MenuSheetView.h"
#include "romBrowser/IRomBrowserController.h"
#include "romBrowser/FileInfo.h"

class MaterialColorScheme;
class IFontRepository;

/// @brief The sheet Y opens on a game: the game's title and maker code, and
///        buttons that toggle its favorite and completed marks.
class GameActionsBottomSheetView : public MenuSheetView
{
    SHARED_ONLY(GameActionsBottomSheetView)

public:
    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    void Activate(int index) override;

protected:
    void Close() override;

private:
    enum Item
    {
        ITEM_FAVORITE = 0,
        ITEM_COMPLETE,
        ITEM_COUNT
    };

    IRomBrowserController* _romBrowserController;
    const MaterialColorScheme* _materialColorScheme;
    FileInfo _fileInfo;
    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<Label2DView> _subtitleLabel;

    GameActionsBottomSheetView(IRomBrowserController* romBrowserController,
        const char16_t* gameTitle, const char* fileName, const char* makerCode,
        const MaterialColorScheme* materialColorScheme, const IFontRepository* fontRepository);
};
