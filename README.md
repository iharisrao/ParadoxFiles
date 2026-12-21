# PARADOX FILES

**Interactive Case Investigation and Management System**

PARADOX FILES is a desktop detective game written in C++17 with a Qt 6 Widgets interface. You play an investigator: open a case, meet the people involved, study the evidence, question witnesses in the interrogation room, pin clues on a corkboard, then name the culprit.

We built it as our Data Structures course project at the Institute of Space Technology, Islamabad. Every feature runs on a data structure we wrote by hand with nodes and pointers. No STL containers are used in their place.

Repository: [https://github.com/iharisrao/ParadoxFiles.git](https://github.com/iharisrao/ParadoxFiles.git)

---

## Features

- **Three fictional cases:** *The Vanishing Heirloom* (Easy), *The Last Broadcast* (Medium) and *The Museum Switch* (Hard). All case data comes from text files in `data/`.
- **Guided play:** an **Objective** bar at the top of every in-case screen says what to do next and has a **GO** button that takes you there. The five steps are: study the evidence, read the people files, question the witnesses, follow the clues on the corkboard, and name the culprit.
- **Character introductions:** after the case briefing, each person in the case walks in and introduces themselves in a dialogue box with typewriter text. Suspects give their own story; witnesses tell you to find them in the interrogation room.
- **Interrogation room:** call witnesses in from the list (they wait outside in a queue), then bring in the one at the front. The detective asks a question and the witness answers.
- **Investigation board:** a corkboard with photos, red pins and red string. Connect and disconnect items, see the degree on every pin, run BFS and DFS with the visit order, find the connection chain between two items, and find the most connected item.
- **Records:** add, search, update and delete people and evidence; add, update and delete cases. Evidence has Previous and Next buttons.
- **Undo:** changes to people, evidence and board links can be undone with the Undo button or Ctrl+Z.
- **Case file tree** with node details (parent, children, level, path) and pre-order, post-order and level-order traversal.
- **Evidence index (BST):** A-Z order, search by title, and a drawn tree with in-order, pre-order and post-order traversal.
- **Final conclusion:** pick a suspect. The game checks the hidden solution and shows CASE SOLVED or NOT PROVEN with the explanation.
- **Look and sound:** a warm noir style (dark wood, lamp light, old paper), 18 original character portraits, fades between screens, background music and sound effects (clicks, typewriter, paper, pin, final sting).
- **Text-based console mode** that uses the same classes, plus a built-in test menu.
- **Input checks everywhere:** empty fields, duplicate IDs, missing records, empty structures and invalid moves all show a clear message.

## Data structures

| Structure | Class | Used for |
| --- | --- | --- |
| Singly linked list | `PersonList` | People Records; character introductions walk this list |
| Doubly linked list | `EvidenceList` | Evidence Records (Previous / Next) |
| Circular linked list | `CaseList` | Case Archives (Next Case wraps around) |
| Stack | `Stack<T>` | Undo; DFS on the board |
| Queue | `Queue<T>` | Interrogation room (witnesses waiting outside); BFS; tree level-order |
| General tree | `CaseTree` | Case File hierarchy |
| Binary search tree | `EvidenceBST` | Evidence index sorted by title |
| Graph (adjacency list) | `ClueGraph` | Investigation Board |

`CaseManager` owns all of these and keeps them in sync. The Qt GUI and the console only call `CaseManager`; they never touch a node directly.

## Screens

Main Menu → Case Archives → Case Introduction → Character Introductions → Investigation Room → People Records, Evidence Records, Interrogation Room, Case File (tree and BST), Investigation Board → Final Conclusion → Result. That is 12 screens in total.

## Technologies and tools

- C++17
- Qt 6 Widgets (developed with Qt 6.12.1, MSVC 2022 64-bit kit)
- CMake 3.21 or newer
- Visual Studio Community (Open Folder mode, with C++ CMake tools)
- Git and GitHub
- Windows multimedia API (`winmm`) for music and sound effects; no extra Qt module is needed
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
├── assets/         backgrounds/, portraits/, sounds/, fonts/,
│                   styles/paradox.qss, icons/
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
4. Choose **Project → Delete Cache and Reconfigure** the first time, and again whenever files are added.
5. Choose **Build → Build All**.
6. From the startup item list, run **ParadoxFiles.exe** for the game, or **ParadoxConsole.exe** for the text version.

The build copies the `data/` folder next to each program, so the cases load on start. Images, sounds, fonts and the style sheet are built into the exe as Qt resources.

## Build from the command line

In a **PowerShell** window in the project folder, first load the Visual Studio compiler (do this once per window):

```powershell
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath
Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments "-arch=x64 -host_arch=x64"
```

Then build and run:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug "-DCMAKE_PREFIX_PATH=C:/Qt/6.12.1/msvc2022_64"
cmake --build build
$env:PATH = "C:\Qt\6.12.1\msvc2022_64\bin;$env:PATH"
.\build\ParadoxFiles.exe
```

In the **x64 Native Tools Command Prompt for VS** the same two `cmake` lines work, and the Qt `bin` folder is added with `set PATH=C:\Qt\6.12.1\msvc2022_64\bin;%PATH%`.

## Running the tests

1. Start `ParadoxConsole.exe`.
2. Choose **2. Run data structure tests**.
3. Pick one suite, or **10. Run all tests**.

The full run gives **289 passed, 0 failed** across 9 suites: CaseList, PersonList, EvidenceList, Stack and Queue, CaseTree, EvidenceBST, ClueGraph, DataLoader and CaseManager.

## How to play

1. On the Main Menu, choose **New Investigation**, or pick a case in **Case Archives** and press **Open Case**.
2. Read the briefing, then press **Begin Investigation**.
3. Meet the people of the case. Click, or press Space or Enter, to move to the next person. **Skip** jumps straight to the desk.
4. In the Investigation Room, follow the **Objective** bar and press **GO**, or click the objects on the desk: People Files, Evidence Box, Witness Tapes, Case File and Investigation Board. **◀ Desk** always brings you back.
5. In the Interrogation Room, press **Call In** next to a witness, then **Bring In Next**. Click the dialogue box to hear the answer.
6. On the corkboard, link clues and follow the strings with BFS, DFS and Show Chain.
7. When the objective says so, press **Submit Conclusion**, choose the suspect you believe is guilty and submit.

Keys: **Esc** goes back, **Ctrl+Z** undoes the last change, **Ctrl+M** turns sound on or off.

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

## Character portraits

Portraits live in `assets/portraits/` and are named `<caseId>_<personId>`, for example `C001_P002.png` for Emily Blackwood. Person IDs repeat between cases, so the case ID is part of the name. To use your own art, save a PNG (or JPG) with the same name, then choose **Project → Delete Cache and Reconfigure** and build again. If no picture is found, the game draws a silhouette instead.

## Troubleshooting

- **`main already defined` or other duplicate symbols when linking:** the project is picking up files from another copy of the project. Make sure `CMakeLists.txt` is the one from this repository, delete the build folder (or use **Delete Cache and Reconfigure**) and build again.
- **Linker errors about `metaObject` or `navigateTo` after adding files:** choose **Project → Delete Cache and Reconfigure**, then build again.
- **`cmake` or `cl` is not recognized:** you are in a plain terminal. Load the Visual Studio compiler first, as shown in *Build from the command line*.
- **"No case files found in the data folder":** make sure `data/` sits next to the exe. A normal build copies it there.
- **Windows says a Qt DLL is missing when you start the exe outside Visual Studio:** add Qt's `bin` folder to `PATH`, or run Qt's `windeployqt` on `ParadoxFiles.exe` to copy the Qt DLLs next to it.
- **No sound:** sound works on Windows only. Press Ctrl+M in case it was turned off.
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
