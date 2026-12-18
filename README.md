# QtTaskTree Move Blocks Example

A declarative reimplementation of the classic Qt State Machine [Move Blocks Example](https://doc.qt.io/qt-6/qtstatemachine-moveblocks-example.html) using the **QtTaskTree** module (introduced in Qt 6.11).

## Overview

In the original Qt State Machine example, four blue squares smoothly animate across a scene between seven predefined layouts in a random, non-repeating sequence with staggered start delays (`200ms`, `150ms`, `100ms`, `0ms`).

This repository demonstrates how replacing an imperative state graph with a declarative task tree eliminates boilerplate classes and expresses the temporal choreography directly in the code structure.

## Comparison: `QStateMachine` vs `QtTaskTree`

| Aspect | Original (`QStateMachine`) | This Example (`QtTaskTree`) |
| :--- | :--- | :--- |
| **Code Size (excluding comments)** | ~190 lines | **~95 lines (~2x shorter)** |
| **Helper Classes** | 4 (`StateSwitchEvent`, `StateSwitchTransition`, `StateSwitcher`, `QGraphicsRectWidget`) | 2 (`AnimationAdapter`, `BlockItem`) |
| **State Management** | 7 `QState` objects + `QStateMachine` + `QTimer` | Plain `std::array` table (`states`) + `Storage<int>` |
| **Staggered Timing** | `QParallelAnimationGroup` + 3x `QSequentialAnimationGroup` + `addPause()` | `Group { parallel, moveWithDelay(...) }` |
| **Random Non-Repeating Routing** | Custom `StateSwitcher::onEntry()` + `postEvent()` + `StateSwitchTransition::eventTest()` | 5-line `QSyncTask` updating `Storage<int>` |

## How It Works

The entire animation loop is described as a single declarative recipe:

```cpp
const Group choreography {
    lastState,
    Forever {
        timeoutTask(1250ms, DoneResult::Success),
        QSyncTask([lastState, count = states.size()] {
            int next = *lastState;
            while (next == *lastState)
                next = QRandomGenerator::global()->bounded(count);
            *lastState = next;
        }),
        Group {
            parallel,
            moveWithDelay(blocks[0], lastState, states, 0, 200ms),
            moveWithDelay(blocks[1], lastState, states, 1, 150ms),
            moveWithDelay(blocks[2], lastState, states, 2, 100ms),
            moveWithDelay(blocks[3], lastState, states, 3, 0ms)
        }
    }
};
```

A lightweight 8-line `AnimationAdapter` wraps `QPropertyAnimation` into a `QCustomTask`, allowing animations to compose naturally with `timeoutTask()` and `parallel` groups.

## Requirements

- **Qt 6.11** or newer (with `Qt6::Widgets` and `Qt6::TaskTree`)
- **CMake 3.16** or newer
- **C++20** compatible compiler

## Building and Running

```bash
cmake -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.11.0/gcc_64
cmake --build build
./build/qttasktree-moveblocks
```
