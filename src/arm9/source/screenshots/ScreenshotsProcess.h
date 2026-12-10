#pragma once
#include <memory>
#include "animation/Animator.h"
#include "gui/AdvancedPaletteManager.h"
#include "gui/AscendingStackVramManager.h"
#include "gui/FocusManager.h"
#include "gui/OamManager.h"
#include "gui/Rgb6Palette.h"
#include "gui/SimplePaletteManager.h"
#include "gui/VramContext.h"
#include "gui/input/InputRepeater.h"
#include "gui/input/PadInputSource.h"
#include "gui/input/SampledInputProvider.h"
#include "gui/input/TouchInputSource.h"
#include "gui/views/Label2DView.h"
#include "gui/views/ViewContainer.h"
#include "romBrowser/views/IconButton2DView.h"
#include "themes/ITheme.h"
#include "services/process/IProcess.h"
#include "services/settings/IAppSettingsService.h"

/// @brief A raw screenshot browser: file names on the bottom screen, the
///        selected image on the top screen, and a back button. No sorting,
///        pairing or favorites; App handles the capture itself.
class alignas(32) ScreenshotsProcess : public IProcess
{
public:
    explicit ScreenshotsProcess(IAppSettingsService& appSettingsService);

    void Run() override;
    void Exit() override;

private:
    static constexpr int VISIBLE_ROWS = 6;
    static constexpr int MAX_FILES = 128;
    static constexpr int NAME_LENGTH = 64;

    AdvancedPaletteManager<64> _mainObjPltt;
    OamManager _mainOam;
    AscendingStackVramManager _mainObjVram;
    OamManager _subOam;
    SimplePaletteManager _subObjPltt;
    AscendingStackVramManager _subObjVram;
    AscendingStackVramManager _textureVram;
    AscendingStackVramManager _texturePaletteVram;
    VramContext _mainVramContext;
    VramContext _subVramContext;
    Rgb6Palette _rgb6Palette;
    Animator<int> _fadeAnimator;

    std::unique_ptr<ITheme> _theme;
    std::unique_ptr<IThemeBackground> _bottomBackground;

    IAppSettingsService& _appSettingsService;
    volatile bool _exit = false;

    PadInputSource _keyInputSource;
    TouchInputSource _touchInputSource;
    SampledInputProvider _inputProvider;
    InputRepeater _inputRepeater;

    FocusManager _focusManager;

    IconButton2DView::VramToken _buttonVram;
    u32 _backIconVram = 0;
    SharedPtr<IconButton2DView> _backButton;

    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<Label2DView> _rows[VISIBLE_ROWS];
    std::unique_ptr<ViewContainer> _listView;

    char _names[MAX_FILES][NAME_LENGTH];
    u32 _count = 0;
    int _selected = 0;
    int _scroll = 0;
    bool _previewDirty = false;
    bool _vcountIrqStarted = false;

    Point _lastTouchPoint = Point(0, 0);

    void InitVramMapping() const;
    void LoadTheme();
    void ScanFiles();
    void LoadPreview();
    void EnsureVisible();
    void Select(int selected);
    void HandleInput();
    void Update();
    void Draw();
    void VBlank();
    void VCountIrq();
};
