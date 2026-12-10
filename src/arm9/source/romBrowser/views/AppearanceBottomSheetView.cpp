#include "common.h"
#include "gui/GraphicsContext.h"
#include "gui/VramContext.h"
#include "gui/input/InputProvider.h"
#include "gui/FocusManager.h"
#include "gui/views/SheetLayout.h"
#include "themes/material/MaterialColorScheme.h"
#include "themes/IFontRepository.h"
#include "services/settings/IAppSettingsService.h"
#include "i18n/I18n.h"
#include "../IRomBrowserController.h"
#include "AppearanceBottomSheetView.h"

#define TITLE_X             sheet::TitleX
#define TITLE_Y             sheet::Padding
#define TITLE_WIDTH         sheet::TitleWidth

#define LIST_X              sheet::Border
#define LIST_Y              sheet::Below(TITLE_Y, sheet::TitleHeight)
#define LIST_WIDTH          sheet::ContentWidth

AppearanceBottomSheetView::AppearanceBottomSheetView(IAppSettingsService* appSettingsService,
    IRomBrowserController* romBrowserController, VBlankTextureLoader* vblankTextureLoader,
    ITopPreviewPresenter* previewPresenter, const MaterialColorScheme* materialColorScheme,
    const IFontRepository* fontRepository)
    : _appSettingsService(appSettingsService)
    , _romBrowserController(romBrowserController)
    , _vblankTextureLoader(vblankTextureLoader)
    , _previewPresenter(previewPresenter)
    , _materialColorScheme(materialColorScheme)
{
    // A queue of our own, stopped in the destructor before the controller and
    // the theme info it loads are torn down.
    _ioTaskQueue.StartThread(1, _ioTaskThreadStack, sizeof(_ioTaskThreadStack));
    _settingsController = std::make_unique<SettingsController>(appSettingsService, &_ioTaskQueue);
    _settingsController->Initialize();

    // The sheet is always Material: a custom theme's own banner-list art can
    // make the theme picker unreadable, and its cells are not loaded for a
    // dialog.
    _materialViewFactory = std::make_unique<MaterialRomBrowserViewFactory>(
        materialColorScheme, fontRepository);
    _materialIconFactory = std::make_unique<MaterialThemeFileIconFactory>(
        materialColorScheme, fontRepository);

    _titleLabel = Label2DView::CreateShared(TITLE_WIDTH, sheet::TitleHeight, 25,
        fontRepository->GetFont(FontType::Medium11));
    _titleLabel->SetText(I18n::Get(Str::Appearance));
    AddChildTail(_titleLabel.GetPointer());

    _recycler = RecyclerView::CreateShared(LIST_X, LIST_Y, LIST_WIDTH, 120,
        RecyclerView::Mode::VerticalList);
    AddChildTail(_recycler.GetPointer());

    _themeAdapter = SharedPtr<ThemeAdapter>::MakeShared(
        _settingsController.get(), _materialViewFactory.get(), _materialIconFactory.get(),
        vblankTextureLoader);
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
    if (!_closing && selected >= 0 && selected != _previewIndex)
    {
        auto info = _settingsController->GetThemeInfoManager().GetExtraThemeInfo(selected);
        if (info)
        {
            if (info->hasPreview)
                _previewPresenter->ShowTopPreview(info->previewImage);
            else
                _previewPresenter->ShowTopMessage(I18n::Get(Str::NoPreviewFound));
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
    if (_closing)
        return;
    _closing = true;
    _previewPresenter->HideTopPreview();
    _previewInfo.Reset();
    _previewIndex = -1;
    _romBrowserController->HideAppearance();
}
