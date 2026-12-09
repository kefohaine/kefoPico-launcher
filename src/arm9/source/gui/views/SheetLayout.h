#pragma once

/// @brief Shared metrics for bottom sheets. A sheet is laid out from the
///        element above it: the first block sits Padding below the sheet top,
///        and each following block starts Spacing below the previous block's
///        bottom. Borders, content width and row/icon sizes come from here too,
///        so every sheet uses the same values instead of its own numbers.
namespace sheet
{
    // Borders and content width.
    constexpr int Border = 16;
    constexpr int ContentWidth = 256 - 2 * Border; // 224
    constexpr int TitleX = Border + 4;
    constexpr int TitleWidth = 128;

    // Vertical rhythm between stacked blocks.
    constexpr int Padding = 16;
    constexpr int Spacing = 8;

    // Standard element sizes.
    constexpr int TitleHeight = 16;
    constexpr int RowHeight = 16;
    constexpr int MenuRowHeight = 24;
    constexpr int IconSize = 16;
    constexpr int SelectorWidth = 64;
    constexpr int SelectorHeight = 32;

    /// @brief Y of a block that follows a block at @p y with @p height.
    constexpr int Below(int y, int height, int spacing = Spacing)
    {
        return y + height + spacing;
    }

    /// @brief Y of one repeated menu/list row.
    constexpr int Row(int firstY, int index, int pitch = MenuRowHeight)
    {
        return firstY + index * pitch;
    }
}
