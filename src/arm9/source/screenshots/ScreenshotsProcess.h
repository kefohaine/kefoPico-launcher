#pragma once
#include <memory>
#include <array>
#include "core/SharedPtr.h"
#include "animation/Animator.h"
#include "core/task/TaskQueue.h"
#include "gui/AdvancedPaletteManager.h"
#include "gui/AscendingStackVramManager.h"
#include "gui/DescendingStackVramManager.h"
#include "gui/OamManager.h"
#include "gui/Rgb6Palette.h"
#include "gui/SimplePaletteManager.h"
#include "gui/VramContext.h"
#include "gui/input/InputRepeater.h"
#include "gui/input/PadInputSource.h"
#include "gui/input/SampledInputProvider.h"
#include "gui/input/TouchInputSource.h"
#include "gui/views/Label2DView.h"
#include "themes/ITheme.h"
#include "services/process/IProcess.h"
#include "services/settings/IAppSettingsService.h"

class alignas(32) ScreenshotsProcess : public IProcess
{
public:
    explicit ScreenshotsProcess(IAppSettingsService& appSettingsService);
    void Run() override;
    void Exit() override;

private:
    struct Entry
    {
        char base[40];
        char top[64];
        char bottom[64];
        u32 date;
        u32 time;
    };
    static constexpr int kMaxEntries = 128;
    static constexpr int kVisibleRows = 6;

    AdvancedPaletteManager<64> _mainObjPltt;
    OamManager _mainOam;
    AscendingStackVramManager _mainObjVram;
    DescendingStackVramManager _mainObjDialogVram;
    OamManager _subOam;
    SimplePaletteManager _subObjPltt;
    AscendingStackVramManager _subObjVram;
    AscendingStackVramManager _textureVram;
    AscendingStackVramManager _texturePaletteVram;
    VramContext _mainVramContext;
    VramContext _subVramContext;
    Rgb6Palette _rgb6Palette;
    Animator<int> _fadeAnimator;

    IAppSettingsService& _appSettingsService;
    volatile bool _exit = false;
    bool _fadeIn = true;
    bool _vcountIrqStarted = false;

    PadInputSource _keyInputSource;
    TouchInputSource _touchInputSource;
    SampledInputProvider _inputProvider;
    InputRepeater _inputRepeater;

    std::unique_ptr<ITheme> _theme;
    SharedPtr<Label2DView> _titleLabel;
    SharedPtr<Label2DView> _statusLabel;
    SharedPtr<Label2DView> _rows[kVisibleRows];
    SharedPtr<Label2DView> _sortLabel;

    Entry _entries[kMaxEntries];
    int _entryCount = 0;
    int _selected = 0;
    int _scroll = 0;
    int _sortMode = 0; // 0 name asc, 1 name desc, 2 newest, 3 oldest
    bool _showTop = true;
    bool _previewDirty = false;
    u16 _preview[256 * 192] alignas(32);

    void InitVramMapping() const;
    void LoadTheme();
    void Scan();
    void Sort();
    void LoadPreview();
    void Update();
    void Draw();
    void VBlank();
    void HandleInput();
    void ExitToLauncher();
};
