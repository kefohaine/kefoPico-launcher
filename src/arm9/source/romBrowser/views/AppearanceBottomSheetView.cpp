#include "common.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "gui/views/SheetLayout.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "services/settings/IAppSettingsService.h"
#include "../IRomBrowserController.h"
#include "AppearanceBottomSheetView.h"

#define TITLE_X             sheet::TitleX
#define TITLE_Y             sheet::Padding
#define TITLE_WIDTH         sheet::TitleWidth

#define LIST_X              sheet::Border
#define LIST_Y              sheet::Below(TITLE_Y, sheet::TitleHeight)
#define LIST_WIDTH          sheet::ContentWidth

AppearanceBottomSheetView::AppearanceBottomSheetView(IAppSettingsService* appSettingsService,
    IRomBrowserController* romBrowserController, const IRomBrowserViewFactory* viewFactory,
    const IThemeFileIconFactory* themeIconFactory, VBlankTextureLoader* vblankTextureLoader,
    ITopPreviewPresenter* previewPresenter, const MaterialColorScheme* materialColorScheme,
    const IFontRepository* fontRepository)
    : _appSettingsService(appSettingsService)
    , _romBrowserController(romBrowserController)
    , _viewFactory(viewFactory)
    , _themeIconFactory(themeIconFactory)
    , _vblankTextureLoader(vblankTextureLoader)
    , _previewPresenter(previewPresenter)
    , _materialColorScheme(materialColorScheme)
{
    // A queue of our own, stopped in the destructor before the controller and
    // the theme info it loads are torn down.
    _ioTaskQueue.StartThread(1, _ioTaskThreadStack, sizeof(_ioTaskThreadStack));
    _settingsController = std::make_unique<SettingsController>(appSettingsService, &_ioTaskQueue);
    _settingsController->Initialize();

    _titleLabel = Label2DView::CreateShared(TITLE_WIDTH, sheet::TitleHeight, 25,
        fontRepository->GetFont(FontType::Medium11));
    _titleLabel->SetText(u"Appearance");
    AddChildTail(_titleLabel.GetPointer());

    _recycler = RecyclerView::CreateShared(LIST_X, LIST_Y, LIST_WIDTH, 120,
        RecyclerView::Mode::VerticalList);
    AddChildTail(_recycler.GetPointer());

    _themeAdapter = SharedPtr<ThemeAdapter>::MakeShared(
        _settingsController.get(), viewFactory, themeIconFactory, vblankTextureLoader);
}

AppearanceBottomSheetView::~AppearanceBottomSheetView()
{
    if (_previewPresenter)
        _previewPresenter->HideTopPreview();
    _ioTaskQueue.StopThread();
}

void AppearanceBottomSheetView::InitVram(const VramContext& vramContext)
{
    BottomSheetView::InitVram(vramContext);
    _themeAdapter->InitVram(vramContext);
    int activeIndex = _settingsController->GetThemeRepository().FindThemeIndex(
        _appSettingsService->GetAppSettings().theme.GetString());
    _recycler->SetAdapter(_themeAdapter, activeIndex);
    _recycler->InitVram(vramContext);
}

void AppearanceBottomSheetView::Update()
{
    int y = _position.y;
    _titleLabel->SetPosition(TITLE_X, y + TITLE_Y);
    _recycler->SetPosition(LIST_X, y + LIST_Y);
    BottomSheetView::Update();

    int selected = _recycler->GetSelectedItem();
    if (selected >= 0 && selected != _previewIndex)
    {
        auto info = _settingsController->GetThemeInfoManager().GetExtraThemeInfo(selected);
        if (info)
        {
            _previewPresenter->ShowTopPreview(info->previewImage);
            _previewInfo = info;
            _previewIndex = selected;
        }
    }
}

void AppearanceBottomSheetView::Draw(GraphicsContext& graphicsContext)
{
    graphicsContext.SetClipArea(GetBounds());
    u32 oldPrio = graphicsContext.SetPriority(1);
    {
        _titleLabel->SetBackgroundColor(_materialColorScheme->GetColor(md::sys::color::surfaceContainerLow));
        _titleLabel->SetForegroundColor(_materialColorScheme->onSurface);
        BottomSheetView::Draw(graphicsContext);
    }
    graphicsContext.SetPriority(oldPrio);
    graphicsContext.ResetClipArea();
}

bool AppearanceBottomSheetView::HandleInput(
    const InputProvider& inputProvider, FocusManager& focusManager)
{
    if (inputProvider.Triggered(InputKey::B))
    {
        Close();
        return true;
    }
    return false;
}

void AppearanceBottomSheetView::Focus(FocusManager& focusManager)
{
    _recycler->Focus(focusManager);
}

void AppearanceBottomSheetView::Close()
{
    _previewPresenter->HideTopPreview();
    _previewInfo.Reset();
    _previewIndex = -1;
    _romBrowserController->HideAppearance();
}
