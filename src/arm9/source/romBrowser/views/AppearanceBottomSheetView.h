#pragma once
#include <memory>
#include "core/SharedPtr.h"
#include "core/task/TaskQueue.h"
#include "gui/Alignment.h"
#include "gui/ITopPreviewPresenter.h"
#include "romBrowser/views/BottomSheetView.h"
#include "gui/views/Label2DView.h"
#include "gui/views/RecyclerView.h"
#include "settings/SettingsController.h"
#include "settings/views/ThemeAdapter.h"
#include "romBrowser/Theme/Material/MaterialRomBrowserViewFactory.h"
#include "romBrowser/Theme/Material/MaterialThemeFileIconFactory.h"

class IAppSettingsService;
class IRomBrowserController;
class VBlankTextureLoader;
class MaterialColorScheme;
class IFontRepository;
class TaskQueueBase;

/// @brief Appearance sheet: the theme list, with the selected theme previewed
///        on the top screen. Choosing a theme saves it and relaunches the app,
///        so the normal boot path reloads it.
class AppearanceBottomSheetView : public BottomSheetView
{
    SHARED_ONLY(AppearanceBottomSheetView)

public:
    ~AppearanceBottomSheetView() override;

    void InitVram(const VramContext& vramContext) override;
    void Update() override;
    void Draw(GraphicsContext& graphicsContext) override;
    bool HandleInput(const InputProvider& inputProvider, FocusManager& focusManager) override;
    void Focus(FocusManager& focusManager) override;

protected:
    void Close() override;

private:
    TaskQueue<32, sizeof(TaskBase) + 32> _ioTaskQueue;
    u32 _ioTaskThreadStack[4096 / 4];
    std::unique_ptr<SettingsController> _settingsController;
    std::unique_ptr<MaterialRomBrowserViewFactory> _materialViewFactory;
    std::unique_ptr<MaterialThemeFileIconFactory> _materialIconFactory;
    IAppSettingsService* _appSettingsService;
    IRomBrowserController* _romBrowserController;
    VBlankTextureLoader* _vblankTextureLoader;
    ITopPreviewPresenter* _previewPresenter;
    const MaterialColorScheme* _materialColorScheme;

    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<RecyclerView> _recycler;
    SharedPtr<ThemeAdapter> _themeAdapter;
    SharedPtr<ThemeInfoManager::ExtraThemeInfo> _previewInfo;
    int _previewIndex = -1;
    bool _closing = false;

    AppearanceBottomSheetView(IAppSettingsService* appSettingsService,
        IRomBrowserController* romBrowserController, VBlankTextureLoader* vblankTextureLoader,
        ITopPreviewPresenter* previewPresenter, const MaterialColorScheme* materialColorScheme,
        const IFontRepository* fontRepository);
};
