# Parallel Low Pass Filter

An image blurring program that applies a low pass (averaging) filter, implemented in three ways:

- **Sequential**: single-threaded baseline
- **OpenMP**: shared memory, image rows are split across threads
- **MPI**: distributed memory, image rows (plus halo rows) are split across processes

The input image is converted to grayscale, and borders are handled with zero padding. All three implementations produce the same output.

## Requirements

- Windows
- Visual Studio with the C++ desktop workload and C++/CLI support (the projects use the v145 toolset)
- [Microsoft MPI](https://learn.microsoft.com/en-us/message-passing-interface/microsoft-mpi) (runtime and SDK)

## Build

Open `ParallelLowPassFilter.sln` in Visual Studio, select **Release | x64**, and build the solution.

The executables are created in `build\<Project>\x64\Release\`.

## Run

Run the commands from the project root, since image paths are relative to it.

**Sequential**

```powershell
.\build\Sequential\x64\Release\LowPass_Sequential.exe <kernel_size> <image_path>
```

**OpenMP**

```powershell
.\build\OpenMP\x64\Release\LowPass_OpenMP.exe <kernel_size> <num_threads> <image_path>
```

**MPI**

```powershell
mpiexec -n <num_processes> .\build\MPI\x64\Release\LowPass_MPI.exe <kernel_size> <image_path>
```

| Argument | Description | Default |
|---|---|---|
| `kernel_size` | Odd number >= 3 | `3` |
| `num_threads` | Number of OpenMP threads | `4` |
| `image_path` | Path to the input image | `data/input/lena.png` |

For example, to blur Lena with a 7x7 kernel using 8 threads:

```powershell
.\build\OpenMP\x64\Release\LowPass_OpenMP.exe 7 8 data/input/lena.png
```

## Output

Each program prints its execution time in milliseconds and saves the blurred image in `data/output/`:

| Implementation | Output file |
|---|---|
| Sequential | `outputRes1.png` |
| OpenMP | `outputRes2.png` |
| MPI | `outputRes3.png` |

## Project Structure

```
├── src/
│   ├── Sequential/
│   ├── OpenMP/
│   └── MPI/
├── data/
│   ├── input/          # input images
│   └── output/         # blurred images
├── benchmarks/         # timing results
├── docs/               # report and images
└── ParallelLowPassFilter.sln
```
