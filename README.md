# Parallel Low Pass Filter (Blurring)

High-Performance Computing (HPC) Course Project #1 — Image Low-Pass Filtering (Convolution Blurring) implemented using **Sequential**, **OpenMP**, and **MPI** approaches.

## Project Requirements Summary

- **Approaches (All Compulsory):**
  1. **Sequential** (`src/Sequential`)
  2. **OpenMP** (`src/OpenMP`) — shared-memory parallelism with dynamic thread count
  3. **MPI** (`src/MPI`) — distributed-memory parallelism with dynamic process count
- **Core Functionality:**
  - 2D image convolution using a low-pass (averaging/blurring) kernel
  - Border handling via **zero padding** or **border replication**
  - Support for **dynamic input image sizes** and **dynamic number of threads / MPI processes**
  - **Bonus:** Support for **dynamic kernel filter size** (e.g. `3x3`, `5x5`, `7x7`, `k x k`) instead of fixed `3x3`
- **Deliverables:**
  1. Project source code
  2. Project report (`docs/report/`):
     - Description of Sequential, OpenMP, and MPI implementations
     - Input & output screenshots (`docs/images/`)
     - Execution time comparison across approaches, image sizes, and thread/process counts, plus conclusion
- **Deadlines:**
  - **LMS Submission:** `19/12/2026 11:59 PM`
  - **Project Discussions:** Starting `20/12/2026`

---

## Repository Structure

```text
.
├── ParallelLowPassFilter.sln       # Visual Studio solution containing all 3 projects
├── src/
│   ├── Sequential/                 # Sequential C++ starter project
│   │   ├── Sequential.vcxproj
│   │   └── Source.cpp
│   ├── OpenMP/                     # OpenMP C++ starter project (/openmp enabled)
│   │   ├── OpenMP.vcxproj
│   │   └── Source.cpp
│   └── MPI/                        # MS-MPI C++ starter project (msmpi.lib linked)
│       ├── MPI.vcxproj
│       └── Source.cpp
├── data/
│   ├── input/                      # Place test images & course datasets here
│   └── output/                     # Filtered output images (ignored by git)
├── benchmarks/
│   └── results.csv                 # Execution time, speedup, and efficiency log
└── docs/
    ├── images/                     # Input/output screenshots & charts for the report
    └── report/                     # Final report (.docx / .pdf)
```

---

## Prerequisites

1. **Visual Studio** (C++ Desktop Development + **C++/CLI support** for `System.Drawing` image I/O used in the starter `Source.cpp`).
   - Configured for toolset `v145` (Visual Studio 2026). If a teammate uses VS 2022 (`v143`) or VS 2019 (`v142`), right-click the solution in Visual Studio and select **Retarget solution**.
2. **Microsoft MPI (MS-MPI)** (both Runtime and SDK) for `src/MPI`:
   - Default SDK path expected: `C:\Program Files (x86)\Microsoft SDKs\MPI\` (or via `MSMPI_INC`, `MSMPI_LIB32`, `MSMPI_LIB64`).
   - Default `mpiexec` path: `C:\Program Files\Microsoft MPI\Bin\mpiexec.exe`.

---

## Building & Running

Open `ParallelLowPassFilter.sln` in Visual Studio and select `Release | x64` (recommended for benchmarking) or `Debug | x64`.

All executables are built into `build/<ProjectName>/<Platform>/<Configuration>/`, and the Visual Studio debugger working directory is set to the repository root so `data/input/...` and `data/output/...` resolve consistently.

### 1. Sequential
Build `Sequential` and press **F5** (or run from the repository root):
```powershell
.\build\Sequential\x64\Release\LowPass_Sequential.exe
```

### 2. OpenMP
Build `OpenMP` (OpenMP support `/openmp` is pre-enabled) and run from Visual Studio or the repository root:
```powershell
.\build\OpenMP\x64\Release\LowPass_OpenMP.exe
```

### 3. MPI
Build `MPI` and launch with a dynamic number of processes `<P>` from the repository root:
```powershell
mpiexec -n 4 .\build\MPI\x64\Release\LowPass_MPI.exe
```

---

## Team Git Workflow

```bash
# Clone the repo
git clone <your-repo-url>
cd <repo-folder>

# Create a feature branch for your work
git checkout -b feature/openmp-filter

# Stage, commit, and push your changes
git add .
git commit -m "Implement OpenMP low-pass filter"
git push -u origin feature/openmp-filter
```

> **Note:** Build artifacts (`build/`, `.vs/`, `*.user`) and generated images in `data/output/` are excluded via `.gitignore`.
