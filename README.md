# PARADOX FILES

**Interactive Case Investigation and Management System**

PARADOX FILES is a desktop detective game written in C++17 with a Qt 6 Widgets interface. You play an investigator: open a case, study the people and the evidence, interview witnesses, link clues on an investigation board, then name the culprit.

We built it as our Data Structures course project at the Institute of Space Technology, Islamabad. Every feature runs on a data structure we wrote by hand with nodes and pointers. No STL containers are used in their place.

Repository: [https://github.com/iharisrao/ParadoxFiles.git](https://github.com/iharisrao/ParadoxFiles.git)

---

## Features

- **Three fictional cases:** *The Vanishing Heirloom* (Easy), *The Last Broadcast* (Medium) and *The Museum Switch* (Hard). All case data comes from text files in `data/`.
- **11 game screens:** Main Menu, Case Archives, Case Introduction, Investigation Room, People Records, Evidence Records, Witness Interviews, Case File (tree + BST), Investigation Board, Final Conclusion and Result.
- **Records:** add, search, update and delete people and evidence; add, update and delete cases.
- **Undo:** changes to people, evidence and board links can be undone with the Undo button or Ctrl+Z.
- **Witness interviews** in first-in, first-out order, with each witness's statement.
- **Case file tree** with node details (parent, children, level, path) and pre-order, post-order and level-order traversal.
- **Evidence index (BST):** A-Z order, search by title, and a drawn tree with in-order, pre-order and post-order traversal.
- **Investigation board (graph):** connect and disconnect items, degree on every pin, BFS and DFS with visit order, the connection chain between two items, and the most connected item.
- **Final conclusion:** pick a suspect. The game checks the hidden solution and shows CASE SOLVED or NOT PROVEN with the explanation.
- **Text-based console mode** that uses the same classes, plus a built-in test menu.
- **Input checks everywhere:** empty fields, duplicate IDs, missing records, empty structures and invalid moves all show a clear message.

## Data structures

| Structure | Class | Used for |
| --- | --- | --- |
| Singly linked list | `PersonList` | People Records |
| Doubly linked list | `EvidenceList` | Evidence Records (Previous / Next) |
| Circular linked list | `CaseList` | Case Archives (Next Case wraps around) |
| Stack | `Stack<T>` | Undo; DFS on the board |
| Queue | `Queue<T>` | Witness interviews; BFS; tree level-order |
| General tree | `CaseTree` | Case File hierarchy |
| Binary search tree | `EvidenceBST` | Evidence index sorted by title |
| Graph (adjacency list) | `ClueGraph` | Investigation Board |

`CaseManager` owns all of these and keeps them in sync. The Qt GUI and the console only call `CaseManager`; they never touch a node directly.

## Technologies and tools

- C++17
- Qt 6 Widgets (developed with Qt 6.12.1, MSVC 2022 64-bit kit)
- CMake 3.21 or newer
- Visual Studio Community (Open Folder mode, with C++ CMake tools)
- Git and GitHub
- Fonts bundled in `assets/fonts`: Kaushan Script, Barlow Condensed, Special Elite and a subset of Material Symbols (from Google Fonts)

## Project structure

```
ParadoxFiles/
├── CMakeLists.txt
├── include/
│   ├── models/     Person, Evidence, CaseRecord, Solution, Action
│   ├── ds/         PersonList, EvidenceList, CaseList, Stack, Queue,
│   │               CaseTree, EvidenceBST, ClueGraph
│   ├── core/       CaseManager, DataLoader, TextUtils
│   └── console/    ConsoleGame
├── src/            .cpp files for the folders above + console_main.cpp
├── tests/          9 test suites (run from the console)
├── gui/            Qt GUI: main.cpp, MainWindow, screens/, widgets/
├── assets/         fonts/, styles/paradox.qss, backgrounds/, icons/
└── data/           cases.txt, people.txt, evidence.txt,
                    connections.txt, solutions.txt
```

## Requirements

- Windows 10 or 11 (64-bit)
- Visual Studio with the "Desktop development with C++" workload (includes CMake and Ninja)
- Qt 6 for MSVC 2022 64-bit, installed with the Qt Online Installer

If Qt is not found, CMake still builds the console version (`ParadoxConsole`) and skips the GUI.

## Build and run (Visual Studio)

1. Clone the repository:
   ```
   git clone https://github.com/iharisrao/ParadoxFiles.git
   ```
2. In Visual Studio, choose **File → Open → Folder** and open the `ParadoxFiles` folder. Visual Studio reads `CMakeLists.txt` by itself.
3. If Qt is installed at `C:/Qt/6.12.1/msvc2022_64`, CMake finds it automatically. Otherwise, set `CMAKE_PREFIX_PATH` to your Qt folder in the CMake settings.
4. Choose **Build → Build All**.
5. From the startup item list, run **ParadoxFiles.exe** for the game, or **ParadoxConsole.exe** for the text version.

The build copies the `data/` folder next to each program, so the cases load on start.

## Build from the command line

Open the **x64 Native Tools Command Prompt for VS** in the project folder, then run:

```
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.12.1/msvc2022_64
cmake --build build
```

Then run `build/ParadoxFiles.exe` (GUI) or `build/ParadoxConsole.exe` (console).

## Running the tests

1. Start `ParadoxConsole.exe`.
2. Choose **2. Run data structure tests**.
3. Pick one suite, or **10. Run all tests**.

The full run gives **289 passed, 0 failed** across 9 suites: CaseList, PersonList, EvidenceList, Stack and Queue, CaseTree, EvidenceBST, ClueGraph, DataLoader and CaseManager.

## How to play

1. On the Main Menu, choose **New Investigation**, or pick a case in **Case Archives** and press **Open Case**.
2. Read the briefing, then press **Begin Investigation**.
3. In the Investigation Room, click the objects on the desk: People Files, Evidence Box, Witness Tapes, Case File and Investigation Board.
4. Read the evidence, interview the witnesses (add them to the queue, then press **Interview Next**) and link clues on the board.
5. Press **Submit Conclusion**, choose the suspect you believe is guilty and submit.

Keys: **Esc** goes back, **Ctrl+Z** undoes the last change.

## Data files

All files in `data/` are plain text with one record per line and `|` between fields. Lines starting with `#` are headers.

| File | Fields |
| --- | --- |
| `cases.txt` | caseId, title, summary, location, incidentTime, difficulty, status |
| `people.txt` | personId, caseId, name, role, type (Suspect/Witness), description, statement |
| `evidence.txt` | evidenceId, caseId, title, category, description, foundAt |
| `connections.txt` | caseId, fromId, toId (one board link) |
| `solutions.txt` | caseId, culpritId, explanation |

Bad rows are skipped while loading, and the game reports how many were skipped.

## Troubleshooting

- **Linker errors about `metaObject` or `navigateTo` after adding files:** choose **Project → Delete Cache and Reconfigure**, then build again.
- **"No case files found in the data folder":** make sure `data/` sits next to the exe. A normal build copies it there.
- **Windows says a Qt DLL is missing when you start the exe outside Visual Studio:** run Qt's `windeployqt` on `ParadoxFiles.exe` to copy the Qt DLLs next to it.
- **The GUI looks too big or too small:** the game picks a UI scale for your screen at start-up. To force a size, set the `QT_SCALE_FACTOR` environment variable (for example `0.8`) before starting it.
- **Log file:** each run writes `paradox_log.txt` next to the exe, with the UI scale used and any warnings.

## Team

| Member | Registration No. |
| --- | --- |
| Haris Rao | 251201035 |
| Marwa Hayat | 251201017 |
| Mohammad Qasim | 251201048 |
| Fareeha Rehan | 251201011 |

Course: Data Structures, Department of Computing, Institute of Space Technology, Islamabad.