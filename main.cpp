#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "minesweeper.h"

namespace {

// ---------- 布局常量 ----------
const int kRows = 9;
const int kCols = 9;
const int kMines = 10;

const int kTile = 56;                 // 单元格边长
const int kGap = 4;                   // 单元格间隙
const int kBoardW = kCols * kTile + (kCols - 1) * kGap;
const int kBoardH = kRows * kTile + (kRows - 1) * kGap;
const int kMarginX = 32;
const int kBoardX = kMarginX;
const int kBoardY = 120;
const int kWinW = kBoardW + kMarginX * 2;
const int kWinH = kBoardY + kBoardH + 60;

// ---------- 配色 ----------
const Color kBg = {242, 245, 249, 255};
const Color kCard = {255, 255, 255, 255};
const Color kCardLine = {223, 230, 239, 255};
const Color kRevealed = {229, 236, 244, 255};
const Color kRevealedLine = {209, 219, 231, 255};
const Color kText = {38, 50, 63, 255};
const Color kTextDim = {122, 137, 153, 255};
const Color kBoom = {235, 108, 100, 255};

const Color kNumColor[9] = {
    {0, 0, 0, 0},
    {33, 118, 210, 255},   // 1 蓝
    {56, 142, 60, 255},    // 2 绿
    {211, 47, 47, 255},    // 3 红
    {81, 45, 168, 255},    // 4 紫
    {141, 110, 99, 255},   // 5 棕
    {0, 131, 143, 255},    // 6 青
    {55, 71, 79, 255},     // 7 深灰
    {117, 117, 117, 255},  // 8 灰
};

// ---------- 需要加载字形的字符（ASCII + 界面中文） ----------
const char* kChinese =
    "扫雷剩余用时秒再来一局胜利踩到雷了左键翻开右键插旗重新开始·";

struct GameState {
    MineField field{kRows, kCols, kMines};
    double startClock = 0.0;
    double frozenTime = 0.0;
    bool timing = false;
};

// ---------- 工具函数 ----------
std::vector<int> BuildGlyphSet() {
    std::vector<int> cps;
    for (int c = 32; c < 127; ++c) cps.push_back(c);

    int i = 0;
    while (kChinese[i] != '\0') {
        int bytes = 0;
        const int cp = GetCodepointNext(&kChinese[i], &bytes);
        cps.push_back(cp);
        i += bytes;
    }
    std::sort(cps.begin(), cps.end());
    cps.erase(std::unique(cps.begin(), cps.end()), cps.end());
    return cps;
}

Font LoadUiFont(const std::vector<int>& glyphs) {
    const char* candidates[] = {
        "C:/Windows/Fonts/Deng.ttf",
        "C:/Windows/Fonts/msyh.ttc",
        "C:/Windows/Fonts/simhei.ttf",
    };
    for (const char* path : candidates) {
        if (!FileExists(path)) continue;
        Font f = LoadFontEx(path, 48, const_cast<int*>(glyphs.data()),
                            static_cast<int>(glyphs.size()));
        if (IsFontValid(f) && f.texture.id != 0) {
            SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
            return f;
        }
    }
    return GetFontDefault();
}

void DrawTextAt(Font font, const char* text, float x, float y, float size, Color color) {
    DrawTextEx(font, text, {x, y}, size, 1.0f, color);
}

void DrawTextCentered(Font font, const char* text, float cx, float cy, float size, Color color) {
    const Vector2 m = MeasureTextEx(font, text, size, 1.0f);
    DrawTextEx(font, text, {cx - m.x / 2.0f, cy - m.y / 2.0f}, size, 1.0f, color);
}

void DrawTextRight(Font font, const char* text, float rx, float y, float size, Color color) {
    const Vector2 m = MeasureTextEx(font, text, size, 1.0f);
    DrawTextEx(font, text, {rx - m.x, y}, size, 1.0f, color);
}

Rectangle CellRect(int r, int c) {
    return {(float)(kBoardX + c * (kTile + kGap)), (float)(kBoardY + r * (kTile + kGap)),
            (float)kTile, (float)kTile};
}

// 鼠标位置换算成格子坐标，越界返回 false
bool CellAtMouse(Vector2 m, int& outR, int& outC) {
    const int c = (int)((m.x - kBoardX + kGap) / (kTile + kGap));
    const int r = (int)((m.y - kBoardY + kGap) / (kTile + kGap));
    if (r < 0 || r >= kRows || c < 0 || c >= kCols) return false;
    if (!CheckCollisionPointRec(m, CellRect(r, c))) return false;
    outR = r;
    outC = c;
    return true;
}

void DrawFace(Vector2 center, float radius, bool lost, bool won) {
    DrawCircleV(center, radius, {255, 205, 78, 255});
    DrawCircleLinesV(center, radius, {226, 172, 48, 255});

    const float eyeDx = radius * 0.36f;
    const float eyeY = center.y - radius * 0.18f;
    if (lost) {  // 失败：叉眼
        const float s = radius * 0.16f;
        for (int side = -1; side <= 1; side += 2) {
            const float ex = center.x + side * eyeDx;
            DrawLineEx({ex - s, eyeY - s}, {ex + s, eyeY + s}, 2.4f, {60, 70, 80, 255});
            DrawLineEx({ex - s, eyeY + s}, {ex + s, eyeY - s}, 2.4f, {60, 70, 80, 255});
        }
        DrawCircleSector({center.x, center.y + radius * 0.55f}, radius * 0.34f, 200, 340, 16,
                         {60, 70, 80, 255});
    } else {  // 正常/胜利：笑脸
        DrawCircleV({center.x - eyeDx, eyeY}, radius * 0.11f, {60, 70, 80, 255});
        DrawCircleV({center.x + eyeDx, eyeY}, radius * 0.11f, {60, 70, 80, 255});
        DrawRing({center.x, center.y + radius * 0.06f}, radius * 0.34f, radius * 0.44f, 25, 155,
                 24, {60, 70, 80, 255});
        if (won) DrawRectangleRounded({center.x - radius * 0.5f, center.y - radius * 0.42f,
                                      radius, radius * 0.22f},
                                     0.6f, 8, {60, 70, 80, 255});
    }
}

}  // namespace

int main() {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIGHDPI);
    InitWindow(kWinW, kWinH, "扫雷 Minesweeper");
    SetTargetFPS(60);

    Font uiFont = LoadUiFont(BuildGlyphSet());
    Texture2D texCover = LoadTexture("assets/cover.png");
    Texture2D texMine = LoadTexture("assets/mine.png");
    Texture2D texFlag = LoadTexture("assets/flag.png");
    SetTextureFilter(texCover, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(texMine, TEXTURE_FILTER_BILINEAR);
    SetTextureFilter(texFlag, TEXTURE_FILTER_BILINEAR);

    GameState game;
    game.field.reset();

    auto restart = [&]() {
        game.field.reset();
        game.timing = false;
        game.startClock = 0.0;
        game.frozenTime = 0.0;
    };

    const Rectangle restartBtn = {kWinW / 2.0f - 26, 36, 52, 52};

    while (!WindowShouldClose()) {
        // ---------------- 更新 ----------------
        const Vector2 mouse = GetMousePosition();
        const bool finished = game.field.lost() || game.field.won();

        if (game.timing && finished) {
            game.frozenTime = GetTime() - game.startClock;
            game.timing = false;
        }

        int hoverR = -1, hoverC = -1;
        const bool onCell = CellAtMouse(mouse, hoverR, hoverC);

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (CheckCollisionPointRec(mouse, restartBtn)) {
                restart();
            } else if (onCell && !finished) {
                const bool boomed = game.field.reveal(hoverR, hoverC);
                if (game.field.started() && !game.timing && !game.field.lost() &&
                    !game.field.won()) {
                    game.timing = true;
                    game.startClock = GetTime();
                }
                if (boomed) game.field.revealAllMines();
            }
        }
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) && onCell && !finished) {
            game.field.toggleFlag(hoverR, hoverC);
        }
        if (IsKeyPressed(KEY_R)) restart();

        const double elapsed = game.timing ? GetTime() - game.startClock : game.frozenTime;
        const int minesLeft = game.field.mineCount() - game.field.flagCount();

        // ---------------- 绘制 ----------------
        BeginDrawing();
        ClearBackground(kBg);

        // 顶部信息卡
        DrawRectangleRounded({(float)kMarginX, 18, (float)kBoardW, 84}, 0.22f, 12, kCard);
        DrawRectangleRoundedLinesEx({(float)kMarginX, 18, (float)kBoardW, 84}, 0.22f, 12, 1.0f,
                                    kCardLine);

        // 左侧：剩余雷数
        if (IsTextureValid(texFlag)) {
            DrawTexturePro(texFlag, {0, 0, (float)texFlag.width, (float)texFlag.height},
                           {kMarginX + 20, 46, 28, 28}, {0, 0}, 0, WHITE);
        }
        DrawTextAt(uiFont, TextFormat("%d", minesLeft), kMarginX + 56, 44, 30, kText);
        DrawTextAt(uiFont, "剩余", kMarginX + 56, 74, 14, kTextDim);

        // 中间：重开按钮
        DrawFace({restartBtn.x + 26, restartBtn.y + 26}, 24, game.field.lost(),
                 game.field.won());

        // 右侧：计时
        DrawTextRight(uiFont, TextFormat("%d", (int)elapsed), (float)(kMarginX + kBoardW - 20),
                      44, 30, kText);
        DrawTextRight(uiFont, "用时(秒)", (float)(kMarginX + kBoardW - 20), 74, 14, kTextDim);

        // 棋盘
        for (int r = 0; r < kRows; ++r) {
            for (int c = 0; c < kCols; ++c) {
                const Cell& cell = game.field.at(r, c);
                const Rectangle rc = CellRect(r, c);

                if (cell.state == CellState::Hidden) {
                    if (IsTextureValid(texCover)) {
                        DrawTexturePro(texCover, {0, 0, (float)texCover.width,
                                                  (float)texCover.height},
                                       rc, {0, 0}, 0, WHITE);
                    } else {
                        DrawRectangleRounded(rc, 0.18f, 8, {200, 211, 224, 255});
                    }
                    if (r == hoverR && c == hoverC && !finished) {
                        DrawRectangleRounded(rc, 0.18f, 8, {255, 255, 255, 60});
                    }
                } else if (cell.state == CellState::Flagged) {
                    if (IsTextureValid(texCover)) {
                        DrawTexturePro(texCover, {0, 0, (float)texCover.width,
                                                  (float)texCover.height},
                                       rc, {0, 0}, 0, WHITE);
                    }
                    if (IsTextureValid(texFlag)) {
                        DrawTexturePro(texFlag, {0, 0, (float)texFlag.width,
                                                 (float)texFlag.height},
                                       {rc.x + 8, rc.y + 8, rc.width - 16, rc.height - 16},
                                       {0, 0}, 0, WHITE);
                    }
                } else {  // Revealed
                    const bool isBoomCell = cell.mine && game.field.lost();
                    DrawRectangleRounded(rc, 0.18f, 8, isBoomCell ? kBoom : kRevealed);
                    if (!isBoomCell) {
                        DrawRectangleRoundedLinesEx(rc, 0.18f, 8, 1.0f, kRevealedLine);
                    }

                    if (cell.mine) {
                        if (IsTextureValid(texMine)) {
                            DrawTexturePro(texMine, {0, 0, (float)texMine.width,
                                                     (float)texMine.height},
                                           {rc.x + 6, rc.y + 6, rc.width - 12, rc.height - 12},
                                           {0, 0}, 0, WHITE);
                        }
                    } else if (cell.adjacent > 0) {
                        DrawTextCentered(uiFont, TextFormat("%d", cell.adjacent),
                                         rc.x + rc.width / 2, rc.y + rc.height / 2 + 1, 30,
                                         kNumColor[cell.adjacent]);
                    }
                }
            }
        }

        // 底部提示
        const char* hint = "左键翻开  ·  右键插旗  ·  R 重来";
        DrawTextCentered(uiFont, hint, kWinW / 2.0f, (float)(kBoardY + kBoardH + 22), 16,
                         kTextDim);

        // 结束遮罩
        if (finished) {
            const char* msg = game.field.won() ? "胜利！" : "踩到雷了";
            const float panelW = 300, panelH = 108;
            const Rectangle panel = {(kWinW - panelW) / 2, kBoardY + kBoardH / 2.0f - panelH / 2,
                                     panelW, panelH};
            DrawRectangleRounded({0, (float)kBoardY, (float)kWinW, (float)kBoardH}, 0, 4,
                                 {255, 255, 255, 150});
            DrawRectangleRounded(panel, 0.12f, 12, kCard);
            DrawRectangleRoundedLinesEx(panel, 0.12f, 12, 1.0f, kCardLine);
            DrawTextCentered(uiFont, msg, kWinW / 2.0f, panel.y + 34, 26,
                             game.field.won() ? (Color){46, 150, 96, 255} : kBoom);
            DrawTextCentered(uiFont, "按 R 再来一局", kWinW / 2.0f, panel.y + 74, 16, kTextDim);
        }

        EndDrawing();

    }

    UnloadTexture(texCover);
    UnloadTexture(texMine);
    UnloadTexture(texFlag);
    if (uiFont.texture.id != GetFontDefault().texture.id) UnloadFont(uiFont);
    CloseWindow();
    return 0;
}
