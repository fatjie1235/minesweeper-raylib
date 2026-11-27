#pragma once
// 扫雷核心逻辑：只管棋盘规则，不涉及任何绘图，便于单独测试
#include <vector>

enum class CellState {
    Hidden,    // 未翻开
    Revealed,  // 已翻开
    Flagged    // 已插旗
};

struct Cell {
    bool mine = false;
    int adjacent = 0;
    CellState state = CellState::Hidden;
};

class MineField {
public:
    MineField(int rows, int cols, int mineCount);

    void reset();                                   // 清空棋盘，回到未开始状态
    void placeMines(int safeRow, int safeCol);      // 首次点击后布雷，保证首击 3x3 无雷
    bool reveal(int row, int col);                  // 返回 true 表示踩雷
    void toggleFlag(int row, int col);
    void revealAllMines();                          // 结束后亮出所有雷

    bool started() const { return started_; }
    bool lost() const { return lost_; }
    bool won() const;

    int rows() const { return rows_; }
    int cols() const { return cols_; }
    int mineCount() const { return mineCount_; }
    int flagCount() const { return flagCount_; }
    int revealedCount() const { return revealedCount_; }

    const Cell& at(int row, int col) const { return grid_[row * cols_ + col]; }

private:
    bool inRange(int row, int col) const;
    void countAdjacent();                           // 统计每格周围雷数
    void expandFrom(int row, int col);              // 从空白格向外扩散翻开

    int rows_, cols_, mineCount_;
    std::vector<Cell> grid_;
    bool started_ = false;
    bool lost_ = false;
    int flagCount_ = 0;
    int revealedCount_ = 0;
};
