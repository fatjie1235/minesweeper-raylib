#include "minesweeper.h"

#include <algorithm>
#include <numeric>
#include <random>

namespace {
// 8 邻域偏移
const int kDr[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
const int kDc[8] = {-1, 0, 1, -1, 1, -1, 0, 1};

std::mt19937& rng() {
    static std::mt19937 engine{std::random_device{}()};
    return engine;
}
}  // namespace

MineField::MineField(int rows, int cols, int mineCount)
    : rows_(rows), cols_(cols), mineCount_(mineCount), grid_(rows * cols) {}

bool MineField::inRange(int row, int col) const {
    return row >= 0 && row < rows_ && col >= 0 && col < cols_;
}

void MineField::reset() {
    grid_.assign(rows_ * cols_, Cell{});
    started_ = false;
    lost_ = false;
    flagCount_ = 0;
    revealedCount_ = 0;
}

void MineField::placeMines(int safeRow, int safeCol) {
    // 候选位置排除首击点及其周围 8 格，保证第一下必定翻开一片
    std::vector<int> candidates;
    candidates.reserve(rows_ * cols_);
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            const bool nearClick = std::abs(r - safeRow) <= 1 && std::abs(c - safeCol) <= 1;
            if (!nearClick) candidates.push_back(r * cols_ + c);
        }
    }
    std::shuffle(candidates.begin(), candidates.end(), rng());

    const int place = std::min(mineCount_, static_cast<int>(candidates.size()));
    for (int i = 0; i < place; ++i) {
        grid_[candidates[i]].mine = true;
    }
    countAdjacent();
    started_ = true;
}

void MineField::countAdjacent() {
    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            if (grid_[r * cols_ + c].mine) continue;
            int n = 0;
            for (int k = 0; k < 8; ++k) {
                const int nr = r + kDr[k], nc = c + kDc[k];
                if (inRange(nr, nc) && grid_[nr * cols_ + nc].mine) ++n;
            }
            grid_[r * cols_ + c].adjacent = n;
        }
    }
}

void MineField::expandFrom(int row, int col) {
    std::vector<int> stack;
    stack.push_back(row * cols_ + col);

    while (!stack.empty()) {
        const int idx = stack.back();
        stack.pop_back();
        Cell& cell = grid_[idx];
        if (cell.state != CellState::Hidden || cell.mine) continue;

        cell.state = CellState::Revealed;
        ++revealedCount_;
        if (cell.adjacent != 0) continue;  // 有数字的格子到此为止

        const int r = idx / cols_, c = idx % cols_;
        for (int k = 0; k < 8; ++k) {
            const int nr = r + kDr[k], nc = c + kDc[k];
            if (!inRange(nr, nc)) continue;
            const Cell& nb = grid_[nr * cols_ + nc];
            if (nb.state == CellState::Hidden && !nb.mine) {
                stack.push_back(nr * cols_ + nc);
            }
        }
    }
}

bool MineField::reveal(int row, int col) {
    if (!inRange(row, col) || lost_ || won()) return false;
    if (!started_) placeMines(row, col);

    Cell& cell = grid_[row * cols_ + col];
    if (cell.state != CellState::Hidden) return false;  // 已翻开或已插旗

    if (cell.mine) {
        cell.state = CellState::Revealed;
        lost_ = true;
        return true;
    }
    expandFrom(row, col);
    return false;
}

void MineField::toggleFlag(int row, int col) {
    if (!inRange(row, col) || lost_ || won() || !started_) return;
    Cell& cell = grid_[row * cols_ + col];
    if (cell.state == CellState::Revealed) return;

    if (cell.state == CellState::Hidden) {
        cell.state = CellState::Flagged;
        ++flagCount_;
    } else {
        cell.state = CellState::Hidden;
        --flagCount_;
    }
}

void MineField::revealAllMines() {
    for (Cell& cell : grid_) {
        if (cell.mine && cell.state != CellState::Flagged) {
            cell.state = CellState::Revealed;
        }
    }
}

bool MineField::won() const {
    return started_ && revealedCount_ == rows_ * cols_ - mineCount_;
}
