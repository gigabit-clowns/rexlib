# A8 matching spike: NVIDIA RTX PRO 4500 Blackwell, 2026-12-16

## Machine

- GPU: NVIDIA RTX PRO 4500 Blackwell
- Compute capability: 12.0
- Multiprocessors: 82
- Memory: 32118 MiB, 31827 MiB free
- CUDA runtime: 13.1, driver API: 13.2, compiled with CUDA 13.1
- TF32 MMA unit: built
- FP64 MMA unit: built
- cuBLAS mark: built
- Driver: 595.99.02
- Power limit: 200.00 W
- Toolkit: Cuda compilation tools, release 13.1, V13.1.115 Build cuda_13.1.r13.1/compiler.37061995_0 
- Host compiler: c++ (Ubuntu 12.4.0-2ubuntu1~24.04.1) 12.4.0
- CMake: cmake version 3.28.3
- Architectures: native
- Commit: 701fada8 (with local changes)
- Host: Linux 7.0.0-38-generic x86_64
- The sweep took: 264 s

## Tensor-core units

- tf32: built, and a small product is right
- f64: built, and a small product is right

## Check

<details><summary>check: passed</summary>


#### check: n=32 N=64 box c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.006 | 0.006 | 1.00 | 0.6469 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 2.589 | row sample |  |  |
| L live lists | 0.017 | 0.017 | 1.00 | 28 | hypothesis |  |  |
| P power | 0.021 | 0.021 | 1.00 | 0.4156 | pair sample |  |  |
| P power K/4 | 0.010 | 0.010 | 1.00 | 0.2037 | pair sample | 0 | 0.519 |
| P power K/16 | 0.010 | 0.010 | 1.00 | 0.185 | pair sample | 0 | 0.58 |
| P power K/64 | 0.011 | 0.011 | 1.00 | 0.2069 | pair sample | 0 | 0.58 |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.3443 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 10.72 | hypothesis |  |  |
| Q p into scratch | 0.005 | 0.005 | 1.00 | 0.8224 | row sample |  |  |
| M2 cores 8x128 | 0.025 | 0.025 | 1.00 | 1.626 | hypothesis sample | 0 | 0.629 |
| M2 cores 8x128, Q p in scratch | 0.025 | 0.025 | 1.00 | 1.614 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 8x128 | 0.023 | 0.023 | 1.00 | 1.468 | hypothesis sample | 0 | 2 |
| M3 3xTF32 8x128, Q p in scratch | 0.023 | 0.023 | 1.00 | 1.489 | hypothesis sample | 0 | 2 |
| M3 TF32 8x128 | 0.019 | 0.019 | 1.00 | 1.211 | hypothesis sample | 0 | 860 |
| M3 TF32 8x128, Q p in scratch | 0.018 | 0.018 | 1.00 | 1.153 | hypothesis sample | 0 | 860 |
| M2 cores 32x128 | 0.039 | 0.039 | 1.00 | 2.534 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 32x128 | 0.041 | 0.041 | 1.00 | 2.681 | hypothesis sample | 0 | 2 |
| M3 TF32 32x128 | 0.035 | 0.035 | 1.00 | 2.249 | hypothesis sample | 0 | 860 |
| M2 cores 64x128 | 0.068 | 0.068 | 1.00 | 4.401 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 64x128 | 0.069 | 0.069 | 1.00 | 4.498 | hypothesis sample | 0 | 2 |
| M3 TF32 64x128 | 0.049 | 0.049 | 1.00 | 3.209 | hypothesis sample | 0 | 860 |
| M2 cores 128x64 | 0.086 | 0.086 | 1.00 | 5.605 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 128x64 | 0.074 | 0.074 | 1.00 | 4.798 | hypothesis sample | 0 | 2 |
| M3 TF32 128x64 | 0.055 | 0.055 | 1.00 | 3.599 | hypothesis sample | 0 | 860 |
| M2 cores 256x64 | 0.088 | 0.088 | 1.00 | 5.732 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 256x64 | 0.087 | 0.087 | 1.00 | 5.659 | hypothesis sample | 0 | 2 |
| M3 TF32 256x64 | 0.055 | 0.055 | 1.00 | 3.58 | hypothesis sample | 0 | 860 |
| M2 cores 8x128 K/4 parts | 0.012 | 0.012 | 1.00 | 0.7518 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 8x128 K/4 parts | 0.013 | 0.013 | 1.00 | 0.812 | hypothesis sample | 0 | 0.701 |
| M3 TF32 8x128 K/4 parts | 0.008 | 0.008 | 1.00 | 0.5234 | hypothesis sample | 0 | 859 |
| M2 cores 32x128 K/4 parts | 0.015 | 0.015 | 1.00 | 0.9616 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 32x128 K/4 parts | 0.018 | 0.018 | 1.00 | 1.146 | hypothesis sample | 0 | 0.701 |
| M3 TF32 32x128 K/4 parts | 0.017 | 0.017 | 1.00 | 1.078 | hypothesis sample | 0 | 859 |
| M2 cores 64x128 K/4 parts | 0.024 | 0.024 | 1.00 | 1.587 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 64x128 K/4 parts | 0.030 | 0.030 | 1.00 | 1.952 | hypothesis sample | 0 | 0.701 |
| M3 TF32 64x128 K/4 parts | 0.024 | 0.024 | 1.00 | 1.537 | hypothesis sample | 0 | 859 |
| M2 cores 128x64 K/4 parts | 0.030 | 0.030 | 1.00 | 1.946 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 128x64 K/4 parts | 0.031 | 0.031 | 1.00 | 2.01 | hypothesis sample | 0 | 0.701 |
| M3 TF32 128x64 K/4 parts | 0.026 | 0.026 | 1.00 | 1.686 | hypothesis sample | 0 | 859 |
| M2 cores 256x64 K/4 parts | 0.030 | 0.030 | 1.00 | 1.938 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 256x64 K/4 parts | 0.035 | 0.035 | 1.00 | 2.285 | hypothesis sample | 0 | 0.701 |
| M3 TF32 256x64 K/4 parts | 0.026 | 0.026 | 1.00 | 1.693 | hypothesis sample | 0 | 859 |
| M2 cores K/4 atomicAdd | 0.014 | 0.014 | 1.00 | 0.8889 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 K/4 atomicAdd | 0.011 | 0.011 | 1.00 | 0.7352 | hypothesis sample | 0 | 0.701 |
| M2 cores 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5587 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 8x128 K/16 parts | 0.007 | 0.007 | 1.00 | 0.4237 | hypothesis sample | 0 | 0.51 |
| M3 TF32 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5587 | hypothesis sample | 0 | 859 |
| M2 cores 32x128 K/16 parts | 0.010 | 0.010 | 1.00 | 0.6251 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 32x128 K/16 parts | 0.014 | 0.014 | 1.00 | 0.891 | hypothesis sample | 0 | 0.51 |
| M3 TF32 32x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.7477 | hypothesis sample | 0 | 859 |
| M2 cores 64x128 K/16 parts | 0.017 | 0.017 | 1.00 | 1.094 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 64x128 K/16 parts | 0.020 | 0.020 | 1.00 | 1.288 | hypothesis sample | 0 | 0.51 |
| M3 TF32 64x128 K/16 parts | 0.018 | 0.018 | 1.00 | 1.153 | hypothesis sample | 0 | 859 |
| M2 cores 128x64 K/16 parts | 0.016 | 0.016 | 1.00 | 1.011 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 128x64 K/16 parts | 0.020 | 0.020 | 1.00 | 1.286 | hypothesis sample | 0 | 0.51 |
| M3 TF32 128x64 K/16 parts | 0.018 | 0.018 | 1.00 | 1.157 | hypothesis sample | 0 | 859 |
| M2 cores 256x64 K/16 parts | 0.017 | 0.017 | 1.00 | 1.092 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 256x64 K/16 parts | 0.022 | 0.022 | 1.00 | 1.416 | hypothesis sample | 0 | 0.51 |
| M3 TF32 256x64 K/16 parts | 0.020 | 0.020 | 1.00 | 1.283 | hypothesis sample | 0 | 859 |
| M2 cores K/16 atomicAdd | 0.008 | 0.008 | 1.00 | 0.5421 | hypothesis sample | 5 | 0.522 |
| M3 3xTF32 K/16 atomicAdd | 0.009 | 0.009 | 1.00 | 0.6106 | hypothesis sample | 3 | 0.51 |
| M2 cores 8x128 K/64 parts | 0.006 | 0.006 | 1.00 | 0.3676 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 8x128 K/64 parts | 0.008 | 0.008 | 1.00 | 0.4984 | hypothesis sample | 0 | 0.395 |
| M3 TF32 8x128 K/64 parts | 0.006 | 0.006 | 1.00 | 0.4154 | hypothesis sample | 0 | 859 |
| M2 cores 32x128 K/64 parts | 0.009 | 0.009 | 1.00 | 0.6127 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 32x128 K/64 parts | 0.012 | 0.012 | 1.00 | 0.7539 | hypothesis sample | 0 | 0.395 |
| M3 TF32 32x128 K/64 parts | 0.011 | 0.011 | 1.00 | 0.7227 | hypothesis sample | 0 | 859 |
| M2 cores 64x128 K/64 parts | 0.015 | 0.015 | 1.00 | 1.001 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 64x128 K/64 parts | 0.028 | 0.028 | 1.00 | 1.828 | hypothesis sample | 0 | 0.395 |
| M3 TF32 64x128 K/64 parts | 0.016 | 0.016 | 1.00 | 1.024 | hypothesis sample | 0 | 859 |
| M2 cores 128x64 K/64 parts | 0.017 | 0.017 | 1.00 | 1.121 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 128x64 K/64 parts | 0.028 | 0.028 | 1.00 | 1.815 | hypothesis sample | 0 | 0.395 |
| M3 TF32 128x64 K/64 parts | 0.018 | 0.018 | 1.00 | 1.151 | hypothesis sample | 0 | 859 |
| M2 cores 256x64 K/64 parts | 0.022 | 0.022 | 1.00 | 1.425 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 256x64 K/64 parts | 0.038 | 0.038 | 1.00 | 2.486 | hypothesis sample | 0 | 0.395 |
| M3 TF32 256x64 K/64 parts | 0.035 | 0.035 | 1.00 | 2.27 | hypothesis sample | 0 | 859 |
| M2 cores K/64 atomicAdd | 0.009 | 0.009 | 1.00 | 0.5753 | hypothesis sample | 7 | 0.522 |
| M3 3xTF32 K/64 atomicAdd | 0.008 | 0.008 | 1.00 | 0.5358 | hypothesis sample | 8 | 0.395 |
| M2 cores K/3 parts | 0.012 | 0.012 | 1.00 | 0.756 | hypothesis sample | 0 | 0.522 |
| M2 cores K/3 atomicAdd | 0.012 | 0.012 | 1.00 | 0.8079 | hypothesis sample | 0 | 0.394 |
| M2 cores per 32 then double | 0.029 | 0.029 | 1.00 | 1.884 | hypothesis sample | 0 | 0.522 |
| M2 cores, double products | 0.322 | 0.322 | 1.00 | 20.88 | hypothesis sample | 0 | 0.395 |
| M3 TF32 K/3 parts | 0.012 | 0.012 | 1.00 | 0.7477 | hypothesis sample | 0 | 859 |
| M3 3xTF32 K/3 parts | 0.012 | 0.012 | 1.00 | 0.7539 | hypothesis sample | 0 | 0.878 |
| M3 3xTF32 per 32 then double | 0.033 | 0.033 | 1.00 | 2.116 | hypothesis sample | 0 | 0.511 |
| M1 fused | 0.073 | 0.073 | 1.00 | 4.75 | hypothesis sample | 0 | 6.6 |
| M1t fused, tables | 0.073 | 0.073 | 1.00 | 4.731 | hypothesis sample | 0 | 0.265 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.05 ms (E 12 %); M3 3xTF32 0.05 ms (E 12 %); M3 TF32 0.05 ms (E 12 %); M1 fused + L + F 0.10 ms; M1t fused, tables + L + F 0.10 ms;

#### check: n=32 N=64 box c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.015 | 0.015 | 1.00 | 25.39 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.011 | 0.011 | 1.00 | 0.7103 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.8951 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.12 | image sample |  |  |
| K1 whole | 0.030 | 0.030 | 1.00 | 1.929 | hypothesis sample | 37 | 0.756 |
| K2 whole | 0.031 | 0.031 | 1.00 | 2.006 | hypothesis sample | 0 | 0.608 |

#### check: n=32 N=64 box c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 22.88 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.011 | 0.011 | 1.00 | 0.6833 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.891 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16 | image sample |  |  |
| K1 whole | 0.030 | 0.030 | 1.00 | 1.95 | hypothesis sample | 8 | 0.574 |
| K2 whole | 0.030 | 0.030 | 1.00 | 1.961 | hypothesis sample | 0 | 0.411 |

#### check: n=32 N=64 linear c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.006 | 0.006 | 1.00 | 0.5786 | slice sample |  |  |
| E coarse | 0.005 | 0.005 | 1.00 | 0.5071 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 2.486 | row sample |  |  |
| L live lists | 0.013 | 0.013 | 1.00 | 21.17 | hypothesis |  |  |
| P power | 0.018 | 0.018 | 1.00 | 0.3477 | pair sample |  |  |
| P power K/4 | 0.010 | 0.010 | 1.00 | 0.1875 | pair sample | 0 | 0.537 |
| P power K/16 | 0.007 | 0.007 | 1.00 | 0.1452 | pair sample | 0 | 0.478 |
| P power K/64 | 0.010 | 0.010 | 1.00 | 0.1963 | pair sample | 0 | 0.537 |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.2104 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 6.613 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.5832 | row sample |  |  |
| M2 cores 8x128 | 0.022 | 0.022 | 1.00 | 1.439 | hypothesis sample | 0 | 0.451 |
| M2 cores 8x128, Q p in scratch | 0.024 | 0.024 | 1.00 | 1.549 | hypothesis sample | 0 | 0.534 |
| M3 3xTF32 8x128 | 0.024 | 0.024 | 1.00 | 1.547 | hypothesis sample | 0 | 2.58 |
| M3 3xTF32 8x128, Q p in scratch | 0.024 | 0.024 | 1.00 | 1.553 | hypothesis sample | 0 | 2.58 |
| M3 TF32 8x128 | 0.018 | 0.018 | 1.00 | 1.161 | hypothesis sample | 0 | 632 |
| M3 TF32 8x128, Q p in scratch | 0.017 | 0.017 | 1.00 | 1.09 | hypothesis sample | 0 | 632 |
| M2 cores 32x128 | 0.038 | 0.038 | 1.00 | 2.49 | hypothesis sample | 0 | 0.451 |
| M3 3xTF32 32x128 | 0.040 | 0.040 | 1.00 | 2.584 | hypothesis sample | 0 | 2.58 |
| M3 TF32 32x128 | 0.034 | 0.034 | 1.00 | 2.212 | hypothesis sample | 0 | 632 |
| M2 cores 64x128 | 0.068 | 0.068 | 1.00 | 4.442 | hypothesis sample | 0 | 0.451 |
| M3 3xTF32 64x128 | 0.068 | 0.068 | 1.00 | 4.444 | hypothesis sample | 0 | 2.58 |
| M3 TF32 64x128 | 0.046 | 0.046 | 1.00 | 3.018 | hypothesis sample | 0 | 632 |
| M2 cores 128x64 | 0.085 | 0.085 | 1.00 | 5.539 | hypothesis sample | 0 | 0.451 |
| M3 3xTF32 128x64 | 0.073 | 0.073 | 1.00 | 4.708 | hypothesis sample | 0 | 2.58 |
| M3 TF32 128x64 | 0.054 | 0.054 | 1.00 | 3.514 | hypothesis sample | 0 | 632 |
| M2 cores 256x64 | 0.087 | 0.087 | 1.00 | 5.67 | hypothesis sample | 0 | 0.451 |
| M3 3xTF32 256x64 | 0.087 | 0.087 | 1.00 | 5.641 | hypothesis sample | 0 | 2.58 |
| M3 TF32 256x64 | 0.054 | 0.054 | 1.00 | 3.514 | hypothesis sample | 0 | 632 |
| M2 cores 8x128 K/4 parts | 0.011 | 0.011 | 1.00 | 0.6874 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 8x128 K/4 parts | 0.011 | 0.011 | 1.00 | 0.7456 | hypothesis sample | 0 | 0.668 |
| M3 TF32 8x128 K/4 parts | 0.010 | 0.010 | 1.00 | 0.6272 | hypothesis sample | 0 | 631 |
| M2 cores 32x128 K/4 parts | 0.014 | 0.014 | 1.00 | 0.893 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 32x128 K/4 parts | 0.018 | 0.018 | 1.00 | 1.146 | hypothesis sample | 0 | 0.668 |
| M3 TF32 32x128 K/4 parts | 0.016 | 0.016 | 1.00 | 1.024 | hypothesis sample | 0 | 631 |
| M2 cores 64x128 K/4 parts | 0.026 | 0.026 | 1.00 | 1.684 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 64x128 K/4 parts | 0.030 | 0.030 | 1.00 | 1.919 | hypothesis sample | 0 | 0.668 |
| M3 TF32 64x128 K/4 parts | 0.024 | 0.024 | 1.00 | 1.535 | hypothesis sample | 0 | 631 |
| M2 cores 128x64 K/4 parts | 0.030 | 0.030 | 1.00 | 1.95 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 128x64 K/4 parts | 0.030 | 0.030 | 1.00 | 1.948 | hypothesis sample | 0 | 0.668 |
| M3 TF32 128x64 K/4 parts | 0.026 | 0.026 | 1.00 | 1.682 | hypothesis sample | 0 | 631 |
| M2 cores 256x64 K/4 parts | 0.030 | 0.030 | 1.00 | 1.946 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 256x64 K/4 parts | 0.034 | 0.034 | 1.00 | 2.214 | hypothesis sample | 0 | 0.668 |
| M3 TF32 256x64 K/4 parts | 0.026 | 0.026 | 1.00 | 1.686 | hypothesis sample | 0 | 631 |
| M2 cores K/4 atomicAdd | 0.011 | 0.011 | 1.00 | 0.7207 | hypothesis sample | 2 | 0.382 |
| M3 3xTF32 K/4 atomicAdd | 0.011 | 0.011 | 1.00 | 0.731 | hypothesis sample | 0 | 0.668 |
| M2 cores 8x128 K/16 parts | 0.007 | 0.007 | 1.00 | 0.4548 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 8x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.4943 | hypothesis sample | 0 | 0.285 |
| M3 TF32 8x128 K/16 parts | 0.007 | 0.007 | 1.00 | 0.4818 | hypothesis sample | 0 | 631 |
| M2 cores 32x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5898 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 32x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.756 | hypothesis sample | 0 | 0.285 |
| M3 TF32 32x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.7871 | hypothesis sample | 0 | 631 |
| M2 cores 64x128 K/16 parts | 0.016 | 0.016 | 1.00 | 1.022 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 64x128 K/16 parts | 0.020 | 0.020 | 1.00 | 1.283 | hypothesis sample | 0 | 0.285 |
| M3 TF32 64x128 K/16 parts | 0.017 | 0.017 | 1.00 | 1.119 | hypothesis sample | 0 | 631 |
| M2 cores 128x64 K/16 parts | 0.016 | 0.016 | 1.00 | 1.018 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 128x64 K/16 parts | 0.020 | 0.020 | 1.00 | 1.281 | hypothesis sample | 0 | 0.285 |
| M3 TF32 128x64 K/16 parts | 0.018 | 0.018 | 1.00 | 1.142 | hypothesis sample | 0 | 631 |
| M2 cores 256x64 K/16 parts | 0.017 | 0.017 | 1.00 | 1.082 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 256x64 K/16 parts | 0.022 | 0.022 | 1.00 | 1.418 | hypothesis sample | 0 | 0.285 |
| M3 TF32 256x64 K/16 parts | 0.017 | 0.017 | 1.00 | 1.13 | hypothesis sample | 0 | 631 |
| M2 cores K/16 atomicAdd | 0.009 | 0.009 | 1.00 | 0.5857 | hypothesis sample | 10 | 0.382 |
| M3 3xTF32 K/16 atomicAdd | 0.010 | 0.010 | 1.00 | 0.6293 | hypothesis sample | 4 | 0.285 |
| M2 cores 8x128 K/64 parts | 0.006 | 0.006 | 1.00 | 0.4133 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 8x128 K/64 parts | 0.008 | 0.008 | 1.00 | 0.4881 | hypothesis sample | 0 | 0.275 |
| M3 TF32 8x128 K/64 parts | 0.007 | 0.007 | 1.00 | 0.4839 | hypothesis sample | 0 | 631 |
| M2 cores 32x128 K/64 parts | 0.008 | 0.008 | 1.00 | 0.5462 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 32x128 K/64 parts | 0.011 | 0.011 | 1.00 | 0.6916 | hypothesis sample | 0 | 0.275 |
| M3 TF32 32x128 K/64 parts | 0.010 | 0.010 | 1.00 | 0.6771 | hypothesis sample | 0 | 631 |
| M2 cores 64x128 K/64 parts | 0.016 | 0.016 | 1.00 | 1.009 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 64x128 K/64 parts | 0.028 | 0.028 | 1.00 | 1.819 | hypothesis sample | 0 | 0.275 |
| M3 TF32 64x128 K/64 parts | 0.016 | 0.016 | 1.00 | 1.022 | hypothesis sample | 0 | 631 |
| M2 cores 128x64 K/64 parts | 0.016 | 0.016 | 1.00 | 1.053 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 128x64 K/64 parts | 0.028 | 0.028 | 1.00 | 1.811 | hypothesis sample | 0 | 0.275 |
| M3 TF32 128x64 K/64 parts | 0.016 | 0.016 | 1.00 | 1.018 | hypothesis sample | 0 | 631 |
| M2 cores 256x64 K/64 parts | 0.022 | 0.022 | 1.00 | 1.416 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 256x64 K/64 parts | 0.038 | 0.038 | 1.00 | 2.48 | hypothesis sample | 0 | 0.275 |
| M3 TF32 256x64 K/64 parts | 0.036 | 0.036 | 1.00 | 2.345 | hypothesis sample | 0 | 631 |
| M2 cores K/64 atomicAdd | 0.008 | 0.008 | 1.00 | 0.5358 | hypothesis sample | 14 | 0.321 |
| M3 3xTF32 K/64 atomicAdd | 0.009 | 0.009 | 1.00 | 0.6147 | hypothesis sample | 14 | 0.207 |
| M2 cores K/3 parts | 0.012 | 0.012 | 1.00 | 0.7518 | hypothesis sample | 0 | 0.376 |
| M2 cores K/3 atomicAdd | 0.012 | 0.012 | 1.00 | 0.7996 | hypothesis sample | 3 | 0.376 |
| M2 cores per 32 then double | 0.029 | 0.029 | 1.00 | 1.88 | hypothesis sample | 0 | 0.321 |
| M2 cores, double products | 0.321 | 0.321 | 1.00 | 20.83 | hypothesis sample | 0 | 0.275 |
| M3 TF32 K/3 parts | 0.010 | 0.010 | 1.00 | 0.6542 | hypothesis sample | 0 | 632 |
| M3 3xTF32 K/3 parts | 0.012 | 0.012 | 1.00 | 0.756 | hypothesis sample | 0 | 0.923 |
| M3 3xTF32 per 32 then double | 0.032 | 0.032 | 1.00 | 2.05 | hypothesis sample | 0 | 0.275 |
| M1 fused | 0.089 | 0.089 | 1.00 | 5.796 | hypothesis sample | 0 | 9.62 |
| M1t fused, tables | 0.083 | 0.083 | 1.00 | 5.404 | hypothesis sample | 0 | 0.189 |
| M1 fused, coarse | 0.090 | 0.090 | 1.00 | 5.84 | hypothesis sample | 0 | 6.39e+03 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.04 ms (E 13 %); M3 3xTF32 0.05 ms (E 12 %); M3 TF32 0.05 ms (E 12 %); with E coarse and M3 3xTF32 0.05 ms (E 11 %); M1 fused + L + F 0.11 ms; M1t fused, tables + L + F 0.10 ms;

#### check: n=32 N=64 linear c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 20.59 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.012 | 0.012 | 1.00 | 0.8017 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.8847 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.17 | image sample |  |  |
| K1 whole | 0.028 | 0.028 | 1.00 | 1.815 | hypothesis sample | 39 | 0.511 |
| K2 whole | 0.031 | 0.031 | 1.00 | 1.996 | hypothesis sample | 0 | 0.511 |

#### check: n=32 N=64 linear c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 20.75 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.011 | 0.011 | 1.00 | 0.6916 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.893 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 15.45 | image sample |  |  |
| K1 whole | 0.030 | 0.030 | 1.00 | 1.954 | hypothesis sample | 12 | 0.469 |
| K2 whole | 0.031 | 0.031 | 1.00 | 2.025 | hypothesis sample | 0 | 0.565 |

#### check: n=32 N=64 kb1.5 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.008 | 0.008 | 1.00 | 0.8354 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.121 | row sample |  |  |
| L live lists | 0.013 | 0.013 | 1.00 | 22.24 | hypothesis |  |  |
| P power | 0.018 | 0.018 | 1.00 | 0.3564 | pair sample |  |  |
| P power K/4 | 0.010 | 0.010 | 1.00 | 0.1969 | pair sample | 0 | 0.565 |
| P power K/16 | 0.008 | 0.008 | 1.00 | 0.1645 | pair sample | 0 | 0.676 |
| P power K/64 | 0.010 | 0.010 | 1.00 | 0.2044 | pair sample | 0 | 0.676 |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.2191 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 9.653 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.628 | row sample |  |  |
| M2 cores 8x128 | 0.024 | 0.024 | 1.00 | 1.564 | hypothesis sample | 0 | 0.72 |
| M2 cores 8x128, Q p in scratch | 0.024 | 0.024 | 1.00 | 1.562 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 8x128 | 0.024 | 0.024 | 1.00 | 1.543 | hypothesis sample | 0 | 2.36 |
| M3 3xTF32 8x128, Q p in scratch | 0.023 | 0.023 | 1.00 | 1.497 | hypothesis sample | 0 | 2.36 |
| M3 TF32 8x128 | 0.017 | 0.017 | 1.00 | 1.119 | hypothesis sample | 0 | 583 |
| M3 TF32 8x128, Q p in scratch | 0.018 | 0.018 | 1.00 | 1.146 | hypothesis sample | 0 | 583 |
| M2 cores 32x128 | 0.037 | 0.037 | 1.00 | 2.409 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 32x128 | 0.039 | 0.039 | 1.00 | 2.54 | hypothesis sample | 0 | 2.36 |
| M3 TF32 32x128 | 0.034 | 0.034 | 1.00 | 2.208 | hypothesis sample | 0 | 583 |
| M2 cores 64x128 | 0.068 | 0.068 | 1.00 | 4.409 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 64x128 | 0.069 | 0.069 | 1.00 | 4.469 | hypothesis sample | 0 | 2.36 |
| M3 TF32 64x128 | 0.048 | 0.048 | 1.00 | 3.144 | hypothesis sample | 0 | 583 |
| M2 cores 128x64 | 0.085 | 0.085 | 1.00 | 5.533 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 128x64 | 0.073 | 0.073 | 1.00 | 4.71 | hypothesis sample | 0 | 2.36 |
| M3 TF32 128x64 | 0.055 | 0.055 | 1.00 | 3.539 | hypothesis sample | 0 | 583 |
| M2 cores 256x64 | 0.087 | 0.087 | 1.00 | 5.668 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 256x64 | 0.087 | 0.087 | 1.00 | 5.637 | hypothesis sample | 0 | 2.36 |
| M3 TF32 256x64 | 0.054 | 0.054 | 1.00 | 3.512 | hypothesis sample | 0 | 583 |
| M2 cores 8x128 K/4 parts | 0.009 | 0.009 | 1.00 | 0.6106 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 8x128 K/4 parts | 0.010 | 0.010 | 1.00 | 0.6272 | hypothesis sample | 0 | 0.72 |
| M3 TF32 8x128 K/4 parts | 0.010 | 0.010 | 1.00 | 0.6168 | hypothesis sample | 0 | 581 |
| M2 cores 32x128 K/4 parts | 0.014 | 0.014 | 1.00 | 0.8868 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 32x128 K/4 parts | 0.018 | 0.018 | 1.00 | 1.151 | hypothesis sample | 0 | 0.72 |
| M3 TF32 32x128 K/4 parts | 0.016 | 0.016 | 1.00 | 1.02 | hypothesis sample | 0 | 581 |
| M2 cores 64x128 K/4 parts | 0.025 | 0.025 | 1.00 | 1.651 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 64x128 K/4 parts | 0.030 | 0.030 | 1.00 | 1.944 | hypothesis sample | 0 | 0.72 |
| M3 TF32 64x128 K/4 parts | 0.024 | 0.024 | 1.00 | 1.547 | hypothesis sample | 0 | 581 |
| M2 cores 128x64 K/4 parts | 0.031 | 0.031 | 1.00 | 2.012 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 128x64 K/4 parts | 0.031 | 0.031 | 1.00 | 2.017 | hypothesis sample | 0 | 0.72 |
| M3 TF32 128x64 K/4 parts | 0.025 | 0.025 | 1.00 | 1.651 | hypothesis sample | 0 | 581 |
| M2 cores 256x64 K/4 parts | 0.030 | 0.030 | 1.00 | 1.94 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 256x64 K/4 parts | 0.034 | 0.034 | 1.00 | 2.193 | hypothesis sample | 0 | 0.72 |
| M3 TF32 256x64 K/4 parts | 0.026 | 0.026 | 1.00 | 1.68 | hypothesis sample | 0 | 581 |
| M2 cores K/4 atomicAdd | 0.013 | 0.013 | 1.00 | 0.8204 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 K/4 atomicAdd | 0.011 | 0.011 | 1.00 | 0.729 | hypothesis sample | 0 | 0.72 |
| M2 cores 8x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.4964 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 8x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.4964 | hypothesis sample | 0 | 0.465 |
| M3 TF32 8x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.4901 | hypothesis sample | 0 | 581 |
| M2 cores 32x128 K/16 parts | 0.010 | 0.010 | 1.00 | 0.6189 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 32x128 K/16 parts | 0.013 | 0.013 | 1.00 | 0.8266 | hypothesis sample | 0 | 0.465 |
| M3 TF32 32x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.7477 | hypothesis sample | 0 | 581 |
| M2 cores 64x128 K/16 parts | 0.016 | 0.016 | 1.00 | 1.024 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 64x128 K/16 parts | 0.020 | 0.020 | 1.00 | 1.288 | hypothesis sample | 0 | 0.465 |
| M3 TF32 64x128 K/16 parts | 0.018 | 0.018 | 1.00 | 1.159 | hypothesis sample | 0 | 581 |
| M2 cores 128x64 K/16 parts | 0.016 | 0.016 | 1.00 | 1.02 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 128x64 K/16 parts | 0.020 | 0.020 | 1.00 | 1.288 | hypothesis sample | 0 | 0.465 |
| M3 TF32 128x64 K/16 parts | 0.018 | 0.018 | 1.00 | 1.148 | hypothesis sample | 0 | 581 |
| M2 cores 256x64 K/16 parts | 0.016 | 0.016 | 1.00 | 1.018 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 256x64 K/16 parts | 0.021 | 0.021 | 1.00 | 1.387 | hypothesis sample | 0 | 0.465 |
| M3 TF32 256x64 K/16 parts | 0.018 | 0.018 | 1.00 | 1.151 | hypothesis sample | 0 | 581 |
| M2 cores K/16 atomicAdd | 0.009 | 0.009 | 1.00 | 0.6127 | hypothesis sample | 8 | 0.549 |
| M3 3xTF32 K/16 atomicAdd | 0.009 | 0.009 | 1.00 | 0.6085 | hypothesis sample | 7 | 0.465 |
| M2 cores 8x128 K/64 parts | 0.005 | 0.005 | 1.00 | 0.3468 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 8x128 K/64 parts | 0.008 | 0.008 | 1.00 | 0.4922 | hypothesis sample | 0 | 0.465 |
| M3 TF32 8x128 K/64 parts | 0.006 | 0.006 | 1.00 | 0.3572 | hypothesis sample | 0 | 581 |
| M2 cores 32x128 K/64 parts | 0.008 | 0.008 | 1.00 | 0.4964 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 32x128 K/64 parts | 0.011 | 0.011 | 1.00 | 0.6937 | hypothesis sample | 0 | 0.465 |
| M3 TF32 32x128 K/64 parts | 0.010 | 0.010 | 1.00 | 0.6791 | hypothesis sample | 0 | 581 |
| M2 cores 64x128 K/64 parts | 0.016 | 0.016 | 1.00 | 1.024 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 64x128 K/64 parts | 0.027 | 0.027 | 1.00 | 1.753 | hypothesis sample | 0 | 0.465 |
| M3 TF32 64x128 K/64 parts | 0.016 | 0.016 | 1.00 | 1.02 | hypothesis sample | 0 | 581 |
| M2 cores 128x64 K/64 parts | 0.017 | 0.017 | 1.00 | 1.092 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 128x64 K/64 parts | 0.027 | 0.027 | 1.00 | 1.749 | hypothesis sample | 0 | 0.465 |
| M3 TF32 128x64 K/64 parts | 0.017 | 0.017 | 1.00 | 1.084 | hypothesis sample | 0 | 581 |
| M2 cores 256x64 K/64 parts | 0.021 | 0.021 | 1.00 | 1.352 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 256x64 K/64 parts | 0.038 | 0.038 | 1.00 | 2.486 | hypothesis sample | 0 | 0.465 |
| M3 TF32 256x64 K/64 parts | 0.036 | 0.036 | 1.00 | 2.351 | hypothesis sample | 0 | 581 |
| M2 cores K/64 atomicAdd | 0.010 | 0.010 | 1.00 | 0.6189 | hypothesis sample | 8 | 0.545 |
| M3 3xTF32 K/64 atomicAdd | 0.010 | 0.010 | 1.00 | 0.621 | hypothesis sample | 14 | 0.486 |
| M2 cores K/3 parts | 0.012 | 0.012 | 1.00 | 0.7518 | hypothesis sample | 0 | 0.465 |
| M2 cores K/3 atomicAdd | 0.013 | 0.013 | 1.00 | 0.8515 | hypothesis sample | 0 | 0.465 |
| M2 cores per 32 then double | 0.030 | 0.030 | 1.00 | 1.952 | hypothesis sample | 0 | 0.465 |
| M2 cores, double products | 0.319 | 0.319 | 1.00 | 20.73 | hypothesis sample | 0 | 0.428 |
| M3 TF32 K/3 parts | 0.012 | 0.012 | 1.00 | 0.7518 | hypothesis sample | 0 | 582 |
| M3 3xTF32 K/3 parts | 0.012 | 0.012 | 1.00 | 0.7497 | hypothesis sample | 0 | 0.955 |
| M3 3xTF32 per 32 then double | 0.032 | 0.032 | 1.00 | 2.085 | hypothesis sample | 0 | 0.503 |
| M1 fused | 0.128 | 0.128 | 1.00 | 8.336 | hypothesis sample | 0 | 6.02 |
| M1t fused, tables | 0.170 | 0.170 | 1.00 | 11.06 | hypothesis sample | 0 | 0.464 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.05 ms (E 17 %); M3 3xTF32 0.05 ms (E 16 %); M3 TF32 0.05 ms (E 17 %); M1 fused + L + F 0.15 ms; M1t fused, tables + L + F 0.19 ms;

#### check: n=32 N=64 kb1.5 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 22.67 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.010 | 0.010 | 1.00 | 0.6812 | hypothesis sample |  |  |
| K2 samples, owner | 0.013 | 0.013 | 1.00 | 0.8141 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 15.38 | image sample |  |  |
| K1 whole | 0.030 | 0.030 | 1.00 | 1.917 | hypothesis sample | 42 | 0.507 |
| K2 whole | 0.029 | 0.029 | 1.00 | 1.888 | hypothesis sample | 0 | 0.615 |

#### check: n=32 N=64 kb1.5 c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 22.61 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.010 | 0.010 | 1.00 | 0.6563 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.8951 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16 | image sample |  |  |
| K1 whole | 0.030 | 0.030 | 1.00 | 1.944 | hypothesis sample | 10 | 0.644 |
| K2 whole | 0.032 | 0.032 | 1.00 | 2.085 | hypothesis sample | 0 | 0.392 |

#### check: n=32 N=64 kb2 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.009 | 0.009 | 1.00 | 0.8972 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.00 | 1.841 | row sample |  |  |
| L live lists | 0.012 | 0.012 | 1.00 | 20.32 | hypothesis |  |  |
| P power | 0.017 | 0.017 | 1.00 | 0.3377 | pair sample |  |  |
| P power K/4 | 0.010 | 0.010 | 1.00 | 0.1963 | pair sample | 0 | 0.479 |
| P power K/16 | 0.008 | 0.008 | 1.00 | 0.1651 | pair sample | 0 | 0.662 |
| P power K/64 | 0.010 | 0.010 | 1.00 | 0.1963 | pair sample | 0 | 0.57 |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.2121 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 6.507 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.6031 | row sample |  |  |
| M2 cores 8x128 | 0.024 | 0.024 | 1.00 | 1.583 | hypothesis sample | 0 | 0.589 |
| M2 cores 8x128, Q p in scratch | 0.024 | 0.024 | 1.00 | 1.551 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 8x128 | 0.023 | 0.023 | 1.00 | 1.487 | hypothesis sample | 0 | 2.37 |
| M3 3xTF32 8x128, Q p in scratch | 0.024 | 0.024 | 1.00 | 1.547 | hypothesis sample | 0 | 2.37 |
| M3 TF32 8x128 | 0.018 | 0.018 | 1.00 | 1.144 | hypothesis sample | 0 | 670 |
| M3 TF32 8x128, Q p in scratch | 0.018 | 0.018 | 1.00 | 1.144 | hypothesis sample | 0 | 670 |
| M2 cores 32x128 | 0.036 | 0.036 | 1.00 | 2.341 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 32x128 | 0.039 | 0.039 | 1.00 | 2.544 | hypothesis sample | 0 | 2.37 |
| M3 TF32 32x128 | 0.034 | 0.034 | 1.00 | 2.208 | hypothesis sample | 0 | 670 |
| M2 cores 64x128 | 0.067 | 0.067 | 1.00 | 4.334 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 64x128 | 0.067 | 0.067 | 1.00 | 4.378 | hypothesis sample | 0 | 2.37 |
| M3 TF32 64x128 | 0.046 | 0.046 | 1.00 | 3.013 | hypothesis sample | 0 | 670 |
| M2 cores 128x64 | 0.085 | 0.085 | 1.00 | 5.535 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 128x64 | 0.074 | 0.074 | 1.00 | 4.777 | hypothesis sample | 0 | 2.37 |
| M3 TF32 128x64 | 0.054 | 0.054 | 1.00 | 3.537 | hypothesis sample | 0 | 670 |
| M2 cores 256x64 | 0.086 | 0.086 | 1.00 | 5.576 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 256x64 | 0.086 | 0.086 | 1.00 | 5.595 | hypothesis sample | 0 | 2.37 |
| M3 TF32 256x64 | 0.054 | 0.054 | 1.00 | 3.537 | hypothesis sample | 0 | 670 |
| M2 cores 8x128 K/4 parts | 0.010 | 0.010 | 1.00 | 0.6168 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 8x128 K/4 parts | 0.010 | 0.010 | 1.00 | 0.6231 | hypothesis sample | 0 | 0.836 |
| M3 TF32 8x128 K/4 parts | 0.011 | 0.011 | 1.00 | 0.6833 | hypothesis sample | 0 | 668 |
| M2 cores 32x128 K/4 parts | 0.014 | 0.014 | 1.00 | 0.8889 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 32x128 K/4 parts | 0.019 | 0.019 | 1.00 | 1.217 | hypothesis sample | 0 | 0.836 |
| M3 TF32 32x128 K/4 parts | 0.017 | 0.017 | 1.00 | 1.08 | hypothesis sample | 0 | 668 |
| M2 cores 64x128 K/4 parts | 0.025 | 0.025 | 1.00 | 1.614 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 64x128 K/4 parts | 0.030 | 0.030 | 1.00 | 1.944 | hypothesis sample | 0 | 0.836 |
| M3 TF32 64x128 K/4 parts | 0.024 | 0.024 | 1.00 | 1.547 | hypothesis sample | 0 | 668 |
| M2 cores 128x64 K/4 parts | 0.030 | 0.030 | 1.00 | 1.919 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 128x64 K/4 parts | 0.030 | 0.030 | 1.00 | 1.95 | hypothesis sample | 0 | 0.836 |
| M3 TF32 128x64 K/4 parts | 0.026 | 0.026 | 1.00 | 1.688 | hypothesis sample | 0 | 668 |
| M2 cores 256x64 K/4 parts | 0.030 | 0.030 | 1.00 | 1.954 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 256x64 K/4 parts | 0.034 | 0.034 | 1.00 | 2.214 | hypothesis sample | 0 | 0.836 |
| M3 TF32 256x64 K/4 parts | 0.026 | 0.026 | 1.00 | 1.684 | hypothesis sample | 0 | 668 |
| M2 cores K/4 atomicAdd | 0.011 | 0.011 | 1.00 | 0.7082 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 K/4 atomicAdd | 0.011 | 0.011 | 1.00 | 0.7373 | hypothesis sample | 0 | 0.836 |
| M2 cores 8x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.4922 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 8x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.4881 | hypothesis sample | 0 | 0.589 |
| M3 TF32 8x128 K/16 parts | 0.007 | 0.007 | 1.00 | 0.4237 | hypothesis sample | 0 | 668 |
| M2 cores 32x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.4922 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 32x128 K/16 parts | 0.011 | 0.011 | 1.00 | 0.7456 | hypothesis sample | 0 | 0.589 |
| M3 TF32 32x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.758 | hypothesis sample | 0 | 668 |
| M2 cores 64x128 K/16 parts | 0.016 | 0.016 | 1.00 | 1.011 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 64x128 K/16 parts | 0.020 | 0.020 | 1.00 | 1.29 | hypothesis sample | 0 | 0.589 |
| M3 TF32 64x128 K/16 parts | 0.018 | 0.018 | 1.00 | 1.155 | hypothesis sample | 0 | 668 |
| M2 cores 128x64 K/16 parts | 0.016 | 0.016 | 1.00 | 1.016 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 128x64 K/16 parts | 0.020 | 0.020 | 1.00 | 1.286 | hypothesis sample | 0 | 0.589 |
| M3 TF32 128x64 K/16 parts | 0.019 | 0.019 | 1.00 | 1.219 | hypothesis sample | 0 | 668 |
| M2 cores 256x64 K/16 parts | 0.017 | 0.017 | 1.00 | 1.08 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 256x64 K/16 parts | 0.022 | 0.022 | 1.00 | 1.421 | hypothesis sample | 0 | 0.589 |
| M3 TF32 256x64 K/16 parts | 0.018 | 0.018 | 1.00 | 1.198 | hypothesis sample | 0 | 668 |
| M2 cores K/16 atomicAdd | 0.009 | 0.009 | 1.00 | 0.5877 | hypothesis sample | 7 | 0.778 |
| M3 3xTF32 K/16 atomicAdd | 0.008 | 0.008 | 1.00 | 0.5421 | hypothesis sample | 4 | 0.589 |
| M2 cores 8x128 K/64 parts | 0.005 | 0.005 | 1.00 | 0.3551 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 8x128 K/64 parts | 0.007 | 0.007 | 1.00 | 0.4818 | hypothesis sample | 0 | 0.778 |
| M3 TF32 8x128 K/64 parts | 0.006 | 0.006 | 1.00 | 0.3593 | hypothesis sample | 0 | 668 |
| M2 cores 32x128 K/64 parts | 0.008 | 0.008 | 1.00 | 0.4881 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 32x128 K/64 parts | 0.011 | 0.011 | 1.00 | 0.7227 | hypothesis sample | 0 | 0.778 |
| M3 TF32 32x128 K/64 parts | 0.010 | 0.010 | 1.00 | 0.6251 | hypothesis sample | 0 | 668 |
| M2 cores 64x128 K/64 parts | 0.016 | 0.016 | 1.00 | 1.026 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 64x128 K/64 parts | 0.028 | 0.028 | 1.00 | 1.815 | hypothesis sample | 0 | 0.778 |
| M3 TF32 64x128 K/64 parts | 0.015 | 0.015 | 1.00 | 0.9927 | hypothesis sample | 0 | 668 |
| M2 cores 128x64 K/64 parts | 0.018 | 0.018 | 1.00 | 1.151 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 128x64 K/64 parts | 0.028 | 0.028 | 1.00 | 1.786 | hypothesis sample | 0 | 0.778 |
| M3 TF32 128x64 K/64 parts | 0.015 | 0.015 | 1.00 | 0.9886 | hypothesis sample | 0 | 668 |
| M2 cores 256x64 K/64 parts | 0.020 | 0.020 | 1.00 | 1.279 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 256x64 K/64 parts | 0.039 | 0.039 | 1.00 | 2.538 | hypothesis sample | 0 | 0.778 |
| M3 TF32 256x64 K/64 parts | 0.036 | 0.036 | 1.00 | 2.316 | hypothesis sample | 0 | 668 |
| M2 cores K/64 atomicAdd | 0.008 | 0.008 | 1.00 | 0.5421 | hypothesis sample | 4 | 0.778 |
| M3 3xTF32 K/64 atomicAdd | 0.008 | 0.008 | 1.00 | 0.5421 | hypothesis sample | 6 | 0.589 |
| M2 cores K/3 parts | 0.012 | 0.012 | 1.00 | 0.7477 | hypothesis sample | 0 | 0.589 |
| M2 cores K/3 atomicAdd | 0.013 | 0.013 | 1.00 | 0.8723 | hypothesis sample | 0 | 0.589 |
| M2 cores per 32 then double | 0.028 | 0.028 | 1.00 | 1.807 | hypothesis sample | 0 | 0.589 |
| M2 cores, double products | 0.320 | 0.320 | 1.00 | 20.75 | hypothesis sample | 0 | 0.589 |
| M3 TF32 K/3 parts | 0.010 | 0.010 | 1.00 | 0.6168 | hypothesis sample | 0 | 669 |
| M3 3xTF32 K/3 parts | 0.011 | 0.011 | 1.00 | 0.7186 | hypothesis sample | 0 | 1.03 |
| M3 3xTF32 per 32 then double | 0.032 | 0.032 | 1.00 | 2.083 | hypothesis sample | 0 | 0.589 |
| M1 fused | 0.151 | 0.151 | 1.00 | 9.794 | hypothesis sample | 0 | 3.93 |
| M1t fused, tables | 0.148 | 0.148 | 1.00 | 9.626 | hypothesis sample | 0 | 0.358 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.05 ms (E 20 %); M3 3xTF32 0.05 ms (E 19 %); M3 TF32 0.05 ms (E 20 %); M1 fused + L + F 0.17 ms; M1t fused, tables + L + F 0.16 ms;

#### check: n=32 N=64 kb2 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 21.92 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.010 | 0.010 | 1.00 | 0.6563 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.8806 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 15.48 | image sample |  |  |
| K1 whole | 0.030 | 0.030 | 1.00 | 1.952 | hypothesis sample | 40 | 0.863 |
| K2 whole | 0.031 | 0.031 | 1.00 | 2.019 | hypothesis sample | 0 | 0.863 |

#### check: n=32 N=64 kb2 c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 20.11 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.011 | 0.011 | 1.00 | 0.7061 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.8889 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.25 | image sample |  |  |
| K1 whole | 0.029 | 0.029 | 1.00 | 1.853 | hypothesis sample | 12 | 0.689 |
| K2 whole | 0.031 | 0.031 | 1.00 | 2.019 | hypothesis sample | 0 | 0.689 |

#### check: n=32 N=63 linear c64 I=2 R=140 T=37 (K = 428, live hypotheses = 10360)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.009 | 0.009 | 1.00 | 0.1431 | slice sample |  |  |
| E coarse | 0.008 | 0.008 | 1.00 | 0.1335 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 0.4045 | row sample |  |  |
| L live lists | 0.012 | 0.012 | 1.00 | 1.143 | hypothesis |  |  |
| P power | 0.024 | 0.024 | 1.00 | 0.2037 | pair sample |  |  |
| P power K/4 | 0.011 | 0.011 | 1.00 | 0.09266 | pair sample | 0 | 1.73 |
| P power K/16 | 0.008 | 0.008 | 1.00 | 0.06702 | pair sample | 0 | 1.73 |
| P power K/64 | 0.011 | 0.011 | 1.00 | 0.08812 | pair sample | 0 | 1.73 |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.09846 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.5313 | hypothesis |  |  |
| Q p into scratch | 0.005 | 0.005 | 1.00 | 0.1465 | row sample |  |  |
| M2 cores 8x128 | 0.029 | 0.029 | 1.00 | 0.006502 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 8x128 | 0.026 | 0.026 | 1.00 | 0.005968 | hypothesis sample | 0 | 3.74 |
| M3 TF32 8x128 | 0.027 | 0.027 | 1.00 | 0.006084 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 32x128 | 0.048 | 0.048 | 1.00 | 0.01086 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 32x128 | 0.051 | 0.051 | 1.00 | 0.01158 | hypothesis sample | 0 | 3.74 |
| M3 TF32 32x128 | 0.049 | 0.049 | 1.00 | 0.01115 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 64x128 | 0.081 | 0.081 | 1.00 | 0.01829 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 64x128 | 0.084 | 0.084 | 1.00 | 0.0189 | hypothesis sample | 0 | 3.74 |
| M3 TF32 64x128 | 0.063 | 0.063 | 1.00 | 0.01414 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 128x64 | 0.094 | 0.094 | 1.00 | 0.02131 | hypothesis sample | 0 | 1.73 |
| M2 cores 128x64, Q p in scratch | 0.095 | 0.095 | 1.00 | 0.02145 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 128x64 | 0.083 | 0.083 | 1.00 | 0.01876 | hypothesis sample | 0 | 3.74 |
| M3 3xTF32 128x64, Q p in scratch | 0.085 | 0.085 | 1.00 | 0.01921 | hypothesis sample | 0 | 3.74 |
| M3 TF32 128x64 | 0.064 | 0.064 | 1.00 | 0.01435 | hypothesis sample | 0 | 1.3e+03 |
| M3 TF32 128x64, Q p in scratch | 0.066 | 0.066 | 1.00 | 0.01485 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 256x64 | 0.092 | 0.092 | 1.00 | 0.02086 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 256x64 | 0.088 | 0.088 | 1.00 | 0.01991 | hypothesis sample | 0 | 3.74 |
| M3 TF32 256x64 | 0.065 | 0.065 | 1.00 | 0.01462 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 8x128 K/4 parts | 0.012 | 0.012 | 1.00 | 0.002598 | hypothesis sample | 0 | 0.617 |
| M3 3xTF32 8x128 K/4 parts | 0.013 | 0.013 | 1.00 | 0.002843 | hypothesis sample | 0 | 1.02 |
| M3 TF32 8x128 K/4 parts | 0.013 | 0.013 | 1.00 | 0.002865 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 32x128 K/4 parts | 0.020 | 0.020 | 1.00 | 0.00446 | hypothesis sample | 0 | 0.617 |
| M3 3xTF32 32x128 K/4 parts | 0.021 | 0.021 | 1.00 | 0.004691 | hypothesis sample | 0 | 1.02 |
| M3 TF32 32x128 K/4 parts | 0.020 | 0.020 | 1.00 | 0.004453 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 64x128 K/4 parts | 0.032 | 0.032 | 1.00 | 0.00721 | hypothesis sample | 0 | 0.617 |
| M3 3xTF32 64x128 K/4 parts | 0.033 | 0.033 | 1.00 | 0.007477 | hypothesis sample | 0 | 1.02 |
| M3 TF32 64x128 K/4 parts | 0.028 | 0.028 | 1.00 | 0.006315 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 128x64 K/4 parts | 0.032 | 0.032 | 1.00 | 0.007246 | hypothesis sample | 0 | 0.617 |
| M3 3xTF32 128x64 K/4 parts | 0.034 | 0.034 | 1.00 | 0.007585 | hypothesis sample | 0 | 1.02 |
| M3 TF32 128x64 K/4 parts | 0.028 | 0.028 | 1.00 | 0.006308 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 256x64 K/4 parts | 0.032 | 0.032 | 1.00 | 0.007202 | hypothesis sample | 0 | 0.617 |
| M3 3xTF32 256x64 K/4 parts | 0.034 | 0.034 | 1.00 | 0.0077 | hypothesis sample | 0 | 1.02 |
| M3 TF32 256x64 K/4 parts | 0.028 | 0.028 | 1.00 | 0.006286 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores K/4 atomicAdd | 0.037 | 0.037 | 1.00 | 0.008393 | hypothesis sample | 5 | 0.617 |
| M3 3xTF32 K/4 atomicAdd | 0.037 | 0.037 | 1.00 | 0.008364 | hypothesis sample | 56 | 1.02 |
| M2 cores 8x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.00262 | hypothesis sample | 0 | 0.507 |
| M3 3xTF32 8x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.002714 | hypothesis sample | 0 | 0.645 |
| M3 TF32 8x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.002634 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 32x128 K/16 parts | 0.013 | 0.013 | 1.00 | 0.003017 | hypothesis sample | 0 | 0.507 |
| M3 3xTF32 32x128 K/16 parts | 0.016 | 0.016 | 1.00 | 0.003522 | hypothesis sample | 0 | 0.645 |
| M3 TF32 32x128 K/16 parts | 0.014 | 0.014 | 1.00 | 0.00324 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 64x128 K/16 parts | 0.020 | 0.020 | 1.00 | 0.004438 | hypothesis sample | 0 | 0.507 |
| M3 3xTF32 64x128 K/16 parts | 0.020 | 0.020 | 1.00 | 0.004619 | hypothesis sample | 0 | 0.645 |
| M3 TF32 64x128 K/16 parts | 0.020 | 0.020 | 1.00 | 0.004431 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 128x64 K/16 parts | 0.017 | 0.017 | 1.00 | 0.003933 | hypothesis sample | 0 | 0.507 |
| M3 3xTF32 128x64 K/16 parts | 0.020 | 0.020 | 1.00 | 0.00459 | hypothesis sample | 0 | 0.645 |
| M3 TF32 128x64 K/16 parts | 0.019 | 0.019 | 1.00 | 0.004287 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 256x64 K/16 parts | 0.016 | 0.016 | 1.00 | 0.003529 | hypothesis sample | 0 | 0.507 |
| M3 3xTF32 256x64 K/16 parts | 0.021 | 0.021 | 1.00 | 0.004835 | hypothesis sample | 0 | 0.645 |
| M3 TF32 256x64 K/16 parts | 0.019 | 0.019 | 1.00 | 0.004229 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores K/16 atomicAdd | 0.020 | 0.020 | 1.00 | 0.004612 | hypothesis sample | 2573 | 0.534 |
| M3 3xTF32 K/16 atomicAdd | 0.022 | 0.022 | 1.00 | 0.005052 | hypothesis sample | 1912 | 0.645 |
| M2 cores 8x128 K/64 parts | 0.015 | 0.015 | 1.00 | 0.003284 | hypothesis sample | 0 | 0.545 |
| M3 3xTF32 8x128 K/64 parts | 0.016 | 0.016 | 1.00 | 0.003515 | hypothesis sample | 0 | 0.497 |
| M3 TF32 8x128 K/64 parts | 0.017 | 0.017 | 1.00 | 0.003767 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 32x128 K/64 parts | 0.018 | 0.018 | 1.00 | 0.003991 | hypothesis sample | 0 | 0.545 |
| M3 3xTF32 32x128 K/64 parts | 0.020 | 0.020 | 1.00 | 0.004431 | hypothesis sample | 0 | 0.497 |
| M3 TF32 32x128 K/64 parts | 0.020 | 0.020 | 1.00 | 0.004446 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 64x128 K/64 parts | 0.024 | 0.024 | 1.00 | 0.005377 | hypothesis sample | 0 | 0.545 |
| M3 3xTF32 64x128 K/64 parts | 0.031 | 0.031 | 1.00 | 0.007008 | hypothesis sample | 0 | 0.497 |
| M3 TF32 64x128 K/64 parts | 0.027 | 0.027 | 1.00 | 0.006199 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 128x64 K/64 parts | 0.021 | 0.021 | 1.00 | 0.004691 | hypothesis sample | 0 | 0.545 |
| M3 3xTF32 128x64 K/64 parts | 0.032 | 0.032 | 1.00 | 0.007231 | hypothesis sample | 0 | 0.497 |
| M3 TF32 128x64 K/64 parts | 0.020 | 0.020 | 1.00 | 0.004453 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 256x64 K/64 parts | 0.024 | 0.024 | 1.00 | 0.005377 | hypothesis sample | 0 | 0.545 |
| M3 3xTF32 256x64 K/64 parts | 0.040 | 0.040 | 1.00 | 0.009072 | hypothesis sample | 0 | 0.497 |
| M3 TF32 256x64 K/64 parts | 0.038 | 0.038 | 1.00 | 0.008602 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores K/64 atomicAdd | 0.023 | 0.023 | 1.00 | 0.005146 | hypothesis sample | 3330 | 0.51 |
| M3 3xTF32 K/64 atomicAdd | 0.031 | 0.031 | 1.00 | 0.007015 | hypothesis sample | 3164 | 0.617 |
| M2 cores K/3 parts | 0.040 | 0.040 | 1.00 | 0.009093 | hypothesis sample | 0 | 0.731 |
| M2 cores K/3 atomicAdd | 0.042 | 0.042 | 1.00 | 0.009555 | hypothesis sample | 0 | 0.731 |
| M2 cores per 32 then double | 0.150 | 0.150 | 1.00 | 0.0338 | hypothesis sample | 0 | 0.534 |
| M2 cores, double products | 1.727 | 1.727 | 1.00 | 0.3894 | hypothesis sample | 0 | 0.415 |
| M3 TF32 K/3 parts | 0.033 | 0.033 | 1.00 | 0.007347 | hypothesis sample | 0 | 1.29e+03 |
| M3 3xTF32 K/3 parts | 0.040 | 0.040 | 1.00 | 0.009072 | hypothesis sample | 0 | 1.3 |
| M3 3xTF32 per 32 then double | 0.206 | 0.206 | 1.00 | 0.04651 | hypothesis sample | 0 | 0.532 |
| M1 fused | 0.109 | 0.109 | 1.00 | 0.02456 | hypothesis sample | 0 | 22 |
| M1t fused, tables | 0.100 | 0.100 | 1.00 | 0.02249 | hypothesis sample | 0 | 0.654 |
| M1 fused, coarse | 0.108 | 0.108 | 1.00 | 0.02434 | hypothesis sample | 0 | 1.08e+04 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.05 ms (E 16 %); M3 3xTF32 0.05 ms (E 16 %); M3 TF32 0.05 ms (E 16 %); with E coarse and M3 3xTF32 0.05 ms (E 15 %); M1 fused + L + F 0.13 ms; M1t fused, tables + L + F 0.12 ms;

#### check: n=32 N=63 linear c64 I=2 R=140 T=37 mask=fine (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 1.134 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.014 | 0.014 | 1.00 | 0.1506 | hypothesis sample |  |  |
| K2 samples, owner | 0.020 | 0.020 | 1.00 | 0.2163 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 23.29 | image sample |  |  |
| K1 whole | 0.037 | 0.037 | 1.00 | 0.4046 | hypothesis sample | 8 | 0.742 |
| K2 whole | 0.035 | 0.035 | 1.00 | 0.3787 | hypothesis sample | 0 | 0.67 |

#### check: n=32 N=63 linear c64 I=2 R=140 T=37 mask=fine one-pair (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 1.22 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.014 | 0.014 | 1.00 | 0.1555 | hypothesis sample |  |  |
| K2 samples, owner | 0.020 | 0.020 | 1.00 | 0.2166 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 23.36 | image sample |  |  |
| K1 whole | 0.032 | 0.032 | 1.00 | 0.3483 | hypothesis sample | 5 | 0.711 |
| K2 whole | 0.037 | 0.037 | 1.00 | 0.4067 | hypothesis sample | 0 | 0.395 |

#### check: n=33 N=66 linear c64 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.007 | 0.007 | 1.00 | 5.226 | slice sample |  |  |
| E coarse | 0.005 | 0.005 | 1.00 | 3.699 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.1234 | row sample |  |  |
| L live lists | 0.012 | 0.012 | 1.00 | 0.576 | hypothesis |  |  |
| P power | 0.019 | 0.019 | 1.00 | 0.3007 | pair sample |  |  |
| P power K/4 | 0.008 | 0.008 | 1.00 | 0.1345 | pair sample | 0 | 0.95 |
| P power K/16 | 0.009 | 0.009 | 1.00 | 0.1365 | pair sample | 0 | 0.995 |
| P power K/64 | 0.010 | 0.010 | 1.00 | 0.1672 | pair sample | 0 | 0.995 |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.1163 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 0.2255 | hypothesis |  |  |
| Q p into scratch | 0.006 | 0.006 | 1.00 | 0.04486 | row sample |  |  |
| M2 cores 8x128 | 0.024 | 0.024 | 1.00 | 0.2259 | hypothesis sample | 0 | 1.12 |
| M3 3xTF32 8x128 | 0.023 | 0.023 | 1.00 | 0.2157 | hypothesis sample | 0 | 3.35 |
| M3 TF32 8x128 | 0.018 | 0.018 | 1.00 | 0.1663 | hypothesis sample | 0 | 763 |
| M2 cores 32x128 | 0.038 | 0.038 | 1.00 | 0.3594 | hypothesis sample | 0 | 1.12 |
| M3 3xTF32 32x128 | 0.041 | 0.041 | 1.00 | 0.3889 | hypothesis sample | 0 | 3.35 |
| M3 TF32 32x128 | 0.036 | 0.036 | 1.00 | 0.3396 | hypothesis sample | 0 | 763 |
| M2 cores 64x128 | 0.073 | 0.073 | 1.00 | 0.6876 | hypothesis sample | 0 | 1.12 |
| M3 3xTF32 64x128 | 0.073 | 0.073 | 1.00 | 0.6873 | hypothesis sample | 0 | 3.35 |
| M3 TF32 64x128 | 0.051 | 0.051 | 1.00 | 0.4753 | hypothesis sample | 0 | 763 |
| M2 cores 128x64 | 0.096 | 0.096 | 1.00 | 0.8994 | hypothesis sample | 0 | 1.12 |
| M2 cores 128x64, Q p in scratch | 0.094 | 0.094 | 1.00 | 0.8879 | hypothesis sample | 0 | 1.18 |
| M3 3xTF32 128x64 | 0.081 | 0.081 | 1.00 | 0.7643 | hypothesis sample | 0 | 3.35 |
| M3 3xTF32 128x64, Q p in scratch | 0.080 | 0.080 | 1.00 | 0.7493 | hypothesis sample | 0 | 3.35 |
| M3 TF32 128x64 | 0.061 | 0.061 | 1.00 | 0.576 | hypothesis sample | 0 | 763 |
| M3 TF32 128x64, Q p in scratch | 0.061 | 0.061 | 1.00 | 0.5712 | hypothesis sample | 0 | 763 |
| M2 cores 256x64 | 0.104 | 0.104 | 1.00 | 0.9755 | hypothesis sample | 0 | 1.12 |
| M3 3xTF32 256x64 | 0.112 | 0.112 | 1.00 | 1.053 | hypothesis sample | 0 | 3.35 |
| M3 TF32 256x64 | 0.069 | 0.069 | 1.00 | 0.6461 | hypothesis sample | 0 | 763 |
| M2 cores 8x128 K/4 parts | 0.012 | 0.012 | 1.00 | 0.1089 | hypothesis sample | 0 | 0.603 |
| M3 3xTF32 8x128 K/4 parts | 0.011 | 0.011 | 1.00 | 0.108 | hypothesis sample | 0 | 0.71 |
| M3 TF32 8x128 K/4 parts | 0.008 | 0.008 | 1.00 | 0.07911 | hypothesis sample | 0 | 761 |
| M2 cores 32x128 K/4 parts | 0.014 | 0.014 | 1.00 | 0.129 | hypothesis sample | 0 | 0.603 |
| M3 3xTF32 32x128 K/4 parts | 0.019 | 0.019 | 1.00 | 0.1763 | hypothesis sample | 0 | 0.71 |
| M3 TF32 32x128 K/4 parts | 0.017 | 0.017 | 1.00 | 0.1624 | hypothesis sample | 0 | 761 |
| M2 cores 64x128 K/4 parts | 0.026 | 0.026 | 1.00 | 0.2439 | hypothesis sample | 0 | 0.603 |
| M3 3xTF32 64x128 K/4 parts | 0.030 | 0.030 | 1.00 | 0.2815 | hypothesis sample | 0 | 0.71 |
| M3 TF32 64x128 K/4 parts | 0.025 | 0.025 | 1.00 | 0.234 | hypothesis sample | 0 | 761 |
| M2 cores 128x64 K/4 parts | 0.031 | 0.031 | 1.00 | 0.2927 | hypothesis sample | 0 | 0.603 |
| M3 3xTF32 128x64 K/4 parts | 0.032 | 0.032 | 1.00 | 0.2972 | hypothesis sample | 0 | 0.71 |
| M3 TF32 128x64 K/4 parts | 0.026 | 0.026 | 1.00 | 0.2433 | hypothesis sample | 0 | 761 |
| M2 cores 256x64 K/4 parts | 0.032 | 0.032 | 1.00 | 0.3017 | hypothesis sample | 0 | 0.603 |
| M3 3xTF32 256x64 K/4 parts | 0.040 | 0.040 | 1.00 | 0.3742 | hypothesis sample | 0 | 0.71 |
| M3 TF32 256x64 K/4 parts | 0.030 | 0.030 | 1.00 | 0.2821 | hypothesis sample | 0 | 761 |
| M2 cores K/4 atomicAdd | 0.035 | 0.035 | 1.00 | 0.3291 | hypothesis sample | 1 | 0.662 |
| M3 3xTF32 K/4 atomicAdd | 0.037 | 0.037 | 1.00 | 0.3504 | hypothesis sample | 3 | 0.733 |
| M2 cores 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.08843 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 8x128 K/16 parts | 0.010 | 0.010 | 1.00 | 0.09054 | hypothesis sample | 0 | 0.397 |
| M3 TF32 8x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.07129 | hypothesis sample | 0 | 761 |
| M2 cores 32x128 K/16 parts | 0.010 | 0.010 | 1.00 | 0.09024 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 32x128 K/16 parts | 0.013 | 0.013 | 1.00 | 0.1197 | hypothesis sample | 0 | 0.397 |
| M3 TF32 32x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.1089 | hypothesis sample | 0 | 761 |
| M2 cores 64x128 K/16 parts | 0.016 | 0.016 | 1.00 | 0.1483 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 64x128 K/16 parts | 0.020 | 0.020 | 1.00 | 0.1856 | hypothesis sample | 0 | 0.397 |
| M3 TF32 64x128 K/16 parts | 0.018 | 0.018 | 1.00 | 0.1666 | hypothesis sample | 0 | 761 |
| M2 cores 128x64 K/16 parts | 0.018 | 0.018 | 1.00 | 0.1666 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 128x64 K/16 parts | 0.022 | 0.022 | 1.00 | 0.2054 | hypothesis sample | 0 | 0.397 |
| M3 TF32 128x64 K/16 parts | 0.018 | 0.018 | 1.00 | 0.1666 | hypothesis sample | 0 | 761 |
| M2 cores 256x64 K/16 parts | 0.018 | 0.018 | 1.00 | 0.1666 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 256x64 K/16 parts | 0.022 | 0.022 | 1.00 | 0.2057 | hypothesis sample | 0 | 0.397 |
| M3 TF32 256x64 K/16 parts | 0.019 | 0.019 | 1.00 | 0.1772 | hypothesis sample | 0 | 761 |
| M2 cores K/16 atomicAdd | 0.021 | 0.021 | 1.00 | 0.1961 | hypothesis sample | 38 | 0.436 |
| M3 3xTF32 K/16 atomicAdd | 0.024 | 0.024 | 1.00 | 0.2295 | hypothesis sample | 62 | 0.453 |
| M2 cores 8x128 K/64 parts | 0.012 | 0.012 | 1.00 | 0.114 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 8x128 K/64 parts | 0.014 | 0.014 | 1.00 | 0.1296 | hypothesis sample | 0 | 0.424 |
| M3 TF32 8x128 K/64 parts | 0.012 | 0.012 | 1.00 | 0.1101 | hypothesis sample | 0 | 761 |
| M2 cores 32x128 K/64 parts | 0.012 | 0.012 | 1.00 | 0.1092 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 32x128 K/64 parts | 0.016 | 0.016 | 1.00 | 0.1483 | hypothesis sample | 0 | 0.424 |
| M3 TF32 32x128 K/64 parts | 0.011 | 0.011 | 1.00 | 0.1041 | hypothesis sample | 0 | 761 |
| M2 cores 64x128 K/64 parts | 0.016 | 0.016 | 1.00 | 0.1486 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 64x128 K/64 parts | 0.026 | 0.026 | 1.00 | 0.2442 | hypothesis sample | 0 | 0.424 |
| M3 TF32 64x128 K/64 parts | 0.016 | 0.016 | 1.00 | 0.1477 | hypothesis sample | 0 | 761 |
| M2 cores 128x64 K/64 parts | 0.013 | 0.013 | 1.00 | 0.1239 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 128x64 K/64 parts | 0.018 | 0.018 | 1.00 | 0.1672 | hypothesis sample | 0 | 0.424 |
| M3 TF32 128x64 K/64 parts | 0.017 | 0.017 | 1.00 | 0.1567 | hypothesis sample | 0 | 761 |
| M2 cores 256x64 K/64 parts | 0.012 | 0.012 | 1.00 | 0.114 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 256x64 K/64 parts | 0.018 | 0.018 | 1.00 | 0.1672 | hypothesis sample | 0 | 0.424 |
| M3 TF32 256x64 K/64 parts | 0.016 | 0.016 | 1.00 | 0.148 | hypothesis sample | 0 | 761 |
| M2 cores K/64 atomicAdd | 0.016 | 0.016 | 1.00 | 0.1477 | hypothesis sample | 111 | 0.48 |
| M3 3xTF32 K/64 atomicAdd | 0.021 | 0.021 | 1.00 | 0.1961 | hypothesis sample | 131 | 0.465 |
| M2 cores K/3 parts | 0.041 | 0.041 | 1.00 | 0.3883 | hypothesis sample | 0 | 0.595 |
| M2 cores K/3 atomicAdd | 0.044 | 0.044 | 1.00 | 0.4172 | hypothesis sample | 0 | 0.595 |
| M2 cores per 32 then double | 0.153 | 0.153 | 1.00 | 1.438 | hypothesis sample | 0 | 0.465 |
| M2 cores, double products | 1.780 | 1.780 | 1.00 | 16.73 | hypothesis sample | 0 | 0.377 |
| M3 TF32 K/3 parts | 0.033 | 0.033 | 1.00 | 0.3065 | hypothesis sample | 0 | 761 |
| M3 3xTF32 K/3 parts | 0.040 | 0.040 | 1.00 | 0.3784 | hypothesis sample | 0 | 0.952 |
| M3 3xTF32 per 32 then double | 0.213 | 0.213 | 1.00 | 2.005 | hypothesis sample | 0 | 0.397 |
| M1 fused | 0.117 | 0.117 | 1.00 | 1.096 | hypothesis sample | 0 | 43.7 |
| M1t fused, tables | 0.111 | 0.111 | 1.00 | 1.041 | hypothesis sample | 0 | 1.45 |
| M1 fused, coarse | 0.116 | 0.116 | 1.00 | 1.09 | hypothesis sample | 0 | 8.44e+03 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 0.05 ms (E 14 %); M3 3xTF32 0.05 ms (E 14 %); M3 TF32 0.05 ms (E 15 %); with E coarse and M3 3xTF32 0.05 ms (E 10 %); M1 fused + L + F 0.13 ms; M1t fused, tables + L + F 0.13 ms;

#### check: n=33 N=66 linear c64 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 0.6263 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.026 | 0.026 | 1.00 | 0.2479 | hypothesis sample |  |  |
| K2 samples, owner | 0.029 | 0.029 | 1.00 | 0.268 | hypothesis sample |  |  |
| shells, segments | 0.010 | 0.010 | 1.00 | 10.74 | image sample |  |  |
| K1 whole | 0.034 | 0.034 | 1.00 | 0.3155 | hypothesis sample | 0 | 1.47 |
| K2 whole | 0.035 | 0.035 | 1.00 | 0.3309 | hypothesis sample | 0 | 1.3 |
| K3 whole | 0.578 | 0.578 | 1.00 | 5.432 | hypothesis sample | 0 | 1.3 |

#### check: n=33 N=66 linear c64 I=2 R=70 T=150 mask=fine one-pair by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 0.6476 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.026 | 0.026 | 1.00 | 0.2488 | hypothesis sample |  |  |
| K2 samples, owner | 0.029 | 0.029 | 1.00 | 0.2728 | hypothesis sample |  |  |
| shells, segments | 0.014 | 0.014 | 1.00 | 15.36 | image sample |  |  |
| K1 whole | 0.042 | 0.042 | 1.00 | 0.3967 | hypothesis sample | 0 | 1.41 |
| K2 whole | 0.039 | 0.039 | 1.00 | 0.3694 | hypothesis sample | 0 | 1.11 |
| K3 whole | 0.579 | 0.579 | 1.00 | 5.441 | hypothesis sample | 0 | 1.11 |

#### check: n=32 N=64 linear c64 I=5 R=33 T=9 shell<=10 zero-shell by-shell (K = 185, live hypotheses = 1485)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.006 | 0.006 | 1.00 | 0.9802 | slice sample |  |  |
| E coarse | 0.005 | 0.005 | 1.00 | 0.8649 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.805 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 6.766 | hypothesis |  |  |
| P power | 0.014 | 0.014 | 1.00 | 0.4424 | pair sample |  |  |
| P power K/4 | 0.008 | 0.008 | 1.00 | 0.2778 | pair sample | 0 | 1.59 |
| P power K/16 | 0.009 | 0.009 | 1.00 | 0.2799 | pair sample | 0 | 1.59 |
| P power K/64 | 0.011 | 0.011 | 1.00 | 0.348 | pair sample | 0 | 1.59 |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.5599 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 4.051 | hypothesis |  |  |
| Q p into scratch | 0.005 | 0.005 | 1.00 | 0.5958 | row sample |  |  |
| M2 cores 8x128 | 0.015 | 0.015 | 1.00 | 0.05498 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 8x128 | 0.015 | 0.015 | 1.00 | 0.05358 | hypothesis sample | 0 | 2.18 |
| M3 TF32 8x128 | 0.015 | 0.015 | 1.00 | 0.05346 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 32x128 | 0.022 | 0.022 | 1.00 | 0.07956 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 32x128 | 0.027 | 0.027 | 1.00 | 0.09761 | hypothesis sample | 0 | 2.18 |
| M3 TF32 32x128 | 0.023 | 0.023 | 1.00 | 0.08328 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 64x128 | 0.039 | 0.039 | 1.00 | 0.1425 | hypothesis sample | 0 | 1.59 |
| M2 cores 64x128, Q p in scratch | 0.036 | 0.036 | 1.00 | 0.1314 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 64x128 | 0.043 | 0.043 | 1.00 | 0.1574 | hypothesis sample | 0 | 2.18 |
| M3 3xTF32 64x128, Q p in scratch | 0.040 | 0.040 | 1.00 | 0.1465 | hypothesis sample | 0 | 2.18 |
| M3 TF32 64x128 | 0.033 | 0.033 | 1.00 | 0.1204 | hypothesis sample | 0 | 1.37e+03 |
| M3 TF32 64x128, Q p in scratch | 0.032 | 0.032 | 1.00 | 0.1164 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 128x64 | 0.047 | 0.047 | 1.00 | 0.1709 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 128x64 | 0.045 | 0.045 | 1.00 | 0.1635 | hypothesis sample | 0 | 2.18 |
| M3 TF32 128x64 | 0.037 | 0.037 | 1.00 | 0.1337 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 256x64 | 0.045 | 0.045 | 1.00 | 0.1635 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 256x64 | 0.050 | 0.050 | 1.00 | 0.1802 | hypothesis sample | 0 | 2.18 |
| M3 TF32 256x64 | 0.036 | 0.036 | 1.00 | 0.1316 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 8x128 K/4 parts | 0.008 | 0.008 | 1.00 | 0.02924 | hypothesis sample | 0 | 0.838 |
| M3 3xTF32 8x128 K/4 parts | 0.007 | 0.007 | 1.00 | 0.02714 | hypothesis sample | 0 | 0.793 |
| M3 TF32 8x128 K/4 parts | 0.008 | 0.008 | 1.00 | 0.02924 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 32x128 K/4 parts | 0.011 | 0.011 | 1.00 | 0.03844 | hypothesis sample | 0 | 0.838 |
| M3 3xTF32 32x128 K/4 parts | 0.016 | 0.016 | 1.00 | 0.05731 | hypothesis sample | 0 | 0.793 |
| M3 TF32 32x128 K/4 parts | 0.014 | 0.014 | 1.00 | 0.04974 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 64x128 K/4 parts | 0.020 | 0.020 | 1.00 | 0.07222 | hypothesis sample | 0 | 0.838 |
| M3 3xTF32 64x128 K/4 parts | 0.023 | 0.023 | 1.00 | 0.08526 | hypothesis sample | 0 | 0.793 |
| M3 TF32 64x128 K/4 parts | 0.022 | 0.022 | 1.00 | 0.07967 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 128x64 K/4 parts | 0.018 | 0.018 | 1.00 | 0.06476 | hypothesis sample | 0 | 0.838 |
| M3 3xTF32 128x64 K/4 parts | 0.025 | 0.025 | 1.00 | 0.09062 | hypothesis sample | 0 | 0.793 |
| M3 TF32 128x64 K/4 parts | 0.022 | 0.022 | 1.00 | 0.07909 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 256x64 K/4 parts | 0.020 | 0.020 | 1.00 | 0.07187 | hypothesis sample | 0 | 0.838 |
| M3 3xTF32 256x64 K/4 parts | 0.024 | 0.024 | 1.00 | 0.08654 | hypothesis sample | 0 | 0.793 |
| M3 TF32 256x64 K/4 parts | 0.021 | 0.021 | 1.00 | 0.07548 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores K/4 atomicAdd | 0.023 | 0.023 | 1.00 | 0.08317 | hypothesis sample | 56 | 0.838 |
| M3 3xTF32 K/4 atomicAdd | 0.025 | 0.025 | 1.00 | 0.09074 | hypothesis sample | 165 | 0.773 |
| M2 cores 8x128 K/16 parts | 0.007 | 0.007 | 1.00 | 0.02714 | hypothesis sample | 0 | 0.628 |
| M3 3xTF32 8x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.02737 | hypothesis sample | 0 | 0.662 |
| M3 TF32 8x128 K/16 parts | 0.007 | 0.007 | 1.00 | 0.02726 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 32x128 K/16 parts | 0.010 | 0.010 | 1.00 | 0.03483 | hypothesis sample | 0 | 0.628 |
| M3 3xTF32 32x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.0424 | hypothesis sample | 0 | 0.662 |
| M3 TF32 32x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.04217 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 64x128 K/16 parts | 0.014 | 0.014 | 1.00 | 0.04962 | hypothesis sample | 0 | 0.628 |
| M3 3xTF32 64x128 K/16 parts | 0.021 | 0.021 | 1.00 | 0.07583 | hypothesis sample | 0 | 0.662 |
| M3 TF32 64x128 K/16 parts | 0.018 | 0.018 | 1.00 | 0.06465 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 128x64 K/16 parts | 0.014 | 0.014 | 1.00 | 0.04985 | hypothesis sample | 0 | 0.628 |
| M3 3xTF32 128x64 K/16 parts | 0.020 | 0.020 | 1.00 | 0.0721 | hypothesis sample | 0 | 0.662 |
| M3 TF32 128x64 K/16 parts | 0.020 | 0.020 | 1.00 | 0.07187 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 256x64 K/16 parts | 0.013 | 0.013 | 1.00 | 0.04589 | hypothesis sample | 0 | 0.628 |
| M3 3xTF32 256x64 K/16 parts | 0.020 | 0.020 | 1.00 | 0.07222 | hypothesis sample | 0 | 0.662 |
| M3 TF32 256x64 K/16 parts | 0.018 | 0.018 | 1.00 | 0.06476 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores K/16 atomicAdd | 0.016 | 0.016 | 1.00 | 0.05906 | hypothesis sample | 383 | 0.745 |
| M3 3xTF32 K/16 atomicAdd | 0.021 | 0.021 | 1.00 | 0.07536 | hypothesis sample | 302 | 0.662 |
| M2 cores 8x128 K/64 parts | 0.008 | 0.008 | 1.00 | 0.02737 | hypothesis sample | 0 | 0.628 |
| M3 3xTF32 8x128 K/64 parts | 0.012 | 0.012 | 1.00 | 0.04263 | hypothesis sample | 0 | 0.662 |
| M3 TF32 8x128 K/64 parts | 0.008 | 0.008 | 1.00 | 0.02737 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 32x128 K/64 parts | 0.010 | 0.010 | 1.00 | 0.03483 | hypothesis sample | 0 | 0.628 |
| M3 3xTF32 32x128 K/64 parts | 0.015 | 0.015 | 1.00 | 0.0551 | hypothesis sample | 0 | 0.662 |
| M3 TF32 32x128 K/64 parts | 0.012 | 0.012 | 1.00 | 0.04345 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 64x128 K/64 parts | 0.012 | 0.012 | 1.00 | 0.04252 | hypothesis sample | 0 | 0.628 |
| M3 3xTF32 64x128 K/64 parts | 0.019 | 0.019 | 1.00 | 0.06837 | hypothesis sample | 0 | 0.662 |
| M3 TF32 64x128 K/64 parts | 0.016 | 0.016 | 1.00 | 0.05719 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 128x64 K/64 parts | 0.014 | 0.014 | 1.00 | 0.04962 | hypothesis sample | 0 | 0.628 |
| M3 3xTF32 128x64 K/64 parts | 0.017 | 0.017 | 1.00 | 0.06104 | hypothesis sample | 0 | 0.662 |
| M3 TF32 128x64 K/64 parts | 0.017 | 0.017 | 1.00 | 0.06069 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 256x64 K/64 parts | 0.012 | 0.012 | 1.00 | 0.0424 | hypothesis sample | 0 | 0.628 |
| M3 3xTF32 256x64 K/64 parts | 0.019 | 0.019 | 1.00 | 0.06814 | hypothesis sample | 0 | 0.662 |
| M3 TF32 256x64 K/64 parts | 0.016 | 0.016 | 1.00 | 0.05742 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores K/64 atomicAdd | 0.017 | 0.017 | 1.00 | 0.06127 | hypothesis sample | 331 | 0.662 |
| M3 3xTF32 K/64 atomicAdd | 0.019 | 0.019 | 1.00 | 0.06872 | hypothesis sample | 276 | 0.693 |
| M2 cores K/3 parts | 0.021 | 0.021 | 1.00 | 0.07536 | hypothesis sample | 0 | 0.939 |
| M2 cores K/3 atomicAdd | 0.022 | 0.022 | 1.00 | 0.08142 | hypothesis sample | 41 | 0.939 |
| M2 cores per 32 then double | 0.075 | 0.075 | 1.00 | 0.2729 | hypothesis sample | 0 | 0.742 |
| M2 cores, double products | 0.772 | 0.772 | 1.00 | 2.812 | hypothesis sample | 0 | 0.575 |
| M3 TF32 K/3 parts | 0.022 | 0.022 | 1.00 | 0.08154 | hypothesis sample | 0 | 1.37e+03 |
| M3 3xTF32 K/3 parts | 0.024 | 0.024 | 1.00 | 0.08899 | hypothesis sample | 0 | 0.912 |
| M3 3xTF32 per 32 then double | 0.102 | 0.102 | 1.00 | 0.3723 | hypothesis sample | 0 | 0.773 |
| M1 fused | 0.053 | 0.053 | 1.00 | 0.1918 | hypothesis sample | 0 | 8.98 |
| M1t fused, tables | 0.049 | 0.049 | 1.00 | 0.1767 | hypothesis sample | 0 | 0.418 |
| M1 fused, coarse | 0.053 | 0.053 | 1.00 | 0.1915 | hypothesis sample | 0 | 1.51e+04 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 0.05 ms (E 13 %); M3 3xTF32 0.05 ms (E 13 %); M3 TF32 0.05 ms (E 13 %); with E coarse and M3 3xTF32 0.04 ms (E 12 %); M1 fused + L + F 0.07 ms; M1t fused, tables + L + F 0.06 ms;

#### check: n=32 N=64 linear c64 I=5 R=33 T=9 shell<=10 mask=fine zero-shell by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 9.546 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 1.44 | hypothesis sample |  |  |
| K2 samples, owner | 0.006 | 0.006 | 1.00 | 1.028 | hypothesis sample |  |  |
| shells, segments | 0.009 | 0.009 | 1.00 | 9.271 | image sample |  |  |
| K1 whole | 0.016 | 0.016 | 1.00 | 2.478 | hypothesis sample | 0 | 0.831 |
| K2 whole | 0.010 | 0.010 | 1.00 | 1.577 | hypothesis sample | 0 | 0.831 |
| K3 whole | 0.037 | 0.037 | 1.00 | 5.927 | hypothesis sample | 0 | 0.831 |

#### check: n=32 N=64 linear c64 I=5 R=33 T=9 shell<=10 mask=fine zero-shell one-pair by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 9.18 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.008 | 0.008 | 1.00 | 1.307 | hypothesis sample |  |  |
| K2 samples, owner | 0.008 | 0.008 | 1.00 | 1.211 | hypothesis sample |  |  |
| shells, segments | 0.018 | 0.018 | 1.00 | 19.37 | image sample |  |  |
| K1 whole | 0.031 | 0.031 | 1.00 | 4.981 | hypothesis sample | 3 | 0.354 |
| K2 whole | 0.021 | 0.021 | 1.00 | 3.322 | hypothesis sample | 0 | 0.354 |
| K3 whole | 0.039 | 0.039 | 1.00 | 6.258 | hypothesis sample | 0 | 0.354 |

#### check: n=32 N=64 kb1.5 c64 I=5 R=33 T=1 shell<=10 own-lists zero-shell (K = 185, live hypotheses = 165)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.008 | 0.008 | 1.00 | 1.373 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 7.726 | row sample |  |  |
| L live lists | 0.009 | 0.009 | 1.00 | 55.47 | hypothesis |  |  |
| P power | 0.012 | 0.012 | 1.00 | 0.3942 | pair sample |  |  |
| P power K/4 | 0.009 | 0.009 | 1.00 | 0.283 | pair sample | 0 | 0.801 |
| P power K/16 | 0.009 | 0.009 | 1.00 | 0.283 | pair sample | 0 | 0.698 |
| P power K/64 | 0.010 | 0.010 | 1.00 | 0.3302 | pair sample | 0 | 0.698 |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.5098 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 29.48 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 4.186 | row sample |  |  |
| M2 cores 8x128 | 0.014 | 0.014 | 1.00 | 0.455 | hypothesis sample | 0 | 1.19 |
| M2 cores 8x128, Q p in scratch | 0.014 | 0.014 | 1.00 | 0.4508 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 8x128 | 0.019 | 0.019 | 1.00 | 0.6164 | hypothesis sample | 0 | 2.08 |
| M3 3xTF32 8x128, Q p in scratch | 0.014 | 0.014 | 1.00 | 0.4655 | hypothesis sample | 0 | 2.08 |
| M3 TF32 8x128 | 0.013 | 0.013 | 1.00 | 0.4162 | hypothesis sample | 0 | 1.05e+03 |
| M3 TF32 8x128, Q p in scratch | 0.012 | 0.012 | 1.00 | 0.3795 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 32x128 | 0.021 | 0.021 | 1.00 | 0.6804 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 32x128 | 0.024 | 0.024 | 1.00 | 0.7831 | hypothesis sample | 0 | 2.08 |
| M3 TF32 32x128 | 0.023 | 0.023 | 1.00 | 0.7464 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 64x128 | 0.036 | 0.036 | 1.00 | 1.181 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 64x128 | 0.039 | 0.039 | 1.00 | 1.286 | hypothesis sample | 0 | 2.08 |
| M3 TF32 64x128 | 0.031 | 0.031 | 1.00 | 1.001 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 128x64 | 0.043 | 0.043 | 1.00 | 1.418 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 128x64 | 0.041 | 0.041 | 1.00 | 1.338 | hypothesis sample | 0 | 2.08 |
| M3 TF32 128x64 | 0.034 | 0.034 | 1.00 | 1.119 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 256x64 | 0.044 | 0.044 | 1.00 | 1.457 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 256x64 | 0.047 | 0.047 | 1.00 | 1.554 | hypothesis sample | 0 | 2.08 |
| M3 TF32 256x64 | 0.034 | 0.034 | 1.00 | 1.119 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 8x128 K/4 parts | 0.008 | 0.008 | 1.00 | 0.2485 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 8x128 K/4 parts | 0.008 | 0.008 | 1.00 | 0.2485 | hypothesis sample | 0 | 1.19 |
| M3 TF32 8x128 K/4 parts | 0.009 | 0.009 | 1.00 | 0.282 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 32x128 K/4 parts | 0.011 | 0.011 | 1.00 | 0.348 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 32x128 K/4 parts | 0.015 | 0.015 | 1.00 | 0.477 | hypothesis sample | 0 | 1.19 |
| M3 TF32 32x128 K/4 parts | 0.014 | 0.014 | 1.00 | 0.4466 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 64x128 K/4 parts | 0.017 | 0.017 | 1.00 | 0.5504 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 64x128 K/4 parts | 0.022 | 0.022 | 1.00 | 0.7171 | hypothesis sample | 0 | 1.19 |
| M3 TF32 64x128 K/4 parts | 0.020 | 0.020 | 1.00 | 0.6479 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 128x64 K/4 parts | 0.017 | 0.017 | 1.00 | 0.5713 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 128x64 K/4 parts | 0.022 | 0.022 | 1.00 | 0.7191 | hypothesis sample | 0 | 1.19 |
| M3 TF32 128x64 K/4 parts | 0.019 | 0.019 | 1.00 | 0.6384 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 256x64 K/4 parts | 0.018 | 0.018 | 1.00 | 0.5829 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 256x64 K/4 parts | 0.024 | 0.024 | 1.00 | 0.7716 | hypothesis sample | 0 | 1.19 |
| M3 TF32 256x64 K/4 parts | 0.021 | 0.021 | 1.00 | 0.6992 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores K/4 atomicAdd | 0.009 | 0.009 | 1.00 | 0.2998 | hypothesis sample | 11 | 0.969 |
| M3 3xTF32 K/4 atomicAdd | 0.009 | 0.009 | 1.00 | 0.2967 | hypothesis sample | 3 | 1.19 |
| M2 cores 8x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.2464 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 8x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.2464 | hypothesis sample | 0 | 0.93 |
| M3 TF32 8x128 K/16 parts | 0.005 | 0.005 | 1.00 | 0.1793 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 32x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.2778 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 32x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.3816 | hypothesis sample | 0 | 0.93 |
| M3 TF32 32x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.3963 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 64x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.3816 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 64x128 K/16 parts | 0.017 | 0.017 | 1.00 | 0.5493 | hypothesis sample | 0 | 0.93 |
| M3 TF32 64x128 K/16 parts | 0.016 | 0.016 | 1.00 | 0.5126 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 128x64 K/16 parts | 0.012 | 0.012 | 1.00 | 0.3805 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 128x64 K/16 parts | 0.018 | 0.018 | 1.00 | 0.586 | hypothesis sample | 0 | 0.93 |
| M3 TF32 128x64 K/16 parts | 0.018 | 0.018 | 1.00 | 0.5797 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 256x64 K/16 parts | 0.014 | 0.014 | 1.00 | 0.4466 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 256x64 K/16 parts | 0.019 | 0.019 | 1.00 | 0.6154 | hypothesis sample | 0 | 0.93 |
| M3 TF32 256x64 K/16 parts | 0.018 | 0.018 | 1.00 | 0.5829 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores K/16 atomicAdd | 0.007 | 0.007 | 1.00 | 0.2338 | hypothesis sample | 29 | 0.969 |
| M3 3xTF32 K/16 atomicAdd | 0.009 | 0.009 | 1.00 | 0.304 | hypothesis sample | 20 | 0.93 |
| M2 cores 8x128 K/64 parts | 0.007 | 0.007 | 1.00 | 0.217 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 8x128 K/64 parts | 0.008 | 0.008 | 1.00 | 0.2505 | hypothesis sample | 0 | 0.93 |
| M3 TF32 8x128 K/64 parts | 0.008 | 0.008 | 1.00 | 0.2485 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 32x128 K/64 parts | 0.012 | 0.012 | 1.00 | 0.3816 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 32x128 K/64 parts | 0.018 | 0.018 | 1.00 | 0.585 | hypothesis sample | 0 | 0.93 |
| M3 TF32 32x128 K/64 parts | 0.012 | 0.012 | 1.00 | 0.3795 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 64x128 K/64 parts | 0.018 | 0.018 | 1.00 | 0.5839 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 64x128 K/64 parts | 0.030 | 0.030 | 1.00 | 0.9833 | hypothesis sample | 0 | 0.93 |
| M3 TF32 64x128 K/64 parts | 0.028 | 0.028 | 1.00 | 0.9183 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 128x64 K/64 parts | 0.020 | 0.020 | 1.00 | 0.651 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 128x64 K/64 parts | 0.030 | 0.030 | 1.00 | 0.9823 | hypothesis sample | 0 | 0.93 |
| M3 TF32 128x64 K/64 parts | 0.028 | 0.028 | 1.00 | 0.9152 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 256x64 K/64 parts | 0.030 | 0.030 | 1.00 | 0.9854 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 256x64 K/64 parts | 0.055 | 0.055 | 1.00 | 1.791 | hypothesis sample | 0 | 0.93 |
| M3 TF32 256x64 K/64 parts | 0.048 | 0.048 | 1.00 | 1.588 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores K/64 atomicAdd | 0.009 | 0.009 | 1.00 | 0.3082 | hypothesis sample | 21 | 0.969 |
| M3 3xTF32 K/64 atomicAdd | 0.009 | 0.009 | 1.00 | 0.3061 | hypothesis sample | 24 | 0.93 |
| M2 cores K/3 parts | 0.008 | 0.008 | 1.00 | 0.2485 | hypothesis sample | 0 | 0.969 |
| M2 cores K/3 atomicAdd | 0.010 | 0.010 | 1.00 | 0.3428 | hypothesis sample | 0 | 0.969 |
| M2 cores per 32 then double | 0.016 | 0.016 | 1.00 | 0.5179 | hypothesis sample | 0 | 1.19 |
| M2 cores, double products | 0.147 | 0.147 | 1.00 | 4.811 | hypothesis sample | 0 | 0.969 |
| M3 TF32 K/3 parts | 0.007 | 0.007 | 1.00 | 0.2453 | hypothesis sample | 0 | 1.05e+03 |
| M3 3xTF32 K/3 parts | 0.010 | 0.010 | 1.00 | 0.3145 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 per 32 then double | 0.018 | 0.018 | 1.00 | 0.5818 | hypothesis sample | 0 | 0.969 |
| M1 fused | 0.159 | 0.159 | 1.00 | 5.211 | hypothesis sample | 0 | 4 |
| M1t fused, tables | 0.177 | 0.177 | 1.00 | 5.799 | hypothesis sample | 0 | 0.698 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 0.05 ms (E 18 %); M3 3xTF32 0.05 ms (E 18 %); M3 TF32 0.05 ms (E 19 %); M1 fused + L + F 0.17 ms; M1t fused, tables + L + F 0.19 ms;

#### check: n=32 N=64 kb1.5 c64 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 73.5 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 11.55 | hypothesis sample |  |  |
| K2 samples, owner | 0.006 | 0.006 | 1.00 | 8.778 | hypothesis sample |  |  |
| shells, owner walk | 0.019 | 0.019 | 1.00 | 20.41 | image sample |  |  |
| K1 whole | 0.027 | 0.027 | 1.00 | 35.98 | hypothesis sample | 4 | 1.02 |
| K2 whole | 0.021 | 0.021 | 1.00 | 28.89 | hypothesis sample | 0 | 1.02 |

#### check: n=32 N=64 kb1.5 c64 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell one-pair (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 73.7 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.008 | 0.008 | 1.00 | 10.85 | hypothesis sample |  |  |
| K2 samples, owner | 0.006 | 0.006 | 1.00 | 7.481 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 21.48 | image sample |  |  |
| K1 whole | 0.026 | 0.026 | 1.00 | 34.59 | hypothesis sample | 2 | 0.549 |
| K2 whole | 0.025 | 0.025 | 1.00 | 33.73 | hypothesis sample | 0 | 0.549 |

#### check: n=32 N=64 linear c64 I=5 R=290 T=9 shell<=10 mask=own zero-shell (K = 185, live hypotheses = 2610, live transforms = 290)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.008 | 0.008 | 1.00 | 0.1503 | slice sample |  |  |
| E coarse | 0.007 | 0.007 | 1.00 | 0.1306 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.829 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 1.059 | hypothesis |  |  |
| P power | 0.015 | 0.015 | 1.00 | 0.05464 | pair sample |  |  |
| P power K/4 | 0.009 | 0.009 | 1.00 | 0.03221 | pair sample | 0 | 1.37 |
| P power K/16 | 0.008 | 0.008 | 1.00 | 0.02994 | pair sample | 0 | 1.42 |
| P power K/64 | 0.010 | 0.010 | 1.00 | 0.03901 | pair sample | 0 | 1.42 |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.07095 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.4561 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.4344 | row sample |  |  |
| M2 cores 8x128 | 0.016 | 0.016 | 1.00 | 0.033 | hypothesis sample | 0 | 1.42 |
| M3 3xTF32 8x128 | 0.015 | 0.015 | 1.00 | 0.03022 | hypothesis sample | 0 | 2.03 |
| M3 TF32 8x128 | 0.014 | 0.014 | 1.00 | 0.02817 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 32x128 | 0.022 | 0.022 | 1.00 | 0.04513 | hypothesis sample | 0 | 1.42 |
| M2 cores 32x128, Q p in scratch | 0.022 | 0.022 | 1.00 | 0.04507 | hypothesis sample | 0 | 1.42 |
| M3 3xTF32 32x128 | 0.025 | 0.025 | 1.00 | 0.05123 | hypothesis sample | 0 | 2.03 |
| M3 3xTF32 32x128, Q p in scratch | 0.024 | 0.024 | 1.00 | 0.04924 | hypothesis sample | 0 | 2.03 |
| M3 TF32 32x128 | 0.024 | 0.024 | 1.00 | 0.04937 | hypothesis sample | 0 | 1.51e+03 |
| M3 TF32 32x128, Q p in scratch | 0.020 | 0.020 | 1.00 | 0.04096 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 64x128 | 0.038 | 0.038 | 1.00 | 0.079 | hypothesis sample | 0 | 1.42 |
| M3 3xTF32 64x128 | 0.040 | 0.040 | 1.00 | 0.08251 | hypothesis sample | 0 | 2.03 |
| M3 TF32 64x128 | 0.033 | 0.033 | 1.00 | 0.06853 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 128x64 | 0.046 | 0.046 | 1.00 | 0.0961 | hypothesis sample | 0 | 1.42 |
| M3 3xTF32 128x64 | 0.044 | 0.044 | 1.00 | 0.09185 | hypothesis sample | 0 | 2.03 |
| M3 TF32 128x64 | 0.036 | 0.036 | 1.00 | 0.07495 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 256x64 | 0.046 | 0.046 | 1.00 | 0.09517 | hypothesis sample | 0 | 1.42 |
| M3 3xTF32 256x64 | 0.048 | 0.048 | 1.00 | 0.1003 | hypothesis sample | 0 | 2.03 |
| M3 TF32 256x64 | 0.037 | 0.037 | 1.00 | 0.07701 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 8x128 K/4 parts | 0.010 | 0.010 | 1.00 | 0.01988 | hypothesis sample | 0 | 0.624 |
| M3 3xTF32 8x128 K/4 parts | 0.010 | 0.010 | 1.00 | 0.02001 | hypothesis sample | 0 | 0.823 |
| M3 TF32 8x128 K/4 parts | 0.010 | 0.010 | 1.00 | 0.01988 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 32x128 K/4 parts | 0.012 | 0.012 | 1.00 | 0.02419 | hypothesis sample | 0 | 0.624 |
| M3 3xTF32 32x128 K/4 parts | 0.014 | 0.014 | 1.00 | 0.02836 | hypothesis sample | 0 | 0.823 |
| M3 TF32 32x128 K/4 parts | 0.014 | 0.014 | 1.00 | 0.02836 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 64x128 K/4 parts | 0.018 | 0.018 | 1.00 | 0.03672 | hypothesis sample | 0 | 0.624 |
| M3 3xTF32 64x128 K/4 parts | 0.021 | 0.021 | 1.00 | 0.04314 | hypothesis sample | 0 | 0.823 |
| M3 TF32 64x128 K/4 parts | 0.020 | 0.020 | 1.00 | 0.04109 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 128x64 K/4 parts | 0.019 | 0.019 | 1.00 | 0.04003 | hypothesis sample | 0 | 0.624 |
| M3 3xTF32 128x64 K/4 parts | 0.024 | 0.024 | 1.00 | 0.04937 | hypothesis sample | 0 | 0.823 |
| M3 TF32 128x64 K/4 parts | 0.019 | 0.019 | 1.00 | 0.04003 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 256x64 K/4 parts | 0.020 | 0.020 | 1.00 | 0.04089 | hypothesis sample | 0 | 0.624 |
| M3 3xTF32 256x64 K/4 parts | 0.024 | 0.024 | 1.00 | 0.04937 | hypothesis sample | 0 | 0.823 |
| M3 TF32 256x64 K/4 parts | 0.021 | 0.021 | 1.00 | 0.04308 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores K/4 atomicAdd | 0.016 | 0.016 | 1.00 | 0.03267 | hypothesis sample | 203 | 0.77 |
| M3 3xTF32 K/4 atomicAdd | 0.018 | 0.018 | 1.00 | 0.03685 | hypothesis sample | 123 | 0.795 |
| M2 cores 8x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.01557 | hypothesis sample | 0 | 0.622 |
| M3 3xTF32 8x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.01584 | hypothesis sample | 0 | 0.61 |
| M3 TF32 8x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.01557 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 32x128 K/16 parts | 0.010 | 0.010 | 1.00 | 0.01968 | hypothesis sample | 0 | 0.622 |
| M3 3xTF32 32x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.02512 | hypothesis sample | 0 | 0.61 |
| M3 TF32 32x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.02419 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 64x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.02412 | hypothesis sample | 0 | 0.622 |
| M3 3xTF32 64x128 K/16 parts | 0.018 | 0.018 | 1.00 | 0.03645 | hypothesis sample | 0 | 0.61 |
| M3 TF32 64x128 K/16 parts | 0.016 | 0.016 | 1.00 | 0.03241 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 128x64 K/16 parts | 0.014 | 0.014 | 1.00 | 0.02836 | hypothesis sample | 0 | 0.622 |
| M3 3xTF32 128x64 K/16 parts | 0.019 | 0.019 | 1.00 | 0.0391 | hypothesis sample | 0 | 0.61 |
| M3 TF32 128x64 K/16 parts | 0.018 | 0.018 | 1.00 | 0.03678 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 256x64 K/16 parts | 0.016 | 0.016 | 1.00 | 0.03261 | hypothesis sample | 0 | 0.622 |
| M3 3xTF32 256x64 K/16 parts | 0.022 | 0.022 | 1.00 | 0.04533 | hypothesis sample | 0 | 0.61 |
| M3 TF32 256x64 K/16 parts | 0.020 | 0.020 | 1.00 | 0.04082 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores K/16 atomicAdd | 0.013 | 0.013 | 1.00 | 0.02631 | hypothesis sample | 615 | 0.575 |
| M3 3xTF32 K/16 atomicAdd | 0.016 | 0.016 | 1.00 | 0.03261 | hypothesis sample | 461 | 0.61 |
| M2 cores 8x128 K/64 parts | 0.010 | 0.010 | 1.00 | 0.01995 | hypothesis sample | 0 | 0.622 |
| M3 3xTF32 8x128 K/64 parts | 0.011 | 0.011 | 1.00 | 0.022 | hypothesis sample | 0 | 0.61 |
| M3 TF32 8x128 K/64 parts | 0.010 | 0.010 | 1.00 | 0.01995 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 32x128 K/64 parts | 0.012 | 0.012 | 1.00 | 0.02426 | hypothesis sample | 0 | 0.622 |
| M3 3xTF32 32x128 K/64 parts | 0.019 | 0.019 | 1.00 | 0.0387 | hypothesis sample | 0 | 0.61 |
| M3 TF32 32x128 K/64 parts | 0.014 | 0.014 | 1.00 | 0.0283 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 64x128 K/64 parts | 0.020 | 0.020 | 1.00 | 0.04082 | hypothesis sample | 0 | 0.622 |
| M3 3xTF32 64x128 K/64 parts | 0.030 | 0.030 | 1.00 | 0.06223 | hypothesis sample | 0 | 0.61 |
| M3 TF32 64x128 K/64 parts | 0.028 | 0.028 | 1.00 | 0.05806 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 128x64 K/64 parts | 0.024 | 0.024 | 1.00 | 0.04951 | hypothesis sample | 0 | 0.622 |
| M3 3xTF32 128x64 K/64 parts | 0.034 | 0.034 | 1.00 | 0.06972 | hypothesis sample | 0 | 0.61 |
| M3 TF32 128x64 K/64 parts | 0.028 | 0.028 | 1.00 | 0.05799 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 256x64 K/64 parts | 0.036 | 0.036 | 1.00 | 0.07502 | hypothesis sample | 0 | 0.622 |
| M3 3xTF32 256x64 K/64 parts | 0.061 | 0.061 | 1.00 | 0.126 | hypothesis sample | 0 | 0.61 |
| M3 TF32 256x64 K/64 parts | 0.057 | 0.057 | 1.00 | 0.1174 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores K/64 atomicAdd | 0.015 | 0.015 | 1.00 | 0.03042 | hypothesis sample | 463 | 0.613 |
| M3 3xTF32 K/64 atomicAdd | 0.021 | 0.021 | 1.00 | 0.04328 | hypothesis sample | 440 | 0.61 |
| M2 cores K/3 parts | 0.014 | 0.014 | 1.00 | 0.02843 | hypothesis sample | 0 | 0.669 |
| M2 cores K/3 atomicAdd | 0.016 | 0.016 | 1.00 | 0.03367 | hypothesis sample | 52 | 0.725 |
| M2 cores per 32 then double | 0.035 | 0.035 | 1.00 | 0.07277 | hypothesis sample | 0 | 0.619 |
| M2 cores, double products | 0.418 | 0.418 | 1.00 | 0.8661 | hypothesis sample | 0 | 0.533 |
| M3 TF32 K/3 parts | 0.014 | 0.014 | 1.00 | 0.0283 | hypothesis sample | 0 | 1.51e+03 |
| M3 3xTF32 K/3 parts | 0.016 | 0.016 | 1.00 | 0.03261 | hypothesis sample | 0 | 1.09 |
| M3 3xTF32 per 32 then double | 0.047 | 0.047 | 1.00 | 0.09636 | hypothesis sample | 0 | 0.639 |
| M1 fused | 0.052 | 0.052 | 1.00 | 0.1086 | hypothesis sample | 0 | 8.7 |
| M1t fused, tables | 0.049 | 0.049 | 1.00 | 0.1005 | hypothesis sample | 0 | 0.477 |
| M1 fused, coarse | 0.053 | 0.053 | 1.00 | 0.109 | hypothesis sample | 0 | 1.6e+04 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.05 ms (E 16 %); M3 3xTF32 0.05 ms (E 16 %); M3 TF32 0.05 ms (E 16 %); with E coarse and M3 3xTF32 0.05 ms (E 14 %); M1 fused + L + F 0.07 ms; M1t fused, tables + L + F 0.07 ms;

#### check: n=32 N=64 linear c64 I=5 R=290 T=9 shell<=10 mask=own zero-shell (K = 185, live hypotheses = 2610, live transforms = 290)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 0.9514 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.01882 | hypothesis sample |  |  |
| K2 samples, owner | 0.044 | 0.044 | 1.00 | 0.09172 | hypothesis sample |  |  |
| shells, owner walk | 0.019 | 0.019 | 1.00 | 20.27 | image sample |  |  |
| K1 whole | 0.027 | 0.027 | 1.00 | 0.0554 | hypothesis sample | 60 | 1.18 |
| K2 whole | 0.061 | 0.061 | 1.00 | 0.1269 | hypothesis sample | 0 | 0.627 |

#### check: n=32 N=64 linear c64 I=5 R=290 T=9 shell<=10 mask=own zero-shell one-pair (K = 185, live hypotheses = 2610, live transforms = 290)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 0.9293 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.010 | 0.010 | 1.00 | 0.02127 | hypothesis sample |  |  |
| K2 samples, owner | 0.044 | 0.044 | 1.00 | 0.09199 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 21.41 | image sample |  |  |
| K1 whole | 0.028 | 0.028 | 1.00 | 0.05706 | hypothesis sample | 11 | 0.565 |
| K2 whole | 0.062 | 0.062 | 1.00 | 0.1292 | hypothesis sample | 0 | 0.565 |

#### check: n=32 N=64 box c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.011 | 0.011 | 1.00 | 1.095 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 2.364 | row sample |  |  |
| L live lists | 0.016 | 0.016 | 1.00 | 26.77 | hypothesis |  |  |
| P power | 0.123 | 0.123 | 1.00 | 2.398 | pair sample |  |  |
| P power K/4 | 0.037 | 0.037 | 1.00 | 0.7259 | pair sample | 0 | 0.777 |
| P power K/16 | 0.014 | 0.014 | 1.00 | 0.2766 | pair sample | 0 | 0.648 |
| P power K/64 | 0.014 | 0.014 | 1.00 | 0.266 | pair sample | 0 | 0.777 |
| M0 floor | 0.007 | 0.007 | 1.00 | 0.3547 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 8.213 | hypothesis |  |  |
| Q p into scratch | 0.005 | 0.005 | 1.00 | 0.7327 | row sample |  |  |
| M2 cores 32x64 | 0.368 | 0.368 | 1.00 | 23.88 | hypothesis sample | 0 | 0.906 |
| M2 cores 32x64, Q p in scratch | 0.368 | 0.368 | 1.00 | 23.88 | hypothesis sample | 0 | 0.99 |
| M3d FP64 MMA 32x64 | 0.393 | 0.393 | 1.00 | 25.51 | hypothesis sample | 0 | 0.906 |
| M2 cores K/4 parts | 0.099 | 0.099 | 1.00 | 6.444 | hypothesis sample | 0 | 1.05 |
| M2 cores K/4 atomicAdd | 0.103 | 0.103 | 1.00 | 6.665 | hypothesis sample | 1 | 1.05 |
| M2 cores K/16 parts | 0.032 | 0.032 | 1.00 | 2.058 | hypothesis sample | 0 | 1.05 |
| M2 cores K/16 atomicAdd | 0.037 | 0.037 | 1.00 | 2.384 | hypothesis sample | 2 | 1.05 |
| M2 cores K/64 parts | 0.025 | 0.025 | 1.00 | 1.653 | hypothesis sample | 0 | 0.785 |
| M2 cores K/64 atomicAdd | 0.028 | 0.028 | 1.00 | 1.807 | hypothesis sample | 14 | 0.866 |
| M2 cores K/3 parts | 0.126 | 0.126 | 1.00 | 8.189 | hypothesis sample | 0 | 0.99 |
| M2 cores K/3 atomicAdd | 0.130 | 0.130 | 1.00 | 8.457 | hypothesis sample | 1 | 0.99 |
| M1 fused | 0.259 | 0.259 | 1.00 | 16.83 | hypothesis sample | 0 | 4.54 |
| M1t fused, tables | 0.226 | 0.226 | 1.00 | 14.68 | hypothesis sample | 0 | 1.05 |

The whole, E + Q + L + P + X + F, with P power K/64: M2 cores 0.08 ms (E 14 %); M3d FP64 MMA 0.45 ms (E 2 %); M1 fused + L + F 0.28 ms; M1t fused, tables + L + F 0.25 ms;

#### check: n=32 N=64 box c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 21.97 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.016 | 0.016 | 1.00 | 1.036 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.427 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.35 | image sample |  |  |
| K1 whole | 0.032 | 0.032 | 1.00 | 2.052 | hypothesis sample | 43 | 6.75 |
| K2 whole | 0.038 | 0.038 | 1.00 | 2.453 | hypothesis sample | 0 | 6.08 |

#### check: n=32 N=64 box c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 20.37 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.014 | 0.014 | 1.00 | 0.9408 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.414 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.22 | image sample |  |  |
| K1 whole | 0.032 | 0.032 | 1.00 | 2.079 | hypothesis sample | 15 | 10.3 |
| K2 whole | 0.039 | 0.039 | 1.00 | 2.563 | hypothesis sample | 0 | 10.3 |

#### check: n=32 N=64 linear c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.012 | 0.012 | 1.00 | 1.222 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.00 | 1.879 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 22.93 | hypothesis |  |  |
| P power | 0.122 | 0.122 | 1.00 | 2.382 | pair sample |  |  |
| P power K/4 | 0.035 | 0.035 | 1.00 | 0.6866 | pair sample | 0 | 1 |
| P power K/16 | 0.016 | 0.016 | 1.00 | 0.3065 | pair sample | 0 | 1 |
| P power K/64 | 0.013 | 0.013 | 1.00 | 0.2467 | pair sample | 0 | 1 |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.3025 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 7.413 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.5931 | row sample |  |  |
| M2 cores 32x64 | 0.367 | 0.367 | 1.00 | 23.8 | hypothesis sample | 0 | 1 |
| M2 cores 32x64, Q p in scratch | 0.367 | 0.367 | 1.00 | 23.85 | hypothesis sample | 0 | 1 |
| M3d FP64 MMA 32x64 | 0.394 | 0.394 | 1.00 | 25.54 | hypothesis sample | 0 | 1 |
| M2 cores K/4 parts | 0.100 | 0.100 | 1.00 | 6.476 | hypothesis sample | 0 | 0.831 |
| M2 cores K/4 atomicAdd | 0.104 | 0.104 | 1.00 | 6.768 | hypothesis sample | 3 | 0.831 |
| M2 cores K/16 parts | 0.032 | 0.032 | 1.00 | 2.075 | hypothesis sample | 0 | 0.692 |
| M2 cores K/16 atomicAdd | 0.035 | 0.035 | 1.00 | 2.272 | hypothesis sample | 2 | 0.831 |
| M2 cores K/64 parts | 0.025 | 0.025 | 1.00 | 1.651 | hypothesis sample | 0 | 0.692 |
| M2 cores K/64 atomicAdd | 0.028 | 0.028 | 1.00 | 1.815 | hypothesis sample | 14 | 0.831 |
| M2 cores K/3 parts | 0.126 | 0.126 | 1.00 | 8.193 | hypothesis sample | 0 | 0.692 |
| M2 cores K/3 atomicAdd | 0.130 | 0.130 | 1.00 | 8.467 | hypothesis sample | 0 | 0.692 |
| M1 fused | 0.329 | 0.329 | 1.00 | 21.35 | hypothesis sample | 0 | 11.5 |
| M1t fused, tables | 0.290 | 0.290 | 1.00 | 18.8 | hypothesis sample | 0 | 0.692 |

The whole, E + Q + L + P + X + F, with P power K/64: M2 cores 0.07 ms (E 16 %); M3d FP64 MMA 0.44 ms (E 3 %); M1 fused + L + F 0.35 ms; M1t fused, tables + L + F 0.31 ms;

#### check: n=32 N=64 linear c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 21.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.014 | 0.014 | 1.00 | 0.9221 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.418 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.2 | image sample |  |  |
| K1 whole | 0.032 | 0.032 | 1.00 | 2.089 | hypothesis sample | 29 | 4.86 |
| K2 whole | 0.037 | 0.037 | 1.00 | 2.407 | hypothesis sample | 0 | 4.86 |

#### check: n=32 N=64 linear c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 21.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.015 | 0.015 | 1.00 | 0.9803 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.418 | hypothesis sample |  |  |
| shells, owner walk | 0.022 | 0.022 | 1.00 | 17.12 | image sample |  |  |
| K1 whole | 0.032 | 0.032 | 1.00 | 2.083 | hypothesis sample | 10 | 8.78 |
| K2 whole | 0.039 | 0.039 | 1.00 | 2.536 | hypothesis sample | 0 | 8.78 |

#### check: n=32 N=64 kb1.5 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.020 | 0.020 | 1.00 | 2.032 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 1.991 | row sample |  |  |
| L live lists | 0.013 | 0.013 | 1.00 | 22.13 | hypothesis |  |  |
| P power | 0.121 | 0.121 | 1.00 | 2.358 | pair sample |  |  |
| P power K/4 | 0.037 | 0.037 | 1.00 | 0.7252 | pair sample | 0 | 1.32 |
| P power K/16 | 0.015 | 0.015 | 1.00 | 0.2879 | pair sample | 0 | 1.2 |
| P power K/64 | 0.014 | 0.014 | 1.00 | 0.2648 | pair sample | 0 | 1.2 |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.2104 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 8.16 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.5981 | row sample |  |  |
| M2 cores 32x64 | 0.366 | 0.366 | 1.00 | 23.76 | hypothesis sample | 0 | 1.2 |
| M2 cores 32x64, Q p in scratch | 0.367 | 0.367 | 1.00 | 23.85 | hypothesis sample | 0 | 1.2 |
| M3d FP64 MMA 32x64 | 0.393 | 0.393 | 1.00 | 25.51 | hypothesis sample | 0 | 1.2 |
| M2 cores K/4 parts | 0.099 | 0.099 | 1.00 | 6.442 | hypothesis sample | 0 | 1.2 |
| M2 cores K/4 atomicAdd | 0.105 | 0.105 | 1.00 | 6.795 | hypothesis sample | 2 | 1.2 |
| M2 cores K/16 parts | 0.033 | 0.033 | 1.00 | 2.143 | hypothesis sample | 0 | 1.2 |
| M2 cores K/16 atomicAdd | 0.035 | 0.035 | 1.00 | 2.262 | hypothesis sample | 4 | 1.2 |
| M2 cores K/64 parts | 0.026 | 0.026 | 1.00 | 1.666 | hypothesis sample | 0 | 1.2 |
| M2 cores K/64 atomicAdd | 0.029 | 0.029 | 1.00 | 1.875 | hypothesis sample | 12 | 1.2 |
| M2 cores K/3 parts | 0.126 | 0.126 | 1.00 | 8.197 | hypothesis sample | 0 | 1.2 |
| M2 cores K/3 atomicAdd | 0.130 | 0.130 | 1.00 | 8.463 | hypothesis sample | 0 | 1.2 |
| M1 fused | 0.603 | 0.603 | 1.00 | 39.16 | hypothesis sample | 0 | 5.05 |
| M1t fused, tables | 0.552 | 0.552 | 1.00 | 35.83 | hypothesis sample | 0 | 1.32 |

The whole, E + Q + L + P + X + F, with P power K/64: M2 cores 0.08 ms (E 24 %); M3d FP64 MMA 0.45 ms (E 4 %); M1 fused + L + F 0.62 ms; M1t fused, tables + L + F 0.57 ms;

#### check: n=32 N=64 kb1.5 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 22.56 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.015 | 0.015 | 1.00 | 0.945 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.425 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.22 | image sample |  |  |
| K1 whole | 0.032 | 0.032 | 1.00 | 2.081 | hypothesis sample | 42 | 5.86 |
| K2 whole | 0.039 | 0.039 | 1.00 | 2.517 | hypothesis sample | 0 | 5.86 |

#### check: n=32 N=64 kb1.5 c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 20.53 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.015 | 0.015 | 1.00 | 0.974 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.421 | hypothesis sample |  |  |
| shells, owner walk | 0.022 | 0.022 | 1.00 | 17.07 | image sample |  |  |
| K1 whole | 0.033 | 0.033 | 1.00 | 2.15 | hypothesis sample | 11 | 13.1 |
| K2 whole | 0.039 | 0.039 | 1.00 | 2.546 | hypothesis sample | 0 | 13.1 |

#### check: n=32 N=64 kb2 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.030 | 0.030 | 1.00 | 3.059 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 1.935 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 22.72 | hypothesis |  |  |
| P power | 0.122 | 0.122 | 1.00 | 2.38 | pair sample |  |  |
| P power K/4 | 0.035 | 0.035 | 1.00 | 0.6866 | pair sample | 0 | 1.01 |
| P power K/16 | 0.016 | 0.016 | 1.00 | 0.3059 | pair sample | 0 | 1.11 |
| P power K/64 | 0.014 | 0.014 | 1.00 | 0.2648 | pair sample | 0 | 1.11 |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.2486 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 8.96 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.6978 | row sample |  |  |
| M2 cores 32x64 | 0.367 | 0.367 | 1.00 | 23.82 | hypothesis sample | 0 | 1.32 |
| M2 cores 32x64, Q p in scratch | 0.368 | 0.368 | 1.00 | 23.89 | hypothesis sample | 0 | 1.25 |
| M3d FP64 MMA 32x64 | 0.392 | 0.392 | 1.00 | 25.47 | hypothesis sample | 0 | 1.32 |
| M2 cores K/4 parts | 0.100 | 0.100 | 1.00 | 6.476 | hypothesis sample | 0 | 1.33 |
| M2 cores K/4 atomicAdd | 0.103 | 0.103 | 1.00 | 6.673 | hypothesis sample | 1 | 1.33 |
| M2 cores K/16 parts | 0.032 | 0.032 | 1.00 | 2.075 | hypothesis sample | 0 | 1.33 |
| M2 cores K/16 atomicAdd | 0.036 | 0.036 | 1.00 | 2.345 | hypothesis sample | 2 | 1.33 |
| M2 cores K/64 parts | 0.027 | 0.027 | 1.00 | 1.745 | hypothesis sample | 0 | 1.33 |
| M2 cores K/64 atomicAdd | 0.028 | 0.028 | 1.00 | 1.821 | hypothesis sample | 10 | 1.33 |
| M2 cores K/3 parts | 0.126 | 0.126 | 1.00 | 8.199 | hypothesis sample | 0 | 1.33 |
| M2 cores K/3 atomicAdd | 0.129 | 0.129 | 1.00 | 8.388 | hypothesis sample | 0 | 1.33 |
| M1 fused | 0.917 | 0.917 | 1.00 | 59.5 | hypothesis sample | 0 | 3.53 |
| M1t fused, tables | 0.886 | 0.886 | 1.00 | 57.48 | hypothesis sample | 0 | 1.14 |

The whole, E + Q + L + P + X + F, with P power K/64: M2 cores 0.10 ms (E 31 %); M3d FP64 MMA 0.46 ms (E 7 %); M1 fused + L + F 0.94 ms; M1t fused, tables + L + F 0.90 ms;

#### check: n=32 N=64 kb2 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.019 | 0.019 | 1.00 | 31.09 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.015 | 0.015 | 1.00 | 0.9823 | hypothesis sample |  |  |
| K2 samples, owner | 0.021 | 0.021 | 1.00 | 1.387 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.25 | image sample |  |  |
| K1 whole | 0.032 | 0.032 | 1.00 | 2.081 | hypothesis sample | 41 | 6.36 |
| K2 whole | 0.037 | 0.037 | 1.00 | 2.407 | hypothesis sample | 0 | 5.07 |

#### check: n=32 N=64 kb2 c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 20.96 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.014 | 0.014 | 1.00 | 0.9221 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.427 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.12 | image sample |  |  |
| K1 whole | 0.033 | 0.033 | 1.00 | 2.135 | hypothesis sample | 12 | 9.01 |
| K2 whole | 0.039 | 0.039 | 1.00 | 2.544 | hypothesis sample | 0 | 9.01 |

#### check: n=32 N=63 linear c128 I=2 R=140 T=37 (K = 428, live hypotheses = 10360)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.030 | 0.030 | 1.00 | 0.4929 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.5023 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 0.973 | hypothesis |  |  |
| P power | 0.122 | 0.122 | 1.00 | 1.021 | pair sample |  |  |
| P power K/4 | 0.037 | 0.037 | 1.00 | 0.3113 | pair sample | 0 | 1.99 |
| P power K/16 | 0.016 | 0.016 | 1.00 | 0.1311 | pair sample | 0 | 1.95 |
| P power K/64 | 0.016 | 0.016 | 1.00 | 0.1319 | pair sample | 0 | 1.95 |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.08898 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.5436 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.1384 | row sample |  |  |
| M2 cores 32x64 | 0.372 | 0.372 | 1.00 | 0.08397 | hypothesis sample | 0 | 1.95 |
| M2 cores 32x64, Q p in scratch | 0.372 | 0.372 | 1.00 | 0.0838 | hypothesis sample | 0 | 1.95 |
| M3d FP64 MMA 32x64 | 0.398 | 0.398 | 1.00 | 0.08969 | hypothesis sample | 0 | 1.95 |
| M2 cores K/4 parts | 0.103 | 0.103 | 1.00 | 0.02317 | hypothesis sample | 0 | 1.89 |
| M2 cores K/4 atomicAdd | 0.106 | 0.106 | 1.00 | 0.02399 | hypothesis sample | 231 | 1.89 |
| M2 cores K/16 parts | 0.059 | 0.059 | 1.00 | 0.01329 | hypothesis sample | 0 | 1.75 |
| M2 cores K/16 atomicAdd | 0.061 | 0.061 | 1.00 | 0.0137 | hypothesis sample | 1622 | 1.75 |
| M2 cores K/64 parts | 0.055 | 0.055 | 1.00 | 0.01231 | hypothesis sample | 0 | 1.75 |
| M2 cores K/64 atomicAdd | 0.057 | 0.057 | 1.00 | 0.0128 | hypothesis sample | 4067 | 1.75 |
| M2 cores K/3 parts | 0.130 | 0.130 | 1.00 | 0.0294 | hypothesis sample | 0 | 1.89 |
| M2 cores K/3 atomicAdd | 0.132 | 0.132 | 1.00 | 0.02988 | hypothesis sample | 14 | 1.89 |
| M1 fused | 0.747 | 0.747 | 1.00 | 0.1684 | hypothesis sample | 0 | 23.9 |
| M1t fused, tables | 0.559 | 0.559 | 1.00 | 0.1261 | hypothesis sample | 0 | 1.99 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.12 ms (E 24 %); M3d FP64 MMA 0.47 ms (E 6 %); M1 fused + L + F 0.76 ms; M1t fused, tables + L + F 0.57 ms;

#### check: n=32 N=63 linear c128 I=2 R=140 T=37 mask=fine (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 1.211 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.024 | 0.024 | 1.00 | 0.2666 | hypothesis sample |  |  |
| K2 samples, owner | 0.045 | 0.045 | 1.00 | 0.4947 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 23.18 | image sample |  |  |
| K1 whole | 0.042 | 0.042 | 1.00 | 0.457 | hypothesis sample | 25 | 20.7 |
| K2 whole | 0.062 | 0.062 | 1.00 | 0.6753 | hypothesis sample | 0 | 20.7 |

#### check: n=32 N=63 linear c128 I=2 R=140 T=37 mask=fine one-pair (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 1.214 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.024 | 0.024 | 1.00 | 0.2666 | hypothesis sample |  |  |
| K2 samples, owner | 0.044 | 0.044 | 1.00 | 0.4835 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 23.14 | image sample |  |  |
| K1 whole | 0.042 | 0.042 | 1.00 | 0.4619 | hypothesis sample | 6 | 17.6 |
| K2 whole | 0.062 | 0.062 | 1.00 | 0.6792 | hypothesis sample | 0 | 18.1 |

#### check: n=33 N=66 linear c128 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.010 | 0.010 | 1.00 | 7.493 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.1168 | row sample |  |  |
| L live lists | 0.016 | 0.016 | 1.00 | 0.7406 | hypothesis |  |  |
| P power | 0.126 | 0.126 | 1.00 | 2.017 | pair sample |  |  |
| P power K/4 | 0.036 | 0.036 | 1.00 | 0.5783 | pair sample | 0 | 1.33 |
| P power K/16 | 0.016 | 0.016 | 1.00 | 0.2516 | pair sample | 0 | 1.33 |
| P power K/64 | 0.014 | 0.014 | 1.00 | 0.2189 | pair sample | 0 | 1.55 |
| M0 floor | 0.007 | 0.007 | 1.00 | 0.2177 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.3048 | hypothesis |  |  |
| Q p into scratch | 0.006 | 0.006 | 1.00 | 0.04152 | row sample |  |  |
| M2 cores 32x64 | 0.383 | 0.383 | 1.00 | 3.604 | hypothesis sample | 0 | 1.44 |
| M2 cores 32x64, Q p in scratch | 0.382 | 0.382 | 1.00 | 3.592 | hypothesis sample | 0 | 1.44 |
| M3d FP64 MMA 32x64 | 0.410 | 0.410 | 1.00 | 3.855 | hypothesis sample | 0 | 1.44 |
| M2 cores K/4 parts | 0.101 | 0.101 | 1.00 | 0.9514 | hypothesis sample | 0 | 1.21 |
| M2 cores K/4 atomicAdd | 0.104 | 0.104 | 1.00 | 0.9806 | hypothesis sample | 10 | 1.21 |
| M2 cores K/16 parts | 0.105 | 0.105 | 1.00 | 0.9899 | hypothesis sample | 0 | 1.33 |
| M2 cores K/16 atomicAdd | 0.108 | 0.108 | 1.00 | 1.018 | hypothesis sample | 22 | 1.33 |
| M2 cores K/64 parts | 0.038 | 0.038 | 1.00 | 0.3591 | hypothesis sample | 0 | 1.22 |
| M2 cores K/64 atomicAdd | 0.041 | 0.041 | 1.00 | 0.3886 | hypothesis sample | 130 | 1.33 |
| M2 cores K/3 parts | 0.134 | 0.134 | 1.00 | 1.26 | hypothesis sample | 0 | 1.21 |
| M2 cores K/3 atomicAdd | 0.138 | 0.138 | 1.00 | 1.293 | hypothesis sample | 4 | 1.21 |
| M1 fused | 2.207 | 2.207 | 1.00 | 20.74 | hypothesis sample | 0 | 52.2 |
| M1t fused, tables | 1.453 | 1.453 | 1.00 | 13.66 | hypothesis sample | 0 | 0.725 |

The whole, E + Q + L + P + X + F, with P power K/64: M2 cores 0.09 ms (E 11 %); M3d FP64 MMA 0.46 ms (E 2 %); M1 fused + L + F 2.23 ms; M1t fused, tables + L + F 1.47 ms;

#### check: n=33 N=66 linear c128 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.015 | 0.015 | 1.00 | 0.7238 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.067 | 0.067 | 1.00 | 0.6311 | hypothesis sample |  |  |
| K2 samples, owner | 0.073 | 0.073 | 1.00 | 0.6864 | hypothesis sample |  |  |
| shells, segments | 0.009 | 0.009 | 1.00 | 10.56 | image sample |  |  |
| K1 whole | 0.073 | 0.073 | 1.00 | 0.6888 | hypothesis sample | 0 | 34.8 |
| K2 whole | 0.079 | 0.079 | 1.00 | 0.7448 | hypothesis sample | 0 | 34.8 |
| K3 whole | 1.299 | 1.299 | 1.00 | 12.21 | hypothesis sample | 0 | 35.5 |

#### check: n=33 N=66 linear c128 I=2 R=70 T=150 mask=fine one-pair by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.015 | 0.015 | 1.00 | 0.7238 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.067 | 0.067 | 1.00 | 0.6338 | hypothesis sample |  |  |
| K2 samples, owner | 0.073 | 0.073 | 1.00 | 0.6864 | hypothesis sample |  |  |
| shells, segments | 0.014 | 0.014 | 1.00 | 15.32 | image sample |  |  |
| K1 whole | 0.076 | 0.076 | 1.00 | 0.7144 | hypothesis sample | 0 | 34.8 |
| K2 whole | 0.082 | 0.082 | 1.00 | 0.7736 | hypothesis sample | 0 | 34.8 |
| K3 whole | 1.301 | 1.301 | 1.00 | 12.23 | hypothesis sample | 0 | 35.5 |

#### check: n=32 N=64 linear c128 I=5 R=33 T=9 shell<=10 zero-shell by-shell (K = 185, live hypotheses = 1485)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.009 | 0.009 | 1.00 | 1.489 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.545 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 7.046 | hypothesis |  |  |
| P power | 0.057 | 0.057 | 1.00 | 1.857 | pair sample |  |  |
| P power K/4 | 0.018 | 0.018 | 1.00 | 0.5996 | pair sample | 0 | 2.01 |
| P power K/16 | 0.011 | 0.011 | 1.00 | 0.3459 | pair sample | 0 | 2.01 |
| P power K/64 | 0.013 | 0.013 | 1.00 | 0.4099 | pair sample | 0 | 2.01 |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.6373 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 2.392 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.442 | row sample |  |  |
| M2 cores 32x64 | 0.170 | 0.170 | 1.00 | 0.618 | hypothesis sample | 0 | 2.01 |
| M2 cores 32x64, Q p in scratch | 0.170 | 0.170 | 1.00 | 0.6183 | hypothesis sample | 0 | 2.01 |
| M3d FP64 MMA 32x64 | 0.179 | 0.179 | 1.00 | 0.6531 | hypothesis sample | 0 | 2.01 |
| M2 cores K/4 parts | 0.048 | 0.048 | 1.00 | 0.1764 | hypothesis sample | 0 | 1.29 |
| M2 cores K/4 atomicAdd | 0.052 | 0.052 | 1.00 | 0.1876 | hypothesis sample | 19 | 1.21 |
| M2 cores K/16 parts | 0.020 | 0.020 | 1.00 | 0.07233 | hypothesis sample | 0 | 1.21 |
| M2 cores K/16 atomicAdd | 0.023 | 0.023 | 1.00 | 0.08305 | hypothesis sample | 321 | 1.35 |
| M2 cores K/64 parts | 0.020 | 0.020 | 1.00 | 0.07175 | hypothesis sample | 0 | 1.35 |
| M2 cores K/64 atomicAdd | 0.033 | 0.033 | 1.00 | 0.1206 | hypothesis sample | 402 | 1.35 |
| M2 cores K/3 parts | 0.060 | 0.060 | 1.00 | 0.2194 | hypothesis sample | 0 | 1.28 |
| M2 cores K/3 atomicAdd | 0.065 | 0.065 | 1.00 | 0.2361 | hypothesis sample | 97 | 1.29 |
| M1 fused | 0.173 | 0.173 | 1.00 | 0.6306 | hypothesis sample | 0 | 9.76 |
| M1t fused, tables | 0.149 | 0.149 | 1.00 | 0.5437 | hypothesis sample | 0 | 1.29 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.06 ms (E 15 %); M3d FP64 MMA 0.22 ms (E 4 %); M1 fused + L + F 0.19 ms; M1t fused, tables + L + F 0.16 ms;

#### check: n=32 N=64 linear c128 I=5 R=33 T=9 shell<=10 mask=fine zero-shell by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 8.081 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.012 | 0.012 | 1.00 | 1.862 | hypothesis sample |  |  |
| K2 samples, owner | 0.010 | 0.010 | 1.00 | 1.521 | hypothesis sample |  |  |
| shells, segments | 0.008 | 0.008 | 1.00 | 8.234 | image sample |  |  |
| K1 whole | 0.016 | 0.016 | 1.00 | 2.513 | hypothesis sample | 0 | 4.01 |
| K2 whole | 0.014 | 0.014 | 1.00 | 2.177 | hypothesis sample | 0 | 4.01 |
| K3 whole | 0.073 | 0.073 | 1.00 | 11.63 | hypothesis sample | 0 | 4.01 |

#### check: n=32 N=64 linear c128 I=5 R=33 T=9 shell<=10 mask=fine zero-shell one-pair by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 8.426 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.012 | 0.012 | 1.00 | 1.837 | hypothesis sample |  |  |
| K2 samples, owner | 0.010 | 0.010 | 1.00 | 1.541 | hypothesis sample |  |  |
| shells, segments | 0.018 | 0.018 | 1.00 | 19.27 | image sample |  |  |
| K1 whole | 0.026 | 0.026 | 1.00 | 4.116 | hypothesis sample | 0 | 6.49 |
| K2 whole | 0.025 | 0.025 | 1.00 | 3.973 | hypothesis sample | 0 | 6.49 |
| K3 whole | 0.073 | 0.073 | 1.00 | 11.61 | hypothesis sample | 0 | 7.3 |

#### check: n=32 N=64 kb1.5 c128 I=5 R=33 T=1 shell<=10 own-lists zero-shell (K = 185, live hypotheses = 165)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.016 | 0.016 | 1.00 | 2.553 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 5.968 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 64.19 | hypothesis |  |  |
| P power | 0.057 | 0.057 | 1.00 | 1.86 | pair sample |  |  |
| P power K/4 | 0.019 | 0.019 | 1.00 | 0.6154 | pair sample | 0 | 1.74 |
| P power K/16 | 0.012 | 0.012 | 1.00 | 0.3795 | pair sample | 0 | 1.49 |
| P power K/64 | 0.014 | 0.014 | 1.00 | 0.4466 | pair sample | 0 | 1.49 |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.5144 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 23.85 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 4.774 | row sample |  |  |
| M2 cores 32x64 | 0.169 | 0.169 | 1.00 | 5.542 | hypothesis sample | 0 | 1.49 |
| M2 cores 32x64, Q p in scratch | 0.168 | 0.168 | 1.00 | 5.497 | hypothesis sample | 0 | 1.25 |
| M3d FP64 MMA 32x64 | 0.178 | 0.178 | 1.00 | 5.846 | hypothesis sample | 0 | 1.49 |
| M2 cores K/4 parts | 0.046 | 0.046 | 1.00 | 1.52 | hypothesis sample | 0 | 1.06 |
| M2 cores K/4 atomicAdd | 0.048 | 0.048 | 1.00 | 1.576 | hypothesis sample | 16 | 1.06 |
| M2 cores K/16 parts | 0.020 | 0.020 | 1.00 | 0.65 | hypothesis sample | 0 | 1.21 |
| M2 cores K/16 atomicAdd | 0.022 | 0.022 | 1.00 | 0.7097 | hypothesis sample | 22 | 1.21 |
| M2 cores K/64 parts | 0.032 | 0.032 | 1.00 | 1.05 | hypothesis sample | 0 | 1.21 |
| M2 cores K/64 atomicAdd | 0.034 | 0.034 | 1.00 | 1.11 | hypothesis sample | 39 | 1.06 |
| M2 cores K/3 parts | 0.061 | 0.061 | 1.00 | 1.99 | hypothesis sample | 0 | 1.21 |
| M2 cores K/3 atomicAdd | 0.063 | 0.063 | 1.00 | 2.054 | hypothesis sample | 1 | 1.21 |
| M1 fused | 0.343 | 0.343 | 1.00 | 11.25 | hypothesis sample | 0 | 3.83 |
| M1t fused, tables | 0.328 | 0.328 | 1.00 | 10.73 | hypothesis sample | 0 | 1.05 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.07 ms (E 23 %); M3d FP64 MMA 0.23 ms (E 7 %); M1 fused + L + F 0.36 ms; M1t fused, tables + L + F 0.34 ms;

#### check: n=32 N=64 kb1.5 c128 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 76.22 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 12.37 | hypothesis sample |  |  |
| K2 samples, owner | 0.007 | 0.007 | 1.00 | 10.03 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 21.45 | image sample |  |  |
| K1 whole | 0.026 | 0.026 | 1.00 | 35.24 | hypothesis sample | 1 | 1.69 |
| K2 whole | 0.023 | 0.023 | 1.00 | 30.7 | hypothesis sample | 0 | 1.69 |

#### check: n=32 N=64 kb1.5 c128 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell one-pair (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 74.47 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.010 | 0.010 | 1.00 | 14.1 | hypothesis sample |  |  |
| K2 samples, owner | 0.007 | 0.007 | 1.00 | 9.989 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 21.52 | image sample |  |  |
| K1 whole | 0.028 | 0.028 | 1.00 | 37.62 | hypothesis sample | 4 | 2.32 |
| K2 whole | 0.022 | 0.022 | 1.00 | 30.31 | hypothesis sample | 0 | 2.32 |

#### check: n=32 N=64 linear c128 I=5 R=290 T=9 shell<=10 mask=own zero-shell (K = 185, live hypotheses = 2610, live transforms = 290)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.023 | 0.023 | 1.00 | 0.4366 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.533 | row sample |  |  |
| L live lists | 0.013 | 0.013 | 1.00 | 1.008 | hypothesis |  |  |
| P power | 0.059 | 0.059 | 1.00 | 0.219 | pair sample |  |  |
| P power K/4 | 0.020 | 0.020 | 1.00 | 0.07575 | pair sample | 0 | 1.3 |
| P power K/16 | 0.011 | 0.011 | 1.00 | 0.03925 | pair sample | 0 | 1.24 |
| P power K/64 | 0.016 | 0.016 | 1.00 | 0.05881 | pair sample | 0 | 1.24 |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.1014 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.4291 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.4497 | row sample |  |  |
| M2 cores 32x64 | 0.169 | 0.169 | 1.00 | 0.3503 | hypothesis sample | 0 | 1.36 |
| M2 cores 32x64, Q p in scratch | 0.169 | 0.169 | 1.00 | 0.3507 | hypothesis sample | 0 | 1.36 |
| M3d FP64 MMA 32x64 | 0.182 | 0.182 | 1.00 | 0.3759 | hypothesis sample | 0 | 1.36 |
| M2 cores K/4 parts | 0.048 | 0.048 | 1.00 | 0.1002 | hypothesis sample | 0 | 1.36 |
| M2 cores K/4 atomicAdd | 0.051 | 0.051 | 1.00 | 0.1058 | hypothesis sample | 79 | 1.36 |
| M2 cores K/16 parts | 0.034 | 0.034 | 1.00 | 0.06965 | hypothesis sample | 0 | 1.25 |
| M2 cores K/16 atomicAdd | 0.036 | 0.036 | 1.00 | 0.07462 | hypothesis sample | 489 | 1.36 |
| M2 cores K/64 parts | 0.028 | 0.028 | 1.00 | 0.05699 | hypothesis sample | 0 | 1.36 |
| M2 cores K/64 atomicAdd | 0.037 | 0.037 | 1.00 | 0.07694 | hypothesis sample | 1027 | 1.36 |
| M2 cores K/3 parts | 0.061 | 0.061 | 1.00 | 0.1255 | hypothesis sample | 0 | 1.29 |
| M2 cores K/3 atomicAdd | 0.064 | 0.064 | 1.00 | 0.132 | hypothesis sample | 61 | 1.13 |
| M1 fused | 0.171 | 0.171 | 1.00 | 0.3547 | hypothesis sample | 0 | 11.3 |
| M1t fused, tables | 0.149 | 0.149 | 1.00 | 0.3082 | hypothesis sample | 0 | 1.1 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.09 ms (E 27 %); M3d FP64 MMA 0.24 ms (E 10 %); M1 fused + L + F 0.19 ms; M1t fused, tables + L + F 0.17 ms;

#### check: n=32 N=64 linear c128 I=5 R=290 T=9 shell<=10 mask=own zero-shell (K = 185, live hypotheses = 2610, live transforms = 290)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 1.01 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.020 | 0.020 | 1.00 | 0.04215 | hypothesis sample |  |  |
| K2 samples, owner | 0.108 | 0.108 | 1.00 | 0.2235 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 21.48 | image sample |  |  |
| K1 whole | 0.034 | 0.034 | 1.00 | 0.07038 | hypothesis sample | 68 | 52.1 |
| K2 whole | 0.123 | 0.123 | 1.00 | 0.2545 | hypothesis sample | 0 | 51.4 |

#### check: n=32 N=64 linear c128 I=5 R=290 T=9 shell<=10 mask=own zero-shell one-pair (K = 185, live hypotheses = 2610, live transforms = 290)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 1.013 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.020 | 0.020 | 1.00 | 0.04076 | hypothesis sample |  |  |
| K2 samples, owner | 0.108 | 0.108 | 1.00 | 0.2235 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 21.66 | image sample |  |  |
| K1 whole | 0.035 | 0.035 | 1.00 | 0.07323 | hypothesis sample | 13 | 42.3 |
| K2 whole | 0.125 | 0.125 | 1.00 | 0.2595 | hypothesis sample | 0 | 41.7 |

check: passed

</details>

## compute-sanitizer

- memcheck, every variant at a small size: ERROR SUMMARY: 0 errors
- racecheck, every variant at a small size: RACECHECK SUMMARY: 0 hazards displayed (0 errors, 0 warnings)
- synccheck, every variant at a small size: ERROR SUMMARY: 0 errors

## Sweep

### The base

#### base: n=128 N=256 linear c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.289 | 0.287 | 1.02 | 0.04291 | slice sample |  |  |
| E coarse | 0.219 | 0.215 | 1.03 | 0.03256 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.520 | 0.516 | 1.01 | 0.009662 | pair sample |  |  |
| P power K/4 | 0.082 | 0.082 | 2.05 | 0.001522 | pair sample | 0 | 1.43 |
| P power K/16 | 0.037 | 0.037 | 1.00 | 0.0006847 | pair sample | 0 | 1.43 |
| P power K/64 | 0.041 | 0.041 | 1.00 | 0.0007608 | pair sample | 0 | 1.42 |
| M0 floor | 0.029 | 0.027 | 1.08 | 0.004227 | row sample |  |  |
| F fold | 0.010 | 0.008 | 1.25 | 0.03906 | hypothesis |  |  |
| Q p into scratch | 0.016 | 0.016 | 1.13 | 0.009719 | row sample |  |  |
| M2 cores 8x128 | 1.168 | 1.152 | 1.02 | 0.0006782 | hypothesis sample | 0 | 1.41 |
| M3 3xTF32 8x128 | 1.004 | 0.997 | 1.01 | 0.0005825 | hypothesis sample | 0 | 13.7 |
| M3 TF32 8x128 | 1.075 | 1.059 | 1.02 | 0.0006241 | hypothesis sample | 0 | 312 |
| M2 cores 32x128 | 0.604 | 0.596 | 1.02 | 0.0003507 | hypothesis sample | 0 | 1.41 |
| M3 3xTF32 32x128 | 0.623 | 0.616 | 1.01 | 0.0003614 | hypothesis sample | 0 | 13.7 |
| M3 TF32 32x128 | 0.610 | 0.606 | 1.01 | 0.0003542 | hypothesis sample | 0 | 312 |
| M2 cores 64x128 | 1.058 | 1.047 | 1.03 | 0.000614 | hypothesis sample | 0 | 1.41 |
| M3 3xTF32 64x128 | 1.078 | 1.071 | 1.01 | 0.0006259 | hypothesis sample | 0 | 13.7 |
| M3 TF32 64x128 | 0.754 | 0.750 | 1.01 | 0.0004375 | hypothesis sample | 0 | 312 |
| M2 cores 128x64 | 1.347 | 1.332 | 1.02 | 0.0007816 | hypothesis sample | 0 | 1.41 |
| M2 cores 128x64, Q p in scratch | 1.742 | 1.727 | 1.01 | 0.001011 | hypothesis sample | 0 | 1.43 |
| M3 3xTF32 128x64 | 1.385 | 1.379 | 1.01 | 0.0008042 | hypothesis sample | 0 | 13.7 |
| M3 3xTF32 128x64, Q p in scratch | 1.445 | 1.435 | 1.01 | 0.0008387 | hypothesis sample | 0 | 13.7 |
| M3 TF32 128x64 | 1.101 | 1.095 | 1.01 | 0.000639 | hypothesis sample | 0 | 312 |
| M3 TF32 128x64, Q p in scratch | 1.154 | 1.152 | 1.01 | 0.0006699 | hypothesis sample | 0 | 312 |
| M2 cores 256x64 | 1.832 | 1.816 | 1.01 | 0.001063 | hypothesis sample | 0 | 1.41 |
| M3 3xTF32 256x64 | 1.564 | 1.547 | 1.04 | 0.0009076 | hypothesis sample | 0 | 13.7 |
| M3 TF32 256x64 | 0.918 | 0.915 | 1.01 | 0.0005326 | hypothesis sample | 0 | 312 |
| M2 cores per 64 then double | 1.910 | 1.895 | 1.03 | 0.001109 | hypothesis sample | 0 | 0.124 |
| M3 3xTF32 per 64 then double | 2.252 | 2.246 | 1.01 | 0.001307 | hypothesis sample | 0 | 0.168 |
| M2 cores per 256 then double | 1.676 | 1.672 | 1.00 | 0.000973 | hypothesis sample | 0 | 0.263 |
| M3 3xTF32 per 256 then double | 1.664 | 1.654 | 1.01 | 0.0009659 | hypothesis sample | 0 | 0.529 |
| M2 cores per 1024 then double | 1.603 | 1.596 | 1.01 | 0.0009302 | hypothesis sample | 0 | 0.409 |
| M3 3xTF32 per 1024 then double | 1.519 | 1.510 | 1.01 | 0.0008815 | hypothesis sample | 0 | 2.03 |
| M2 cores, double products | 26.459 | 26.299 | 1.01 | 0.01536 | hypothesis sample | 0 | 0.0763 |
| M2 cores 8x128 K/4 parts | 0.956 | 0.952 | 1.01 | 0.0005551 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 8x128 K/4 parts | 0.877 | 0.872 | 1.01 | 0.0005088 | hypothesis sample | 0 | 3.45 |
| M3 TF32 8x128 K/4 parts | 0.862 | 0.858 | 1.01 | 0.0005005 | hypothesis sample | 0 | 308 |
| M2 cores 32x128 K/4 parts | 0.512 | 0.504 | 1.18 | 0.0002972 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 32x128 K/4 parts | 0.672 | 0.662 | 1.04 | 0.0003899 | hypothesis sample | 0 | 3.45 |
| M3 TF32 32x128 K/4 parts | 0.354 | 0.350 | 1.02 | 0.0002057 | hypothesis sample | 0 | 308 |
| M2 cores 64x128 K/4 parts | 0.432 | 0.424 | 1.02 | 0.0002508 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 64x128 K/4 parts | 0.375 | 0.369 | 1.03 | 0.0002175 | hypothesis sample | 0 | 3.45 |
| M3 TF32 64x128 K/4 parts | 0.266 | 0.264 | 1.02 | 0.0001545 | hypothesis sample | 0 | 308 |
| M2 cores 128x64 K/4 parts | 0.473 | 0.471 | 1.00 | 0.0002746 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 128x64 K/4 parts | 0.332 | 0.332 | 1.04 | 0.0001926 | hypothesis sample | 0 | 3.45 |
| M3 TF32 128x64 K/4 parts | 0.260 | 0.260 | 1.02 | 0.000151 | hypothesis sample | 0 | 308 |
| M2 cores 256x64 K/4 parts | 0.412 | 0.408 | 1.03 | 0.0002389 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 256x64 K/4 parts | 0.414 | 0.412 | 1.01 | 0.0002401 | hypothesis sample | 0 | 3.45 |
| M3 TF32 256x64 K/4 parts | 0.254 | 0.252 | 1.11 | 0.0001474 | hypothesis sample | 0 | 308 |
| M2 cores K/4 atomicAdd | 0.469 | 0.467 | 1.01 | 0.0002722 | hypothesis sample | 5493 | 0.629 |
| M3 3xTF32 K/4 atomicAdd | 0.332 | 0.328 | 1.03 | 0.0001926 | hypothesis sample | 6589 | 3.46 |
| M2 cores 8x128 K/16 parts | 0.947 | 0.943 | 1.01 | 0.0005498 | hypothesis sample | 0 | 0.247 |
| M3 3xTF32 8x128 K/16 parts | 0.902 | 0.898 | 1.01 | 0.0005237 | hypothesis sample | 0 | 0.817 |
| M3 TF32 8x128 K/16 parts | 0.894 | 0.888 | 1.01 | 0.0005189 | hypothesis sample | 0 | 306 |
| M2 cores 32x128 K/16 parts | 0.487 | 0.471 | 1.04 | 0.0002829 | hypothesis sample | 0 | 0.247 |
| M3 3xTF32 32x128 K/16 parts | 0.520 | 0.510 | 1.03 | 0.0003019 | hypothesis sample | 0 | 0.817 |
| M3 TF32 32x128 K/16 parts | 0.367 | 0.358 | 1.03 | 0.0002128 | hypothesis sample | 0 | 306 |
| M2 cores 64x128 K/16 parts | 0.496 | 0.489 | 1.03 | 0.0002877 | hypothesis sample | 0 | 0.247 |
| M3 3xTF32 64x128 K/16 parts | 0.438 | 0.438 | 1.03 | 0.0002544 | hypothesis sample | 0 | 0.817 |
| M3 TF32 64x128 K/16 parts | 0.311 | 0.305 | 1.07 | 0.0001807 | hypothesis sample | 0 | 306 |
| M2 cores 128x64 K/16 parts | 0.522 | 0.516 | 1.04 | 0.0003031 | hypothesis sample | 0 | 0.247 |
| M3 3xTF32 128x64 K/16 parts | 0.434 | 0.434 | 1.01 | 0.000252 | hypothesis sample | 0 | 0.817 |
| M3 TF32 128x64 K/16 parts | 0.313 | 0.293 | 1.09 | 0.0001819 | hypothesis sample | 0 | 306 |
| M2 cores 256x64 K/16 parts | 0.489 | 0.487 | 1.01 | 0.0002841 | hypothesis sample | 0 | 0.247 |
| M3 3xTF32 256x64 K/16 parts | 0.506 | 0.504 | 1.01 | 0.0002936 | hypothesis sample | 0 | 0.817 |
| M3 TF32 256x64 K/16 parts | 0.340 | 0.338 | 1.01 | 0.0001973 | hypothesis sample | 0 | 306 |
| M2 cores K/16 atomicAdd | 0.504 | 0.500 | 1.08 | 0.0002924 | hypothesis sample | 33728 | 0.247 |
| M3 3xTF32 K/16 atomicAdd | 0.350 | 0.348 | 1.02 | 0.0002033 | hypothesis sample | 39009 | 0.86 |
| M2 cores 8x128 K/64 parts | 1.037 | 1.037 | 1.01 | 0.0006021 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 8x128 K/64 parts | 1.000 | 0.996 | 1.01 | 0.0005807 | hypothesis sample | 0 | 0.213 |
| M3 TF32 8x128 K/64 parts | 0.990 | 0.986 | 1.01 | 0.0005748 | hypothesis sample | 0 | 306 |
| M2 cores 32x128 K/64 parts | 0.530 | 0.526 | 1.02 | 0.0003079 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 32x128 K/64 parts | 0.555 | 0.553 | 1.01 | 0.0003222 | hypothesis sample | 0 | 0.213 |
| M3 TF32 32x128 K/64 parts | 0.422 | 0.420 | 1.01 | 0.0002449 | hypothesis sample | 0 | 306 |
| M2 cores 64x128 K/64 parts | 0.541 | 0.537 | 1.01 | 0.0003138 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 64x128 K/64 parts | 0.539 | 0.535 | 1.02 | 0.0003127 | hypothesis sample | 0 | 0.213 |
| M3 TF32 64x128 K/64 parts | 0.381 | 0.379 | 1.01 | 0.0002211 | hypothesis sample | 0 | 306 |
| M2 cores 128x64 K/64 parts | 0.567 | 0.563 | 1.01 | 0.0003293 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 128x64 K/64 parts | 0.522 | 0.520 | 1.02 | 0.0003031 | hypothesis sample | 0 | 0.213 |
| M3 TF32 128x64 K/64 parts | 0.362 | 0.360 | 1.02 | 0.0002104 | hypothesis sample | 0 | 306 |
| M2 cores 256x64 K/64 parts | 0.522 | 0.522 | 1.00 | 0.0003031 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 256x64 K/64 parts | 0.569 | 0.567 | 1.00 | 0.0003305 | hypothesis sample | 0 | 0.213 |
| M3 TF32 256x64 K/64 parts | 0.432 | 0.432 | 1.00 | 0.0002508 | hypothesis sample | 0 | 306 |
| M2 cores K/64 atomicAdd | 0.539 | 0.537 | 1.01 | 0.0003126 | hypothesis sample | 54414 | 0.161 |
| M3 3xTF32 K/64 atomicAdd | 0.436 | 0.436 | 1.00 | 0.0002532 | hypothesis sample | 39729 | 0.252 |
| M1 fused | 3.869 | 3.838 | 1.08 | 0.002246 | hypothesis sample | 0 | 164 |
| M1t fused, tables | 4.448 | 4.438 | 1.01 | 0.002582 | hypothesis sample | 0 | 0.48 |
| M1 fused, coarse | 2.874 | 2.858 | 1.01 | 0.001668 | hypothesis sample | 0 | 3.46e+03 |
| T' materialised | 0.016 | 0.016 | 1.13 | 0.009738 | row sample |  |  |
| cuBLAS sgemm | 0.322 | 0.317 | 1.02 | 0.0001866 | hypothesis sample |  |  |
| cuBLAS sgemm, TF32 allowed | 0.082 | 0.080 | 1.21 | 4.757e-05 | hypothesis sample |  |  |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.77 ms (E 37 %); M3 3xTF32 0.69 ms (E 42 %); M3 TF32 0.61 ms (E 47 %); with E coarse and M3 3xTF32 0.62 ms (E 35 %); M1 fused + L + F 3.89 ms; M1t fused, tables + L + F 4.47 ms;

### Sizes

#### size: n=256 N=512 linear c64 I=8 R=1024 T=32 (K = 26026, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 4.375 | 4.366 | 1.00 | 0.1641 | slice sample |  |  |
| E coarse | 3.299 | 3.256 | 1.02 | 0.1238 | slice sample |  |  |
| Q image side | 0.014 | 0.014 | 1.00 | 0.01374 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 2.082 | 2.065 | 1.01 | 0.009764 | pair sample |  |  |
| P power K/4 | 0.662 | 0.657 | 1.07 | 0.003103 | pair sample | 0 | 2.12 |
| P power K/16 | 0.434 | 0.416 | 1.05 | 0.002036 | pair sample | 0 | 2.14 |
| P power K/64 | 0.672 | 0.649 | 1.03 | 0.003151 | pair sample | 0 | 2.13 |
| M0 floor | 0.270 | 0.270 | 1.01 | 0.01007 | row sample |  |  |
| F fold | 0.010 | 0.010 | 1.00 | 0.03906 | hypothesis |  |  |
| M2 cores 8x128 | 4.823 | 4.790 | 1.02 | 0.0007069 | hypothesis sample | 0 | 2.13 |
| M3 3xTF32 8x128 | 4.229 | 4.209 | 1.01 | 0.0006199 | hypothesis sample | 0 | 29.6 |
| M3 TF32 8x128 | 5.062 | 5.050 | 1.01 | 0.0007419 | hypothesis sample | 0 | 191 |
| M2 cores 32x128 | 3.086 | 3.084 | 1.00 | 0.0004524 | hypothesis sample | 0 | 2.13 |
| M3 3xTF32 32x128 | 3.273 | 3.262 | 1.01 | 0.0004797 | hypothesis sample | 0 | 29.6 |
| M3 TF32 32x128 | 3.867 | 3.850 | 1.01 | 0.0005667 | hypothesis sample | 0 | 191 |
| M2 cores 64x128 | 5.678 | 5.637 | 1.03 | 0.0008323 | hypothesis sample | 0 | 2.13 |
| M3 3xTF32 64x128 | 5.461 | 5.441 | 1.01 | 0.0008004 | hypothesis sample | 0 | 29.6 |
| M3 TF32 64x128 | 4.176 | 4.162 | 1.01 | 0.0006121 | hypothesis sample | 0 | 191 |
| M2 cores 128x64 | 7.118 | 7.095 | 1.01 | 0.001043 | hypothesis sample | 0 | 2.13 |
| M3 3xTF32 128x64 | 5.672 | 5.656 | 1.01 | 0.0008314 | hypothesis sample | 0 | 29.6 |
| M3 TF32 128x64 | 4.569 | 4.549 | 1.01 | 0.0006697 | hypothesis sample | 0 | 191 |
| M2 cores 256x64 | 7.475 | 7.438 | 1.01 | 0.001096 | hypothesis sample | 0 | 2.13 |
| M3 3xTF32 256x64 | 7.717 | 7.715 | 1.00 | 0.001131 | hypothesis sample | 0 | 29.6 |
| M3 TF32 256x64 | 5.151 | 5.140 | 1.01 | 0.000755 | hypothesis sample | 0 | 191 |
| M2 cores per 64 then double | 8.030 | 8.020 | 1.01 | 0.001177 | hypothesis sample | 0 | 0.0554 |
| M3 3xTF32 per 64 then double | 8.995 | 8.989 | 1.01 | 0.001318 | hypothesis sample | 0 | 0.097 |
| M2 cores per 256 then double | 6.899 | 6.872 | 1.01 | 0.001011 | hypothesis sample | 0 | 0.114 |
| M3 3xTF32 per 256 then double | 6.686 | 6.684 | 1.00 | 0.0009799 | hypothesis sample | 0 | 0.303 |
| M2 cores per 1024 then double | 6.600 | 6.589 | 1.00 | 0.0009673 | hypothesis sample | 0 | 0.173 |
| M3 3xTF32 per 1024 then double | 6.131 | 6.106 | 1.01 | 0.0008986 | hypothesis sample | 0 | 1.15 |
| M2 cores, double products | 104.180 | 104.110 | 1.00 | 0.01527 | hypothesis sample | 0 | 0.0275 |
| M2 cores 8x128 K/4 parts | 3.920 | 3.910 | 1.01 | 0.0005745 | hypothesis sample | 0 | 0.664 |
| M3 3xTF32 8x128 K/4 parts | 3.553 | 3.539 | 1.02 | 0.0005208 | hypothesis sample | 0 | 8.48 |
| M3 TF32 8x128 K/4 parts | 3.518 | 3.506 | 1.01 | 0.0005157 | hypothesis sample | 0 | 179 |
| M2 cores 32x128 K/4 parts | 2.264 | 2.254 | 1.01 | 0.0003318 | hypothesis sample | 0 | 0.664 |
| M3 3xTF32 32x128 K/4 parts | 2.479 | 2.465 | 1.05 | 0.0003634 | hypothesis sample | 0 | 8.48 |
| M3 TF32 32x128 K/4 parts | 1.457 | 1.447 | 1.01 | 0.0002136 | hypothesis sample | 0 | 179 |
| M2 cores 64x128 K/4 parts | 1.748 | 1.738 | 1.02 | 0.0002562 | hypothesis sample | 0 | 0.664 |
| M3 3xTF32 64x128 K/4 parts | 1.580 | 1.570 | 1.01 | 0.0002316 | hypothesis sample | 0 | 8.48 |
| M3 TF32 64x128 K/4 parts | 1.242 | 1.238 | 1.01 | 0.0001821 | hypothesis sample | 0 | 179 |
| M2 cores 128x64 K/4 parts | 1.971 | 1.959 | 1.01 | 0.0002889 | hypothesis sample | 0 | 0.664 |
| M3 3xTF32 128x64 K/4 parts | 1.582 | 1.576 | 1.01 | 0.0002319 | hypothesis sample | 0 | 8.48 |
| M3 TF32 128x64 K/4 parts | 1.283 | 1.277 | 1.01 | 0.0001881 | hypothesis sample | 0 | 179 |
| M2 cores 256x64 K/4 parts | 2.035 | 2.022 | 1.01 | 0.0002982 | hypothesis sample | 0 | 0.664 |
| M3 3xTF32 256x64 K/4 parts | 2.121 | 2.106 | 1.01 | 0.0003108 | hypothesis sample | 0 | 8.48 |
| M3 TF32 256x64 K/4 parts | 1.443 | 1.431 | 1.01 | 0.0002115 | hypothesis sample | 0 | 179 |
| M2 cores K/4 atomicAdd | 1.973 | 1.957 | 1.01 | 0.0002892 | hypothesis sample | 0 | 0.664 |
| M3 3xTF32 K/4 atomicAdd | 1.576 | 1.568 | 1.01 | 0.000231 | hypothesis sample | 6981 | 8.47 |
| M2 cores 8x128 K/16 parts | 3.795 | 3.783 | 1.01 | 0.0005562 | hypothesis sample | 0 | 0.294 |
| M3 3xTF32 8x128 K/16 parts | 3.459 | 3.449 | 1.01 | 0.000507 | hypothesis sample | 0 | 1.83 |
| M3 TF32 8x128 K/16 parts | 3.400 | 3.387 | 1.01 | 0.0004983 | hypothesis sample | 0 | 175 |
| M2 cores 32x128 K/16 parts | 1.779 | 1.725 | 1.04 | 0.0002607 | hypothesis sample | 0 | 0.294 |
| M3 3xTF32 32x128 K/16 parts | 1.981 | 1.918 | 1.04 | 0.0002904 | hypothesis sample | 0 | 1.83 |
| M3 TF32 32x128 K/16 parts | 1.295 | 1.289 | 1.01 | 0.0001899 | hypothesis sample | 0 | 175 |
| M2 cores 64x128 K/16 parts | 1.854 | 1.836 | 1.02 | 0.0002718 | hypothesis sample | 0 | 0.294 |
| M3 3xTF32 64x128 K/16 parts | 1.689 | 1.668 | 1.02 | 0.0002475 | hypothesis sample | 0 | 1.83 |
| M3 TF32 64x128 K/16 parts | 1.160 | 1.109 | 1.06 | 0.0001701 | hypothesis sample | 0 | 175 |
| M2 cores 128x64 K/16 parts | 2.164 | 2.051 | 1.06 | 0.0003171 | hypothesis sample | 0 | 0.294 |
| M3 3xTF32 128x64 K/16 parts | 1.670 | 1.660 | 1.01 | 0.0002448 | hypothesis sample | 0 | 1.83 |
| M3 TF32 128x64 K/16 parts | 1.103 | 1.099 | 1.06 | 0.0001616 | hypothesis sample | 0 | 175 |
| M2 cores 256x64 K/16 parts | 2.043 | 2.012 | 1.02 | 0.0002994 | hypothesis sample | 0 | 0.294 |
| M3 3xTF32 256x64 K/16 parts | 2.149 | 2.137 | 1.01 | 0.000315 | hypothesis sample | 0 | 1.83 |
| M3 TF32 256x64 K/16 parts | 1.453 | 1.449 | 1.01 | 0.000213 | hypothesis sample | 0 | 175 |
| M2 cores K/16 atomicAdd | 2.162 | 2.065 | 1.07 | 0.0003168 | hypothesis sample | 42595 | 0.294 |
| M3 3xTF32 K/16 atomicAdd | 1.629 | 1.617 | 1.01 | 0.0002388 | hypothesis sample | 42304 | 1.83 |
| M2 cores 8x128 K/64 parts | 3.842 | 3.832 | 1.01 | 0.0005631 | hypothesis sample | 0 | 0.139 |
| M3 3xTF32 8x128 K/64 parts | 3.572 | 3.562 | 1.01 | 0.0005235 | hypothesis sample | 0 | 0.416 |
| M3 TF32 8x128 K/64 parts | 3.494 | 3.482 | 1.01 | 0.0005121 | hypothesis sample | 0 | 174 |
| M2 cores 32x128 K/64 parts | 1.742 | 1.736 | 1.01 | 0.0002553 | hypothesis sample | 0 | 0.139 |
| M3 3xTF32 32x128 K/64 parts | 1.848 | 1.840 | 1.01 | 0.0002709 | hypothesis sample | 0 | 0.416 |
| M3 TF32 32x128 K/64 parts | 1.275 | 1.271 | 1.01 | 0.0001869 | hypothesis sample | 0 | 174 |
| M2 cores 64x128 K/64 parts | 1.658 | 1.648 | 1.01 | 0.000243 | hypothesis sample | 0 | 0.139 |
| M3 3xTF32 64x128 K/64 parts | 1.500 | 1.496 | 1.01 | 0.0002199 | hypothesis sample | 0 | 0.416 |
| M3 TF32 64x128 K/64 parts | 1.023 | 1.017 | 1.02 | 0.0001499 | hypothesis sample | 0 | 174 |
| M2 cores 128x64 K/64 parts | 1.791 | 1.779 | 1.01 | 0.0002625 | hypothesis sample | 0 | 0.139 |
| M3 3xTF32 128x64 K/64 parts | 1.457 | 1.453 | 1.01 | 0.0002136 | hypothesis sample | 0 | 0.416 |
| M3 TF32 128x64 K/64 parts | 0.992 | 0.980 | 1.02 | 0.0001454 | hypothesis sample | 0 | 174 |
| M2 cores 256x64 K/64 parts | 1.639 | 1.629 | 1.01 | 0.0002403 | hypothesis sample | 0 | 0.139 |
| M3 3xTF32 256x64 K/64 parts | 1.672 | 1.664 | 1.01 | 0.0002451 | hypothesis sample | 0 | 0.416 |
| M3 TF32 256x64 K/64 parts | 1.189 | 1.181 | 1.01 | 0.0001743 | hypothesis sample | 0 | 174 |
| M2 cores K/64 atomicAdd | 1.793 | 1.770 | 1.02 | 0.0002628 | hypothesis sample | 44158 | 0.139 |
| M3 3xTF32 K/64 atomicAdd | 1.412 | 1.402 | 1.01 | 0.000207 | hypothesis sample | 15463 | 0.437 |
| M1 fused | 32.743 | 32.161 | 1.03 | 0.004799 | hypothesis sample | 0 | 739 |
| M1t fused, tables | 36.044 | 35.935 | 1.03 | 0.005283 | hypothesis sample | 0 | 0.733 |
| M1 fused, coarse | 22.244 | 22.010 | 1.02 | 0.00326 | hypothesis sample | 0 | 1.86e+03 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 6.49 ms (E 67 %); M3 3xTF32 6.30 ms (E 69 %); M3 TF32 5.84 ms (E 75 %); with E coarse and M3 3xTF32 5.23 ms (E 63 %); M1 fused + L + F 32.77 ms; M1t fused, tables + L + F 36.07 ms;

#### size: n=128 N=128 linear c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.147 | 0.145 | 1.01 | 0.02191 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.451 | 0.428 | 1.11 | 0.008369 | pair sample |  |  |
| P power K/4 | 0.082 | 0.082 | 1.45 | 0.001522 | pair sample | 0 | 1.62 |
| P power K/16 | 0.037 | 0.037 | 1.00 | 0.0006847 | pair sample | 0 | 1.62 |
| P power K/64 | 0.041 | 0.041 | 1.00 | 0.0007608 | pair sample | 0 | 1.62 |
| M0 floor | 0.029 | 0.027 | 1.08 | 0.004227 | row sample |  |  |
| F fold | 0.010 | 0.008 | 1.25 | 0.03906 | hypothesis |  |  |
| M2 cores 128x64 | 1.648 | 1.447 | 1.16 | 0.0009564 | hypothesis sample | 0 | 1.62 |
| M3 3xTF32 128x64 | 1.029 | 1.021 | 1.01 | 0.0005973 | hypothesis sample | 0 | 13.9 |
| M3 TF32 128x64 | 0.750 | 0.743 | 1.01 | 0.0004351 | hypothesis sample | 0 | 295 |
| M2 cores K/4 parts | 0.473 | 0.473 | 1.00 | 0.0002746 | hypothesis sample | 0 | 0.615 |
| M3 3xTF32 K/4 parts | 0.332 | 0.328 | 1.03 | 0.0001926 | hypothesis sample | 0 | 3.16 |
| M3 TF32 K/4 parts | 0.262 | 0.260 | 1.02 | 0.0001522 | hypothesis sample | 0 | 284 |
| M2 cores K/4 atomicAdd | 0.471 | 0.471 | 1.01 | 0.0002734 | hypothesis sample | 4549 | 0.615 |
| M3 3xTF32 K/4 atomicAdd | 0.332 | 0.328 | 1.03 | 0.0001926 | hypothesis sample | 4414 | 3.16 |
| M2 cores K/16 parts | 0.502 | 0.498 | 1.02 | 0.0002912 | hypothesis sample | 0 | 0.251 |
| M3 3xTF32 K/16 parts | 0.442 | 0.436 | 1.02 | 0.0002568 | hypothesis sample | 0 | 0.833 |
| M3 TF32 K/16 parts | 0.301 | 0.295 | 1.03 | 0.0001747 | hypothesis sample | 0 | 282 |
| M2 cores K/16 atomicAdd | 0.530 | 0.506 | 1.06 | 0.0003079 | hypothesis sample | 24084 | 0.251 |
| M3 3xTF32 K/16 atomicAdd | 0.352 | 0.350 | 1.01 | 0.0002045 | hypothesis sample | 21667 | 0.814 |
| M2 cores K/64 parts | 0.549 | 0.545 | 1.01 | 0.0003186 | hypothesis sample | 0 | 0.147 |
| M3 3xTF32 K/64 parts | 0.526 | 0.526 | 1.00 | 0.0003055 | hypothesis sample | 0 | 0.242 |
| M3 TF32 K/64 parts | 0.367 | 0.367 | 1.01 | 0.0002128 | hypothesis sample | 0 | 281 |
| M2 cores K/64 atomicAdd | 0.545 | 0.543 | 1.01 | 0.0003162 | hypothesis sample | 39020 | 0.21 |
| M3 3xTF32 K/64 atomicAdd | 0.440 | 0.438 | 1.01 | 0.0002556 | hypothesis sample | 25845 | 0.24 |
| M1 fused | 2.680 | 2.661 | 1.02 | 0.001555 | hypothesis sample | 0 | 98.7 |
| M1t fused, tables | 3.152 | 3.138 | 1.01 | 0.001829 | hypothesis sample | 0 | 0.727 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.69 ms (E 21 %); M3 3xTF32 0.55 ms (E 27 %); M3 TF32 0.48 ms (E 31 %); M1 fused + L + F 2.70 ms; M1t fused, tables + L + F 3.18 ms;

#### size: n=129 N=257 linear c64 I=8 R=1024 T=32 (K = 6607, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.289 | 0.289 | 1.01 | 0.04268 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.031 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.524 | 0.522 | 1.01 | 0.009687 | pair sample |  |  |
| P power K/4 | 0.084 | 0.084 | 2.02 | 0.001551 | pair sample | 0 | 2.07 |
| P power K/16 | 0.037 | 0.037 | 1.17 | 0.0006811 | pair sample | 0 | 2.07 |
| P power K/64 | 0.041 | 0.039 | 1.05 | 0.0007568 | pair sample | 0 | 2.07 |
| M0 floor | 0.029 | 0.027 | 1.08 | 0.004205 | row sample |  |  |
| F fold | 0.010 | 0.008 | 1.25 | 0.03906 | hypothesis |  |  |
| M2 cores 128x64 | 1.654 | 1.447 | 1.16 | 0.0009549 | hypothesis sample | 0 | 2.07 |
| M3 3xTF32 128x64 | 1.035 | 1.035 | 1.00 | 0.0005977 | hypothesis sample | 0 | 13.8 |
| M3 TF32 128x64 | 0.754 | 0.752 | 1.00 | 0.0004351 | hypothesis sample | 0 | 315 |
| M2 cores K/4 parts | 0.475 | 0.473 | 1.00 | 0.0002743 | hypothesis sample | 0 | 0.987 |
| M3 3xTF32 K/4 parts | 0.332 | 0.330 | 1.08 | 0.0001916 | hypothesis sample | 0 | 3.07 |
| M3 TF32 K/4 parts | 0.260 | 0.260 | 1.02 | 0.0001502 | hypothesis sample | 0 | 309 |
| M2 cores K/4 atomicAdd | 0.473 | 0.473 | 1.00 | 0.0002731 | hypothesis sample | 5803 | 0.987 |
| M3 3xTF32 K/4 atomicAdd | 0.332 | 0.328 | 1.02 | 0.0001916 | hypothesis sample | 4182 | 3.07 |
| M2 cores K/16 parts | 0.496 | 0.479 | 1.04 | 0.0002862 | hypothesis sample | 0 | 0.263 |
| M3 3xTF32 K/16 parts | 0.432 | 0.428 | 1.01 | 0.0002495 | hypothesis sample | 0 | 0.888 |
| M3 TF32 K/16 parts | 0.301 | 0.291 | 1.09 | 0.0001738 | hypothesis sample | 0 | 307 |
| M2 cores K/16 atomicAdd | 0.522 | 0.500 | 1.07 | 0.0003015 | hypothesis sample | 43728 | 0.281 |
| M3 3xTF32 K/16 atomicAdd | 0.350 | 0.350 | 1.01 | 0.0002022 | hypothesis sample | 23803 | 0.841 |
| M2 cores K/64 parts | 0.547 | 0.543 | 1.01 | 0.0003157 | hypothesis sample | 0 | 0.14 |
| M3 3xTF32 K/64 parts | 0.522 | 0.522 | 1.00 | 0.0003015 | hypothesis sample | 0 | 0.249 |
| M3 TF32 K/64 parts | 0.367 | 0.365 | 1.01 | 0.0002117 | hypothesis sample | 0 | 307 |
| M2 cores K/64 atomicAdd | 0.541 | 0.541 | 1.00 | 0.0003122 | hypothesis sample | 57396 | 0.153 |
| M3 3xTF32 K/64 atomicAdd | 0.438 | 0.436 | 1.00 | 0.000253 | hypothesis sample | 37035 | 0.266 |
| M1 fused | 3.906 | 3.887 | 1.01 | 0.002255 | hypothesis sample | 0 | 151 |
| M1t fused, tables | 4.477 | 4.473 | 1.01 | 0.002585 | hypothesis sample | 0 | 0.596 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.83 ms (E 35 %); M3 3xTF32 0.69 ms (E 42 %); M3 TF32 0.62 ms (E 47 %); M1 fused + L + F 3.93 ms; M1t fused, tables + L + F 4.50 ms;

#### size: n=256 N=512 kb1.5 c64 I=8 R=1024 T=32 (K = 26026, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 6.645 | 6.401 | 1.05 | 0.2493 | slice sample |  |  |
| Q image side | 0.014 | 0.014 | 1.00 | 0.01377 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 2.080 | 2.070 | 1.01 | 0.009755 | pair sample |  |  |
| P power K/4 | 0.662 | 0.659 | 1.06 | 0.003103 | pair sample | 0 | 1.28 |
| P power K/16 | 0.432 | 0.416 | 1.05 | 0.002027 | pair sample | 0 | 1.26 |
| P power K/64 | 0.672 | 0.653 | 1.03 | 0.003151 | pair sample | 0 | 1.28 |
| M0 floor | 0.270 | 0.268 | 1.02 | 0.01007 | row sample |  |  |
| F fold | 0.010 | 0.008 | 1.25 | 0.03906 | hypothesis |  |  |
| M2 cores 128x64 | 7.052 | 7.050 | 1.01 | 0.001034 | hypothesis sample | 0 | 1.25 |
| M3 3xTF32 128x64 | 5.676 | 5.674 | 1.00 | 0.000832 | hypothesis sample | 0 | 26.8 |
| M3 TF32 128x64 | 4.569 | 4.563 | 1.00 | 0.0006697 | hypothesis sample | 0 | 186 |
| M2 cores K/4 parts | 1.961 | 1.955 | 1.01 | 0.0002874 | hypothesis sample | 0 | 0.907 |
| M3 3xTF32 K/4 parts | 1.582 | 1.580 | 1.01 | 0.0002319 | hypothesis sample | 0 | 7.5 |
| M3 TF32 K/4 parts | 1.277 | 1.271 | 1.01 | 0.0001872 | hypothesis sample | 0 | 175 |
| M2 cores K/4 atomicAdd | 1.981 | 1.975 | 1.01 | 0.0002904 | hypothesis sample | 0 | 0.907 |
| M3 3xTF32 K/4 atomicAdd | 1.578 | 1.572 | 1.01 | 0.0002313 | hypothesis sample | 4538 | 7.5 |
| M2 cores K/16 parts | 2.123 | 2.096 | 1.03 | 0.0003111 | hypothesis sample | 0 | 0.253 |
| M3 3xTF32 K/16 parts | 1.672 | 1.666 | 1.01 | 0.0002451 | hypothesis sample | 0 | 1.73 |
| M3 TF32 K/16 parts | 1.111 | 1.103 | 1.05 | 0.0001628 | hypothesis sample | 0 | 172 |
| M2 cores K/16 atomicAdd | 2.133 | 2.080 | 1.05 | 0.0003126 | hypothesis sample | 30387 | 0.253 |
| M3 3xTF32 K/16 atomicAdd | 1.637 | 1.629 | 1.01 | 0.00024 | hypothesis sample | 19441 | 1.73 |
| M2 cores K/64 parts | 1.801 | 1.787 | 1.01 | 0.000264 | hypothesis sample | 0 | 0.145 |
| M3 3xTF32 K/64 parts | 1.465 | 1.453 | 1.01 | 0.0002148 | hypothesis sample | 0 | 0.417 |
| M3 TF32 K/64 parts | 0.994 | 0.982 | 1.02 | 0.0001457 | hypothesis sample | 0 | 170 |
| M2 cores K/64 atomicAdd | 1.793 | 1.781 | 1.01 | 0.0002628 | hypothesis sample | 21803 | 0.145 |
| M3 3xTF32 K/64 atomicAdd | 1.416 | 1.412 | 1.01 | 0.0002076 | hypothesis sample | 10113 | 0.438 |
| M1 fused | 95.069 | 93.609 | 1.04 | 0.01393 | hypothesis sample | 0 | 358 |
| M1t fused, tables | 122.194 | 118.853 | 1.05 | 0.01791 | hypothesis sample | 0 | 0.94 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 8.92 ms (E 75 %); M3 3xTF32 8.58 ms (E 77 %); M3 TF32 8.11 ms (E 82 %); M1 fused + L + F 95.09 ms; M1t fused, tables + L + F 122.22 ms;

#### size: n=256 N=512 kb2 c64 I=8 R=1024 T=32 (K = 26026, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 8.057 | 8.020 | 1.01 | 0.3023 | slice sample |  |  |
| Q image side | 0.014 | 0.012 | 1.17 | 0.01377 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 2.078 | 2.063 | 1.01 | 0.009745 | pair sample |  |  |
| P power K/4 | 0.664 | 0.659 | 1.05 | 0.003112 | pair sample | 0 | 1.26 |
| P power K/16 | 0.432 | 0.414 | 1.05 | 0.002027 | pair sample | 0 | 1.26 |
| P power K/64 | 0.672 | 0.651 | 1.03 | 0.003151 | pair sample | 0 | 1.27 |
| M0 floor | 0.270 | 0.268 | 1.02 | 0.01007 | row sample |  |  |
| F fold | 0.010 | 0.008 | 1.25 | 0.03906 | hypothesis |  |  |
| M2 cores 128x64 | 7.052 | 7.048 | 1.02 | 0.001034 | hypothesis sample | 0 | 1.26 |
| M3 3xTF32 128x64 | 5.676 | 5.670 | 1.01 | 0.000832 | hypothesis sample | 0 | 31.9 |
| M3 TF32 128x64 | 4.571 | 4.561 | 1.00 | 0.00067 | hypothesis sample | 0 | 193 |
| M2 cores K/4 parts | 1.963 | 1.957 | 1.01 | 0.0002877 | hypothesis sample | 0 | 0.625 |
| M3 3xTF32 K/4 parts | 1.582 | 1.576 | 1.02 | 0.0002319 | hypothesis sample | 0 | 6.74 |
| M3 TF32 K/4 parts | 1.277 | 1.273 | 1.01 | 0.0001872 | hypothesis sample | 0 | 173 |
| M2 cores K/4 atomicAdd | 1.975 | 1.963 | 1.01 | 0.0002895 | hypothesis sample | 0 | 0.625 |
| M3 3xTF32 K/4 atomicAdd | 1.576 | 1.568 | 1.01 | 0.000231 | hypothesis sample | 3336 | 6.76 |
| M2 cores K/16 parts | 2.108 | 2.082 | 1.04 | 0.000309 | hypothesis sample | 0 | 0.295 |
| M3 3xTF32 K/16 parts | 1.674 | 1.664 | 1.01 | 0.0002454 | hypothesis sample | 0 | 1.77 |
| M3 TF32 K/16 parts | 1.107 | 1.099 | 1.05 | 0.0001622 | hypothesis sample | 0 | 170 |
| M2 cores K/16 atomicAdd | 2.139 | 2.084 | 1.04 | 0.0003135 | hypothesis sample | 21404 | 0.295 |
| M3 3xTF32 K/16 atomicAdd | 1.644 | 1.625 | 1.02 | 0.0002409 | hypothesis sample | 13588 | 1.77 |
| M2 cores K/64 parts | 1.801 | 1.795 | 1.01 | 0.000264 | hypothesis sample | 0 | 0.136 |
| M3 3xTF32 K/64 parts | 1.465 | 1.461 | 1.00 | 0.0002148 | hypothesis sample | 0 | 0.435 |
| M3 TF32 K/64 parts | 0.998 | 0.984 | 1.03 | 0.0001463 | hypothesis sample | 0 | 169 |
| M2 cores K/64 atomicAdd | 1.789 | 1.777 | 1.02 | 0.0002622 | hypothesis sample | 18495 | 0.149 |
| M3 3xTF32 K/64 atomicAdd | 1.414 | 1.412 | 1.01 | 0.0002073 | hypothesis sample | 5820 | 0.435 |
| M1 fused | 124.959 | 123.235 | 1.03 | 0.01832 | hypothesis sample | 0 | 236 |
| M1t fused, tables | 126.585 | 122.487 | 1.05 | 0.01855 | hypothesis sample | 0 | 0.978 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 10.33 ms (E 78 %); M3 3xTF32 9.99 ms (E 81 %); M3 TF32 9.53 ms (E 85 %); M1 fused + L + F 124.98 ms; M1t fused, tables + L + F 126.61 ms;

### Last shell

#### shell: n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15 (K = 390, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.020 | 0.018 | 1.11 | 0.05128 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.00 | 0.3938 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.023 | 0.023 | 1.00 | 0.007051 | pair sample |  |  |
| P power K/4 | 0.012 | 0.010 | 1.20 | 0.003846 | pair sample | 0 | 1.28 |
| P power K/16 | 0.010 | 0.008 | 1.25 | 0.003205 | pair sample | 0 | 1.28 |
| P power K/64 | 0.014 | 0.014 | 1.00 | 0.004487 | pair sample | 0 | 1.29 |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.01527 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.00 | 0.03125 | hypothesis |  |  |
| M2 cores 128x64 | 0.102 | 0.100 | 1.02 | 0.001002 | hypothesis sample | 0 | 1.25 |
| M3 3xTF32 128x64 | 0.096 | 0.096 | 1.00 | 0.0009415 | hypothesis sample | 0 | 3.22 |
| M3 TF32 128x64 | 0.076 | 0.076 | 1.00 | 0.0007412 | hypothesis sample | 0 | 1.14e+03 |
| M2 cores K/4 parts | 0.045 | 0.045 | 1.00 | 0.0004407 | hypothesis sample | 0 | 0.602 |
| M3 3xTF32 K/4 parts | 0.043 | 0.041 | 1.05 | 0.0004207 | hypothesis sample | 0 | 0.972 |
| M3 TF32 K/4 parts | 0.037 | 0.037 | 1.00 | 0.0003606 | hypothesis sample | 0 | 1.14e+03 |
| M2 cores K/4 atomicAdd | 0.043 | 0.043 | 1.00 | 0.0004207 | hypothesis sample | 3069 | 0.585 |
| M3 3xTF32 K/4 atomicAdd | 0.041 | 0.039 | 1.05 | 0.0004006 | hypothesis sample | 769 | 0.972 |
| M2 cores K/16 parts | 0.068 | 0.066 | 1.06 | 0.0006611 | hypothesis sample | 0 | 0.487 |
| M3 3xTF32 K/16 parts | 0.076 | 0.074 | 1.08 | 0.0007412 | hypothesis sample | 0 | 0.563 |
| M3 TF32 K/16 parts | 0.059 | 0.055 | 1.15 | 0.0005809 | hypothesis sample | 0 | 1.14e+03 |
| M2 cores K/16 atomicAdd | 0.063 | 0.063 | 1.00 | 0.000621 | hypothesis sample | 27211 | 0.51 |
| M3 3xTF32 K/16 atomicAdd | 0.074 | 0.070 | 1.06 | 0.0007212 | hypothesis sample | 23755 | 0.568 |
| M2 cores K/64 parts | 0.150 | 0.147 | 1.03 | 0.001462 | hypothesis sample | 0 | 0.492 |
| M3 3xTF32 K/64 parts | 0.223 | 0.221 | 1.01 | 0.002183 | hypothesis sample | 0 | 0.53 |
| M3 TF32 K/64 parts | 0.168 | 0.168 | 1.01 | 0.001643 | hypothesis sample | 0 | 1.14e+03 |
| M2 cores K/64 atomicAdd | 0.135 | 0.135 | 1.00 | 0.001322 | hypothesis sample | 9907 | 0.455 |
| M3 3xTF32 K/64 atomicAdd | 0.186 | 0.186 | 1.01 | 0.001823 | hypothesis sample | 10065 | 0.568 |
| M1 fused | 0.233 | 0.231 | 1.03 | 0.002284 | hypothesis sample | 0 | 15.6 |
| M1t fused, tables | 0.285 | 0.281 | 1.02 | 0.002784 | hypothesis sample | 0 | 0.41 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.10 ms (E 20 %); M3 3xTF32 0.10 ms (E 20 %); M3 TF32 0.10 ms (E 21 %); M1 fused + L + F 0.26 ms; M1t fused, tables + L + F 0.31 ms;

#### shell: n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32 (K = 1689, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.072 | 0.072 | 1.00 | 0.04144 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.00 | 0.09094 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.084 | 0.082 | 1.03 | 0.006069 | pair sample |  |  |
| P power K/4 | 0.027 | 0.025 | 1.08 | 0.001924 | pair sample | 0 | 1.31 |
| P power K/16 | 0.014 | 0.014 | 1.14 | 0.001036 | pair sample | 0 | 1.26 |
| P power K/64 | 0.018 | 0.018 | 1.00 | 0.001332 | pair sample | 0 | 1.26 |
| M0 floor | 0.010 | 0.010 | 1.01 | 0.005875 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.00 | 0.03125 | hypothesis |  |  |
| M2 cores 128x64 | 0.360 | 0.358 | 1.01 | 0.0008141 | hypothesis sample | 0 | 1.31 |
| M3 3xTF32 128x64 | 0.291 | 0.291 | 1.00 | 0.0006568 | hypothesis sample | 0 | 7.37 |
| M3 TF32 128x64 | 0.215 | 0.215 | 1.01 | 0.0004857 | hypothesis sample | 0 | 624 |
| M2 cores K/4 parts | 0.139 | 0.139 | 1.00 | 0.0003145 | hypothesis sample | 0 | 0.558 |
| M3 3xTF32 K/4 parts | 0.102 | 0.100 | 1.02 | 0.0002313 | hypothesis sample | 0 | 1.67 |
| M3 TF32 K/4 parts | 0.086 | 0.086 | 1.00 | 0.0001943 | hypothesis sample | 0 | 620 |
| M2 cores K/4 atomicAdd | 0.135 | 0.135 | 1.00 | 0.0003053 | hypothesis sample | 384 | 0.558 |
| M3 3xTF32 K/4 atomicAdd | 0.100 | 0.098 | 1.02 | 0.0002267 | hypothesis sample | 5980 | 1.65 |
| M2 cores K/16 parts | 0.160 | 0.156 | 1.04 | 0.0003608 | hypothesis sample | 0 | 0.259 |
| M3 3xTF32 K/16 parts | 0.133 | 0.133 | 1.02 | 0.0003007 | hypothesis sample | 0 | 0.497 |
| M3 TF32 K/16 parts | 0.104 | 0.102 | 1.08 | 0.0002359 | hypothesis sample | 0 | 618 |
| M2 cores K/16 atomicAdd | 0.154 | 0.154 | 1.01 | 0.0003469 | hypothesis sample | 24611 | 0.269 |
| M3 3xTF32 K/16 atomicAdd | 0.129 | 0.129 | 1.00 | 0.0002914 | hypothesis sample | 14507 | 0.484 |
| M2 cores K/64 parts | 0.233 | 0.231 | 1.02 | 0.0005273 | hypothesis sample | 0 | 0.183 |
| M3 3xTF32 K/64 parts | 0.289 | 0.285 | 1.02 | 0.0006522 | hypothesis sample | 0 | 0.217 |
| M3 TF32 K/64 parts | 0.213 | 0.211 | 1.02 | 0.0004811 | hypothesis sample | 0 | 618 |
| M2 cores K/64 atomicAdd | 0.219 | 0.219 | 1.00 | 0.0004949 | hypothesis sample | 63749 | 0.262 |
| M3 3xTF32 K/64 atomicAdd | 0.240 | 0.240 | 1.01 | 0.0005412 | hypothesis sample | 52214 | 0.279 |
| M1 fused | 1.007 | 1.000 | 1.01 | 0.002273 | hypothesis sample | 0 | 43 |
| M1t fused, tables | 1.185 | 1.181 | 1.01 | 0.002676 | hypothesis sample | 0 | 0.456 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.25 ms (E 28 %); M3 3xTF32 0.22 ms (E 33 %); M3 TF32 0.20 ms (E 36 %); M1 fused + L + F 1.03 ms; M1t fused, tables + L + F 1.21 ms;

### Images

#### images: n=128 N=256 linear c64 I=1 R=1024 T=32 (K = 6572, live hypotheses = 32768)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.291 | 0.289 | 1.01 | 0.04321 | slice sample |  |  |
| Q image side | 0.008 | 0.006 | 1.33 | 0.03777 | row sample |  |  |
| L live lists | 0.012 | 0.010 | 1.20 | 0.375 | hypothesis |  |  |
| P power | 0.522 | 0.516 | 1.01 | 0.0776 | pair sample |  |  |
| P power K/4 | 0.082 | 0.082 | 2.00 | 0.01217 | pair sample | 0 | 1.38 |
| P power K/16 | 0.037 | 0.037 | 1.00 | 0.005478 | pair sample | 0 | 1.33 |
| P power K/64 | 0.039 | 0.039 | 1.05 | 0.005782 | pair sample | 0 | 1.33 |
| M0 floor | 0.027 | 0.027 | 1.08 | 0.003952 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.50 | 0.125 | hypothesis |  |  |
| M2 cores 32x128 | 0.631 | 0.600 | 1.31 | 0.002929 | hypothesis sample | 0 | 1.38 |
| M3 3xTF32 32x128 | 0.621 | 0.618 | 1.01 | 0.002882 | hypothesis sample | 0 | 13.8 |
| M3 TF32 32x128 | 0.610 | 0.606 | 1.01 | 0.002834 | hypothesis sample | 0 | 336 |
| M2 cores K/4 parts | 0.158 | 0.158 | 1.01 | 0.0007323 | hypothesis sample | 0 | 0.597 |
| M3 3xTF32 K/4 parts | 0.166 | 0.164 | 1.01 | 0.0007703 | hypothesis sample | 0 | 3.54 |
| M3 TF32 K/4 parts | 0.164 | 0.164 | 1.01 | 0.0007608 | hypothesis sample | 0 | 328 |
| M2 cores K/4 atomicAdd | 0.160 | 0.158 | 1.01 | 0.0007418 | hypothesis sample | 1348 | 0.597 |
| M3 3xTF32 K/4 atomicAdd | 0.166 | 0.166 | 1.00 | 0.0007703 | hypothesis sample | 1846 | 3.54 |
| M2 cores K/16 parts | 0.074 | 0.074 | 1.03 | 0.0003424 | hypothesis sample | 0 | 0.293 |
| M3 3xTF32 K/16 parts | 0.074 | 0.072 | 1.83 | 0.0003425 | hypothesis sample | 0 | 0.759 |
| M3 TF32 K/16 parts | 0.063 | 0.061 | 1.03 | 0.0002948 | hypothesis sample | 0 | 326 |
| M2 cores K/16 atomicAdd | 0.074 | 0.074 | 1.03 | 0.0003425 | hypothesis sample | 7373 | 0.312 |
| M3 3xTF32 K/16 atomicAdd | 0.074 | 0.072 | 1.06 | 0.0003424 | hypothesis sample | 6720 | 0.759 |
| M2 cores K/64 parts | 0.084 | 0.078 | 1.13 | 0.0003901 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 K/64 parts | 0.086 | 0.082 | 1.20 | 0.0003996 | hypothesis sample | 0 | 0.217 |
| M3 TF32 K/64 parts | 0.063 | 0.063 | 1.03 | 0.0002948 | hypothesis sample | 0 | 325 |
| M2 cores K/64 atomicAdd | 0.084 | 0.078 | 1.11 | 0.0003901 | hypothesis sample | 13553 | 0.176 |
| M3 3xTF32 K/64 atomicAdd | 0.082 | 0.078 | 1.08 | 0.0003804 | hypothesis sample | 12926 | 0.242 |
| M1 fused | 1.603 | 1.598 | 1.01 | 0.007442 | hypothesis sample | 0 | 179 |
| M1t fused, tables | 1.668 | 1.662 | 1.01 | 0.007746 | hypothesis sample | 0 | 0.624 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.43 ms (E 68 %); M3 3xTF32 0.43 ms (E 68 %); M3 TF32 0.42 ms (E 70 %); M1 fused + L + F 1.62 ms; M1t fused, tables + L + F 1.68 ms;

#### images: n=128 N=256 linear c64 I=32 R=1024 T=32 (K = 6572, live hypotheses = 1048576)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.291 | 0.291 | 1.01 | 0.04321 | slice sample |  |  |
| Q image side | 0.010 | 0.010 | 1.00 | 0.02435 | row sample |  |  |
| L live lists | 0.020 | 0.020 | 1.10 | 0.01953 | hypothesis |  |  |
| P power | 0.520 | 0.518 | 1.02 | 0.002416 | pair sample |  |  |
| P power K/4 | 0.127 | 0.127 | 1.39 | 0.0005896 | pair sample | 0 | 1.76 |
| P power K/16 | 0.135 | 0.133 | 1.02 | 0.0006277 | pair sample | 0 | 1.8 |
| P power K/64 | 0.133 | 0.131 | 1.03 | 0.0006182 | pair sample | 0 | 1.8 |
| M0 floor | 0.037 | 0.029 | 1.36 | 0.005312 | row sample |  |  |
| F fold | 0.025 | 0.023 | 1.09 | 0.02344 | hypothesis |  |  |
| M2 cores 128x64 | 1.893 | 1.891 | 1.00 | 0.0002748 | hypothesis sample | 0 | 1.76 |
| M3 3xTF32 128x64 | 1.277 | 1.267 | 1.06 | 0.0001853 | hypothesis sample | 0 | 16.2 |
| M3 TF32 128x64 | 0.992 | 0.990 | 1.05 | 0.000144 | hypothesis sample | 0 | 387 |
| M2 cores K/4 parts | 1.908 | 1.832 | 1.06 | 0.0002768 | hypothesis sample | 0 | 0.798 |
| M3 3xTF32 K/4 parts | 1.396 | 1.390 | 1.01 | 0.0002025 | hypothesis sample | 0 | 4.28 |
| M3 TF32 K/4 parts | 0.970 | 0.966 | 1.08 | 0.0001407 | hypothesis sample | 0 | 374 |
| M2 cores K/4 atomicAdd | 1.979 | 1.967 | 1.02 | 0.0002872 | hypothesis sample | 0 | 0.786 |
| M3 3xTF32 K/4 atomicAdd | 1.306 | 1.285 | 1.04 | 0.0001895 | hypothesis sample | 0 | 4.26 |
| M2 cores K/16 parts | 1.719 | 1.713 | 1.01 | 0.0002495 | hypothesis sample | 0 | 0.266 |
| M3 3xTF32 K/16 parts | 1.377 | 1.371 | 1.01 | 0.0001999 | hypothesis sample | 0 | 0.775 |
| M3 TF32 K/16 parts | 0.908 | 0.904 | 1.01 | 0.0001318 | hypothesis sample | 0 | 372 |
| M2 cores K/16 atomicAdd | 1.730 | 1.725 | 1.00 | 0.000251 | hypothesis sample | 3897 | 0.266 |
| M3 3xTF32 K/16 atomicAdd | 1.238 | 1.236 | 1.02 | 0.0001797 | hypothesis sample | 0 | 0.802 |
| M2 cores K/64 parts | 2.051 | 2.045 | 1.00 | 0.0002976 | hypothesis sample | 0 | 0.139 |
| M3 3xTF32 K/64 parts | 1.887 | 1.885 | 1.00 | 0.0002739 | hypothesis sample | 0 | 0.276 |
| M3 TF32 K/64 parts | 1.254 | 1.250 | 1.01 | 0.000182 | hypothesis sample | 0 | 372 |
| M2 cores K/64 atomicAdd | 1.979 | 1.977 | 1.00 | 0.0002872 | hypothesis sample | 2687 | 0.163 |
| M3 3xTF32 K/64 atomicAdd | 1.695 | 1.691 | 1.02 | 0.0002459 | hypothesis sample | 0 | 0.276 |
| M1 fused | 13.673 | 13.604 | 1.01 | 0.001984 | hypothesis sample | 0 | 183 |
| M1t fused, tables | 15.458 | 15.392 | 1.01 | 0.002243 | hypothesis sample | 0 | 0.571 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 2.19 ms (E 13 %); M3 3xTF32 1.75 ms (E 17 %); M3 TF32 1.38 ms (E 21 %); M1 fused + L + F 13.72 ms; M1t fused, tables + L + F 15.50 ms;

### Transforms

#### transforms: n=128 N=256 linear c64 I=8 R=100 T=32 (K = 6572, live hypotheses = 25600)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.031 | 0.031 | 1.00 | 0.0467 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.34 | 0.02337 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 0.4 | hypothesis |  |  |
| P power | 0.293 | 0.289 | 1.48 | 0.0557 | pair sample |  |  |
| P power K/4 | 0.076 | 0.076 | 1.08 | 0.01441 | pair sample | 0 | 1.5 |
| P power K/16 | 0.025 | 0.025 | 1.00 | 0.004674 | pair sample | 0 | 1.53 |
| P power K/64 | 0.014 | 0.014 | 1.00 | 0.002727 | pair sample | 0 | 1.53 |
| M0 floor | 0.006 | 0.006 | 1.34 | 0.008656 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 0.16 | hypothesis |  |  |
| M2 cores 128x64 | 1.349 | 1.349 | 1.00 | 0.008016 | hypothesis sample | 0 | 1.49 |
| M3 3xTF32 128x64 | 1.031 | 1.031 | 1.00 | 0.006129 | hypothesis sample | 0 | 13.4 |
| M3 TF32 128x64 | 0.751 | 0.751 | 1.00 | 0.004461 | hypothesis sample | 0 | 355 |
| M2 cores K/4 parts | 0.350 | 0.348 | 1.01 | 0.002082 | hypothesis sample | 0 | 0.634 |
| M3 3xTF32 K/4 parts | 0.272 | 0.272 | 1.00 | 0.001619 | hypothesis sample | 0 | 3.46 |
| M3 TF32 K/4 parts | 0.201 | 0.201 | 1.00 | 0.001193 | hypothesis sample | 0 | 345 |
| M2 cores K/4 atomicAdd | 0.350 | 0.348 | 1.01 | 0.002082 | hypothesis sample | 1400 | 0.634 |
| M3 3xTF32 K/4 atomicAdd | 0.272 | 0.272 | 1.00 | 0.001619 | hypothesis sample | 627 | 3.46 |
| M2 cores K/16 parts | 0.098 | 0.098 | 1.00 | 0.0005843 | hypothesis sample | 0 | 0.243 |
| M3 3xTF32 K/16 parts | 0.080 | 0.080 | 1.00 | 0.0004747 | hypothesis sample | 0 | 0.863 |
| M3 TF32 K/16 parts | 0.063 | 0.061 | 1.03 | 0.0003774 | hypothesis sample | 0 | 343 |
| M2 cores K/16 atomicAdd | 0.098 | 0.098 | 1.00 | 0.0005843 | hypothesis sample | 2586 | 0.243 |
| M3 3xTF32 K/16 atomicAdd | 0.080 | 0.080 | 1.00 | 0.0004747 | hypothesis sample | 3053 | 0.821 |
| M2 cores K/64 parts | 0.078 | 0.076 | 1.08 | 0.0004628 | hypothesis sample | 0 | 0.135 |
| M3 3xTF32 K/64 parts | 0.072 | 0.070 | 1.06 | 0.000426 | hypothesis sample | 0 | 0.241 |
| M3 TF32 K/64 parts | 0.061 | 0.059 | 1.03 | 0.0003652 | hypothesis sample | 0 | 342 |
| M2 cores K/64 atomicAdd | 0.078 | 0.076 | 1.05 | 0.0004626 | hypothesis sample | 10493 | 0.166 |
| M3 3xTF32 K/64 atomicAdd | 0.070 | 0.068 | 1.06 | 0.0004139 | hypothesis sample | 10166 | 0.27 |
| M1 fused | 1.545 | 1.543 | 1.04 | 0.009184 | hypothesis sample | 0 | 160 |
| M1t fused, tables | 1.445 | 1.443 | 1.00 | 0.008588 | hypothesis sample | 0 | 0.533 |

The whole, E + Q + L + P + X + F, with P power K/64: M2 cores 0.14 ms (E 21 %); M3 3xTF32 0.14 ms (E 22 %); M3 TF32 0.13 ms (E 24 %); M1 fused + L + F 1.56 ms; M1t fused, tables + L + F 1.46 ms;

#### transforms: n=128 N=256 linear c64 I=8 R=5000 T=32 (K = 6572, live hypotheses = 1280000)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 1.480 | 1.476 | 1.01 | 0.04503 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.023 | 0.023 | 1.00 | 0.0176 | hypothesis |  |  |
| P power | 0.749 | 0.736 | 1.03 | 0.002847 | pair sample |  |  |
| P power K/4 | 0.543 | 0.539 | 1.04 | 0.002065 | pair sample | 0 | 1.66 |
| P power K/16 | 0.783 | 0.773 | 1.02 | 0.00298 | pair sample | 0 | 1.66 |
| P power K/64 | 0.849 | 0.820 | 1.04 | 0.003229 | pair sample | 0 | 1.66 |
| M0 floor | 0.338 | 0.338 | 1.01 | 0.01027 | row sample |  |  |
| F fold | 0.033 | 0.025 | 1.33 | 0.0256 | hypothesis |  |  |
| M2 cores 128x64 | 2.033 | 2.022 | 1.01 | 0.0002416 | hypothesis sample | 0 | 1.66 |
| M3 3xTF32 128x64 | 1.744 | 1.738 | 1.01 | 0.0002073 | hypothesis sample | 0 | 12.8 |
| M3 TF32 128x64 | 1.437 | 1.426 | 1.01 | 0.0001708 | hypothesis sample | 0 | 335 |
| M2 cores K/4 parts | 2.250 | 2.190 | 1.05 | 0.0002674 | hypothesis sample | 0 | 0.561 |
| M3 3xTF32 K/4 parts | 1.791 | 1.781 | 1.01 | 0.0002129 | hypothesis sample | 0 | 3.05 |
| M3 TF32 K/4 parts | 1.224 | 1.205 | 1.03 | 0.0001455 | hypothesis sample | 0 | 328 |
| M2 cores K/4 atomicAdd | 2.287 | 2.254 | 1.03 | 0.0002718 | hypothesis sample | 577 | 0.561 |
| M3 3xTF32 K/4 atomicAdd | 1.793 | 1.781 | 1.01 | 0.0002131 | hypothesis sample | 2331 | 3.05 |
| M2 cores K/16 parts | 2.156 | 2.149 | 1.01 | 0.0002562 | hypothesis sample | 0 | 0.231 |
| M3 3xTF32 K/16 parts | 1.725 | 1.721 | 1.00 | 0.0002051 | hypothesis sample | 0 | 0.89 |
| M3 TF32 K/16 parts | 1.150 | 1.146 | 1.01 | 0.0001367 | hypothesis sample | 0 | 326 |
| M2 cores K/16 atomicAdd | 2.172 | 2.166 | 1.00 | 0.0002582 | hypothesis sample | 0 | 0.231 |
| M3 3xTF32 K/16 atomicAdd | 1.682 | 1.678 | 1.00 | 0.0002 | hypothesis sample | 0 | 0.937 |
| M2 cores K/64 parts | 2.565 | 2.561 | 1.00 | 0.0003049 | hypothesis sample | 0 | 0.139 |
| M3 3xTF32 K/64 parts | 2.356 | 2.356 | 1.00 | 0.0002801 | hypothesis sample | 0 | 0.277 |
| M3 TF32 K/64 parts | 1.586 | 1.584 | 1.00 | 0.0001886 | hypothesis sample | 0 | 325 |
| M2 cores K/64 atomicAdd | 2.493 | 2.491 | 1.00 | 0.0002964 | hypothesis sample | 0 | 0.145 |
| M3 3xTF32 K/64 atomicAdd | 2.223 | 2.221 | 1.00 | 0.0002643 | hypothesis sample | 0 | 0.341 |
| M1 fused | 16.787 | 16.749 | 1.01 | 0.001996 | hypothesis sample | 0 | 165 |
| M1t fused, tables | 19.000 | 18.943 | 1.01 | 0.002259 | hypothesis sample | 0 | 0.516 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 4.12 ms (E 36 %); M3 3xTF32 3.81 ms (E 39 %); M3 TF32 3.24 ms (E 46 %); M1 fused + L + F 16.84 ms; M1t fused, tables + L + F 19.06 ms;

### Shifts

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=1 (K = 6572, live hypotheses = 8192)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.291 | 0.289 | 1.01 | 0.04321 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.00 | 0.1039 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 1.25 | hypothesis |  |  |
| P power | 0.520 | 0.512 | 1.02 | 0.009662 | pair sample |  |  |
| P power K/4 | 0.084 | 0.084 | 1.98 | 0.00156 | pair sample | 0 | 1.98 |
| P power K/16 | 0.037 | 0.037 | 1.00 | 0.0006847 | pair sample | 0 | 1.97 |
| P power K/64 | 0.041 | 0.041 | 1.00 | 0.0007608 | pair sample | 0 | 1.95 |
| M0 floor | 0.029 | 0.027 | 1.08 | 0.004227 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 0.5 | hypothesis |  |  |
| M2 cores 8x128 | 0.334 | 0.330 | 1.15 | 0.006201 | hypothesis sample | 0 | 1.97 |
| M3 3xTF32 8x128 | 0.297 | 0.297 | 1.01 | 0.005516 | hypothesis sample | 0 | 15.8 |
| M3 TF32 8x128 | 0.322 | 0.317 | 1.01 | 0.005972 | hypothesis sample | 0 | 361 |
| M2 cores 32x128 | 0.618 | 0.616 | 1.01 | 0.01149 | hypothesis sample | 0 | 1.97 |
| M3 3xTF32 32x128 | 0.625 | 0.625 | 1.00 | 0.0116 | hypothesis sample | 0 | 15.8 |
| M3 TF32 32x128 | 0.590 | 0.588 | 1.01 | 0.01096 | hypothesis sample | 0 | 361 |
| M2 cores 64x128 | 1.009 | 1.009 | 1.00 | 0.01873 | hypothesis sample | 0 | 1.97 |
| M3 3xTF32 64x128 | 1.054 | 1.052 | 1.00 | 0.01957 | hypothesis sample | 0 | 15.8 |
| M3 TF32 64x128 | 0.734 | 0.732 | 1.01 | 0.01364 | hypothesis sample | 0 | 361 |
| M2 cores 128x64 | 1.226 | 1.226 | 1.00 | 0.02277 | hypothesis sample | 0 | 1.97 |
| M3 3xTF32 128x64 | 0.998 | 0.996 | 1.00 | 0.01854 | hypothesis sample | 0 | 15.8 |
| M3 TF32 128x64 | 0.720 | 0.718 | 1.47 | 0.01337 | hypothesis sample | 0 | 361 |
| M2 cores 256x64 | 1.230 | 1.230 | 1.00 | 0.02284 | hypothesis sample | 0 | 1.97 |
| M3 3xTF32 256x64 | 1.132 | 1.131 | 1.00 | 0.02102 | hypothesis sample | 0 | 15.8 |
| M3 TF32 256x64 | 0.738 | 0.736 | 1.00 | 0.01371 | hypothesis sample | 0 | 361 |
| M2 cores 8x128 K/4 parts | 0.088 | 0.088 | 1.00 | 0.001636 | hypothesis sample | 0 | 0.885 |
| M3 3xTF32 8x128 K/4 parts | 0.080 | 0.080 | 1.00 | 0.001484 | hypothesis sample | 0 | 3.85 |
| M3 TF32 8x128 K/4 parts | 0.086 | 0.084 | 1.02 | 0.001598 | hypothesis sample | 0 | 349 |
| M2 cores 32x128 K/4 parts | 0.162 | 0.162 | 1.01 | 0.003005 | hypothesis sample | 0 | 0.885 |
| M3 3xTF32 32x128 K/4 parts | 0.166 | 0.164 | 1.02 | 0.003081 | hypothesis sample | 0 | 3.85 |
| M3 TF32 32x128 K/4 parts | 0.158 | 0.158 | 1.01 | 0.002929 | hypothesis sample | 0 | 349 |
| M2 cores 64x128 K/4 parts | 0.262 | 0.260 | 1.02 | 0.004869 | hypothesis sample | 0 | 0.885 |
| M3 3xTF32 64x128 K/4 parts | 0.281 | 0.279 | 1.01 | 0.005212 | hypothesis sample | 0 | 3.85 |
| M3 TF32 64x128 K/4 parts | 0.199 | 0.199 | 1.02 | 0.00369 | hypothesis sample | 0 | 349 |
| M2 cores 128x64 K/4 parts | 0.313 | 0.313 | 1.01 | 0.00582 | hypothesis sample | 0 | 0.885 |
| M3 3xTF32 128x64 K/4 parts | 0.260 | 0.260 | 1.04 | 0.004831 | hypothesis sample | 0 | 3.85 |
| M3 TF32 128x64 K/4 parts | 0.190 | 0.190 | 1.00 | 0.003538 | hypothesis sample | 0 | 349 |
| M2 cores 256x64 K/4 parts | 0.317 | 0.315 | 1.01 | 0.005896 | hypothesis sample | 0 | 0.885 |
| M3 3xTF32 256x64 K/4 parts | 0.295 | 0.293 | 1.01 | 0.005478 | hypothesis sample | 0 | 3.85 |
| M3 TF32 256x64 K/4 parts | 0.195 | 0.195 | 1.00 | 0.003614 | hypothesis sample | 0 | 349 |
| M2 cores K/4 atomicAdd | 0.088 | 0.088 | 1.02 | 0.001636 | hypothesis sample | 760 | 0.885 |
| M3 3xTF32 K/4 atomicAdd | 0.080 | 0.080 | 1.00 | 0.001484 | hypothesis sample | 395 | 3.84 |
| M2 cores 8x128 K/16 parts | 0.043 | 0.043 | 1.00 | 0.0007988 | hypothesis sample | 0 | 0.232 |
| M3 3xTF32 8x128 K/16 parts | 0.037 | 0.035 | 1.06 | 0.0006847 | hypothesis sample | 0 | 0.879 |
| M3 TF32 8x128 K/16 parts | 0.039 | 0.039 | 1.05 | 0.0007228 | hypothesis sample | 0 | 346 |
| M2 cores 32x128 K/16 parts | 0.074 | 0.074 | 1.03 | 0.001369 | hypothesis sample | 0 | 0.232 |
| M3 3xTF32 32x128 K/16 parts | 0.070 | 0.068 | 1.03 | 0.001293 | hypothesis sample | 0 | 0.879 |
| M3 TF32 32x128 K/16 parts | 0.057 | 0.057 | 1.04 | 0.001065 | hypothesis sample | 0 | 346 |
| M2 cores 64x128 K/16 parts | 0.100 | 0.100 | 1.00 | 0.001864 | hypothesis sample | 0 | 0.232 |
| M3 3xTF32 64x128 K/16 parts | 0.102 | 0.100 | 1.02 | 0.001902 | hypothesis sample | 0 | 0.879 |
| M3 TF32 64x128 K/16 parts | 0.070 | 0.070 | 1.09 | 0.001293 | hypothesis sample | 0 | 346 |
| M2 cores 128x64 K/16 parts | 0.217 | 0.215 | 1.01 | 0.004032 | hypothesis sample | 0 | 0.232 |
| M3 3xTF32 128x64 K/16 parts | 0.170 | 0.170 | 1.04 | 0.003157 | hypothesis sample | 0 | 0.879 |
| M3 TF32 128x64 K/16 parts | 0.133 | 0.129 | 1.03 | 0.002473 | hypothesis sample | 0 | 346 |
| M2 cores 256x64 K/16 parts | 0.336 | 0.336 | 1.01 | 0.006239 | hypothesis sample | 0 | 0.232 |
| M3 3xTF32 256x64 K/16 parts | 0.328 | 0.328 | 1.02 | 0.006086 | hypothesis sample | 0 | 0.879 |
| M3 TF32 256x64 K/16 parts | 0.219 | 0.219 | 1.01 | 0.00407 | hypothesis sample | 0 | 346 |
| M2 cores K/16 atomicAdd | 0.043 | 0.043 | 1.05 | 0.0007988 | hypothesis sample | 1929 | 0.247 |
| M3 3xTF32 K/16 atomicAdd | 0.037 | 0.037 | 1.00 | 0.0006847 | hypothesis sample | 1896 | 0.842 |
| M2 cores 8x128 K/64 parts | 0.043 | 0.043 | 1.10 | 0.0007988 | hypothesis sample | 0 | 0.155 |
| M3 3xTF32 8x128 K/64 parts | 0.041 | 0.039 | 1.11 | 0.0007608 | hypothesis sample | 0 | 0.26 |
| M3 TF32 8x128 K/64 parts | 0.043 | 0.043 | 1.05 | 0.0007988 | hypothesis sample | 0 | 346 |
| M2 cores 32x128 K/64 parts | 0.076 | 0.072 | 1.09 | 0.001408 | hypothesis sample | 0 | 0.155 |
| M3 3xTF32 32x128 K/64 parts | 0.074 | 0.072 | 1.11 | 0.00137 | hypothesis sample | 0 | 0.26 |
| M3 TF32 32x128 K/64 parts | 0.055 | 0.053 | 2.12 | 0.001027 | hypothesis sample | 0 | 346 |
| M2 cores 64x128 K/64 parts | 0.123 | 0.121 | 1.12 | 0.002282 | hypothesis sample | 0 | 0.155 |
| M3 3xTF32 64x128 K/64 parts | 0.131 | 0.123 | 1.13 | 0.002435 | hypothesis sample | 0 | 0.26 |
| M3 TF32 64x128 K/64 parts | 0.100 | 0.088 | 1.16 | 0.001864 | hypothesis sample | 0 | 346 |
| M2 cores 128x64 K/64 parts | 0.223 | 0.219 | 1.05 | 0.004146 | hypothesis sample | 0 | 0.155 |
| M3 3xTF32 128x64 K/64 parts | 0.205 | 0.203 | 1.06 | 0.003805 | hypothesis sample | 0 | 0.26 |
| M3 TF32 128x64 K/64 parts | 0.135 | 0.129 | 1.13 | 0.002511 | hypothesis sample | 0 | 346 |
| M2 cores 256x64 K/64 parts | 0.338 | 0.334 | 1.03 | 0.006277 | hypothesis sample | 0 | 0.155 |
| M3 3xTF32 256x64 K/64 parts | 0.381 | 0.377 | 1.04 | 0.007075 | hypothesis sample | 0 | 0.26 |
| M3 TF32 256x64 K/64 parts | 0.285 | 0.281 | 1.07 | 0.005288 | hypothesis sample | 0 | 346 |
| M2 cores K/64 atomicAdd | 0.047 | 0.043 | 1.10 | 0.0008749 | hypothesis sample | 3455 | 0.181 |
| M3 3xTF32 K/64 atomicAdd | 0.041 | 0.041 | 1.05 | 0.0007608 | hypothesis sample | 3461 | 0.26 |
| M1 fused | 3.731 | 3.721 | 1.01 | 0.06931 | hypothesis sample | 0 | 47.6 |
| M1t fused, tables | 3.566 | 3.553 | 1.01 | 0.06623 | hypothesis sample | 0 | 0.231 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.39 ms (E 74 %); M3 3xTF32 0.39 ms (E 76 %); M3 TF32 0.39 ms (E 75 %); M1 fused + L + F 3.75 ms; M1t fused, tables + L + F 3.58 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=9 (K = 6572, live hypotheses = 73728)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.291 | 0.289 | 1.01 | 0.04321 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.33 | 0.05499 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 0.1389 | hypothesis |  |  |
| P power | 0.522 | 0.518 | 1.03 | 0.0097 | pair sample |  |  |
| P power K/4 | 0.084 | 0.084 | 1.98 | 0.00156 | pair sample | 0 | 1.6 |
| P power K/16 | 0.037 | 0.037 | 1.00 | 0.0006847 | pair sample | 0 | 1.57 |
| P power K/64 | 0.041 | 0.041 | 1.15 | 0.0007608 | pair sample | 0 | 1.57 |
| M0 floor | 0.029 | 0.027 | 1.08 | 0.004227 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.08333 | hypothesis |  |  |
| M2 cores 8x128 | 0.350 | 0.338 | 1.15 | 0.0007228 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 8x128 | 0.307 | 0.307 | 1.01 | 0.000634 | hypothesis sample | 0 | 14.7 |
| M3 TF32 8x128 | 0.328 | 0.326 | 1.01 | 0.0006763 | hypothesis sample | 0 | 304 |
| M2 cores 32x128 | 0.608 | 0.606 | 1.01 | 0.001255 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 32x128 | 0.621 | 0.616 | 1.01 | 0.001281 | hypothesis sample | 0 | 14.7 |
| M3 TF32 32x128 | 0.608 | 0.606 | 1.01 | 0.001255 | hypothesis sample | 0 | 304 |
| M2 cores 64x128 | 1.054 | 1.054 | 1.00 | 0.002175 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 64x128 | 1.070 | 1.066 | 1.00 | 0.002208 | hypothesis sample | 0 | 14.7 |
| M3 TF32 64x128 | 0.740 | 0.738 | 1.01 | 0.001528 | hypothesis sample | 0 | 304 |
| M2 cores 128x64 | 1.295 | 1.295 | 1.00 | 0.002673 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 128x64 | 1.021 | 1.021 | 1.00 | 0.002107 | hypothesis sample | 0 | 14.7 |
| M3 TF32 128x64 | 0.736 | 0.734 | 1.01 | 0.001519 | hypothesis sample | 0 | 304 |
| M2 cores 256x64 | 1.258 | 1.258 | 1.00 | 0.002597 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 256x64 | 1.140 | 1.140 | 1.00 | 0.002352 | hypothesis sample | 0 | 14.7 |
| M3 TF32 256x64 | 0.759 | 0.759 | 1.00 | 0.001566 | hypothesis sample | 0 | 304 |
| M2 cores 8x128 K/4 parts | 0.301 | 0.301 | 1.00 | 0.0006213 | hypothesis sample | 0 | 0.636 |
| M3 3xTF32 8x128 K/4 parts | 0.266 | 0.264 | 1.02 | 0.0005495 | hypothesis sample | 0 | 3.38 |
| M3 TF32 8x128 K/4 parts | 0.274 | 0.274 | 1.01 | 0.0005664 | hypothesis sample | 0 | 298 |
| M2 cores 32x128 K/4 parts | 0.266 | 0.260 | 1.03 | 0.0005495 | hypothesis sample | 0 | 0.636 |
| M3 3xTF32 32x128 K/4 parts | 0.231 | 0.229 | 1.02 | 0.0004776 | hypothesis sample | 0 | 3.38 |
| M3 TF32 32x128 K/4 parts | 0.199 | 0.197 | 1.01 | 0.00041 | hypothesis sample | 0 | 298 |
| M2 cores 64x128 K/4 parts | 0.274 | 0.274 | 1.00 | 0.0005664 | hypothesis sample | 0 | 0.636 |
| M3 3xTF32 64x128 K/4 parts | 0.285 | 0.281 | 1.01 | 0.0005875 | hypothesis sample | 0 | 3.38 |
| M3 TF32 64x128 K/4 parts | 0.201 | 0.201 | 1.01 | 0.0004142 | hypothesis sample | 0 | 298 |
| M2 cores 128x64 K/4 parts | 0.334 | 0.332 | 1.01 | 0.0006889 | hypothesis sample | 0 | 0.636 |
| M3 3xTF32 128x64 K/4 parts | 0.266 | 0.266 | 1.00 | 0.0005495 | hypothesis sample | 0 | 3.38 |
| M3 TF32 128x64 K/4 parts | 0.197 | 0.195 | 1.02 | 0.0004058 | hypothesis sample | 0 | 298 |
| M2 cores 256x64 K/4 parts | 0.328 | 0.328 | 1.01 | 0.0006763 | hypothesis sample | 0 | 0.636 |
| M3 3xTF32 256x64 K/4 parts | 0.297 | 0.295 | 1.01 | 0.0006129 | hypothesis sample | 0 | 3.38 |
| M3 TF32 256x64 K/4 parts | 0.201 | 0.201 | 1.00 | 0.0004142 | hypothesis sample | 0 | 298 |
| M2 cores K/4 atomicAdd | 0.334 | 0.334 | 1.32 | 0.0006889 | hypothesis sample | 1302 | 0.649 |
| M3 3xTF32 K/4 atomicAdd | 0.272 | 0.270 | 1.02 | 0.0005621 | hypothesis sample | 2142 | 3.37 |
| M2 cores 8x128 K/16 parts | 0.287 | 0.287 | 1.01 | 0.0005918 | hypothesis sample | 0 | 0.255 |
| M3 3xTF32 8x128 K/16 parts | 0.256 | 0.254 | 1.03 | 0.0005284 | hypothesis sample | 0 | 0.869 |
| M3 TF32 8x128 K/16 parts | 0.262 | 0.260 | 1.02 | 0.000541 | hypothesis sample | 0 | 296 |
| M2 cores 32x128 K/16 parts | 0.188 | 0.188 | 1.02 | 0.0003889 | hypothesis sample | 0 | 0.255 |
| M3 3xTF32 32x128 K/16 parts | 0.184 | 0.182 | 1.02 | 0.0003804 | hypothesis sample | 0 | 0.869 |
| M3 TF32 32x128 K/16 parts | 0.154 | 0.145 | 1.15 | 0.000317 | hypothesis sample | 0 | 296 |
| M2 cores 64x128 K/16 parts | 0.223 | 0.223 | 1.04 | 0.0004607 | hypothesis sample | 0 | 0.255 |
| M3 3xTF32 64x128 K/16 parts | 0.209 | 0.197 | 1.08 | 0.0004311 | hypothesis sample | 0 | 0.869 |
| M3 TF32 64x128 K/16 parts | 0.154 | 0.150 | 1.11 | 0.000317 | hypothesis sample | 0 | 296 |
| M2 cores 128x64 K/16 parts | 0.244 | 0.242 | 1.01 | 0.000503 | hypothesis sample | 0 | 0.255 |
| M3 3xTF32 128x64 K/16 parts | 0.203 | 0.201 | 1.02 | 0.0004184 | hypothesis sample | 0 | 0.869 |
| M3 TF32 128x64 K/16 parts | 0.156 | 0.152 | 1.08 | 0.0003212 | hypothesis sample | 0 | 296 |
| M2 cores 256x64 K/16 parts | 0.360 | 0.358 | 1.01 | 0.0007439 | hypothesis sample | 0 | 0.255 |
| M3 3xTF32 256x64 K/16 parts | 0.336 | 0.336 | 1.05 | 0.0006932 | hypothesis sample | 0 | 0.869 |
| M3 TF32 256x64 K/16 parts | 0.233 | 0.231 | 1.07 | 0.0004818 | hypothesis sample | 0 | 296 |
| M2 cores K/16 atomicAdd | 0.242 | 0.240 | 1.02 | 0.0004987 | hypothesis sample | 15192 | 0.255 |
| M3 3xTF32 K/16 atomicAdd | 0.203 | 0.203 | 1.00 | 0.0004184 | hypothesis sample | 11186 | 0.869 |
| M2 cores 8x128 K/64 parts | 0.291 | 0.289 | 1.01 | 0.0006003 | hypothesis sample | 0 | 0.134 |
| M3 3xTF32 8x128 K/64 parts | 0.281 | 0.279 | 1.01 | 0.0005791 | hypothesis sample | 0 | 0.259 |
| M3 TF32 8x128 K/64 parts | 0.289 | 0.287 | 1.01 | 0.000596 | hypothesis sample | 0 | 295 |
| M2 cores 32x128 K/64 parts | 0.213 | 0.211 | 1.02 | 0.0004396 | hypothesis sample | 0 | 0.134 |
| M3 3xTF32 32x128 K/64 parts | 0.231 | 0.229 | 1.02 | 0.0004777 | hypothesis sample | 0 | 0.259 |
| M3 TF32 32x128 K/64 parts | 0.180 | 0.180 | 1.01 | 0.000372 | hypothesis sample | 0 | 295 |
| M2 cores 64x128 K/64 parts | 0.266 | 0.262 | 1.04 | 0.0005495 | hypothesis sample | 0 | 0.134 |
| M3 3xTF32 64x128 K/64 parts | 0.289 | 0.285 | 1.02 | 0.000596 | hypothesis sample | 0 | 0.259 |
| M3 TF32 64x128 K/64 parts | 0.209 | 0.207 | 1.04 | 0.0004311 | hypothesis sample | 0 | 295 |
| M2 cores 128x64 K/64 parts | 0.289 | 0.285 | 1.01 | 0.000596 | hypothesis sample | 0 | 0.134 |
| M3 3xTF32 128x64 K/64 parts | 0.281 | 0.281 | 1.01 | 0.0005791 | hypothesis sample | 0 | 0.259 |
| M3 TF32 128x64 K/64 parts | 0.201 | 0.197 | 1.03 | 0.0004142 | hypothesis sample | 0 | 295 |
| M2 cores 256x64 K/64 parts | 0.403 | 0.401 | 1.01 | 0.0008327 | hypothesis sample | 0 | 0.134 |
| M3 3xTF32 256x64 K/64 parts | 0.455 | 0.453 | 1.01 | 0.0009383 | hypothesis sample | 0 | 0.259 |
| M3 TF32 256x64 K/64 parts | 0.371 | 0.369 | 1.01 | 0.000765 | hypothesis sample | 0 | 295 |
| M2 cores K/64 atomicAdd | 0.274 | 0.272 | 1.02 | 0.0005664 | hypothesis sample | 24624 | 0.216 |
| M3 3xTF32 K/64 atomicAdd | 0.225 | 0.225 | 1.00 | 0.0004649 | hypothesis sample | 18564 | 0.277 |
| M1 fused | 3.688 | 3.676 | 1.01 | 0.007612 | hypothesis sample | 0 | 52.6 |
| M1t fused, tables | 3.664 | 3.647 | 1.01 | 0.007562 | hypothesis sample | 0 | 0.242 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.54 ms (E 54 %); M3 3xTF32 0.53 ms (E 54 %); M3 TF32 0.50 ms (E 58 %); M1 fused + L + F 3.70 ms; M1t fused, tables + L + F 3.68 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=200 (K = 6572, live hypotheses = 1638400)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.293 | 0.291 | 1.01 | 0.04352 | slice sample |  |  |
| Q image side | 0.016 | 0.014 | 1.15 | 0.01199 | row sample |  |  |
| L live lists | 0.029 | 0.025 | 1.17 | 0.0175 | hypothesis |  |  |
| P power | 0.535 | 0.524 | 1.02 | 0.009928 | pair sample |  |  |
| P power K/4 | 0.084 | 0.082 | 2.25 | 0.00156 | pair sample | 0 | 1.45 |
| P power K/16 | 0.037 | 0.037 | 1.00 | 0.0006847 | pair sample | 0 | 1.45 |
| P power K/64 | 0.041 | 0.041 | 1.00 | 0.0007608 | pair sample | 0 | 1.45 |
| M0 floor | 0.029 | 0.029 | 1.00 | 0.004227 | row sample |  |  |
| F fold | 0.035 | 0.031 | 1.13 | 0.02125 | hypothesis |  |  |
| M2 cores 8x128 | 6.053 | 5.998 | 1.01 | 0.0005621 | hypothesis sample | 0 | 1.47 |
| M3 3xTF32 8x128 | 5.391 | 5.383 | 1.00 | 0.0005007 | hypothesis sample | 0 | 14.2 |
| M3 TF32 8x128 | 5.328 | 5.311 | 1.01 | 0.0004948 | hypothesis sample | 0 | 337 |
| M2 cores 32x128 | 2.602 | 2.592 | 1.01 | 0.0002417 | hypothesis sample | 0 | 1.47 |
| M3 3xTF32 32x128 | 3.000 | 2.994 | 1.01 | 0.0002786 | hypothesis sample | 0 | 14.2 |
| M3 TF32 32x128 | 2.127 | 2.121 | 1.02 | 0.0001975 | hypothesis sample | 0 | 337 |
| M2 cores 64x128 | 3.539 | 3.506 | 1.02 | 0.0003287 | hypothesis sample | 0 | 1.47 |
| M3 3xTF32 64x128 | 2.865 | 2.851 | 1.02 | 0.0002661 | hypothesis sample | 0 | 14.2 |
| M3 TF32 64x128 | 1.484 | 1.478 | 1.01 | 0.0001378 | hypothesis sample | 0 | 337 |
| M2 cores 128x64 | 4.512 | 4.233 | 1.07 | 0.000419 | hypothesis sample | 0 | 1.47 |
| M3 3xTF32 128x64 | 3.086 | 3.078 | 1.02 | 0.0002866 | hypothesis sample | 0 | 14.2 |
| M3 TF32 128x64 | 1.699 | 1.637 | 1.05 | 0.0001578 | hypothesis sample | 0 | 337 |
| M2 cores 256x64 | 3.844 | 3.836 | 1.00 | 0.000357 | hypothesis sample | 0 | 1.47 |
| M3 3xTF32 256x64 | 3.826 | 3.817 | 1.00 | 0.0003553 | hypothesis sample | 0 | 14.2 |
| M3 TF32 256x64 | 2.502 | 2.493 | 1.01 | 0.0002323 | hypothesis sample | 0 | 337 |
| M1 fused | 9.737 | 9.715 | 1.00 | 0.0009043 | hypothesis sample | 0 | 598 |
| M1t fused, tables | 14.941 | 14.929 | 1.00 | 0.001388 | hypothesis sample | 0 | 1.72 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 3.01 ms (E 10 %); M3 3xTF32 3.27 ms (E 9 %); M3 TF32 1.89 ms (E 15 %); M1 fused + L + F 9.80 ms; M1t fused, tables + L + F 15.00 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists (K = 6572, live hypotheses = 8192)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.291 | 0.289 | 1.01 | 0.04321 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.00 | 0.1039 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 1.25 | hypothesis |  |  |
| P power | 0.522 | 0.520 | 1.03 | 0.0097 | pair sample |  |  |
| P power K/4 | 0.084 | 0.082 | 2.03 | 0.00156 | pair sample | 0 | 1.98 |
| P power K/16 | 0.037 | 0.037 | 1.00 | 0.0006847 | pair sample | 0 | 1.97 |
| P power K/64 | 0.041 | 0.041 | 1.00 | 0.0007608 | pair sample | 0 | 1.95 |
| M0 floor | 0.029 | 0.027 | 1.08 | 0.004227 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.50 | 0.5 | hypothesis |  |  |
| M2 cores 8x128 | 0.334 | 0.328 | 1.15 | 0.006201 | hypothesis sample | 0 | 1.97 |
| M3 3xTF32 8x128 | 0.299 | 0.297 | 1.01 | 0.005554 | hypothesis sample | 0 | 15.8 |
| M3 TF32 8x128 | 0.319 | 0.317 | 1.02 | 0.005934 | hypothesis sample | 0 | 361 |
| M2 cores K/4 parts | 0.287 | 0.285 | 1.01 | 0.005326 | hypothesis sample | 0 | 0.885 |
| M3 3xTF32 K/4 parts | 0.250 | 0.246 | 1.03 | 0.004641 | hypothesis sample | 0 | 3.85 |
| M3 TF32 K/4 parts | 0.266 | 0.264 | 1.02 | 0.004945 | hypothesis sample | 0 | 349 |
| M2 cores K/4 atomicAdd | 0.287 | 0.287 | 1.01 | 0.005326 | hypothesis sample | 140 | 0.885 |
| M3 3xTF32 K/4 atomicAdd | 0.248 | 0.248 | 1.01 | 0.004603 | hypothesis sample | 376 | 3.84 |
| M2 cores K/16 parts | 0.240 | 0.240 | 1.01 | 0.004451 | hypothesis sample | 0 | 0.232 |
| M3 3xTF32 K/16 parts | 0.221 | 0.219 | 1.01 | 0.004109 | hypothesis sample | 0 | 0.879 |
| M3 TF32 K/16 parts | 0.223 | 0.221 | 1.02 | 0.004146 | hypothesis sample | 0 | 346 |
| M2 cores K/16 atomicAdd | 0.242 | 0.240 | 1.01 | 0.004489 | hypothesis sample | 588 | 0.236 |
| M3 3xTF32 K/16 atomicAdd | 0.221 | 0.219 | 1.02 | 0.004109 | hypothesis sample | 1115 | 0.892 |
| M2 cores K/64 parts | 0.242 | 0.240 | 1.02 | 0.004489 | hypothesis sample | 0 | 0.155 |
| M3 3xTF32 K/64 parts | 0.219 | 0.219 | 1.01 | 0.004071 | hypothesis sample | 0 | 0.26 |
| M3 TF32 K/64 parts | 0.225 | 0.223 | 1.02 | 0.004184 | hypothesis sample | 0 | 346 |
| M2 cores K/64 atomicAdd | 0.242 | 0.240 | 1.01 | 0.004489 | hypothesis sample | 2059 | 0.168 |
| M3 3xTF32 K/64 atomicAdd | 0.221 | 0.219 | 1.02 | 0.004109 | hypothesis sample | 2378 | 0.283 |
| M1 fused | 3.758 | 3.719 | 1.01 | 0.0698 | hypothesis sample | 0 | 47.6 |
| M1t fused, tables | 3.582 | 3.561 | 1.01 | 0.06653 | hypothesis sample | 0 | 0.231 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.59 ms (E 49 %); M3 3xTF32 0.57 ms (E 51 %); M3 TF32 0.57 ms (E 51 %); M1 fused + L + F 3.77 ms; M1t fused, tables + L + F 3.60 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.291 | 0.289 | 1.01 | 0.04321 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.524 | 0.520 | 1.01 | 0.009738 | pair sample |  |  |
| P power K/4 | 0.084 | 0.084 | 2.00 | 0.00156 | pair sample | 0 | 1.43 |
| P power K/16 | 0.037 | 0.037 | 1.00 | 0.0006847 | pair sample | 0 | 1.43 |
| P power K/64 | 0.041 | 0.041 | 1.00 | 0.0007608 | pair sample | 0 | 1.42 |
| M0 floor | 0.029 | 0.027 | 1.08 | 0.004227 | row sample |  |  |
| F fold | 0.010 | 0.008 | 1.25 | 0.03906 | hypothesis |  |  |
| M2 cores 32x128 | 0.787 | 0.785 | 1.00 | 0.0004571 | hypothesis sample | 0 | 1.41 |
| M3 3xTF32 32x128 | 0.629 | 0.629 | 1.00 | 0.0003649 | hypothesis sample | 0 | 13.7 |
| M3 TF32 32x128 | 0.616 | 0.616 | 1.00 | 0.0003578 | hypothesis sample | 0 | 312 |
| M2 cores K/4 parts | 0.518 | 0.516 | 1.17 | 0.0003008 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 K/4 parts | 0.623 | 0.614 | 1.11 | 0.0003614 | hypothesis sample | 0 | 3.45 |
| M3 TF32 K/4 parts | 0.358 | 0.354 | 1.02 | 0.000208 | hypothesis sample | 0 | 308 |
| M2 cores K/4 atomicAdd | 0.518 | 0.518 | 1.17 | 0.0003008 | hypothesis sample | 10077 | 0.629 |
| M3 3xTF32 K/4 atomicAdd | 0.677 | 0.616 | 1.12 | 0.0003929 | hypothesis sample | 9525 | 3.46 |
| M2 cores K/16 parts | 0.459 | 0.457 | 1.01 | 0.0002663 | hypothesis sample | 0 | 0.247 |
| M3 3xTF32 K/16 parts | 0.532 | 0.522 | 1.03 | 0.0003091 | hypothesis sample | 0 | 0.817 |
| M3 TF32 K/16 parts | 0.367 | 0.362 | 1.04 | 0.0002128 | hypothesis sample | 0 | 306 |
| M2 cores K/16 atomicAdd | 0.471 | 0.467 | 1.01 | 0.0002734 | hypothesis sample | 27996 | 0.247 |
| M3 3xTF32 K/16 atomicAdd | 0.485 | 0.483 | 1.04 | 0.0002817 | hypothesis sample | 17675 | 0.86 |
| M2 cores K/64 parts | 0.526 | 0.522 | 1.01 | 0.0003055 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 K/64 parts | 0.567 | 0.567 | 1.01 | 0.0003293 | hypothesis sample | 0 | 0.213 |
| M3 TF32 K/64 parts | 0.434 | 0.434 | 1.00 | 0.000252 | hypothesis sample | 0 | 306 |
| M2 cores K/64 atomicAdd | 0.522 | 0.518 | 1.01 | 0.0003032 | hypothesis sample | 42180 | 0.161 |
| M3 3xTF32 K/64 atomicAdd | 0.506 | 0.504 | 1.00 | 0.0002936 | hypothesis sample | 13704 | 0.252 |
| M1 fused | 3.932 | 3.912 | 1.01 | 0.002282 | hypothesis sample | 0 | 164 |
| M1t fused, tables | 4.534 | 4.518 | 1.01 | 0.002632 | hypothesis sample | 0 | 0.48 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.82 ms (E 36 %); M3 3xTF32 0.89 ms (E 33 %); M3 TF32 0.72 ms (E 40 %); M1 fused + L + F 3.96 ms; M1t fused, tables + L + F 4.56 ms;

### Masks

#### mask: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform (K = 6572, live hypotheses = 13108, live transforms = 1024)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.293 | 0.291 | 1.01 | 0.04352 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.016 | 0.014 | 1.14 | 0.0625 | hypothesis |  |  |
| P power | 0.524 | 0.520 | 1.01 | 0.009738 | pair sample |  |  |
| P power K/4 | 0.084 | 0.084 | 2.00 | 0.00156 | pair sample | 0 | 1.86 |
| P power K/16 | 0.037 | 0.037 | 1.00 | 0.0006847 | pair sample | 0 | 1.86 |
| P power K/64 | 0.041 | 0.041 | 1.00 | 0.0007608 | pair sample | 0 | 1.86 |
| M0 floor | 0.029 | 0.027 | 1.08 | 0.004227 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.00 | 0.03125 | hypothesis |  |  |
| M2 cores 32x128 | 0.703 | 0.685 | 1.03 | 0.008166 | hypothesis sample | 0 | 1.87 |
| M3 3xTF32 32x128 | 0.633 | 0.625 | 1.02 | 0.007346 | hypothesis sample | 0 | 14.1 |
| M3 TF32 32x128 | 0.625 | 0.623 | 1.01 | 0.007251 | hypothesis sample | 0 | 322 |
| M2 cores K/4 parts | 0.369 | 0.367 | 1.01 | 0.00428 | hypothesis sample | 0 | 0.53 |
| M3 3xTF32 K/4 parts | 0.389 | 0.385 | 1.02 | 0.004517 | hypothesis sample | 0 | 3.14 |
| M3 TF32 K/4 parts | 0.319 | 0.317 | 1.02 | 0.003709 | hypothesis sample | 0 | 313 |
| M2 cores K/4 atomicAdd | 0.369 | 0.369 | 1.01 | 0.00428 | hypothesis sample | 599 | 0.53 |
| M3 3xTF32 K/4 atomicAdd | 0.389 | 0.385 | 1.02 | 0.004517 | hypothesis sample | 364 | 3.14 |
| M2 cores K/16 parts | 0.383 | 0.381 | 1.01 | 0.004446 | hypothesis sample | 0 | 0.281 |
| M3 3xTF32 K/16 parts | 0.412 | 0.410 | 1.02 | 0.004779 | hypothesis sample | 0 | 0.929 |
| M3 TF32 K/16 parts | 0.293 | 0.289 | 1.03 | 0.0034 | hypothesis sample | 0 | 311 |
| M2 cores K/16 atomicAdd | 0.389 | 0.387 | 1.04 | 0.004517 | hypothesis sample | 2011 | 0.281 |
| M3 3xTF32 K/16 atomicAdd | 0.387 | 0.385 | 1.02 | 0.004494 | hypothesis sample | 1708 | 0.978 |
| M2 cores K/64 parts | 0.449 | 0.444 | 1.01 | 0.005207 | hypothesis sample | 0 | 0.159 |
| M3 3xTF32 K/64 parts | 0.492 | 0.490 | 1.01 | 0.005706 | hypothesis sample | 0 | 0.227 |
| M3 TF32 K/64 parts | 0.377 | 0.377 | 1.01 | 0.004375 | hypothesis sample | 0 | 310 |
| M2 cores K/64 atomicAdd | 0.446 | 0.444 | 1.00 | 0.005183 | hypothesis sample | 2882 | 0.171 |
| M3 3xTF32 K/64 atomicAdd | 0.426 | 0.424 | 1.01 | 0.004945 | hypothesis sample | 1629 | 0.278 |
| M1 fused | 3.641 | 3.631 | 1.01 | 0.04227 | hypothesis sample | 0 | 164 |
| M1t fused, tables | 4.266 | 4.258 | 1.01 | 0.04952 | hypothesis sample | 0 | 0.519 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.73 ms (E 40 %); M3 3xTF32 0.75 ms (E 39 %); M3 TF32 0.66 ms (E 45 %); M1 fused + L + F 3.67 ms; M1t fused, tables + L + F 4.29 ms;

#### mask: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.098 | 0.098 | 1.02 | 0.04387 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.15 | 0.05469 | hypothesis |  |  |
| P power | 0.399 | 0.395 | 1.02 | 0.007418 | pair sample |  |  |
| P power K/4 | 0.066 | 0.066 | 1.66 | 0.001217 | pair sample | 0 | 1.74 |
| P power K/16 | 0.025 | 0.025 | 1.08 | 0.0004565 | pair sample | 0 | 1.74 |
| P power K/64 | 0.025 | 0.025 | 1.00 | 0.0004565 | pair sample | 0 | 1.69 |
| M0 floor | 0.051 | 0.051 | 1.00 | 0.007549 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.02344 | hypothesis |  |  |
| M2 cores 32x128 | 0.687 | 0.524 | 1.33 | 0.01621 | hypothesis sample | 0 | 1.69 |
| M3 3xTF32 32x128 | 0.522 | 0.522 | 1.00 | 0.01232 | hypothesis sample | 0 | 13.9 |
| M3 TF32 32x128 | 0.463 | 0.459 | 1.01 | 0.01092 | hypothesis sample | 0 | 304 |
| M2 cores K/4 parts | 0.139 | 0.137 | 1.30 | 0.003286 | hypothesis sample | 0 | 0.672 |
| M3 3xTF32 K/4 parts | 0.139 | 0.139 | 1.01 | 0.003287 | hypothesis sample | 0 | 3.38 |
| M3 TF32 K/4 parts | 0.125 | 0.125 | 1.02 | 0.002948 | hypothesis sample | 0 | 298 |
| M2 cores K/4 atomicAdd | 0.139 | 0.139 | 1.00 | 0.003286 | hypothesis sample | 116 | 0.677 |
| M3 3xTF32 K/4 atomicAdd | 0.141 | 0.141 | 1.00 | 0.003334 | hypothesis sample | 221 | 3.41 |
| M2 cores K/16 parts | 0.074 | 0.072 | 1.03 | 0.00174 | hypothesis sample | 0 | 0.258 |
| M3 3xTF32 K/16 parts | 0.074 | 0.072 | 1.03 | 0.00174 | hypothesis sample | 0 | 0.793 |
| M3 TF32 K/16 parts | 0.059 | 0.051 | 1.20 | 0.001401 | hypothesis sample | 0 | 297 |
| M2 cores K/16 atomicAdd | 0.074 | 0.074 | 1.03 | 0.00174 | hypothesis sample | 1777 | 0.258 |
| M3 3xTF32 K/16 atomicAdd | 0.074 | 0.074 | 1.00 | 0.00174 | hypothesis sample | 1798 | 0.768 |
| M2 cores K/64 parts | 0.059 | 0.057 | 1.07 | 0.001402 | hypothesis sample | 0 | 0.157 |
| M3 3xTF32 K/64 parts | 0.061 | 0.059 | 1.07 | 0.00145 | hypothesis sample | 0 | 0.213 |
| M3 TF32 K/64 parts | 0.045 | 0.045 | 1.05 | 0.001063 | hypothesis sample | 0 | 296 |
| M2 cores K/64 atomicAdd | 0.061 | 0.057 | 1.11 | 0.00145 | hypothesis sample | 2507 | 0.157 |
| M3 3xTF32 K/64 atomicAdd | 0.062 | 0.059 | 1.07 | 0.001451 | hypothesis sample | 2469 | 0.265 |
| M1 fused | 1.666 | 1.629 | 1.02 | 0.03931 | hypothesis sample | 0 | 165 |
| M1t fused, tables | 1.439 | 1.435 | 1.11 | 0.03395 | hypothesis sample | 0 | 0.546 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.21 ms (E 47 %); M3 3xTF32 0.21 ms (E 46 %); M3 TF32 0.20 ms (E 50 %); M1 fused + L + F 1.69 ms; M1t fused, tables + L + F 1.46 ms;

### Transforms of each image's own

#### own: n=128 N=256 linear c64 I=8 R=800 T=32 mask=own (K = 6572, live hypotheses = 25600, live transforms = 800)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.227 | 0.225 | 1.02 | 0.04324 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.07 | hypothesis |  |  |
| P power | 0.510 | 0.508 | 1.00 | 0.01212 | pair sample |  |  |
| P power K/4 | 0.084 | 0.084 | 1.83 | 0.001996 | pair sample | 0 | 2.42 |
| P power K/16 | 0.037 | 0.035 | 1.06 | 0.0008764 | pair sample | 0 | 2.42 |
| P power K/64 | 0.033 | 0.033 | 1.00 | 0.0007791 | pair sample | 0 | 2.4 |
| M0 floor | 0.023 | 0.023 | 1.00 | 0.004242 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.03 | hypothesis |  |  |
| M2 cores 32x128 | 0.608 | 0.575 | 1.27 | 0.003615 | hypothesis sample | 0 | 2.4 |
| M3 3xTF32 32x128 | 0.559 | 0.557 | 1.00 | 0.003323 | hypothesis sample | 0 | 13.7 |
| M3 TF32 32x128 | 0.526 | 0.524 | 1.01 | 0.003128 | hypothesis sample | 0 | 312 |
| M2 cores K/4 parts | 0.227 | 0.201 | 1.14 | 0.001351 | hypothesis sample | 0 | 0.632 |
| M3 3xTF32 K/4 parts | 0.188 | 0.188 | 1.00 | 0.00112 | hypothesis sample | 0 | 3.46 |
| M3 TF32 K/4 parts | 0.164 | 0.164 | 1.01 | 0.0009738 | hypothesis sample | 0 | 304 |
| M2 cores K/4 atomicAdd | 0.229 | 0.203 | 1.13 | 0.001363 | hypothesis sample | 514 | 0.632 |
| M3 3xTF32 K/4 atomicAdd | 0.188 | 0.188 | 1.01 | 0.00112 | hypothesis sample | 487 | 3.51 |
| M2 cores K/16 parts | 0.086 | 0.084 | 1.02 | 0.0005113 | hypothesis sample | 0 | 0.28 |
| M3 3xTF32 K/16 parts | 0.080 | 0.080 | 1.03 | 0.0004747 | hypothesis sample | 0 | 0.943 |
| M3 TF32 K/16 parts | 0.076 | 0.066 | 1.22 | 0.0004504 | hypothesis sample | 0 | 303 |
| M2 cores K/16 atomicAdd | 0.086 | 0.086 | 1.02 | 0.0005113 | hypothesis sample | 7054 | 0.261 |
| M3 3xTF32 K/16 atomicAdd | 0.080 | 0.080 | 1.03 | 0.0004749 | hypothesis sample | 7056 | 0.893 |
| M2 cores K/64 parts | 0.074 | 0.070 | 1.09 | 0.0004382 | hypothesis sample | 0 | 0.145 |
| M3 3xTF32 K/64 parts | 0.078 | 0.074 | 1.06 | 0.0004628 | hypothesis sample | 0 | 0.241 |
| M3 TF32 K/64 parts | 0.057 | 0.055 | 1.07 | 0.0003408 | hypothesis sample | 0 | 303 |
| M2 cores K/64 atomicAdd | 0.074 | 0.072 | 1.06 | 0.0004384 | hypothesis sample | 10133 | 0.245 |
| M3 3xTF32 K/64 atomicAdd | 0.074 | 0.070 | 1.22 | 0.0004384 | hypothesis sample | 9618 | 0.245 |
| M1 fused | 1.740 | 1.734 | 1.01 | 0.01034 | hypothesis sample | 0 | 171 |
| M1t fused, tables | 1.574 | 1.570 | 1.01 | 0.009355 | hypothesis sample | 0 | 0.668 |

The whole, E + Q + L + P + X + F, with P power K/64: M2 cores 0.36 ms (E 63 %); M3 3xTF32 0.37 ms (E 62 %); M3 TF32 0.35 ms (E 66 %); M1 fused + L + F 1.76 ms; M1t fused, tables + L + F 1.59 ms;

#### own: n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own (K = 6572, live hypotheses = 262144, live transforms = 8192)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 2.434 | 2.426 | 1.00 | 0.04521 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.031 | 0.029 | 1.07 | 0.01465 | hypothesis |  |  |
| P power | 0.994 | 0.978 | 1.03 | 0.002309 | pair sample |  |  |
| P power K/4 | 0.962 | 0.955 | 1.03 | 0.002232 | pair sample | 0 | 1.66 |
| P power K/16 | 1.320 | 1.304 | 1.02 | 0.003065 | pair sample | 0 | 1.63 |
| P power K/64 | 1.394 | 1.388 | 1.01 | 0.003236 | pair sample | 0 | 1.64 |
| M0 floor | 0.559 | 0.557 | 1.01 | 0.01037 | row sample |  |  |
| F fold | 0.025 | 0.020 | 1.20 | 0.01172 | hypothesis |  |  |
| M2 cores 32x128 | 1.263 | 1.213 | 1.56 | 0.0007329 | hypothesis sample | 0 | 1.66 |
| M3 3xTF32 32x128 | 1.617 | 1.594 | 1.27 | 0.0009385 | hypothesis sample | 0 | 14.8 |
| M3 TF32 32x128 | 1.486 | 1.426 | 1.24 | 0.0008624 | hypothesis sample | 0 | 338 |
| M2 cores K/4 parts | 1.078 | 0.988 | 1.17 | 0.0006259 | hypothesis sample | 0 | 0.599 |
| M3 3xTF32 K/4 parts | 1.451 | 1.345 | 1.10 | 0.0008422 | hypothesis sample | 0 | 3.45 |
| M3 TF32 K/4 parts | 1.033 | 1.017 | 1.02 | 0.0005997 | hypothesis sample | 0 | 330 |
| M2 cores K/4 atomicAdd | 1.101 | 0.992 | 1.20 | 0.000639 | hypothesis sample | 21708 | 0.599 |
| M3 3xTF32 K/4 atomicAdd | 1.377 | 1.355 | 1.10 | 0.0007994 | hypothesis sample | 19720 | 3.45 |
| M2 cores K/16 parts | 0.898 | 0.888 | 1.03 | 0.0005213 | hypothesis sample | 0 | 0.282 |
| M3 3xTF32 K/16 parts | 1.195 | 1.189 | 1.02 | 0.0006936 | hypothesis sample | 0 | 0.813 |
| M3 TF32 K/16 parts | 1.046 | 1.033 | 1.03 | 0.0006069 | hypothesis sample | 0 | 328 |
| M2 cores K/16 atomicAdd | 0.916 | 0.886 | 1.04 | 0.000532 | hypothesis sample | 38268 | 0.282 |
| M3 3xTF32 K/16 atomicAdd | 1.193 | 1.189 | 1.01 | 0.0006924 | hypothesis sample | 27410 | 0.811 |
| M2 cores K/64 parts | 0.828 | 0.828 | 1.01 | 0.0004809 | hypothesis sample | 0 | 0.131 |
| M3 3xTF32 K/64 parts | 1.170 | 1.164 | 1.01 | 0.0006794 | hypothesis sample | 0 | 0.254 |
| M3 TF32 K/64 parts | 0.937 | 0.931 | 1.02 | 0.0005439 | hypothesis sample | 0 | 328 |
| M2 cores K/64 atomicAdd | 0.800 | 0.787 | 1.02 | 0.0004642 | hypothesis sample | 55619 | 0.164 |
| M3 3xTF32 K/64 atomicAdd | 1.089 | 1.084 | 1.01 | 0.0006318 | hypothesis sample | 54755 | 0.287 |
| M1 fused | 3.906 | 3.846 | 1.04 | 0.002267 | hypothesis sample | 0 | 167 |
| M1t fused, tables | 4.420 | 4.375 | 1.02 | 0.002565 | hypothesis sample | 0 | 0.589 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 4.29 ms (E 57 %); M3 3xTF32 4.63 ms (E 53 %); M3 TF32 4.40 ms (E 55 %); M1 fused + L + F 3.96 ms; M1t fused, tables + L + F 4.47 ms;

#### own: n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own (K = 6572, live hypotheses = 102400, live transforms = 3200)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.943 | 0.939 | 1.01 | 0.04484 | slice sample |  |  |
| Q image side | 0.012 | 0.010 | 1.20 | 0.02921 | row sample |  |  |
| L live lists | 0.035 | 0.033 | 1.09 | 0.01063 | hypothesis |  |  |
| P power | 0.645 | 0.627 | 1.04 | 0.0009586 | pair sample |  |  |
| P power K/4 | 0.340 | 0.338 | 1.10 | 0.0005052 | pair sample | 0 | 1.65 |
| P power K/16 | 0.438 | 0.430 | 1.09 | 0.0006512 | pair sample | 0 | 1.69 |
| P power K/64 | 0.477 | 0.465 | 1.07 | 0.0007091 | pair sample | 0 | 1.69 |
| M0 floor | 0.209 | 0.209 | 1.00 | 0.009835 | row sample |  |  |
| F fold | 0.029 | 0.025 | 1.17 | 0.00875 | hypothesis |  |  |
| M2 cores 32x128 | 1.117 | 1.101 | 1.28 | 0.00166 | hypothesis sample | 0 | 1.65 |
| M3 3xTF32 32x128 | 1.013 | 0.998 | 1.03 | 0.001505 | hypothesis sample | 0 | 15.2 |
| M3 TF32 32x128 | 1.039 | 0.964 | 1.18 | 0.001544 | hypothesis sample | 0 | 385 |
| M2 cores K/4 parts | 0.424 | 0.416 | 1.03 | 0.0006299 | hypothesis sample | 0 | 0.505 |
| M3 3xTF32 K/4 parts | 0.528 | 0.516 | 1.04 | 0.0007851 | hypothesis sample | 0 | 3.68 |
| M3 TF32 K/4 parts | 0.494 | 0.451 | 1.18 | 0.0007334 | hypothesis sample | 0 | 378 |
| M2 cores K/4 atomicAdd | 0.446 | 0.440 | 1.03 | 0.0006634 | hypothesis sample | 9731 | 0.505 |
| M3 3xTF32 K/4 atomicAdd | 0.555 | 0.543 | 1.05 | 0.0008247 | hypothesis sample | 10144 | 3.77 |
| M2 cores K/16 parts | 0.328 | 0.319 | 1.04 | 0.0004869 | hypothesis sample | 0 | 0.225 |
| M3 3xTF32 K/16 parts | 0.479 | 0.475 | 1.02 | 0.0007121 | hypothesis sample | 0 | 1.03 |
| M3 TF32 K/16 parts | 0.360 | 0.358 | 1.02 | 0.0005356 | hypothesis sample | 0 | 375 |
| M2 cores K/16 atomicAdd | 0.371 | 0.367 | 1.06 | 0.0005508 | hypothesis sample | 20875 | 0.225 |
| M3 3xTF32 K/16 atomicAdd | 0.494 | 0.489 | 1.01 | 0.0007334 | hypothesis sample | 19472 | 1.03 |
| M2 cores K/64 parts | 0.340 | 0.336 | 1.03 | 0.0005052 | hypothesis sample | 0 | 0.158 |
| M3 3xTF32 K/64 parts | 0.434 | 0.432 | 1.02 | 0.0006452 | hypothesis sample | 0 | 0.265 |
| M3 TF32 K/64 parts | 0.338 | 0.336 | 1.02 | 0.0005021 | hypothesis sample | 0 | 374 |
| M2 cores K/64 atomicAdd | 0.348 | 0.344 | 1.02 | 0.0005174 | hypothesis sample | 30708 | 0.154 |
| M3 3xTF32 K/64 atomicAdd | 0.412 | 0.410 | 1.04 | 0.0006118 | hypothesis sample | 30950 | 0.294 |
| M1 fused | 2.493 | 2.321 | 1.21 | 0.003705 | hypothesis sample | 0 | 169 |
| M1t fused, tables | 2.668 | 2.389 | 1.45 | 0.003964 | hypothesis sample | 0 | 0.557 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 1.69 ms (E 56 %); M3 3xTF32 1.79 ms (E 53 %); M3 TF32 1.70 ms (E 56 %); M1 fused + L + F 2.56 ms; M1t fused, tables + L + F 2.73 ms;

### Windows, weights and packing

#### window: n=128 N=256 box c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.135 | 0.133 | 1.02 | 0.02009 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.522 | 0.518 | 1.01 | 0.0097 | pair sample |  |  |
| P power K/4 | 0.084 | 0.084 | 1.98 | 0.00156 | pair sample | 0 | 1.48 |
| P power K/16 | 0.037 | 0.037 | 1.00 | 0.0006847 | pair sample | 0 | 1.48 |
| P power K/64 | 0.041 | 0.041 | 1.00 | 0.0007608 | pair sample | 0 | 1.46 |
| M0 floor | 0.029 | 0.027 | 1.08 | 0.004227 | row sample |  |  |
| F fold | 0.010 | 0.008 | 1.25 | 0.03906 | hypothesis |  |  |
| M2 cores 128x64 | 1.678 | 1.668 | 1.01 | 0.0009742 | hypothesis sample | 0 | 1.46 |
| M3 3xTF32 128x64 | 1.037 | 1.037 | 1.00 | 0.0006021 | hypothesis sample | 0 | 12.5 |
| M3 TF32 128x64 | 0.755 | 0.753 | 1.00 | 0.0004381 | hypothesis sample | 0 | 300 |
| M2 cores K/4 parts | 0.479 | 0.479 | 1.00 | 0.0002782 | hypothesis sample | 0 | 0.829 |
| M3 3xTF32 K/4 parts | 0.344 | 0.332 | 1.08 | 0.0001997 | hypothesis sample | 0 | 3.35 |
| M3 TF32 K/4 parts | 0.264 | 0.262 | 1.02 | 0.0001533 | hypothesis sample | 0 | 295 |
| M2 cores K/4 atomicAdd | 0.475 | 0.475 | 1.01 | 0.0002758 | hypothesis sample | 6037 | 0.734 |
| M3 3xTF32 K/4 atomicAdd | 0.334 | 0.332 | 1.04 | 0.0001938 | hypothesis sample | 2470 | 3.34 |
| M2 cores K/16 parts | 0.508 | 0.492 | 1.05 | 0.0002948 | hypothesis sample | 0 | 0.241 |
| M3 3xTF32 K/16 parts | 0.442 | 0.440 | 1.01 | 0.0002568 | hypothesis sample | 0 | 0.705 |
| M3 TF32 K/16 parts | 0.303 | 0.297 | 1.08 | 0.0001759 | hypothesis sample | 0 | 292 |
| M2 cores K/16 atomicAdd | 0.541 | 0.516 | 1.07 | 0.0003138 | hypothesis sample | 23419 | 0.251 |
| M3 3xTF32 K/16 atomicAdd | 0.354 | 0.354 | 1.03 | 0.0002057 | hypothesis sample | 22899 | 0.772 |
| M2 cores K/64 parts | 0.553 | 0.549 | 1.01 | 0.000321 | hypothesis sample | 0 | 0.162 |
| M3 3xTF32 K/64 parts | 0.530 | 0.526 | 1.02 | 0.0003079 | hypothesis sample | 0 | 0.22 |
| M3 TF32 K/64 parts | 0.369 | 0.367 | 1.02 | 0.000214 | hypothesis sample | 0 | 292 |
| M2 cores K/64 atomicAdd | 0.549 | 0.547 | 1.01 | 0.0003186 | hypothesis sample | 33715 | 0.188 |
| M3 3xTF32 K/64 atomicAdd | 0.446 | 0.444 | 1.01 | 0.0002591 | hypothesis sample | 24497 | 0.242 |
| M1 fused | 2.203 | 2.164 | 1.03 | 0.001279 | hypothesis sample | 0 | 79.9 |
| M1t fused, tables | 2.477 | 2.467 | 1.02 | 0.001438 | hypothesis sample | 0 | 0.763 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.68 ms (E 20 %); M3 3xTF32 0.55 ms (E 25 %); M3 TF32 0.47 ms (E 29 %); M1 fused + L + F 2.23 ms; M1t fused, tables + L + F 2.50 ms;

#### window: n=128 N=256 kb1.5 c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.825 | 0.820 | 1.01 | 0.1226 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.524 | 0.522 | 1.01 | 0.009738 | pair sample |  |  |
| P power K/4 | 0.084 | 0.082 | 2.08 | 0.00156 | pair sample | 0 | 1.54 |
| P power K/16 | 0.037 | 0.037 | 1.00 | 0.0006847 | pair sample | 0 | 1.61 |
| P power K/64 | 0.041 | 0.041 | 1.00 | 0.0007608 | pair sample | 0 | 1.54 |
| M0 floor | 0.029 | 0.027 | 1.08 | 0.004227 | row sample |  |  |
| F fold | 0.010 | 0.008 | 1.25 | 0.03906 | hypothesis |  |  |
| M2 cores 128x64 | 1.678 | 1.666 | 1.01 | 0.0009742 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 128x64 | 1.037 | 1.035 | 1.01 | 0.0006021 | hypothesis sample | 0 | 13.3 |
| M3 TF32 128x64 | 0.755 | 0.753 | 1.00 | 0.0004381 | hypothesis sample | 0 | 319 |
| M2 cores K/4 parts | 0.479 | 0.479 | 1.00 | 0.0002782 | hypothesis sample | 0 | 0.636 |
| M3 3xTF32 K/4 parts | 0.346 | 0.334 | 1.06 | 0.0002009 | hypothesis sample | 0 | 3.28 |
| M3 TF32 K/4 parts | 0.264 | 0.264 | 1.01 | 0.0001533 | hypothesis sample | 0 | 313 |
| M2 cores K/4 atomicAdd | 0.477 | 0.475 | 1.02 | 0.000277 | hypothesis sample | 4372 | 0.636 |
| M3 3xTF32 K/4 atomicAdd | 0.336 | 0.332 | 1.02 | 0.000195 | hypothesis sample | 3319 | 3.28 |
| M2 cores K/16 parts | 0.508 | 0.489 | 1.05 | 0.0002948 | hypothesis sample | 0 | 0.3 |
| M3 3xTF32 K/16 parts | 0.442 | 0.436 | 1.02 | 0.0002568 | hypothesis sample | 0 | 0.801 |
| M3 TF32 K/16 parts | 0.313 | 0.297 | 1.08 | 0.0001819 | hypothesis sample | 0 | 311 |
| M2 cores K/16 atomicAdd | 0.545 | 0.514 | 1.07 | 0.0003162 | hypothesis sample | 22392 | 0.3 |
| M3 3xTF32 K/16 atomicAdd | 0.354 | 0.354 | 1.03 | 0.0002057 | hypothesis sample | 21148 | 0.823 |
| M2 cores K/64 parts | 0.553 | 0.549 | 1.01 | 0.000321 | hypothesis sample | 0 | 0.167 |
| M3 3xTF32 K/64 parts | 0.530 | 0.528 | 1.02 | 0.0003079 | hypothesis sample | 0 | 0.271 |
| M3 TF32 K/64 parts | 0.369 | 0.365 | 1.03 | 0.000214 | hypothesis sample | 0 | 311 |
| M2 cores K/64 atomicAdd | 0.549 | 0.549 | 1.01 | 0.0003186 | hypothesis sample | 36784 | 0.171 |
| M3 3xTF32 K/64 atomicAdd | 0.446 | 0.444 | 1.01 | 0.0002591 | hypothesis sample | 24037 | 0.3 |
| M1 fused | 19.999 | 19.825 | 1.01 | 0.01161 | hypothesis sample | 0 | 71.7 |
| M1t fused, tables | 28.269 | 27.946 | 1.02 | 0.01641 | hypothesis sample | 0 | 0.825 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 1.37 ms (E 60 %); M3 3xTF32 1.24 ms (E 67 %); M3 TF32 1.16 ms (E 71 %); M1 fused + L + F 20.02 ms; M1t fused, tables + L + F 28.29 ms;

#### window: n=128 N=256 kb2 c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 1.345 | 1.338 | 1.01 | 0.1998 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.524 | 0.518 | 1.02 | 0.009738 | pair sample |  |  |
| P power K/4 | 0.084 | 0.084 | 2.05 | 0.00156 | pair sample | 0 | 1.38 |
| P power K/16 | 0.037 | 0.037 | 1.00 | 0.0006847 | pair sample | 0 | 1.39 |
| P power K/64 | 0.041 | 0.041 | 1.00 | 0.0007608 | pair sample | 0 | 1.45 |
| M0 floor | 0.029 | 0.027 | 1.08 | 0.004227 | row sample |  |  |
| F fold | 0.010 | 0.008 | 1.25 | 0.03906 | hypothesis |  |  |
| M2 cores 128x64 | 1.678 | 1.666 | 1.01 | 0.0009742 | hypothesis sample | 0 | 1.38 |
| M3 3xTF32 128x64 | 1.037 | 1.037 | 1.00 | 0.0006021 | hypothesis sample | 0 | 12.6 |
| M3 TF32 128x64 | 0.755 | 0.748 | 1.01 | 0.0004381 | hypothesis sample | 0 | 322 |
| M2 cores K/4 parts | 0.481 | 0.479 | 1.00 | 0.0002794 | hypothesis sample | 0 | 0.568 |
| M3 3xTF32 K/4 parts | 0.340 | 0.330 | 1.07 | 0.0001973 | hypothesis sample | 0 | 3.21 |
| M3 TF32 K/4 parts | 0.264 | 0.264 | 1.01 | 0.0001533 | hypothesis sample | 0 | 313 |
| M2 cores K/4 atomicAdd | 0.477 | 0.475 | 1.01 | 0.000277 | hypothesis sample | 3247 | 0.568 |
| M3 3xTF32 K/4 atomicAdd | 0.334 | 0.330 | 1.05 | 0.0001938 | hypothesis sample | 2109 | 3.18 |
| M2 cores K/16 parts | 0.508 | 0.489 | 1.05 | 0.0002948 | hypothesis sample | 0 | 0.281 |
| M3 3xTF32 K/16 parts | 0.442 | 0.440 | 1.01 | 0.0002568 | hypothesis sample | 0 | 0.885 |
| M3 TF32 K/16 parts | 0.305 | 0.299 | 1.07 | 0.0001771 | hypothesis sample | 0 | 311 |
| M2 cores K/16 atomicAdd | 0.541 | 0.510 | 1.08 | 0.0003138 | hypothesis sample | 17361 | 0.281 |
| M3 3xTF32 K/16 atomicAdd | 0.356 | 0.354 | 1.03 | 0.0002068 | hypothesis sample | 18288 | 0.848 |
| M2 cores K/64 parts | 0.553 | 0.553 | 1.01 | 0.000321 | hypothesis sample | 0 | 0.187 |
| M3 3xTF32 K/64 parts | 0.530 | 0.528 | 1.00 | 0.0003079 | hypothesis sample | 0 | 0.262 |
| M3 TF32 K/64 parts | 0.369 | 0.367 | 1.01 | 0.000214 | hypothesis sample | 0 | 311 |
| M2 cores K/64 atomicAdd | 0.549 | 0.547 | 1.01 | 0.0003186 | hypothesis sample | 27915 | 0.187 |
| M3 3xTF32 K/64 atomicAdd | 0.446 | 0.444 | 1.01 | 0.0002591 | hypothesis sample | 18769 | 0.281 |
| M1 fused | 22.019 | 21.929 | 1.02 | 0.01278 | hypothesis sample | 0 | 66.4 |
| M1t fused, tables | 22.453 | 22.207 | 1.02 | 0.01303 | hypothesis sample | 0 | 0.895 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 1.90 ms (E 71 %); M3 3xTF32 1.75 ms (E 77 %); M3 TF32 1.68 ms (E 80 %); M1 fused + L + F 22.04 ms; M1t fused, tables + L + F 22.48 ms;

#### packing: n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.322 | 0.319 | 1.02 | 0.04778 | slice sample |  |  |
| E coarse | 0.236 | 0.236 | 1.01 | 0.035 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.522 | 0.522 | 1.00 | 0.0097 | pair sample |  |  |
| P power K/4 | 0.084 | 0.082 | 2.05 | 0.00156 | pair sample | 0 | 1.97 |
| P power K/16 | 0.037 | 0.037 | 1.00 | 0.0006847 | pair sample | 0 | 1.96 |
| P power K/64 | 0.041 | 0.041 | 1.00 | 0.0007608 | pair sample | 0 | 1.97 |
| M0 floor | 0.029 | 0.029 | 1.00 | 0.004227 | row sample |  |  |
| F fold | 0.010 | 0.008 | 1.25 | 0.03906 | hypothesis |  |  |
| M2 cores 128x64 | 1.678 | 1.666 | 1.01 | 0.0009742 | hypothesis sample | 0 | 1.98 |
| M3 3xTF32 128x64 | 1.037 | 1.031 | 1.03 | 0.0006021 | hypothesis sample | 0 | 17.2 |
| M3 TF32 128x64 | 0.755 | 0.748 | 1.01 | 0.0004381 | hypothesis sample | 0 | 319 |
| M2 cores K/4 parts | 0.479 | 0.475 | 1.01 | 0.0002782 | hypothesis sample | 0 | 0.967 |
| M3 3xTF32 K/4 parts | 0.346 | 0.336 | 1.08 | 0.0002009 | hypothesis sample | 0 | 4.07 |
| M3 TF32 K/4 parts | 0.264 | 0.262 | 1.02 | 0.0001533 | hypothesis sample | 0 | 309 |
| M2 cores K/4 atomicAdd | 0.475 | 0.471 | 1.01 | 0.0002758 | hypothesis sample | 10286 | 0.967 |
| M3 3xTF32 K/4 atomicAdd | 0.338 | 0.334 | 1.02 | 0.0001961 | hypothesis sample | 6736 | 4.07 |
| M2 cores K/16 parts | 0.512 | 0.487 | 1.05 | 0.0002972 | hypothesis sample | 0 | 0.432 |
| M3 3xTF32 K/16 parts | 0.442 | 0.440 | 1.01 | 0.0002568 | hypothesis sample | 0 | 0.946 |
| M3 TF32 K/16 parts | 0.315 | 0.299 | 1.08 | 0.0001831 | hypothesis sample | 0 | 307 |
| M2 cores K/16 atomicAdd | 0.543 | 0.514 | 1.07 | 0.000315 | hypothesis sample | 41600 | 0.432 |
| M3 3xTF32 K/16 atomicAdd | 0.356 | 0.354 | 1.02 | 0.0002068 | hypothesis sample | 39199 | 0.956 |
| M2 cores K/64 parts | 0.551 | 0.551 | 1.01 | 0.0003198 | hypothesis sample | 0 | 0.157 |
| M3 3xTF32 K/64 parts | 0.530 | 0.528 | 1.02 | 0.0003079 | hypothesis sample | 0 | 0.286 |
| M3 TF32 K/64 parts | 0.369 | 0.367 | 1.02 | 0.000214 | hypothesis sample | 0 | 306 |
| M2 cores K/64 atomicAdd | 0.549 | 0.547 | 1.01 | 0.0003186 | hypothesis sample | 58227 | 0.19 |
| M3 3xTF32 K/64 atomicAdd | 0.446 | 0.444 | 1.01 | 0.0002591 | hypothesis sample | 43567 | 0.286 |
| M1 fused | 4.026 | 4.002 | 1.01 | 0.002337 | hypothesis sample | 0 | 148 |
| M1t fused, tables | 4.618 | 4.592 | 1.01 | 0.002681 | hypothesis sample | 0 | 0.794 |
| M1 fused, coarse | 2.963 | 2.951 | 1.01 | 0.00172 | hypothesis sample | 0 | 3.47e+03 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.87 ms (E 37 %); M3 3xTF32 0.74 ms (E 44 %); M3 TF32 0.66 ms (E 49 %); with E coarse and M3 3xTF32 0.65 ms (E 36 %); M1 fused + L + F 4.05 ms; M1t fused, tables + L + F 4.64 ms;

### Crossings

#### crossing: n=128 N=256 linear c64 I=1 R=5000 T=1 (K = 6572, live hypotheses = 5000)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 1.476 | 1.471 | 1.00 | 0.04491 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.00 | 0.4674 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 2.048 | hypothesis |  |  |
| P power | 0.749 | 0.714 | 1.06 | 0.02278 | pair sample |  |  |
| P power K/4 | 0.547 | 0.543 | 1.02 | 0.01664 | pair sample | 0 | 1.79 |
| P power K/16 | 0.777 | 0.773 | 1.01 | 0.02365 | pair sample | 0 | 1.78 |
| P power K/64 | 0.804 | 0.785 | 1.03 | 0.02446 | pair sample | 0 | 1.81 |
| M0 floor | 0.336 | 0.332 | 1.01 | 0.01022 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.50 | 0.8256 | hypothesis |  |  |
| M2 cores 8x128 | 0.473 | 0.469 | 1.01 | 0.0144 | hypothesis sample | 0 | 1.81 |
| M3 3xTF32 8x128 | 0.451 | 0.449 | 1.01 | 0.01371 | hypothesis sample | 0 | 14.2 |
| M3 TF32 8x128 | 0.649 | 0.643 | 1.01 | 0.01976 | hypothesis sample | 0 | 383 |
| M2 cores K/4 parts | 0.475 | 0.465 | 1.04 | 0.01446 | hypothesis sample | 0 | 0.616 |
| M3 3xTF32 K/4 parts | 0.453 | 0.446 | 1.03 | 0.01377 | hypothesis sample | 0 | 3.21 |
| M3 TF32 K/4 parts | 0.604 | 0.598 | 1.01 | 0.01839 | hypothesis sample | 0 | 374 |
| M2 cores K/4 atomicAdd | 0.479 | 0.471 | 1.03 | 0.01458 | hypothesis sample | 250 | 0.595 |
| M3 3xTF32 K/4 atomicAdd | 0.451 | 0.444 | 1.04 | 0.01371 | hypothesis sample | 308 | 3.26 |
| M2 cores K/16 parts | 0.526 | 0.518 | 1.04 | 0.01602 | hypothesis sample | 0 | 0.222 |
| M3 3xTF32 K/16 parts | 0.530 | 0.526 | 1.02 | 0.01614 | hypothesis sample | 0 | 0.995 |
| M3 TF32 K/16 parts | 0.716 | 0.714 | 1.01 | 0.02178 | hypothesis sample | 0 | 372 |
| M2 cores K/16 atomicAdd | 0.537 | 0.530 | 1.02 | 0.01633 | hypothesis sample | 1120 | 0.249 |
| M3 3xTF32 K/16 atomicAdd | 0.530 | 0.526 | 1.02 | 0.01614 | hypothesis sample | 1118 | 0.945 |
| M2 cores K/64 parts | 0.520 | 0.514 | 1.02 | 0.01583 | hypothesis sample | 0 | 0.127 |
| M3 3xTF32 K/64 parts | 0.518 | 0.514 | 1.02 | 0.01577 | hypothesis sample | 0 | 0.231 |
| M3 TF32 K/64 parts | 0.668 | 0.657 | 1.02 | 0.02032 | hypothesis sample | 0 | 371 |
| M2 cores K/64 atomicAdd | 0.520 | 0.514 | 1.02 | 0.01583 | hypothesis sample | 1861 | 0.153 |
| M3 3xTF32 K/64 atomicAdd | 0.516 | 0.514 | 1.01 | 0.01571 | hypothesis sample | 1905 | 0.244 |
| M1 fused | 2.135 | 2.125 | 1.01 | 0.06497 | hypothesis sample | 0 | 56.7 |
| M1t fused, tables | 2.016 | 2.012 | 1.01 | 0.06136 | hypothesis sample | 0 | 0.289 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 2.52 ms (E 59 %); M3 3xTF32 2.49 ms (E 59 %); M3 TF32 2.65 ms (E 56 %); M1 fused + L + F 2.15 ms; M1t fused, tables + L + F 2.03 ms;

#### crossing: n=128 N=256 linear c64 I=32 R=100 T=200 (K = 6572, live hypotheses = 640000)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.031 | 0.031 | 1.00 | 0.04674 | slice sample |  |  |
| Q image side | 0.018 | 0.016 | 1.13 | 0.01209 | row sample |  |  |
| L live lists | 0.020 | 0.018 | 1.11 | 0.032 | hypothesis |  |  |
| P power | 0.408 | 0.330 | 1.35 | 0.01938 | pair sample |  |  |
| P power K/4 | 0.076 | 0.076 | 1.41 | 0.003603 | pair sample | 0 | 1.5 |
| P power K/16 | 0.025 | 0.025 | 1.00 | 0.001169 | pair sample | 0 | 1.5 |
| P power K/64 | 0.023 | 0.023 | 1.00 | 0.001071 | pair sample | 0 | 1.5 |
| M0 floor | 0.008 | 0.008 | 1.00 | 0.009443 | row sample |  |  |
| F fold | 0.014 | 0.014 | 1.00 | 0.0224 | hypothesis |  |  |
| M2 cores 128x64 | 2.055 | 2.051 | 1.02 | 0.0004886 | hypothesis sample | 0 | 1.5 |
| M3 3xTF32 128x64 | 1.377 | 1.367 | 1.01 | 0.0003274 | hypothesis sample | 0 | 14.4 |
| M3 TF32 128x64 | 1.136 | 1.134 | 1.01 | 0.00027 | hypothesis sample | 0 | 316 |
| M2 cores K/4 parts | 1.625 | 1.619 | 1.01 | 0.0003864 | hypothesis sample | 0 | 0.645 |
| M3 3xTF32 K/4 parts | 1.119 | 1.097 | 1.03 | 0.0002661 | hypothesis sample | 0 | 3.05 |
| M3 TF32 K/4 parts | 0.906 | 0.898 | 1.03 | 0.0002155 | hypothesis sample | 0 | 310 |
| M2 cores K/4 atomicAdd | 1.619 | 1.613 | 1.01 | 0.0003849 | hypothesis sample | 0 | 0.645 |
| M3 3xTF32 K/4 atomicAdd | 1.117 | 1.107 | 1.02 | 0.0002656 | hypothesis sample | 274 | 3.05 |
| M2 cores K/16 parts | 1.431 | 1.424 | 1.01 | 0.0003401 | hypothesis sample | 0 | 0.267 |
| M3 3xTF32 K/16 parts | 1.099 | 1.097 | 1.00 | 0.0002612 | hypothesis sample | 0 | 0.833 |
| M3 TF32 K/16 parts | 0.898 | 0.876 | 1.03 | 0.0002135 | hypothesis sample | 0 | 308 |
| M2 cores K/16 atomicAdd | 1.418 | 1.414 | 1.01 | 0.0003372 | hypothesis sample | 1608 | 0.267 |
| M3 3xTF32 K/16 atomicAdd | 1.080 | 1.076 | 1.01 | 0.0002568 | hypothesis sample | 1084 | 0.845 |
| M2 cores K/64 parts | 1.656 | 1.654 | 1.00 | 0.0003937 | hypothesis sample | 0 | 0.145 |
| M3 3xTF32 K/64 parts | 1.613 | 1.611 | 1.00 | 0.0003834 | hypothesis sample | 0 | 0.267 |
| M3 TF32 K/64 parts | 1.156 | 1.154 | 1.01 | 0.0002749 | hypothesis sample | 0 | 307 |
| M2 cores K/64 atomicAdd | 1.617 | 1.613 | 1.01 | 0.0003844 | hypothesis sample | 761 | 0.183 |
| M3 3xTF32 K/64 atomicAdd | 1.435 | 1.433 | 1.01 | 0.0003411 | hypothesis sample | 3958 | 0.267 |
| M1 fused | 4.258 | 4.248 | 1.00 | 0.001012 | hypothesis sample | 0 | 836 |
| M1t fused, tables | 6.454 | 6.446 | 1.00 | 0.001535 | hypothesis sample | 0 | 2.03 |

The whole, E + Q + L + P + X + F, with P power K/64: M2 cores 1.54 ms (E 2 %); M3 3xTF32 1.21 ms (E 3 %); M3 TF32 1.00 ms (E 3 %); M1 fused + L + F 4.29 ms; M1t fused, tables + L + F 6.49 ms;

#### split: n=256 N=512 linear c64 I=1 R=128 T=9 (K = 26026, live hypotheses = 1152)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.498 | 0.494 | 1.02 | 0.1494 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03148 | row sample |  |  |
| L live lists | 0.008 | 0.008 | 1.00 | 7.111 | hypothesis |  |  |
| P power | 1.930 | 1.922 | 1.01 | 0.5794 | pair sample |  |  |
| P power K/4 | 0.307 | 0.307 | 1.62 | 0.09222 | pair sample | 0 | 1.56 |
| P power K/16 | 0.082 | 0.082 | 1.00 | 0.02459 | pair sample | 0 | 1.56 |
| P power K/64 | 0.029 | 0.027 | 1.23 | 0.008607 | pair sample | 0 | 1.56 |
| M0 floor | 0.016 | 0.016 | 1.00 | 0.00488 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.01 | 3.556 | hypothesis |  |  |
| M2 cores 32x128 | 2.348 | 2.348 | 1.27 | 0.07831 | hypothesis sample | 0 | 1.56 |
| M3 3xTF32 32x128 | 2.297 | 2.293 | 1.00 | 0.07661 | hypothesis sample | 0 | 25.9 |
| M3 TF32 32x128 | 2.164 | 2.156 | 1.00 | 0.07217 | hypothesis sample | 0 | 191 |
| M2 cores K/4 parts | 0.594 | 0.592 | 1.00 | 0.01981 | hypothesis sample | 0 | 0.544 |
| M3 3xTF32 K/4 parts | 0.588 | 0.584 | 1.01 | 0.0196 | hypothesis sample | 0 | 6.16 |
| M3 TF32 K/4 parts | 0.549 | 0.547 | 1.01 | 0.01831 | hypothesis sample | 0 | 173 |
| M2 cores K/4 atomicAdd | 0.596 | 0.594 | 1.00 | 0.01988 | hypothesis sample | 0 | 0.549 |
| M3 3xTF32 K/4 atomicAdd | 0.588 | 0.586 | 1.01 | 0.0196 | hypothesis sample | 138 | 6.16 |
| M2 cores K/16 parts | 0.156 | 0.156 | 1.00 | 0.005191 | hypothesis sample | 0 | 0.212 |
| M3 3xTF32 K/16 parts | 0.158 | 0.156 | 1.01 | 0.00526 | hypothesis sample | 0 | 1.68 |
| M3 TF32 K/16 parts | 0.147 | 0.145 | 1.01 | 0.004918 | hypothesis sample | 0 | 169 |
| M2 cores K/16 atomicAdd | 0.158 | 0.158 | 1.00 | 0.00526 | hypothesis sample | 253 | 0.212 |
| M3 3xTF32 K/16 atomicAdd | 0.156 | 0.156 | 1.01 | 0.005191 | hypothesis sample | 286 | 1.68 |
| M2 cores K/64 parts | 0.047 | 0.045 | 1.05 | 0.001571 | hypothesis sample | 0 | 0.109 |
| M3 3xTF32 K/64 parts | 0.047 | 0.047 | 1.04 | 0.001571 | hypothesis sample | 0 | 0.362 |
| M3 TF32 K/64 parts | 0.045 | 0.043 | 1.05 | 0.001503 | hypothesis sample | 0 | 168 |
| M2 cores K/64 atomicAdd | 0.047 | 0.047 | 1.00 | 0.001571 | hypothesis sample | 455 | 0.129 |
| M3 3xTF32 K/64 atomicAdd | 0.049 | 0.049 | 1.00 | 0.001639 | hypothesis sample | 475 | 0.359 |
| M1 fused | 5.924 | 5.903 | 1.01 | 0.1976 | hypothesis sample | 0 | 169 |
| M1t fused, tables | 5.846 | 5.828 | 1.01 | 0.195 | hypothesis sample | 0 | 0.204 |

The whole, E + Q + L + P + X + F, with P power K/64: M2 cores 0.59 ms (E 84 %); M3 3xTF32 0.59 ms (E 84 %); M3 TF32 0.59 ms (E 84 %); M1 fused + L + F 5.94 ms; M1t fused, tables + L + F 5.86 ms;

### complex128

#### type: n=128 N=256 linear c128 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 2.113 | 2.110 | 1.00 | 0.3139 | slice sample |  |  |
| Q image side | 0.014 | 0.014 | 1.00 | 0.05453 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.14 | 0.05469 | hypothesis |  |  |
| P power | 2.051 | 2.039 | 1.01 | 0.0381 | pair sample |  |  |
| P power K/4 | 0.555 | 0.553 | 1.08 | 0.01031 | pair sample | 0 | 2.02 |
| P power K/16 | 0.307 | 0.303 | 1.03 | 0.005706 | pair sample | 0 | 2.02 |
| P power K/64 | 0.309 | 0.293 | 1.07 | 0.005744 | pair sample | 0 | 1.97 |
| M0 floor | 0.137 | 0.123 | 1.17 | 0.02023 | row sample |  |  |
| F fold | 0.012 | 0.010 | 1.20 | 0.04688 | hypothesis |  |  |
| M2 cores 32x64 | 10.397 | 10.393 | 1.00 | 0.006035 | hypothesis sample | 0 | 2.07 |
| M3d FP64 MMA 32x64 | 11.510 | 11.475 | 1.01 | 0.006681 | hypothesis sample | 0 | 2.07 |
| M2 cores K/4 parts | 8.976 | 8.925 | 1.01 | 0.00521 | hypothesis sample | 0 | 1.7 |
| M2 cores K/4 atomicAdd | 8.954 | 8.921 | 1.01 | 0.005197 | hypothesis sample | 0 | 1.7 |
| M2 cores K/16 parts | 8.026 | 7.950 | 1.01 | 0.004659 | hypothesis sample | 0 | 1.52 |
| M2 cores K/16 atomicAdd | 8.028 | 7.950 | 1.01 | 0.00466 | hypothesis sample | 0 | 1.52 |
| M2 cores K/64 parts | 8.008 | 7.971 | 1.01 | 0.004648 | hypothesis sample | 0 | 1.54 |
| M2 cores K/64 atomicAdd | 8.061 | 7.989 | 1.01 | 0.004679 | hypothesis sample | 0 | 1.54 |
| M1 fused | 60.683 | 60.628 | 1.00 | 0.03522 | hypothesis sample | 0 | 154 |
| M1t fused, tables | 45.038 | 44.713 | 1.01 | 0.02614 | hypothesis sample | 0 | 1.57 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 10.47 ms (E 20 %); M3d FP64 MMA 13.97 ms (E 15 %); M1 fused + L + F 60.71 ms; M1t fused, tables + L + F 45.06 ms;

#### type: n=256 N=512 linear c128 I=8 R=256 T=32 (K = 26026, live hypotheses = 65536)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 2.088 | 2.088 | 1.00 | 0.3134 | slice sample |  |  |
| Q image side | 0.035 | 0.035 | 1.06 | 0.03341 | row sample |  |  |
| L live lists | 0.012 | 0.012 | 1.00 | 0.1875 | hypothesis |  |  |
| P power | 8.002 | 7.995 | 1.01 | 0.1501 | pair sample |  |  |
| P power K/4 | 2.014 | 1.996 | 1.03 | 0.03779 | pair sample | 0 | 3.15 |
| P power K/16 | 0.571 | 0.555 | 1.04 | 0.01072 | pair sample | 0 | 3.15 |
| P power K/64 | 0.336 | 0.332 | 1.02 | 0.006301 | pair sample | 0 | 3.18 |
| M0 floor | 0.127 | 0.121 | 1.07 | 0.01848 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.09375 | hypothesis |  |  |
| M2 cores 32x64 | 23.865 | 23.843 | 1.00 | 0.01399 | hypothesis sample | 0 | 3.2 |
| M3d FP64 MMA 32x64 | 24.617 | 24.605 | 1.00 | 0.01443 | hypothesis sample | 0 | 3.2 |
| M2 cores K/4 parts | 10.079 | 10.069 | 1.00 | 0.005909 | hypothesis sample | 0 | 2.07 |
| M2 cores K/4 atomicAdd | 10.120 | 10.069 | 1.01 | 0.005933 | hypothesis sample | 2859 | 2.07 |
| M2 cores K/16 parts | 8.829 | 8.792 | 1.02 | 0.005176 | hypothesis sample | 0 | 1.58 |
| M2 cores K/16 atomicAdd | 8.837 | 8.808 | 1.01 | 0.005181 | hypothesis sample | 6407 | 1.58 |
| M2 cores K/64 parts | 7.875 | 7.862 | 1.01 | 0.004617 | hypothesis sample | 0 | 1.67 |
| M2 cores K/64 atomicAdd | 7.897 | 7.862 | 1.01 | 0.00463 | hypothesis sample | 10354 | 1.67 |
| M1 fused | 68.324 | 68.251 | 1.00 | 0.04006 | hypothesis sample | 0 | 664 |
| M1t fused, tables | 52.751 | 52.694 | 1.00 | 0.03093 | hypothesis sample | 0 | 1.96 |

The whole, E + Q + L + P + X + F, with P power K/64: M2 cores 10.35 ms (E 20 %); M3d FP64 MMA 27.09 ms (E 8 %); M1 fused + L + F 68.34 ms; M1t fused, tables + L + F 52.77 ms;

### The correlation

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.137 | 0.133 | 1.08 | 0.003238 | hypothesis sample |  |  |
| K2 samples, owner | 0.160 | 0.158 | 1.01 | 0.003769 | hypothesis sample |  |  |
| shells, segments | 0.018 | 0.018 | 1.00 | 0.3506 | image sample |  |  |
| K1 whole | 0.160 | 0.158 | 1.05 | 0.003769 | hypothesis sample | 540 |  |
| K2 whole | 0.174 | 0.174 | 1.01 | 0.004107 | hypothesis sample | 0 |  |
| K3 whole | 0.957 | 0.921 | 1.12 | 0.02259 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.135 | 0.135 | 1.02 | 0.003189 | hypothesis sample |  |  |
| K2 samples, owner | 0.160 | 0.158 | 1.01 | 0.003769 | hypothesis sample |  |  |
| shells, segments | 0.121 | 0.121 | 1.00 | 2.298 | image sample |  |  |
| K1 whole | 0.319 | 0.317 | 1.01 | 0.007538 | hypothesis sample | 56 |  |
| K2 whole | 0.276 | 0.276 | 1.01 | 0.006523 | hypothesis sample | 0 |  |
| K3 whole | 0.974 | 0.945 | 1.06 | 0.02298 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=128 T=32 by-shell (K = 6572, live hypotheses = 32768)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 0.3125 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.324 | 0.305 | 1.07 | 0.001503 | hypothesis sample |  |  |
| K2 samples, owner | 0.532 | 0.532 | 1.00 | 0.002473 | hypothesis sample |  |  |
| shells, segments | 0.018 | 0.018 | 1.00 | 0.3506 | image sample |  |  |
| K1 whole | 0.350 | 0.330 | 1.07 | 0.001626 | hypothesis sample | 557 |  |
| K2 whole | 0.551 | 0.549 | 1.00 | 0.002558 | hypothesis sample | 0 |  |
| K3 whole | 1.875 | 1.867 | 1.01 | 0.008706 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.137 | 0.133 | 1.05 | 0.003238 | hypothesis sample |  |  |
| K2 samples, owner | 0.160 | 0.158 | 1.01 | 0.003769 | hypothesis sample |  |  |
| shells, owner walk | 0.027 | 0.027 | 1.08 | 0.5064 | image sample |  |  |
| K1 whole | 0.164 | 0.160 | 1.05 | 0.003866 | hypothesis sample | 533 |  |
| K2 whole | 0.184 | 0.182 | 1.01 | 0.004349 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.135 | 0.135 | 1.05 | 0.003189 | hypothesis sample |  |  |
| K2 samples, owner | 0.160 | 0.160 | 1.00 | 0.003769 | hypothesis sample |  |  |
| shells, owner walk | 0.039 | 0.037 | 1.05 | 0.7401 | image sample |  |  |
| K1 whole | 0.174 | 0.172 | 1.02 | 0.004107 | hypothesis sample | 60 |  |
| K2 whole | 0.195 | 0.195 | 1.00 | 0.004591 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=128 T=32 (K = 6572, live hypotheses = 32768)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 0.3125 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.326 | 0.324 | 1.02 | 0.001512 | hypothesis sample |  |  |
| K2 samples, owner | 0.532 | 0.532 | 1.00 | 0.002473 | hypothesis sample |  |  |
| shells, owner walk | 0.029 | 0.027 | 1.08 | 0.5453 | image sample |  |  |
| K1 whole | 0.352 | 0.334 | 1.06 | 0.001636 | hypothesis sample | 555 |  |
| K2 whole | 0.559 | 0.557 | 1.00 | 0.002596 | hypothesis sample | 0 |  |

## nvidia-smi before the sweep

```

==============NVSMI LOG==============

Timestamp                                              : Wed Dec 16 15:31:04 2026
Driver Version                                         : 595.99.02
CUDA Version                                           : 13.2

Attached GPUs                                          : 1
GPU 00000000:73:00.0
    Temperature
        GPU Current Temp                               : 35 C
        GPU T.Limit Temp                               : 58 C
        GPU Shutdown T.Limit Temp                      : N/A
        GPU Slowdown T.Limit Temp                      : N/A
        GPU Max Operating T.Limit Temp                 : 0 C
        GPU Target Temperature                         : N/A
        Memory Current Temp                            : N/A
        Memory Max Operating T.Limit Temp              : N/A
    GPU Power Readings
        Average Power Draw                             : 45.63 W
        Instantaneous Power Draw                       : 48.05 W
        Current Power Limit                            : 200.00 W
        Requested Power Limit                          : 200.00 W
        Default Power Limit                            : 200.00 W
        Min Power Limit                                : 150.00 W
        Max Power Limit                                : 200.00 W
    Power Samples
        Duration                                       : 2.36 sec
        Number of Samples                              : 119
        Max                                            : 56.09 W
        Min                                            : 37.78 W
        Avg                                            : 44.65 W
    GPU Memory Power Readings 
        Average Power Draw                             : N/A
        Instantaneous Power Draw                       : N/A
    Module Power Readings
        Average Power Draw                             : N/A
        Instantaneous Power Draw                       : N/A
        Current Power Limit                            : N/A
        Requested Power Limit                          : N/A
        Default Power Limit                            : N/A
        Min Power Limit                                : N/A
        Max Power Limit                                : N/A
    EDPp Multiplier                                    : N/A
    Clocks
        Graphics                                       : 2827 MHz
        SM                                             : 2827 MHz
        Memory                                         : 13365 MHz
        Video                                          : 2377 MHz
    Applications Clocks
        Graphics                                       : Requested functionality has been deprecated
        Memory                                         : Requested functionality has been deprecated
    Default Applications Clocks
        Graphics                                       : Requested functionality has been deprecated
        Memory                                         : Requested functionality has been deprecated
    Deferred Clocks
        Memory                                         : N/A
    Max Clocks
        Graphics                                       : 3090 MHz
        SM                                             : 3090 MHz
        Memory                                         : 14001 MHz
        Video                                          : 3090 MHz
    Max Customer Boost Clocks
        Graphics                                       : N/A
    SM Clock Samples
        Duration                                       : N/A
        Number of Samples                              : N/A
        Max                                            : N/A
        Min                                            : N/A
        Avg                                            : N/A
    Memory Clock Samples
        Duration                                       : N/A
        Number of Samples                              : N/A
        Max                                            : N/A
        Min                                            : N/A
        Avg                                            : N/A
    Clock Policy
        Auto Boost                                     : N/A
        Auto Boost Default                             : N/A

```

## nvidia-smi after the sweep (throttle reasons)

```

==============NVSMI LOG==============

Timestamp                                              : Wed Dec 16 15:35:28 2026
Driver Version                                         : 595.99.02
CUDA Version                                           : 13.2

Attached GPUs                                          : 1
GPU 00000000:73:00.0
    Performance State                                  : P1
    Clocks Event Reasons
        Idle                                           : Not Active
        Applications Clocks Setting                    : Not Active
        SW Power Cap                                   : Not Active
        HW Slowdown                                    : Not Active
            HW Thermal Slowdown                        : Not Active
            HW Power Brake Slowdown                    : Not Active
        Sync Boost                                     : Not Active
        SW Thermal Slowdown                            : Not Active
        Display Clock Setting                          : Not Active
    Clocks Event Reasons Counters
        SW Power Capping                               : 189391381994 us
        Sync Boost                                     : 0 us
        SW Thermal Slowdown                            : 0 us
        HW Thermal Slowdown                            : 0 us
        HW Power Braking                               : 0 us
    Sparse Operation Mode                              : N/A
    Temperature
        GPU Current Temp                               : 77 C
        GPU T.Limit Temp                               : 26 C
        GPU Shutdown T.Limit Temp                      : N/A
        GPU Slowdown T.Limit Temp                      : N/A
        GPU Max Operating T.Limit Temp                 : 0 C
        GPU Target Temperature                         : N/A
        Memory Current Temp                            : N/A
        Memory Max Operating T.Limit Temp              : N/A
    Clocks
        Graphics                                       : 2730 MHz
        SM                                             : 2730 MHz
        Memory                                         : 13365 MHz
        Video                                          : 2332 MHz
    Applications Clocks
        Graphics                                       : Requested functionality has been deprecated
        Memory                                         : Requested functionality has been deprecated
    Default Applications Clocks
        Graphics                                       : Requested functionality has been deprecated
        Memory                                         : Requested functionality has been deprecated
    Deferred Clocks
        Memory                                         : N/A
    Max Clocks
        Graphics                                       : 3090 MHz
        SM                                             : 3090 MHz
        Memory                                         : 14001 MHz
        Video                                          : 3090 MHz
    Max Customer Boost Clocks
        Graphics                                       : N/A
    SM Clock Samples
        Duration                                       : N/A
        Number of Samples                              : N/A
        Max                                            : N/A
        Min                                            : N/A
        Avg                                            : N/A
    Memory Clock Samples
        Duration                                       : N/A
        Number of Samples                              : N/A
        Max                                            : N/A
        Min                                            : N/A
        Avg                                            : N/A
    Clock Policy
        Auto Boost                                     : N/A
        Auto Boost Default                             : N/A

```

## CSV

```csv
group,case,variant,median_ms,best_ms,worst_ms,work,unit,ns_per_unit,differing,error_eps
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","E exact",0.288768,0.28672,0.292864,6.72973e+06,slice sample,0.0429093,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","E coarse",0.219136,0.21504,0.221184,6.72973e+06,slice sample,0.0325624,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","Q image side",0.008192,0.00816,0.008192,262880,row sample,0.0311625,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","P power",0.520192,0.516096,0.52224,5.38378e+07,pair sample,0.0096622,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","P power K/4",0.08192,0.08192,0.167936,5.38378e+07,pair sample,0.00152161,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","P power K/16",0.036864,0.036864,0.036864,5.38378e+07,pair sample,0.000684723,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","P power K/64",0.04096,0.04096,0.04096,5.38378e+07,pair sample,0.000760803,0,1.42179
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M0 floor",0.028672,0.026592,0.028672,6.7823e+06,row sample,0.00422747,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","F fold",0.01024,0.00816,0.01024,262144,hypothesis,0.0390625,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","Q p into scratch",0.016352,0.01632,0.018432,1.68243e+06,row sample,0.00971926,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 8x128",1.16838,1.152,1.17248,1.72281e+09,hypothesis sample,0.000678185,0,1.4099
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128",1.00352,0.997376,1.01069,1.72281e+09,hypothesis sample,0.00058249,0,13.7059
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 8x128",1.0752,1.05882,1.08442,1.72281e+09,hypothesis sample,0.000624097,0,311.944
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 32x128",0.60416,0.595968,0.606208,1.72281e+09,hypothesis sample,0.000350683,0,1.4099
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128",0.622592,0.616448,0.62464,1.72281e+09,hypothesis sample,0.000361382,0,13.7059
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 32x128",0.610304,0.606208,0.612352,1.72281e+09,hypothesis sample,0.000354249,0,311.944
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 64x128",1.05779,1.04653,1.07827,1.72281e+09,hypothesis sample,0.000613992,0,1.4099
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128",1.07827,1.0711,1.08237,1.72281e+09,hypothesis sample,0.00062588,0,13.7059
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 64x128",0.753664,0.749568,0.75776,1.72281e+09,hypothesis sample,0.000437462,0,311.944
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 128x64",1.34656,1.33222,1.3527,1.72281e+09,hypothesis sample,0.000781607,0,1.4099
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 128x64, Q p in scratch",1.74179,1.72749,1.74592,1.72281e+09,hypothesis sample,0.00101102,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",1.38547,1.37933,1.38957,1.72281e+09,hypothesis sample,0.000804193,0,13.7059
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64, Q p in scratch",1.44486,1.43462,1.44691,1.72281e+09,hypothesis sample,0.000838667,0,13.7059
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",1.1008,1.09466,1.10285,1.72281e+09,hypothesis sample,0.000638956,0,311.944
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 128x64, Q p in scratch",1.15405,1.152,1.15814,1.72281e+09,hypothesis sample,0.000669864,0,311.944
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 256x64",1.83194,1.81555,1.83398,1.72281e+09,hypothesis sample,0.00106334,0,1.4099
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64",1.56365,1.54726,1.6087,1.72281e+09,hypothesis sample,0.000907615,0,13.7059
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 256x64",0.917504,0.915456,0.92672,1.72281e+09,hypothesis sample,0.000532562,0,311.944
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores per 64 then double",1.90976,1.89542,1.95482,1.72281e+09,hypothesis sample,0.00110851,0,0.12438
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 64 then double",2.25178,2.24563,2.27226,1.72281e+09,hypothesis sample,0.00130704,0,0.168168
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores per 256 then double",1.67629,1.67219,1.67834,1.72281e+09,hypothesis sample,0.000972996,0,0.263002
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 256 then double",1.664,1.65376,1.66605,1.72281e+09,hypothesis sample,0.000965864,0,0.529466
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores per 1024 then double",1.60256,1.59642,1.60666,1.72281e+09,hypothesis sample,0.000930201,0,0.409313
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 1024 then double",1.51859,1.5104,1.52269,1.72281e+09,hypothesis sample,0.000881462,0,2.02807
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores, double products",26.4591,26.2994,26.6578,1.72281e+09,hypothesis sample,0.0153581,0,0.0763428
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 8x128 K/4 parts",0.956416,0.95232,0.958464,1.72281e+09,hypothesis sample,0.000555149,0,0.628924
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128 K/4 parts",0.876544,0.872448,0.882688,1.72281e+09,hypothesis sample,0.000508787,0,3.45422
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 8x128 K/4 parts",0.862208,0.858112,0.868352,1.72281e+09,hypothesis sample,0.000500466,0,308.317
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 32x128 K/4 parts",0.512,0.503808,0.59392,1.72281e+09,hypothesis sample,0.000297189,0,0.628924
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128 K/4 parts",0.671744,0.661504,0.690176,1.72281e+09,hypothesis sample,0.000389912,0,3.45422
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 32x128 K/4 parts",0.354304,0.350208,0.356352,1.72281e+09,hypothesis sample,0.000205655,0,308.317
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 64x128 K/4 parts",0.432128,0.423936,0.432128,1.72281e+09,hypothesis sample,0.000250827,0,0.628924
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128 K/4 parts",0.374784,0.36864,0.380928,1.72281e+09,hypothesis sample,0.000217542,0,3.45422
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 64x128 K/4 parts",0.26624,0.264192,0.268288,1.72281e+09,hypothesis sample,0.000154538,0,308.317
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 128x64 K/4 parts",0.473088,0.47104,0.473088,1.72281e+09,hypothesis sample,0.000274602,0,0.628924
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64 K/4 parts",0.331776,0.331776,0.344064,1.72281e+09,hypothesis sample,0.000192578,0,3.45422
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 128x64 K/4 parts",0.260096,0.260096,0.264192,1.72281e+09,hypothesis sample,0.000150972,0,308.317
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 256x64 K/4 parts",0.411648,0.407552,0.417792,1.72281e+09,hypothesis sample,0.00023894,0,0.628924
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64 K/4 parts",0.413696,0.411648,0.415744,1.72281e+09,hypothesis sample,0.000240129,0,3.45422
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 256x64 K/4 parts",0.253952,0.251904,0.280576,1.72281e+09,hypothesis sample,0.000147406,0,308.317
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",0.468992,0.466944,0.47104,1.72281e+09,hypothesis sample,0.000272225,5493,0.628924
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",0.331776,0.32768,0.337952,1.72281e+09,hypothesis sample,0.000192578,6589,3.46302
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 8x128 K/16 parts",0.947232,0.943136,0.94928,1.72281e+09,hypothesis sample,0.000549818,0,0.246934
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128 K/16 parts",0.902176,0.89808,0.904224,1.72281e+09,hypothesis sample,0.000523665,0,0.817054
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 8x128 K/16 parts",0.893952,0.887808,0.898048,1.72281e+09,hypothesis sample,0.000518892,0,306.485
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 32x128 K/16 parts",0.487424,0.47104,0.489472,1.72281e+09,hypothesis sample,0.000282924,0,0.246934
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128 K/16 parts",0.520192,0.509952,0.524288,1.72281e+09,hypothesis sample,0.000301944,0,0.817054
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 32x128 K/16 parts",0.366592,0.3584,0.36864,1.72281e+09,hypothesis sample,0.000212787,0,306.485
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 64x128 K/16 parts",0.495616,0.489472,0.50176,1.72281e+09,hypothesis sample,0.000287679,0,0.246934
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128 K/16 parts",0.438272,0.438272,0.452608,1.72281e+09,hypothesis sample,0.000254394,0,0.817054
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 64x128 K/16 parts",0.311296,0.305152,0.325632,1.72281e+09,hypothesis sample,0.000180691,0,306.485
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 128x64 K/16 parts",0.52224,0.516096,0.538624,1.72281e+09,hypothesis sample,0.000303133,0,0.246934
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64 K/16 parts",0.434176,0.434176,0.44032,1.72281e+09,hypothesis sample,0.000252016,0,0.817054
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 128x64 K/16 parts",0.313344,0.292864,0.319488,1.72281e+09,hypothesis sample,0.00018188,0,306.485
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 256x64 K/16 parts",0.489472,0.487424,0.49152,1.72281e+09,hypothesis sample,0.000284113,0,0.246934
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64 K/16 parts",0.505856,0.503808,0.507904,1.72281e+09,hypothesis sample,0.000293623,0,0.817054
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 256x64 K/16 parts",0.339968,0.33792,0.342016,1.72281e+09,hypothesis sample,0.000197333,0,306.485
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",0.503808,0.499712,0.538624,1.72281e+09,hypothesis sample,0.000292434,33728,0.246934
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",0.350208,0.34816,0.356352,1.72281e+09,hypothesis sample,0.000203277,39009,0.860326
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 8x128 K/64 parts",1.03734,1.03734,1.04758,1.72281e+09,hypothesis sample,0.000602123,0,0.143488
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128 K/64 parts",1.00048,0.996384,1.00253,1.72281e+09,hypothesis sample,0.000580726,0,0.21344
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 8x128 K/64 parts",0.990208,0.98608,0.992256,1.72281e+09,hypothesis sample,0.000574763,0,305.969
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 32x128 K/64 parts",0.530464,0.526336,0.53456,1.72281e+09,hypothesis sample,0.000307906,0,0.143488
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128 K/64 parts",0.55504,0.552992,0.559136,1.72281e+09,hypothesis sample,0.000322171,0,0.21344
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 32x128 K/64 parts",0.42192,0.419872,0.423968,1.72281e+09,hypothesis sample,0.000244902,0,305.969
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 64x128 K/64 parts",0.540672,0.536576,0.54272,1.72281e+09,hypothesis sample,0.000313831,0,0.143488
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128 K/64 parts",0.538656,0.534528,0.54272,1.72281e+09,hypothesis sample,0.000312661,0,0.21344
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 64x128 K/64 parts",0.380928,0.37888,0.382976,1.72281e+09,hypothesis sample,0.000221108,0,305.969
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 128x64 K/64 parts",0.567296,0.5632,0.571392,1.72281e+09,hypothesis sample,0.000329285,0,0.143488
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64 K/64 parts",0.52224,0.520192,0.528384,1.72281e+09,hypothesis sample,0.000303133,0,0.21344
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 128x64 K/64 parts",0.362496,0.360448,0.36864,1.72281e+09,hypothesis sample,0.00021041,0,305.969
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 256x64 K/64 parts",0.52224,0.52224,0.524288,1.72281e+09,hypothesis sample,0.000303133,0,0.143488
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64 K/64 parts",0.569344,0.567296,0.569344,1.72281e+09,hypothesis sample,0.000330474,0,0.21344
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 256x64 K/64 parts",0.432128,0.432128,0.434176,1.72281e+09,hypothesis sample,0.000250827,0,305.969
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",0.538624,0.536576,0.540672,1.72281e+09,hypothesis sample,0.000312643,54414,0.160978
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",0.436224,0.436224,0.438272,1.72281e+09,hypothesis sample,0.000253205,39729,0.251973
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M1 fused",3.86867,3.83795,4.14208,1.72281e+09,hypothesis sample,0.00224556,0,163.991
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M1t fused, tables",4.44826,4.43802,4.46874,1.72281e+09,hypothesis sample,0.00258198,0,0.480401
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M1 fused, coarse",2.87437,2.85798,2.8887,1.72281e+09,hypothesis sample,0.00166842,0,3461.46
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","T' materialised",0.016384,0.016352,0.018432,1.68243e+06,row sample,0.00973828,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","cuBLAS sgemm",0.321536,0.31744,0.323584,1.72281e+09,hypothesis sample,0.000186635,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","cuBLAS sgemm, TF32 allowed",0.081952,0.079904,0.096288,1.72281e+09,hypothesis sample,4.75688e-05,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","E exact",4.37453,4.36634,4.38477,2.66506e+07,slice sample,0.164144,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","E coarse",3.29933,3.25632,3.31366,2.66506e+07,slice sample,0.123799,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","Q image side",0.014304,0.014304,0.014336,1.04104e+06,row sample,0.0137401,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","P power",2.08179,2.06541,2.09408,2.13205e+08,pair sample,0.00976427,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","P power K/4",0.661504,0.657408,0.700416,2.13205e+08,pair sample,0.00310267,0,2.12307
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","P power K/16",0.434176,0.415744,0.436224,2.13205e+08,pair sample,0.00203643,0,2.13935
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","P power K/64",0.671744,0.649216,0.671744,2.13205e+08,pair sample,0.0031507,0,2.13392
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M0 floor",0.270336,0.270336,0.272384,2.68588e+07,row sample,0.0100651,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","F fold",0.01024,0.01024,0.01024,262144,hypothesis,0.0390625,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 8x128",4.82301,4.79027,4.86605,6.82256e+09,hypothesis sample,0.000706921,0,2.12849
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128",4.22912,4.20864,4.24755,6.82256e+09,hypothesis sample,0.000619873,0,29.6415
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 8x128",5.06163,5.05037,5.11795,6.82256e+09,hypothesis sample,0.000741896,0,191.385
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 32x128",3.08634,3.08429,3.08634,6.82256e+09,hypothesis sample,0.000452372,0,2.12849
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128",3.2727,3.26246,3.2809,6.82256e+09,hypothesis sample,0.000479689,0,29.6415
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 32x128",3.86662,3.85024,3.87277,6.82256e+09,hypothesis sample,0.000566741,0,191.385
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 64x128",5.67808,5.63712,5.80301,6.82256e+09,hypothesis sample,0.000832251,0,2.12849
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128",5.46099,5.44051,5.49376,6.82256e+09,hypothesis sample,0.000800432,0,29.6415
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 64x128",4.17587,4.16154,4.18816,6.82256e+09,hypothesis sample,0.000612068,0,191.385
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 128x64",7.11782,7.0953,7.14854,6.82256e+09,hypothesis sample,0.00104328,0,2.12849
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",5.67194,5.65555,5.71904,6.82256e+09,hypothesis sample,0.00083135,0,29.6415
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",4.56909,4.54861,4.59366,6.82256e+09,hypothesis sample,0.000669703,0,191.385
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 256x64",7.4752,7.43834,7.53664,6.82256e+09,hypothesis sample,0.00109566,0,2.12849
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64",7.71686,7.71482,7.72915,6.82256e+09,hypothesis sample,0.00113108,0,29.6415
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 256x64",5.15072,5.14048,5.1712,6.82256e+09,hypothesis sample,0.000754954,0,191.385
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores per 64 then double",8.03021,8.01997,8.12442,6.82256e+09,hypothesis sample,0.00117701,0,0.0553717
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 64 then double",8.99482,8.98867,9.0624,6.82256e+09,hypothesis sample,0.00131839,0,0.0969508
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores per 256 then double",6.89869,6.87206,6.93555,6.82256e+09,hypothesis sample,0.00101116,0,0.113654
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 256 then double",6.6857,6.68365,6.71232,6.82256e+09,hypothesis sample,0.00097994,0,0.302938
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores per 1024 then double",6.59968,6.58944,6.62221,6.82256e+09,hypothesis sample,0.000967332,0,0.17303
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 1024 then double",6.13069,6.10611,6.13683,6.82256e+09,hypothesis sample,0.000898591,0,1.14707
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores, double products",104.18,104.11,104.288,6.82256e+09,hypothesis sample,0.0152699,0,0.0275032
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 8x128 K/4 parts",3.91987,3.90963,3.93216,6.82256e+09,hypothesis sample,0.000574546,0,0.66416
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128 K/4 parts",3.55328,3.53894,3.61062,6.82256e+09,hypothesis sample,0.000520813,0,8.47682
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 8x128 K/4 parts",3.51846,3.50618,3.55328,6.82256e+09,hypothesis sample,0.00051571,0,178.831
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 32x128 K/4 parts",2.26406,2.25382,2.2825,6.82256e+09,hypothesis sample,0.00033185,0,0.66416
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128 K/4 parts",2.4791,2.46477,2.59994,6.82256e+09,hypothesis sample,0.000363369,0,8.47682
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 32x128 K/4 parts",1.45715,1.44691,1.46739,6.82256e+09,hypothesis sample,0.000213578,0,178.831
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 64x128 K/4 parts",1.74797,1.73773,1.76435,6.82256e+09,hypothesis sample,0.000256204,0,0.66416
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128 K/4 parts",1.58003,1.56979,1.58822,6.82256e+09,hypothesis sample,0.000231589,0,8.47682
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 64x128 K/4 parts",1.24211,1.23802,1.2503,6.82256e+09,hypothesis sample,0.00018206,0,178.831
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 128x64 K/4 parts",1.9712,1.95888,1.98144,6.82256e+09,hypothesis sample,0.000288924,0,0.66416
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64 K/4 parts",1.58208,1.57594,1.59232,6.82256e+09,hypothesis sample,0.00023189,0,8.47682
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 128x64 K/4 parts",1.28307,1.27693,1.28512,6.82256e+09,hypothesis sample,0.000188063,0,178.831
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 256x64 K/4 parts",2.03469,2.0224,2.04288,6.82256e+09,hypothesis sample,0.000298229,0,0.66416
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64 K/4 parts",2.1207,2.10637,2.13094,6.82256e+09,hypothesis sample,0.000310837,0,8.47682
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 256x64 K/4 parts",1.44282,1.43053,1.44691,6.82256e+09,hypothesis sample,0.000211477,0,178.831
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",1.97325,1.95686,1.98349,6.82256e+09,hypothesis sample,0.000289224,0,0.66416
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",1.57594,1.56774,1.58003,6.82256e+09,hypothesis sample,0.000230989,6981,8.47271
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 8x128 K/16 parts",3.79498,3.78269,3.81133,6.82256e+09,hypothesis sample,0.000556239,0,0.294088
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128 K/16 parts",3.45907,3.44883,3.47136,6.82256e+09,hypothesis sample,0.000507005,0,1.83006
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 8x128 K/16 parts",3.39968,3.38739,3.40787,6.82256e+09,hypothesis sample,0.0004983,0,175.113
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 32x128 K/16 parts",1.77869,1.72541,1.80122,6.82256e+09,hypothesis sample,0.000260707,0,0.294088
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128 K/16 parts",1.98144,1.91795,1.98963,6.82256e+09,hypothesis sample,0.000290425,0,1.83006
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 32x128 K/16 parts",1.29536,1.28922,1.29946,6.82256e+09,hypothesis sample,0.000189864,0,175.113
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 64x128 K/16 parts",1.85446,1.83603,1.87494,6.82256e+09,hypothesis sample,0.000271814,0,0.294088
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128 K/16 parts",1.68858,1.6681,1.70701,6.82256e+09,hypothesis sample,0.000247499,0,1.83006
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 64x128 K/16 parts",1.16019,1.10899,1.17248,6.82256e+09,hypothesis sample,0.000170052,0,175.113
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 128x64 K/16 parts",2.16371,2.05107,2.1801,6.82256e+09,hypothesis sample,0.000317141,0,0.294088
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64 K/16 parts",1.67014,1.6599,1.68038,6.82256e+09,hypothesis sample,0.000244797,0,1.83006
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 128x64 K/16 parts",1.10285,1.09875,1.16019,6.82256e+09,hypothesis sample,0.000161647,0,175.113
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 256x64 K/16 parts",2.04288,2.01216,2.04902,6.82256e+09,hypothesis sample,0.00029943,0,0.294088
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64 K/16 parts",2.14938,2.13709,2.14938,6.82256e+09,hypothesis sample,0.00031504,0,1.83006
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 256x64 K/16 parts",1.45306,1.44896,1.46944,6.82256e+09,hypothesis sample,0.000212978,0,175.113
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",2.16166,2.06541,2.20877,6.82256e+09,hypothesis sample,0.000316841,42595,0.294088
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",1.62918,1.6169,1.63738,6.82256e+09,hypothesis sample,0.000238794,42304,1.8328
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 8x128 K/64 parts",3.84208,3.83184,3.85642,6.82256e+09,hypothesis sample,0.000563143,0,0.138823
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128 K/64 parts",3.57174,3.5615,3.58198,6.82256e+09,hypothesis sample,0.00052352,0,0.416497
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 8x128 K/64 parts",3.49389,3.4816,3.50211,6.82256e+09,hypothesis sample,0.000512108,0,174.063
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 32x128 K/64 parts",1.74186,1.73574,1.75206,6.82256e+09,hypothesis sample,0.000255308,0,0.138823
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128 K/64 parts",1.84835,1.84016,1.8504,6.82256e+09,hypothesis sample,0.000270918,0,0.416497
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 32x128 K/64 parts",1.27491,1.27078,1.28106,6.82256e+09,hypothesis sample,0.000186867,0,174.063
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 64x128 K/64 parts",1.65786,1.64762,1.67011,6.82256e+09,hypothesis sample,0.000242996,0,0.138823
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128 K/64 parts",1.50016,1.49603,1.50835,6.82256e+09,hypothesis sample,0.000219882,0,0.416497
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 64x128 K/64 parts",1.02298,1.01683,1.03322,6.82256e+09,hypothesis sample,0.00014994,0,174.063
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 128x64 K/64 parts",1.79098,1.77869,1.79712,6.82256e+09,hypothesis sample,0.000262508,0,0.138823
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64 K/64 parts",1.45715,1.45306,1.46739,6.82256e+09,hypothesis sample,0.000213578,0,0.416497
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 128x64 K/64 parts",0.992256,0.979968,1.00045,6.82256e+09,hypothesis sample,0.000145437,0,174.063
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 256x64 K/64 parts",1.63942,1.62918,1.64557,6.82256e+09,hypothesis sample,0.000240295,0,0.138823
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64 K/64 parts",1.67219,1.664,1.67629,6.82256e+09,hypothesis sample,0.000245097,0,0.416497
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 256x64 K/64 parts",1.18886,1.18067,1.19296,6.82256e+09,hypothesis sample,0.000174255,0,174.063
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",1.79302,1.7705,1.80531,6.82256e+09,hypothesis sample,0.000262808,44158,0.138823
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",1.4121,1.40186,1.41619,6.82256e+09,hypothesis sample,0.000206975,15463,0.436555
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M1 fused",32.7434,32.1608,33.0977,6.82256e+09,hypothesis sample,0.00479929,0,738.8
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M1t fused, tables",36.0438,35.9352,37.0606,6.82256e+09,hypothesis sample,0.00528303,0,0.733126
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M1 fused, coarse",22.2444,22.0099,22.5393,6.82256e+09,hypothesis sample,0.00326041,0,1863.14
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","E exact",0.147456,0.14544,0.147488,6.72973e+06,slice sample,0.0219111,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","P power",0.45056,0.428032,0.475136,5.38378e+07,pair sample,0.00836884,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","P power K/4",0.08192,0.08192,0.118784,5.38378e+07,pair sample,0.00152161,0,1.6235
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","P power K/16",0.036864,0.036864,0.036864,5.38378e+07,pair sample,0.000684723,0,1.6235
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","P power K/64",0.04096,0.04096,0.04096,5.38378e+07,pair sample,0.000760803,0,1.6235
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M0 floor",0.028672,0.026592,0.028672,6.7823e+06,row sample,0.00422747,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","F fold",0.01024,0.00816,0.01024,262144,hypothesis,0.0390625,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores 128x64",1.64762,1.44691,1.68448,1.72281e+09,hypothesis sample,0.000956354,0,1.6235
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",1.02912,1.02093,1.03117,1.72281e+09,hypothesis sample,0.00059735,0,13.9386
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",0.749568,0.743424,0.749568,1.72281e+09,hypothesis sample,0.000435084,0,294.878
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores K/4 parts",0.473088,0.473088,0.475136,1.72281e+09,hypothesis sample,0.000274602,0,0.615299
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 parts",0.331776,0.32768,0.33792,1.72281e+09,hypothesis sample,0.000192578,0,3.15552
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 TF32 K/4 parts",0.262144,0.260096,0.264192,1.72281e+09,hypothesis sample,0.000152161,0,283.829
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",0.47104,0.47104,0.475136,1.72281e+09,hypothesis sample,0.000273414,4549,0.615299
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",0.331776,0.32768,0.335872,1.72281e+09,hypothesis sample,0.000192578,4414,3.15552
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores K/16 parts",0.50176,0.497664,0.505856,1.72281e+09,hypothesis sample,0.000291245,0,0.251492
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 parts",0.442368,0.436224,0.444416,1.72281e+09,hypothesis sample,0.000256771,0,0.833432
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 TF32 K/16 parts",0.301056,0.294912,0.303104,1.72281e+09,hypothesis sample,0.000174747,0,281.909
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",0.530432,0.505856,0.538624,1.72281e+09,hypothesis sample,0.000307888,24084,0.251492
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",0.352256,0.350208,0.354304,1.72281e+09,hypothesis sample,0.000204466,21667,0.8135
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores K/64 parts",0.548864,0.544768,0.550912,1.72281e+09,hypothesis sample,0.000318586,0,0.147173
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 parts",0.526336,0.526336,0.526368,1.72281e+09,hypothesis sample,0.00030551,0,0.242115
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 TF32 K/64 parts",0.366592,0.366592,0.370688,1.72281e+09,hypothesis sample,0.000212787,0,281.357
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",0.544768,0.54272,0.548864,1.72281e+09,hypothesis sample,0.000316209,39020,0.2097
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",0.44032,0.438272,0.442368,1.72281e+09,hypothesis sample,0.000255582,25845,0.239796
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M1 fused",2.67981,2.66138,2.71667,1.72281e+09,hypothesis sample,0.00155549,0,98.7073
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M1t fused, tables",3.15187,3.13754,3.16208,1.72281e+09,hypothesis sample,0.00182949,0,0.727052
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","E exact",0.288768,0.288768,0.290816,6.76557e+06,slice sample,0.042682,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","Q image side",0.008192,0.008192,0.008192,264280,row sample,0.0309974,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","P power",0.524288,0.52224,0.526336,5.41245e+07,pair sample,0.0096867,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","P power K/4",0.083968,0.083968,0.169984,5.41245e+07,pair sample,0.00155138,0,2.07286
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","P power K/16",0.036864,0.036864,0.043008,5.41245e+07,pair sample,0.000681096,0,2.07286
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","P power K/64",0.04096,0.038912,0.04096,5.41245e+07,pair sample,0.000756773,0,2.07286
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M0 floor",0.028672,0.026624,0.028672,6.81842e+06,row sample,0.00420508,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","F fold",0.01024,0.008192,0.01024,262144,hypothesis,0.0390625,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores 128x64",1.65379,1.44691,1.68243,1.73199e+09,hypothesis sample,0.000954853,0,2.07286
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",1.03526,1.03526,1.03731,1.73199e+09,hypothesis sample,0.000597733,0,13.8374
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",0.753664,0.751616,0.753664,1.73199e+09,hypothesis sample,0.000435145,0,315.424
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores K/4 parts",0.475136,0.473088,0.475136,1.73199e+09,hypothesis sample,0.00027433,0,0.986999
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 parts",0.331776,0.329728,0.356352,1.73199e+09,hypothesis sample,0.000191558,0,3.06892
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 TF32 K/4 parts",0.260096,0.260096,0.264192,1.73199e+09,hypothesis sample,0.000150172,0,308.8
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",0.473088,0.473088,0.473088,1.73199e+09,hypothesis sample,0.000273148,5803,0.986999
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",0.331776,0.32768,0.333824,1.73199e+09,hypothesis sample,0.000191558,4182,3.06892
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores K/16 parts",0.495616,0.479232,0.497664,1.73199e+09,hypothesis sample,0.000286155,0,0.263329
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 parts",0.432128,0.428032,0.434176,1.73199e+09,hypothesis sample,0.000249499,0,0.888269
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 TF32 K/16 parts",0.301056,0.290816,0.31744,1.73199e+09,hypothesis sample,0.000173821,0,307.038
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",0.52224,0.499712,0.536576,1.73199e+09,hypothesis sample,0.000301527,43728,0.281049
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",0.350208,0.350208,0.352256,1.73199e+09,hypothesis sample,0.0002022,23803,0.840561
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores K/64 parts",0.546816,0.54272,0.548864,1.73199e+09,hypothesis sample,0.000315716,0,0.140096
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 parts",0.52224,0.52224,0.524288,1.73199e+09,hypothesis sample,0.000301527,0,0.248802
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 TF32 K/64 parts",0.366592,0.364544,0.36864,1.73199e+09,hypothesis sample,0.00021166,0,306.913
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",0.540672,0.540672,0.54272,1.73199e+09,hypothesis sample,0.000312169,57396,0.152683
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",0.438272,0.436224,0.438272,1.73199e+09,hypothesis sample,0.000253046,37035,0.2663
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M1 fused",3.90554,3.8871,3.91373,1.73199e+09,hypothesis sample,0.00225495,0,151.32
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M1t fused, tables",4.47693,4.47283,4.49946,1.73199e+09,hypothesis sample,0.00258485,0,0.596358
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","E exact",6.64474,6.40102,6.69184,2.66506e+07,slice sample,0.249328,-1,-1
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","Q image side",0.014336,0.014304,0.014336,1.04104e+06,row sample,0.0137708,-1,-1
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","L live lists",0.014336,0.014304,0.014336,262144,hypothesis,0.0546875,-1,-1
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","P power",2.07974,2.0695,2.08384,2.13205e+08,pair sample,0.00975467,-1,-1
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","P power K/4",0.661504,0.659456,0.698368,2.13205e+08,pair sample,0.00310267,0,1.28058
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","P power K/16",0.432128,0.415744,0.436224,2.13205e+08,pair sample,0.00202682,0,1.25629
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","P power K/64",0.671744,0.653312,0.673792,2.13205e+08,pair sample,0.0031507,0,1.28058
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M0 floor",0.270336,0.268288,0.272384,2.68588e+07,row sample,0.0100651,-1,-1
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","F fold",0.01024,0.008192,0.01024,262144,hypothesis,0.0390625,-1,-1
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M2 cores 128x64",7.05229,7.05024,7.10758,6.82256e+09,hypothesis sample,0.00103367,0,1.24708
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 128x64",5.67603,5.67398,5.68013,6.82256e+09,hypothesis sample,0.000831951,0,26.8184
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M3 TF32 128x64",4.56909,4.56294,4.57114,6.82256e+09,hypothesis sample,0.000669703,0,185.847
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/4 parts",1.96096,1.95482,1.97939,6.82256e+09,hypothesis sample,0.000287423,0,0.906739
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/4 parts",1.58208,1.58003,1.59027,6.82256e+09,hypothesis sample,0.00023189,0,7.50164
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M3 TF32 K/4 parts",1.27693,1.27078,1.28512,6.82256e+09,hypothesis sample,0.000187163,0,174.706
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",1.98144,1.9753,1.99782,6.82256e+09,hypothesis sample,0.000290425,0,0.906739
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",1.57798,1.57184,1.58413,6.82256e+09,hypothesis sample,0.000231289,4538,7.50164
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/16 parts",2.12275,2.09613,2.16166,6.82256e+09,hypothesis sample,0.000311137,0,0.252884
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/16 parts",1.67219,1.66605,1.68038,6.82256e+09,hypothesis sample,0.000245097,0,1.73004
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M3 TF32 K/16 parts",1.11104,1.10285,1.1561,6.82256e+09,hypothesis sample,0.000162848,0,171.508
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",2.13299,2.07974,2.18419,6.82256e+09,hypothesis sample,0.000312638,30387,0.252884
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",1.63738,1.62918,1.64352,6.82256e+09,hypothesis sample,0.000239994,19441,1.73004
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/64 parts",1.80122,1.78688,1.80941,6.82256e+09,hypothesis sample,0.000264009,0,0.145308
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/64 parts",1.46534,1.45306,1.46739,6.82256e+09,hypothesis sample,0.000214779,0,0.416805
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M3 TF32 K/64 parts",0.994304,0.982016,1.0025,6.82256e+09,hypothesis sample,0.000145738,0,170.222
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",1.79302,1.78074,1.80326,6.82256e+09,hypothesis sample,0.000262808,21803,0.145308
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",1.41619,1.4121,1.42234,6.82256e+09,hypothesis sample,0.000207575,10113,0.438174
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M1 fused",95.0692,93.609,96.8929,6.82256e+09,hypothesis sample,0.0139345,0,358.414
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M1t fused, tables",122.194,118.853,125.18,6.82256e+09,hypothesis sample,0.0179103,0,0.939996
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","E exact",8.05683,8.01997,8.11421,2.66506e+07,slice sample,0.302313,-1,-1
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","Q image side",0.014336,0.012256,0.014336,1.04104e+06,row sample,0.0137708,-1,-1
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","P power",2.0777,2.06336,2.08998,2.13205e+08,pair sample,0.00974506,-1,-1
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","P power K/4",0.663552,0.659456,0.694272,2.13205e+08,pair sample,0.00311227,0,1.25574
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","P power K/16",0.432128,0.413696,0.436224,2.13205e+08,pair sample,0.00202682,0,1.25574
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","P power K/64",0.671744,0.651264,0.673792,2.13205e+08,pair sample,0.0031507,0,1.26763
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M0 floor",0.270336,0.268288,0.272384,2.68588e+07,row sample,0.0100651,-1,-1
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","F fold",0.01024,0.008192,0.01024,262144,hypothesis,0.0390625,-1,-1
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M2 cores 128x64",7.05229,7.04819,7.16083,6.82256e+09,hypothesis sample,0.00103367,0,1.25574
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 128x64",5.67603,5.66989,5.71699,6.82256e+09,hypothesis sample,0.000831951,0,31.9471
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M3 TF32 128x64",4.57114,4.5609,4.57318,6.82256e+09,hypothesis sample,0.000670003,0,192.943
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M2 cores K/4 parts",1.96301,1.95686,1.97734,6.82256e+09,hypothesis sample,0.000287723,0,0.624742
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/4 parts",1.58208,1.57594,1.60461,6.82256e+09,hypothesis sample,0.00023189,0,6.74034
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M3 TF32 K/4 parts",1.27693,1.27283,1.28922,6.82256e+09,hypothesis sample,0.000187163,0,173.191
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",1.9753,1.96301,1.98144,6.82256e+09,hypothesis sample,0.000289524,0,0.624742
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",1.57594,1.56774,1.58413,6.82256e+09,hypothesis sample,0.000230989,3336,6.75808
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M2 cores K/16 parts",2.10842,2.08179,2.1719,6.82256e+09,hypothesis sample,0.000309036,0,0.295426
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/16 parts",1.67424,1.664,1.68858,6.82256e+09,hypothesis sample,0.000245398,0,1.77205
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M3 TF32 K/16 parts",1.10694,1.09875,1.15405,6.82256e+09,hypothesis sample,0.000162248,0,170.266
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",2.13914,2.08384,2.176,6.82256e+09,hypothesis sample,0.000313539,21404,0.295426
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",1.64352,1.62509,1.65581,6.82256e+09,hypothesis sample,0.000240895,13588,1.77205
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M2 cores K/64 parts",1.80122,1.79507,1.80941,6.82256e+09,hypothesis sample,0.000264009,0,0.13588
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/64 parts",1.46534,1.46125,1.46739,6.82256e+09,hypothesis sample,0.000214779,0,0.435181
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M3 TF32 K/64 parts",0.9984,0.984064,1.01274,6.82256e+09,hypothesis sample,0.000146338,0,169.118
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",1.78893,1.77664,1.81146,6.82256e+09,hypothesis sample,0.000262208,18495,0.149252
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",1.41414,1.4121,1.42234,6.82256e+09,hypothesis sample,0.000207275,5820,0.435181
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M1 fused",124.959,123.235,127.395,6.82256e+09,hypothesis sample,0.0183155,0,235.55
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M1t fused, tables",126.585,122.487,128.298,6.82256e+09,hypothesis sample,0.0185539,0,0.97827
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","E exact",0.02048,0.0184,0.02048,399360,slice sample,0.051282,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","Q image side",0.006144,0.006144,0.006144,15600,row sample,0.393846,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","P power",0.022528,0.022528,0.022528,3.19488e+06,pair sample,0.00705128,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","P power K/4",0.012288,0.01024,0.012288,3.19488e+06,pair sample,0.00384615,0,1.28449
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","P power K/16",0.01024,0.008224,0.01024,3.19488e+06,pair sample,0.00320513,0,1.28449
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","P power K/64",0.014336,0.014336,0.014336,3.19488e+06,pair sample,0.00448718,0,1.28896
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M0 floor",0.006144,0.006144,0.006144,402480,row sample,0.0152654,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","F fold",0.008192,0.008192,0.008192,262144,hypothesis,0.03125,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores 128x64",0.1024,0.100352,0.1024,1.02236e+08,hypothesis sample,0.0010016,0,1.24927
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 128x64",0.096256,0.096256,0.096256,1.02236e+08,hypothesis sample,0.000941506,0,3.22129
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 TF32 128x64",0.075776,0.075776,0.075776,1.02236e+08,hypothesis sample,0.000741186,0,1142.59
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores K/4 parts",0.045056,0.045056,0.045056,1.02236e+08,hypothesis sample,0.000440705,0,0.601754
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 K/4 parts",0.043008,0.04096,0.043008,1.02236e+08,hypothesis sample,0.000420673,0,0.971668
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 TF32 K/4 parts",0.036864,0.036864,0.036864,1.02236e+08,hypothesis sample,0.000360577,0,1140.37
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores K/4 atomicAdd",0.043008,0.043008,0.043008,1.02236e+08,hypothesis sample,0.000420673,3069,0.584837
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 K/4 atomicAdd",0.04096,0.038912,0.04096,1.02236e+08,hypothesis sample,0.000400641,769,0.971668
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores K/16 parts",0.067584,0.065536,0.069632,1.02236e+08,hypothesis sample,0.000661058,0,0.487352
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 K/16 parts",0.075776,0.073728,0.079872,1.02236e+08,hypothesis sample,0.000741186,0,0.563485
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 TF32 K/16 parts",0.059392,0.055296,0.063488,1.02236e+08,hypothesis sample,0.00058093,0,1140.09
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores K/16 atomicAdd",0.063488,0.063456,0.063488,1.02236e+08,hypothesis sample,0.000620994,27211,0.509581
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 K/16 atomicAdd",0.073728,0.069632,0.073728,1.02236e+08,hypothesis sample,0.000721154,23755,0.567689
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores K/64 parts",0.149504,0.147456,0.151552,1.02236e+08,hypothesis sample,0.00146234,0,0.492013
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 K/64 parts",0.223232,0.221184,0.223232,1.02236e+08,hypothesis sample,0.00218349,0,0.529851
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 TF32 K/64 parts",0.167936,0.167936,0.169984,1.02236e+08,hypothesis sample,0.00164263,0,1140.02
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores K/64 atomicAdd",0.135168,0.135168,0.135168,1.02236e+08,hypothesis sample,0.00132212,9907,0.454773
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 K/64 atomicAdd",0.186368,0.186368,0.188416,1.02236e+08,hypothesis sample,0.00182292,10065,0.567689
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M1 fused",0.233472,0.231424,0.237568,1.02236e+08,hypothesis sample,0.00228365,0,15.6016
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M1t fused, tables",0.284672,0.280576,0.28672,1.02236e+08,hypothesis sample,0.00278446,0,0.410402
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","E exact",0.07168,0.07168,0.07168,1.72954e+06,slice sample,0.0414446,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","Q image side",0.006144,0.006144,0.006144,67560,row sample,0.0909414,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","P power",0.083968,0.08192,0.083968,1.38363e+07,pair sample,0.00606868,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","P power K/4",0.026624,0.024576,0.026624,1.38363e+07,pair sample,0.00192422,0,1.31002
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","P power K/16",0.014336,0.014336,0.016384,1.38363e+07,pair sample,0.00103612,0,1.25834
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","P power K/64",0.018432,0.018432,0.018432,1.38363e+07,pair sample,0.00133215,0,1.25834
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M0 floor",0.01024,0.010176,0.01024,1.74305e+06,row sample,0.00587477,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","F fold",0.008192,0.008192,0.008192,262144,hypothesis,0.03125,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores 128x64",0.360448,0.3584,0.360448,4.42761e+08,hypothesis sample,0.000814091,0,1.31002
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 128x64",0.290816,0.290816,0.290816,4.42761e+08,hypothesis sample,0.000656824,0,7.37489
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 TF32 128x64",0.21504,0.21504,0.217088,4.42761e+08,hypothesis sample,0.000485679,0,623.743
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores K/4 parts",0.139264,0.139232,0.139264,4.42761e+08,hypothesis sample,0.000314535,0,0.557894
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 K/4 parts",0.1024,0.100352,0.102432,4.42761e+08,hypothesis sample,0.000231276,0,1.67356
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 TF32 K/4 parts",0.086016,0.086016,0.086016,4.42761e+08,hypothesis sample,0.000194272,0,619.537
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores K/4 atomicAdd",0.135168,0.135168,0.135168,4.42761e+08,hypothesis sample,0.000305284,384,0.557894
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 K/4 atomicAdd",0.100352,0.098304,0.100384,4.42761e+08,hypothesis sample,0.00022665,5980,1.6468
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores K/16 parts",0.159744,0.155648,0.161792,4.42761e+08,hypothesis sample,0.00036079,0,0.258916
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 K/16 parts",0.13312,0.13312,0.135168,4.42761e+08,hypothesis sample,0.000300659,0,0.497037
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 TF32 K/16 parts",0.104448,0.1024,0.110592,4.42761e+08,hypothesis sample,0.000235901,0,618.467
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores K/16 atomicAdd",0.1536,0.1536,0.155648,4.42761e+08,hypothesis sample,0.000346914,24611,0.269388
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 K/16 atomicAdd",0.129024,0.129024,0.129024,4.42761e+08,hypothesis sample,0.000291408,14507,0.483633
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores K/64 parts",0.233472,0.231424,0.23552,4.42761e+08,hypothesis sample,0.000527309,0,0.182681
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 K/64 parts",0.288768,0.284672,0.290784,4.42761e+08,hypothesis sample,0.000652198,0,0.217232
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 TF32 K/64 parts",0.212992,0.210944,0.21504,4.42761e+08,hypothesis sample,0.000481054,0,618.135
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores K/64 atomicAdd",0.219136,0.219136,0.219136,4.42761e+08,hypothesis sample,0.00049493,63749,0.262252
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 K/64 atomicAdd",0.239616,0.239616,0.241664,4.42761e+08,hypothesis sample,0.000541186,52214,0.279131
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M1 fused",1.00659,1.00045,1.01274,4.42761e+08,hypothesis sample,0.00227344,0,43.008
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M1t fused, tables",1.18477,1.18067,1.19091,4.42761e+08,hypothesis sample,0.00267586,0,0.455593
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","E exact",0.290816,0.288768,0.290816,6.72973e+06,slice sample,0.0432136,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","Q image side",0.008192,0.006144,0.008192,216876,row sample,0.0377727,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","L live lists",0.012288,0.01024,0.012288,32768,hypothesis,0.375,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","P power",0.52224,0.516096,0.52224,6.72973e+06,pair sample,0.0776019,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","P power K/4",0.08192,0.08192,0.16384,6.72973e+06,pair sample,0.0121729,0,1.37877
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","P power K/16",0.036864,0.036864,0.036864,6.72973e+06,pair sample,0.00547778,0,1.33264
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","P power K/64",0.038912,0.038912,0.04096,6.72973e+06,pair sample,0.00578211,0,1.33264
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M0 floor",0.026624,0.026592,0.028672,6.7363e+06,row sample,0.00395232,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","F fold",0.004096,0.004096,0.006144,32768,hypothesis,0.125,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores 32x128",0.630784,0.600064,0.785408,2.15351e+08,hypothesis sample,0.00292909,0,1.37877
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 32x128",0.620544,0.618496,0.62464,2.15351e+08,hypothesis sample,0.00288154,0,13.835
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 TF32 32x128",0.610304,0.606208,0.612352,2.15351e+08,hypothesis sample,0.00283399,0,335.724
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/4 parts",0.157696,0.157696,0.159744,2.15351e+08,hypothesis sample,0.000732273,0,0.597043
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/4 parts",0.165888,0.16384,0.165888,2.15351e+08,hypothesis sample,0.000770313,0,3.53882
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 TF32 K/4 parts",0.16384,0.16384,0.165888,2.15351e+08,hypothesis sample,0.000760803,0,327.756
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/4 atomicAdd",0.159744,0.157696,0.159744,2.15351e+08,hypothesis sample,0.000741783,1348,0.597043
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",0.165888,0.165888,0.165888,2.15351e+08,hypothesis sample,0.000770313,1846,3.53882
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/16 parts",0.073728,0.073728,0.075776,2.15351e+08,hypothesis sample,0.000342362,0,0.293276
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/16 parts",0.07376,0.07168,0.131072,2.15351e+08,hypothesis sample,0.00034251,0,0.758751
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 TF32 K/16 parts",0.063488,0.06144,0.063488,2.15351e+08,hypothesis sample,0.000294811,0,325.686
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/16 atomicAdd",0.07376,0.073728,0.075808,2.15351e+08,hypothesis sample,0.00034251,7373,0.312355
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",0.073728,0.071648,0.075808,2.15351e+08,hypothesis sample,0.000342362,6720,0.758751
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/64 parts",0.084,0.077856,0.088096,2.15351e+08,hypothesis sample,0.00039006,0,0.14336
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/64 parts",0.086048,0.081952,0.098336,2.15351e+08,hypothesis sample,0.00039957,0,0.217459
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 TF32 K/64 parts",0.063488,0.063488,0.065536,2.15351e+08,hypothesis sample,0.000294811,0,325.186
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/64 atomicAdd",0.084,0.077856,0.086048,2.15351e+08,hypothesis sample,0.00039006,13553,0.175694
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",0.08192,0.077856,0.084,2.15351e+08,hypothesis sample,0.000380402,12926,0.242409
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M1 fused",1.60256,1.59846,1.61075,2.15351e+08,hypothesis sample,0.00744161,0,179.13
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M1t fused, tables",1.6681,1.66195,1.67219,2.15351e+08,hypothesis sample,0.00774593,0,0.624368
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","E exact",0.290816,0.290816,0.292864,6.72973e+06,slice sample,0.0432136,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","Q image side",0.01024,0.01024,0.01024,420608,row sample,0.0243457,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","L live lists",0.02048,0.02048,0.022528,1.04858e+06,hypothesis,0.0195312,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","P power",0.520192,0.518144,0.526336,2.15351e+08,pair sample,0.00241555,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","P power K/4",0.126976,0.126976,0.176128,2.15351e+08,pair sample,0.000589623,0,1.75546
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","P power K/16",0.135168,0.13312,0.135168,2.15351e+08,pair sample,0.000627663,0,1.80037
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","P power K/64",0.13312,0.131072,0.135168,2.15351e+08,pair sample,0.000618153,0,1.80037
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M0 floor",0.036864,0.028672,0.038912,6.94003e+06,row sample,0.00531179,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","F fold",0.024576,0.022528,0.024576,1.04858e+06,hypothesis,0.0234375,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores 128x64",1.89338,1.89133,1.89747,6.89124e+09,hypothesis sample,0.000274751,0,1.75546
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 128x64",1.27693,1.26669,1.34246,6.89124e+09,hypothesis sample,0.000185297,0,16.189
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 TF32 128x64",0.992256,0.990208,1.04141,6.89124e+09,hypothesis sample,0.000143988,0,387.411
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores K/4 parts",1.90771,1.83194,1.94048,6.89124e+09,hypothesis sample,0.000276831,0,0.797887
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 K/4 parts",1.39571,1.38957,1.39776,6.89124e+09,hypothesis sample,0.000202534,0,4.27531
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 TF32 K/4 parts",0.969728,0.965632,1.03936,6.89124e+09,hypothesis sample,0.000140719,0,374.059
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores K/4 atomicAdd",1.97939,1.9671,1.99782,6.89124e+09,hypothesis sample,0.000287233,0,0.786459
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",1.3056,1.28512,1.33837,6.89124e+09,hypothesis sample,0.000189458,0,4.26402
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores K/16 parts",1.7193,1.71315,1.72749,6.89124e+09,hypothesis sample,0.00024949,0,0.26593
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 K/16 parts",1.37728,1.37114,1.37933,6.89124e+09,hypothesis sample,0.000199859,0,0.774513
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 TF32 K/16 parts",0.908288,0.904192,0.912384,6.89124e+09,hypothesis sample,0.000131803,0,372.189
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores K/16 atomicAdd",1.72954,1.72544,1.73363,6.89124e+09,hypothesis sample,0.000250976,3897,0.26593
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",1.23802,1.23597,1.26054,6.89124e+09,hypothesis sample,0.000179651,0,0.801752
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores K/64 parts",2.05107,2.04493,2.05312,6.89124e+09,hypothesis sample,0.000297635,0,0.139014
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 K/64 parts",1.88726,1.88518,1.89133,6.89124e+09,hypothesis sample,0.000273864,0,0.275514
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 TF32 K/64 parts",1.2544,1.2503,1.26054,6.89124e+09,hypothesis sample,0.000182028,0,371.7
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores K/64 atomicAdd",1.97939,1.97734,1.98144,6.89124e+09,hypothesis sample,0.000287233,2687,0.162598
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",1.69472,1.69062,1.71725,6.89124e+09,hypothesis sample,0.000245924,0,0.275514
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M1 fused",13.6735,13.6038,13.7349,6.89124e+09,hypothesis sample,0.00198418,0,182.733
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M1t fused, tables",15.4583,15.3917,15.5361,6.89124e+09,hypothesis sample,0.00224318,0,0.570808
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","E exact",0.030688,0.030688,0.03072,657200,slice sample,0.0466951,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","Q image side",0.006144,0.006112,0.00816,262880,row sample,0.0233719,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","L live lists",0.01024,0.01024,0.01024,25600,hypothesis,0.4,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","P power",0.292864,0.288768,0.425984,5.2576e+06,pair sample,0.055703,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","P power K/4",0.075776,0.075776,0.08192,5.2576e+06,pair sample,0.0144127,0,1.49738
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","P power K/16",0.024576,0.024544,0.024576,5.2576e+06,pair sample,0.00467438,0,1.53099
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","P power K/64",0.014336,0.014336,0.014336,5.2576e+06,pair sample,0.00272672,0,1.53099
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M0 floor",0.006144,0.006112,0.008192,709776,row sample,0.00865625,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","F fold",0.004096,0.004096,0.004096,25600,hypothesis,0.16,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores 128x64",1.34861,1.34861,1.35066,1.68243e+08,hypothesis sample,0.00801582,0,1.48585
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 128x64",1.03117,1.03114,1.03322,1.68243e+08,hypothesis sample,0.00612903,0,13.4155
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 TF32 128x64",0.750592,0.750592,0.750592,1.68243e+08,hypothesis sample,0.00446135,0,354.974
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/4 parts",0.350208,0.34816,0.350208,1.68243e+08,hypothesis sample,0.00208156,0,0.634103
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/4 parts",0.272384,0.272384,0.272384,1.68243e+08,hypothesis sample,0.00161899,0,3.46236
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 TF32 K/4 parts",0.200704,0.200704,0.200704,1.68243e+08,hypothesis sample,0.00119294,0,345.07
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/4 atomicAdd",0.350208,0.34816,0.350208,1.68243e+08,hypothesis sample,0.00208156,1400,0.634103
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/4 atomicAdd",0.272384,0.272384,0.272384,1.68243e+08,hypothesis sample,0.00161899,627,3.46236
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/16 parts",0.098304,0.098304,0.098304,1.68243e+08,hypothesis sample,0.000584297,0,0.242673
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/16 parts",0.079872,0.079872,0.079872,1.68243e+08,hypothesis sample,0.000474741,0,0.862892
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 TF32 K/16 parts",0.063488,0.06144,0.063488,1.68243e+08,hypothesis sample,0.000377358,0,342.664
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/16 atomicAdd",0.098304,0.098304,0.098304,1.68243e+08,hypothesis sample,0.000584297,2586,0.242673
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/16 atomicAdd",0.079872,0.079872,0.079872,1.68243e+08,hypothesis sample,0.000474741,3053,0.821396
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/64 parts",0.077856,0.075776,0.08192,1.68243e+08,hypothesis sample,0.000462759,0,0.134866
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/64 parts",0.07168,0.069632,0.073728,1.68243e+08,hypothesis sample,0.00042605,0,0.241378
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 TF32 K/64 parts",0.06144,0.059392,0.06144,1.68243e+08,hypothesis sample,0.000365186,0,342.109
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/64 atomicAdd",0.077824,0.075776,0.079872,1.68243e+08,hypothesis sample,0.000462568,10493,0.166093
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/64 atomicAdd",0.069632,0.067584,0.07168,1.68243e+08,hypothesis sample,0.000413877,10166,0.270092
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M1 fused",1.54522,1.54317,1.60666,1.68243e+08,hypothesis sample,0.00918442,0,159.626
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M1t fused, tables",1.44486,1.44282,1.44691,1.68243e+08,hypothesis sample,0.00858795,0,0.532715
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","E exact",1.47971,1.47558,1.492,3.286e+07,slice sample,0.0450308,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","Q image side",0.008192,0.00816,0.008192,262880,row sample,0.0311625,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","L live lists",0.022528,0.022528,0.022528,1.28e+06,hypothesis,0.0176,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","P power",0.748544,0.736256,0.756736,2.6288e+08,pair sample,0.00284747,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","P power K/4",0.54272,0.538624,0.559104,2.6288e+08,pair sample,0.00206452,0,1.66013
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","P power K/16",0.78336,0.77312,0.790528,2.6288e+08,pair sample,0.00297991,0,1.66013
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","P power K/64",0.848896,0.820224,0.850944,2.6288e+08,pair sample,0.00322921,0,1.66013
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M0 floor",0.33792,0.33792,0.339968,3.29126e+07,row sample,0.0102672,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","F fold",0.032768,0.024576,0.032768,1.28e+06,hypothesis,0.0256,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores 128x64",2.03264,2.02243,2.03472,8.41216e+09,hypothesis sample,0.000241631,0,1.66013
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 128x64",1.74387,1.73773,1.75002,8.41216e+09,hypothesis sample,0.000207304,0,12.7952
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 TF32 128x64",1.43667,1.42643,1.44486,8.41216e+09,hypothesis sample,0.000170785,0,335.081
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores K/4 parts",2.24973,2.19034,2.30093,8.41216e+09,hypothesis sample,0.000267438,0,0.560867
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 K/4 parts",1.79098,1.78074,1.79712,8.41216e+09,hypothesis sample,0.000212903,0,3.05217
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 TF32 K/4 parts",1.22368,1.20525,1.23802,8.41216e+09,hypothesis sample,0.000145466,0,328.1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores K/4 atomicAdd",2.28659,2.25382,2.31936,8.41216e+09,hypothesis sample,0.00027182,577,0.560867
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 K/4 atomicAdd",1.79302,1.78074,1.79712,8.41216e+09,hypothesis sample,0.000213147,2331,3.05217
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores K/16 parts",2.15552,2.14938,2.16371,8.41216e+09,hypothesis sample,0.000256239,0,0.230844
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 K/16 parts",1.72547,1.72138,1.72752,8.41216e+09,hypothesis sample,0.000205116,0,0.889837
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 TF32 K/16 parts",1.14995,1.14586,1.152,8.41216e+09,hypothesis sample,0.000136701,0,325.746
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores K/16 atomicAdd",2.1719,2.16576,2.176,8.41216e+09,hypothesis sample,0.000258186,0,0.230844
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 K/16 atomicAdd",1.68246,1.67834,1.68656,8.41216e+09,hypothesis sample,0.000200004,0,0.937277
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores K/64 parts",2.56515,2.56102,2.56717,8.41216e+09,hypothesis sample,0.000304934,0,0.1394
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 K/64 parts",2.35626,2.35622,2.3583,8.41216e+09,hypothesis sample,0.000280101,0,0.277095
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 TF32 K/64 parts",1.58621,1.58416,1.5903,8.41216e+09,hypothesis sample,0.000188561,0,325.446
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores K/64 atomicAdd",2.49344,2.49139,2.49958,8.41216e+09,hypothesis sample,0.000296409,0,0.144764
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 K/64 atomicAdd",2.22314,2.22109,2.2272,8.41216e+09,hypothesis sample,0.000264276,0,0.341338
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M1 fused",16.7875,16.7485,16.855,8.41216e+09,hypothesis sample,0.00199562,0,165.153
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M1t fused, tables",19.0003,18.943,19.0515,8.41216e+09,hypothesis sample,0.00225867,0,0.515678
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","E exact",0.290816,0.288768,0.292864,6.72973e+06,slice sample,0.0432136,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","Q image side",0.006144,0.006144,0.006144,59148,row sample,0.103875,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","L live lists",0.01024,0.01024,0.01024,8192,hypothesis,1.25,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","P power",0.520192,0.512,0.52224,5.38378e+07,pair sample,0.0096622,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","P power K/4",0.083968,0.083968,0.165888,5.38378e+07,pair sample,0.00155965,0,1.98441
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","P power K/16",0.036864,0.036864,0.036864,5.38378e+07,pair sample,0.000684723,0,1.97163
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","P power K/64",0.04096,0.04096,0.04096,5.38378e+07,pair sample,0.000760803,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M0 floor",0.028672,0.026592,0.028672,6.7823e+06,row sample,0.00422747,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","F fold",0.004096,0.004096,0.004096,8192,hypothesis,0.5,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 8x128",0.333824,0.329728,0.37888,5.38378e+07,hypothesis sample,0.00620055,0,1.97163
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 8x128",0.29696,0.29696,0.299008,5.38378e+07,hypothesis sample,0.00551582,0,15.8285
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 8x128",0.321536,0.31744,0.321536,5.38378e+07,hypothesis sample,0.00597231,0,360.527
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 32x128",0.618496,0.616448,0.620544,5.38378e+07,hypothesis sample,0.0114881,0,1.97163
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 32x128",0.62464,0.62464,0.626688,5.38378e+07,hypothesis sample,0.0116023,0,15.8285
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 32x128",0.589824,0.587776,0.591872,5.38378e+07,hypothesis sample,0.0109556,0,360.527
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 64x128",1.00864,1.00864,1.01069,5.38378e+07,hypothesis sample,0.0187348,0,1.97163
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 64x128",1.0537,1.05165,1.05574,5.38378e+07,hypothesis sample,0.0195717,0,15.8285
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 64x128",0.734208,0.73216,0.738304,5.38378e+07,hypothesis sample,0.0136374,0,360.527
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 128x64",1.22573,1.22573,1.22778,5.38378e+07,hypothesis sample,0.022767,0,1.97163
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 128x64",0.9984,0.996352,0.9984,5.38378e+07,hypothesis sample,0.0185446,0,15.8285
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 128x64",0.719872,0.717824,1.05779,5.38378e+07,hypothesis sample,0.0133711,0,360.527
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 256x64",1.22982,1.22982,1.23187,5.38378e+07,hypothesis sample,0.0228431,0,1.97163
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 256x64",1.13152,1.13149,1.13357,5.38378e+07,hypothesis sample,0.0210172,0,15.8285
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 256x64",0.738304,0.736256,0.738304,5.38378e+07,hypothesis sample,0.0137135,0,360.527
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 8x128 K/4 parts",0.088064,0.088064,0.088064,5.38378e+07,hypothesis sample,0.00163573,0,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 8x128 K/4 parts",0.079872,0.079872,0.079872,5.38378e+07,hypothesis sample,0.00148357,0,3.84966
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 8x128 K/4 parts",0.086016,0.083968,0.086016,5.38378e+07,hypothesis sample,0.00159769,0,349.326
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 32x128 K/4 parts",0.161792,0.161792,0.16384,5.38378e+07,hypothesis sample,0.00300517,0,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 32x128 K/4 parts",0.165888,0.163872,0.167936,5.38378e+07,hypothesis sample,0.00308125,0,3.84966
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 32x128 K/4 parts",0.157696,0.157696,0.159744,5.38378e+07,hypothesis sample,0.00292909,0,349.326
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 64x128 K/4 parts",0.262144,0.260096,0.26624,5.38378e+07,hypothesis sample,0.00486914,0,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 64x128 K/4 parts",0.280576,0.278528,0.282624,5.38378e+07,hypothesis sample,0.0052115,0,3.84966
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 64x128 K/4 parts",0.198656,0.198656,0.202752,5.38378e+07,hypothesis sample,0.0036899,0,349.326
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 128x64 K/4 parts",0.313344,0.313312,0.31744,5.38378e+07,hypothesis sample,0.00582015,0,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 128x64 K/4 parts",0.260096,0.260096,0.270336,5.38378e+07,hypothesis sample,0.0048311,0,3.84966
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 128x64 K/4 parts",0.190464,0.190464,0.190464,5.38378e+07,hypothesis sample,0.00353774,0,349.326
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 256x64 K/4 parts",0.31744,0.315392,0.31744,5.38378e+07,hypothesis sample,0.00589623,0,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 256x64 K/4 parts",0.294912,0.292864,0.294912,5.38378e+07,hypothesis sample,0.00547778,0,3.84966
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 256x64 K/4 parts",0.19456,0.19456,0.19456,5.38378e+07,hypothesis sample,0.00361382,0,349.326
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/4 atomicAdd",0.088064,0.088064,0.090112,5.38378e+07,hypothesis sample,0.00163573,760,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/4 atomicAdd",0.079872,0.07984,0.079904,5.38378e+07,hypothesis sample,0.00148357,395,3.84031
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 8x128 K/16 parts",0.043008,0.043008,0.043008,5.38378e+07,hypothesis sample,0.000798844,0,0.232291
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 8x128 K/16 parts",0.036864,0.034816,0.036864,5.38378e+07,hypothesis sample,0.000684723,0,0.87948
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 8x128 K/16 parts",0.038912,0.038912,0.04096,5.38378e+07,hypothesis sample,0.000722763,0,346.127
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 32x128 K/16 parts",0.073728,0.073728,0.075776,5.38378e+07,hypothesis sample,0.00136945,0,0.232291
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 32x128 K/16 parts",0.069632,0.067584,0.069632,5.38378e+07,hypothesis sample,0.00129337,0,0.87948
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 32x128 K/16 parts",0.057344,0.057344,0.059392,5.38378e+07,hypothesis sample,0.00106512,0,346.127
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 64x128 K/16 parts",0.100352,0.100352,0.100384,5.38378e+07,hypothesis sample,0.00186397,0,0.232291
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 64x128 K/16 parts",0.1024,0.100352,0.1024,5.38378e+07,hypothesis sample,0.00190201,0,0.87948
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 64x128 K/16 parts",0.069632,0.069632,0.075776,5.38378e+07,hypothesis sample,0.00129337,0,346.127
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 128x64 K/16 parts",0.217088,0.21504,0.217088,5.38378e+07,hypothesis sample,0.00403226,0,0.232291
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 128x64 K/16 parts",0.169984,0.169984,0.176128,5.38378e+07,hypothesis sample,0.00315733,0,0.87948
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 128x64 K/16 parts",0.13312,0.129024,0.13312,5.38378e+07,hypothesis sample,0.00247261,0,346.127
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 256x64 K/16 parts",0.335872,0.335872,0.339968,5.38378e+07,hypothesis sample,0.00623859,0,0.232291
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 256x64 K/16 parts",0.32768,0.32768,0.333824,5.38378e+07,hypothesis sample,0.00608643,0,0.87948
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 256x64 K/16 parts",0.219136,0.219136,0.221184,5.38378e+07,hypothesis sample,0.0040703,0,346.127
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/16 atomicAdd",0.043008,0.043008,0.045056,5.38378e+07,hypothesis sample,0.000798844,1929,0.247484
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/16 atomicAdd",0.036864,0.036864,0.036864,5.38378e+07,hypothesis sample,0.000684723,1896,0.84241
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 8x128 K/64 parts",0.043008,0.043008,0.047104,5.38378e+07,hypothesis sample,0.000798844,0,0.155355
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 8x128 K/64 parts",0.04096,0.038912,0.043008,5.38378e+07,hypothesis sample,0.000760803,0,0.26
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 8x128 K/64 parts",0.043008,0.043008,0.045056,5.38378e+07,hypothesis sample,0.000798844,0,345.58
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 32x128 K/64 parts",0.075808,0.07168,0.077856,5.38378e+07,hypothesis sample,0.00140808,0,0.155355
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 32x128 K/64 parts",0.07376,0.07168,0.079904,5.38378e+07,hypothesis sample,0.00137004,0,0.26
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 32x128 K/64 parts",0.055296,0.053248,0.11264,5.38378e+07,hypothesis sample,0.00102708,0,345.58
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 64x128 K/64 parts",0.12288,0.120832,0.135168,5.38378e+07,hypothesis sample,0.00228241,0,0.155355
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 64x128 K/64 parts",0.131072,0.12288,0.139264,5.38378e+07,hypothesis sample,0.00243457,0,0.26
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 64x128 K/64 parts",0.100352,0.088064,0.1024,5.38378e+07,hypothesis sample,0.00186397,0,345.58
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 128x64 K/64 parts",0.223232,0.219136,0.229376,5.38378e+07,hypothesis sample,0.00414638,0,0.155355
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 128x64 K/64 parts",0.204832,0.202752,0.21504,5.38378e+07,hypothesis sample,0.00380461,0,0.26
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 128x64 K/64 parts",0.135168,0.129024,0.145408,5.38378e+07,hypothesis sample,0.00251065,0,345.58
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 256x64 K/64 parts",0.33792,0.333824,0.344064,5.38378e+07,hypothesis sample,0.00627663,0,0.155355
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 256x64 K/64 parts",0.380928,0.376832,0.393216,5.38378e+07,hypothesis sample,0.00707547,0,0.26
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 256x64 K/64 parts",0.284672,0.280576,0.299008,5.38378e+07,hypothesis sample,0.00528758,0,345.58
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/64 atomicAdd",0.047104,0.043008,0.047104,5.38378e+07,hypothesis sample,0.000874924,3455,0.180965
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/64 atomicAdd",0.04096,0.040928,0.043008,5.38378e+07,hypothesis sample,0.000760803,3461,0.26
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M1 fused",3.73149,3.72122,3.77037,5.38378e+07,hypothesis sample,0.0693098,0,47.6103
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M1t fused, tables",3.56557,3.55328,3.58195,5.38378e+07,hypothesis sample,0.0662279,0,0.231414
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","E exact",0.290816,0.288768,0.290816,6.72973e+06,slice sample,0.0432136,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","Q image side",0.006144,0.006144,0.008192,111724,row sample,0.0549927,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","L live lists",0.01024,0.01024,0.01024,73728,hypothesis,0.138889,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","P power",0.52224,0.518144,0.535552,5.38378e+07,pair sample,0.00970024,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","P power K/4",0.083968,0.083968,0.165888,5.38378e+07,pair sample,0.00155965,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","P power K/16",0.036864,0.036832,0.036864,5.38378e+07,pair sample,0.000684723,0,1.56629
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","P power K/64",0.04096,0.040928,0.047104,5.38378e+07,pair sample,0.000760803,0,1.56629
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M0 floor",0.028672,0.026624,0.028672,6.7823e+06,row sample,0.00422747,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","F fold",0.006144,0.006144,0.006144,73728,hypothesis,0.0833333,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 8x128",0.350208,0.33792,0.38912,4.8454e+08,hypothesis sample,0.000722763,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 8x128",0.3072,0.3072,0.309248,4.8454e+08,hypothesis sample,0.000634003,0,14.6549
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 8x128",0.32768,0.325632,0.329728,4.8454e+08,hypothesis sample,0.00067627,0,304.367
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 32x128",0.608256,0.606208,0.610304,4.8454e+08,hypothesis sample,0.00125533,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 32x128",0.620544,0.616448,0.622592,4.8454e+08,hypothesis sample,0.00128069,0,14.6549
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 32x128",0.608256,0.606208,0.610304,4.8454e+08,hypothesis sample,0.00125533,0,304.367
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 64x128",1.0537,1.0537,1.0537,4.8454e+08,hypothesis sample,0.00217463,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 64x128",1.07005,1.06598,1.07008,4.8454e+08,hypothesis sample,0.00220838,0,14.6549
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 64x128",0.740352,0.738304,0.7424,4.8454e+08,hypothesis sample,0.00152795,0,304.367
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 128x64",1.29536,1.29536,1.29536,4.8454e+08,hypothesis sample,0.00267338,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 128x64",1.02093,1.02093,1.02298,4.8454e+08,hypothesis sample,0.002107,0,14.6549
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 128x64",0.736256,0.734208,0.7424,4.8454e+08,hypothesis sample,0.00151949,0,304.367
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 256x64",1.2585,1.2585,1.26054,4.8454e+08,hypothesis sample,0.0025973,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 256x64",1.13971,1.13971,1.14381,4.8454e+08,hypothesis sample,0.00235215,0,14.6549
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 256x64",0.758784,0.758784,0.760832,4.8454e+08,hypothesis sample,0.00156599,0,304.367
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 8x128 K/4 parts",0.301056,0.301024,0.301056,4.8454e+08,hypothesis sample,0.000621323,0,0.635978
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 8x128 K/4 parts",0.26624,0.264192,0.268288,4.8454e+08,hypothesis sample,0.000549469,0,3.3793
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 8x128 K/4 parts",0.274432,0.2744,0.27648,4.8454e+08,hypothesis sample,0.000566376,0,297.653
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 32x128 K/4 parts",0.26624,0.260096,0.268288,4.8454e+08,hypothesis sample,0.000549469,0,0.635978
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 32x128 K/4 parts",0.231424,0.229376,0.233472,4.8454e+08,hypothesis sample,0.000477615,0,3.3793
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 32x128 K/4 parts",0.198656,0.196608,0.198656,4.8454e+08,hypothesis sample,0.000409988,0,297.653
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 64x128 K/4 parts",0.274432,0.274432,0.274432,4.8454e+08,hypothesis sample,0.000566376,0,0.635978
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 64x128 K/4 parts",0.284672,0.280576,0.284672,4.8454e+08,hypothesis sample,0.000587509,0,3.3793
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 64x128 K/4 parts",0.200704,0.200704,0.202752,4.8454e+08,hypothesis sample,0.000414215,0,297.653
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 128x64 K/4 parts",0.333824,0.331776,0.335872,4.8454e+08,hypothesis sample,0.00068895,0,0.635978
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 128x64 K/4 parts",0.26624,0.26624,0.26624,4.8454e+08,hypothesis sample,0.000549469,0,3.3793
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 128x64 K/4 parts",0.196608,0.19456,0.198656,4.8454e+08,hypothesis sample,0.000405762,0,297.653
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 256x64 K/4 parts",0.32768,0.32768,0.329728,4.8454e+08,hypothesis sample,0.00067627,0,0.635978
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 256x64 K/4 parts",0.29696,0.294912,0.29696,4.8454e+08,hypothesis sample,0.000612869,0,3.3793
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 256x64 K/4 parts",0.200704,0.200704,0.200704,4.8454e+08,hypothesis sample,0.000414215,0,297.653
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/4 atomicAdd",0.333824,0.333824,0.44032,4.8454e+08,hypothesis sample,0.00068895,1302,0.648731
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/4 atomicAdd",0.272384,0.270336,0.274432,4.8454e+08,hypothesis sample,0.000562149,2142,3.36645
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 8x128 K/16 parts",0.286752,0.286752,0.290848,4.8454e+08,hypothesis sample,0.000591802,0,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 8x128 K/16 parts",0.256032,0.253952,0.262176,4.8454e+08,hypothesis sample,0.000528402,0,0.869466
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 8x128 K/16 parts",0.262144,0.260096,0.26624,4.8454e+08,hypothesis sample,0.000541016,0,295.813
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 32x128 K/16 parts",0.188416,0.188416,0.192512,4.8454e+08,hypothesis sample,0.000388855,0,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 32x128 K/16 parts",0.18432,0.182272,0.186368,4.8454e+08,hypothesis sample,0.000380402,0,0.869466
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 32x128 K/16 parts",0.1536,0.145408,0.167936,4.8454e+08,hypothesis sample,0.000317001,0,295.813
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 64x128 K/16 parts",0.223232,0.223232,0.231424,4.8454e+08,hypothesis sample,0.000460709,0,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 64x128 K/16 parts",0.208896,0.196608,0.212992,4.8454e+08,hypothesis sample,0.000431122,0,0.869466
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 64x128 K/16 parts",0.1536,0.149504,0.165888,4.8454e+08,hypothesis sample,0.000317001,0,295.813
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 128x64 K/16 parts",0.243712,0.241664,0.243712,4.8454e+08,hypothesis sample,0.000502976,0,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 128x64 K/16 parts",0.202752,0.200704,0.2048,4.8454e+08,hypothesis sample,0.000418442,0,0.869466
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 128x64 K/16 parts",0.155648,0.151552,0.16384,4.8454e+08,hypothesis sample,0.000321228,0,295.813
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 256x64 K/16 parts",0.360448,0.3584,0.362496,4.8454e+08,hypothesis sample,0.000743897,0,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 256x64 K/16 parts",0.335872,0.335872,0.352256,4.8454e+08,hypothesis sample,0.000693176,0,0.869466
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 256x64 K/16 parts",0.233472,0.231424,0.247808,4.8454e+08,hypothesis sample,0.000481842,0,295.813
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/16 atomicAdd",0.241664,0.239616,0.243712,4.8454e+08,hypothesis sample,0.000498749,15192,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/16 atomicAdd",0.202752,0.20272,0.202752,4.8454e+08,hypothesis sample,0.000418442,11186,0.869466
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 8x128 K/64 parts",0.290848,0.2888,0.290848,4.8454e+08,hypothesis sample,0.000600255,0,0.133747
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 8x128 K/64 parts",0.280608,0.27856,0.282688,4.8454e+08,hypothesis sample,0.000579122,0,0.258815
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 8x128 K/64 parts",0.288768,0.286752,0.290848,4.8454e+08,hypothesis sample,0.000595963,0,295.464
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 32x128 K/64 parts",0.213024,0.210976,0.215072,4.8454e+08,hypothesis sample,0.000439641,0,0.133747
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 32x128 K/64 parts",0.231456,0.229408,0.233504,4.8454e+08,hypothesis sample,0.000477682,0,0.258815
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 32x128 K/64 parts",0.180256,0.180224,0.182304,4.8454e+08,hypothesis sample,0.000372014,0,295.464
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 64x128 K/64 parts",0.266272,0.262176,0.272384,4.8454e+08,hypothesis sample,0.000549535,0,0.133747
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 64x128 K/64 parts",0.288768,0.284672,0.290816,4.8454e+08,hypothesis sample,0.000595963,0,0.258815
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 64x128 K/64 parts",0.208896,0.206848,0.21504,4.8454e+08,hypothesis sample,0.000431122,0,295.464
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 128x64 K/64 parts",0.288768,0.284672,0.288768,4.8454e+08,hypothesis sample,0.000595963,0,0.133747
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 128x64 K/64 parts",0.280576,0.280576,0.282624,4.8454e+08,hypothesis sample,0.000579056,0,0.258815
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 128x64 K/64 parts",0.200704,0.196608,0.202752,4.8454e+08,hypothesis sample,0.000414215,0,295.464
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 256x64 K/64 parts",0.403456,0.401408,0.405504,4.8454e+08,hypothesis sample,0.000832657,0,0.133747
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 256x64 K/64 parts",0.454656,0.452608,0.456704,4.8454e+08,hypothesis sample,0.000938324,0,0.258815
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 256x64 K/64 parts",0.370688,0.36864,0.372736,4.8454e+08,hypothesis sample,0.00076503,0,295.464
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/64 atomicAdd",0.274432,0.272384,0.27648,4.8454e+08,hypothesis sample,0.000566376,24624,0.215854
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/64 atomicAdd",0.22528,0.22528,0.22528,4.8454e+08,hypothesis sample,0.000464935,18564,0.277191
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M1 fused",3.68845,3.67616,3.71917,4.8454e+08,hypothesis sample,0.00761226,0,52.5961
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M1t fused, tables",3.66387,3.64749,3.67616,4.8454e+08,hypothesis sample,0.00756154,0,0.241641
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","E exact",0.292864,0.290816,0.292864,6.72973e+06,slice sample,0.043518,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","Q image side",0.016384,0.014304,0.016384,1.36698e+06,row sample,0.0119856,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","L live lists",0.028672,0.024576,0.028672,1.6384e+06,hypothesis,0.0175,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","P power",0.534528,0.524288,0.536544,5.38378e+07,pair sample,0.00992848,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","P power K/4",0.083968,0.08192,0.18432,5.38378e+07,pair sample,0.00155965,0,1.44727
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","P power K/16",0.036864,0.036864,0.036864,5.38378e+07,pair sample,0.000684723,0,1.45335
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","P power K/64",0.04096,0.04096,0.04096,5.38378e+07,pair sample,0.000760803,0,1.44727
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M0 floor",0.028672,0.028672,0.028672,6.7823e+06,row sample,0.00422747,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","F fold",0.034816,0.03072,0.034816,1.6384e+06,hypothesis,0.02125,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 8x128",6.05286,5.99757,6.06106,1.07676e+10,hypothesis sample,0.000562139,0,1.46552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 8x128",5.39136,5.38317,5.40774,1.07676e+10,hypothesis sample,0.000500704,0,14.215
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 8x128",5.32787,5.31149,5.34016,1.07676e+10,hypothesis sample,0.000494807,0,336.613
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 32x128",2.60198,2.59174,2.62042,1.07676e+10,hypothesis sample,0.00024165,0,1.46552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 32x128",3.00032,2.99418,3.01466,1.07676e+10,hypothesis sample,0.000278644,0,14.215
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 32x128",2.12685,2.1207,2.16781,1.07676e+10,hypothesis sample,0.000197524,0,336.613
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 64x128",3.53894,3.50618,3.56762,1.07676e+10,hypothesis sample,0.000328667,0,1.46552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 64x128",2.86515,2.85082,2.89792,1.07676e+10,hypothesis sample,0.000266091,0,14.215
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 64x128",1.48378,1.47763,1.49197,1.07676e+10,hypothesis sample,0.000137801,0,336.613
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 128x64",4.51174,4.23322,4.54861,1.07676e+10,hypothesis sample,0.000419012,0,1.46552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 128x64",3.08634,3.07814,3.14982,1.07676e+10,hypothesis sample,0.000286633,0,14.215
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 128x64",1.69882,1.63738,1.71725,1.07676e+10,hypothesis sample,0.000157772,0,336.613
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 256x64",3.8441,3.8359,3.85229,1.07676e+10,hypothesis sample,0.000357007,0,1.46552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 256x64",3.82566,3.81747,3.82771,1.07676e+10,hypothesis sample,0.000355295,0,14.215
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 256x64",2.50163,2.49344,2.50778,1.07676e+10,hypothesis sample,0.00023233,0,336.613
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M1 fused",9.73722,9.71469,9.75565,1.07676e+10,hypothesis sample,0.00090431,0,597.841
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M1t fused, tables",14.9412,14.9289,14.9535,1.07676e+10,hypothesis sample,0.00138761,0,1.72238
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","E exact",0.290816,0.288768,0.290816,6.72973e+06,slice sample,0.0432136,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","Q image side",0.006144,0.006144,0.006144,59148,row sample,0.103875,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","L live lists",0.01024,0.01024,0.01024,8192,hypothesis,1.25,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","P power",0.52224,0.520192,0.534528,5.38378e+07,pair sample,0.00970024,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","P power K/4",0.083968,0.08192,0.165888,5.38378e+07,pair sample,0.00155965,0,1.98441
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","P power K/16",0.036864,0.036864,0.036864,5.38378e+07,pair sample,0.000684723,0,1.97163
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","P power K/64",0.04096,0.04096,0.04096,5.38378e+07,pair sample,0.000760803,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M0 floor",0.028672,0.026624,0.028672,6.7823e+06,row sample,0.00422747,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","F fold",0.004096,0.004096,0.006144,8192,hypothesis,0.5,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores 8x128",0.333824,0.32768,0.376832,5.38378e+07,hypothesis sample,0.00620055,0,1.97163
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 8x128",0.299008,0.29696,0.299008,5.38378e+07,hypothesis sample,0.00555387,0,15.8285
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 TF32 8x128",0.319488,0.31744,0.323584,5.38378e+07,hypothesis sample,0.00593427,0,360.527
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores K/4 parts",0.28672,0.284672,0.28672,5.38378e+07,hypothesis sample,0.00532562,0,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 K/4 parts",0.249856,0.24576,0.251904,5.38378e+07,hypothesis sample,0.0046409,0,3.84966
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 TF32 K/4 parts",0.26624,0.26416,0.270336,5.38378e+07,hypothesis sample,0.00494522,0,349.326
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores K/4 atomicAdd",0.28672,0.28672,0.288768,5.38378e+07,hypothesis sample,0.00532562,140,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 K/4 atomicAdd",0.247808,0.247776,0.249856,5.38378e+07,hypothesis sample,0.00460286,376,3.84031
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores K/16 parts",0.239648,0.239616,0.241696,5.38378e+07,hypothesis sample,0.00445129,0,0.232291
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 K/16 parts",0.221216,0.219136,0.221216,5.38378e+07,hypothesis sample,0.00410893,0,0.87948
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 TF32 K/16 parts",0.223232,0.221184,0.22528,5.38378e+07,hypothesis sample,0.00414638,0,346.127
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores K/16 atomicAdd",0.241664,0.239616,0.241696,5.38378e+07,hypothesis sample,0.00448874,588,0.236099
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 K/16 atomicAdd",0.221216,0.219136,0.223264,5.38378e+07,hypothesis sample,0.00410893,1115,0.891837
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores K/64 parts",0.241696,0.239616,0.243744,5.38378e+07,hypothesis sample,0.00448933,0,0.155355
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 K/64 parts",0.219168,0.219136,0.221216,5.38378e+07,hypothesis sample,0.00407089,0,0.26
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 TF32 K/64 parts",0.22528,0.223232,0.227328,5.38378e+07,hypothesis sample,0.00418442,0,345.58
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores K/64 atomicAdd",0.241696,0.239616,0.241696,5.38378e+07,hypothesis sample,0.00448933,2059,0.168259
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 K/64 atomicAdd",0.221216,0.219136,0.223264,5.38378e+07,hypothesis sample,0.00410893,2378,0.282722
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M1 fused",3.75808,3.71917,3.77037,5.38378e+07,hypothesis sample,0.0698037,0,47.6103
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M1t fused, tables",3.58195,3.56147,3.59219,5.38378e+07,hypothesis sample,0.0665323,0,0.231414
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","E exact",0.290816,0.288768,0.292896,6.72973e+06,slice sample,0.0432136,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","P power",0.524288,0.520192,0.524288,5.38378e+07,pair sample,0.00973828,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","P power K/4",0.083968,0.083968,0.167936,5.38378e+07,pair sample,0.00155965,0,1.43367
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","P power K/16",0.036864,0.036864,0.036864,5.38378e+07,pair sample,0.000684723,0,1.43367
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","P power K/64",0.04096,0.040928,0.04096,5.38378e+07,pair sample,0.000760803,0,1.42179
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M0 floor",0.028672,0.026624,0.028672,6.7823e+06,row sample,0.00422747,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","F fold",0.01024,0.008192,0.01024,262144,hypothesis,0.0390625,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores 32x128",0.787456,0.785408,0.787456,1.72281e+09,hypothesis sample,0.000457076,0,1.4099
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 32x128",0.628736,0.628736,0.630784,1.72281e+09,hypothesis sample,0.000364948,0,13.7059
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 TF32 32x128",0.616448,0.616448,0.618496,1.72281e+09,hypothesis sample,0.000357815,0,311.944
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores K/4 parts",0.518144,0.516096,0.606176,1.72281e+09,hypothesis sample,0.000300755,0,0.628924
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 K/4 parts",0.622592,0.6144,0.683008,1.72281e+09,hypothesis sample,0.000361382,0,3.45422
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 TF32 K/4 parts",0.3584,0.354304,0.362496,1.72281e+09,hypothesis sample,0.000208032,0,308.317
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores K/4 atomicAdd",0.518144,0.518144,0.606208,1.72281e+09,hypothesis sample,0.000300755,10077,0.628924
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 K/4 atomicAdd",0.676864,0.616448,0.6912,1.72281e+09,hypothesis sample,0.000392884,9525,3.46302
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores K/16 parts",0.458752,0.456704,0.4608,1.72281e+09,hypothesis sample,0.000266281,0,0.246934
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 K/16 parts",0.53248,0.52224,0.538624,1.72281e+09,hypothesis sample,0.000309076,0,0.817054
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 TF32 K/16 parts",0.366592,0.362496,0.376832,1.72281e+09,hypothesis sample,0.000212787,0,306.485
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores K/16 atomicAdd",0.471008,0.466944,0.473088,1.72281e+09,hypothesis sample,0.000273395,27996,0.246934
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 K/16 atomicAdd",0.485376,0.483328,0.50176,1.72281e+09,hypothesis sample,0.000281735,17675,0.860326
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores K/64 parts",0.526368,0.522272,0.528416,1.72281e+09,hypothesis sample,0.000305529,0,0.143488
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 K/64 parts",0.567328,0.567328,0.571424,1.72281e+09,hypothesis sample,0.000329304,0,0.21344
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 TF32 K/64 parts",0.434208,0.434176,0.436256,1.72281e+09,hypothesis sample,0.000252035,0,305.969
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores K/64 atomicAdd",0.522272,0.518176,0.52432,1.72281e+09,hypothesis sample,0.000303151,42180,0.160978
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 K/64 atomicAdd",0.505888,0.50384,0.505888,1.72281e+09,hypothesis sample,0.000293641,13704,0.251973
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M1 fused",3.93216,3.91168,3.94445,1.72281e+09,hypothesis sample,0.00228241,0,163.991
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M1t fused, tables",4.53427,4.51789,4.54246,1.72281e+09,hypothesis sample,0.0026319,0,0.480401
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","E exact",0.292864,0.290816,0.292896,6.72973e+06,slice sample,0.043518,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","L live lists",0.016384,0.014336,0.016384,262144,hypothesis,0.0625,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","P power",0.524288,0.520192,0.524288,5.38378e+07,pair sample,0.00973828,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","P power K/4",0.083968,0.083968,0.167936,5.38378e+07,pair sample,0.00155965,0,1.85563
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","P power K/16",0.036864,0.036864,0.036864,5.38378e+07,pair sample,0.000684723,0,1.85859
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","P power K/64",0.04096,0.04096,0.04096,5.38378e+07,pair sample,0.000760803,0,1.85563
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M0 floor",0.028672,0.026592,0.028672,6.7823e+06,row sample,0.00422747,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","F fold",0.008192,0.008192,0.008192,262144,hypothesis,0.03125,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores 32x128",0.703488,0.685056,0.705536,8.61458e+07,hypothesis sample,0.00816625,0,1.86599
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 32x128",0.632832,0.62464,0.63488,8.61458e+07,hypothesis sample,0.00734606,0,14.1143
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 TF32 32x128",0.62464,0.622592,0.626688,8.61458e+07,hypothesis sample,0.00725096,0,322.236
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores K/4 parts",0.368672,0.366592,0.37072,8.61458e+07,hypothesis sample,0.00427963,0,0.530388
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 K/4 parts",0.38912,0.385024,0.391168,8.61458e+07,hypothesis sample,0.00451699,0,3.13802
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 TF32 K/4 parts",0.319488,0.31744,0.323584,8.61458e+07,hypothesis sample,0.00370869,0,312.713
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores K/4 atomicAdd",0.368672,0.36864,0.37072,8.61458e+07,hypothesis sample,0.00427963,599,0.530388
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 K/4 atomicAdd",0.38912,0.385024,0.391168,8.61458e+07,hypothesis sample,0.00451699,364,3.13802
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores K/16 parts",0.382976,0.38096,0.385056,8.61458e+07,hypothesis sample,0.00444567,0,0.281016
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 K/16 parts",0.41168,0.409632,0.417824,8.61458e+07,hypothesis sample,0.00477888,0,0.92861
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 TF32 K/16 parts",0.292896,0.2888,0.296992,8.61458e+07,hypothesis sample,0.0034,0,310.618
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores K/16 atomicAdd",0.389152,0.387104,0.40144,8.61458e+07,hypothesis sample,0.00451737,2011,0.281016
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 K/16 atomicAdd",0.387104,0.385056,0.393248,8.61458e+07,hypothesis sample,0.00449359,1708,0.97824
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores K/64 parts",0.448544,0.444448,0.450592,8.61458e+07,hypothesis sample,0.0052068,0,0.158852
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 K/64 parts",0.491552,0.489504,0.4936,8.61458e+07,hypothesis sample,0.00570605,0,0.227227
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 TF32 K/64 parts",0.376864,0.376832,0.38096,8.61458e+07,hypothesis sample,0.00437472,0,309.995
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores K/64 atomicAdd",0.446496,0.444448,0.446496,8.61458e+07,hypothesis sample,0.00518303,2882,0.171312
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 K/64 atomicAdd",0.426016,0.423936,0.428064,8.61458e+07,hypothesis sample,0.00494529,1629,0.27759
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M1 fused",3.64134,3.6311,3.67411,8.61458e+07,hypothesis sample,0.0422696,0,163.979
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M1t fused, tables",4.26598,4.25779,4.29261,8.61458e+07,hypothesis sample,0.0495205,0,0.519186
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","E exact",0.098304,0.098304,0.100352,2.24105e+06,slice sample,0.0438651,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","L live lists",0.014336,0.014304,0.016384,262144,hypothesis,0.0546875,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","P power",0.39936,0.395264,0.401408,5.38378e+07,pair sample,0.00741783,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","P power K/4",0.065536,0.065536,0.108544,5.38378e+07,pair sample,0.00121729,0,1.73867
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","P power K/16",0.024576,0.024576,0.026624,5.38378e+07,pair sample,0.000456482,0,1.73867
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","P power K/64",0.024576,0.024576,0.024576,5.38378e+07,pair sample,0.000456482,0,1.69175
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M0 floor",0.0512,0.0512,0.0512,6.7823e+06,row sample,0.00754906,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","F fold",0.006144,0.006144,0.006144,262144,hypothesis,0.0234375,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores 32x128",0.687104,0.524288,0.695296,4.23828e+07,hypothesis sample,0.0162118,0,1.69175
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 32x128",0.52224,0.52224,0.52224,4.23828e+07,hypothesis sample,0.012322,0,13.8598
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 TF32 32x128",0.462848,0.458752,0.462848,4.23828e+07,hypothesis sample,0.0109206,0,303.764
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/4 parts",0.139264,0.137216,0.178176,4.23828e+07,hypothesis sample,0.00328586,0,0.672066
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/4 parts",0.139296,0.139264,0.141312,4.23828e+07,hypothesis sample,0.00328661,0,3.38417
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 TF32 K/4 parts",0.124928,0.124928,0.126976,4.23828e+07,hypothesis sample,0.00294761,0,298.335
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/4 atomicAdd",0.139264,0.139264,0.139264,4.23828e+07,hypothesis sample,0.00328586,116,0.676982
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/4 atomicAdd",0.141312,0.14128,0.141312,4.23828e+07,hypothesis sample,0.00333418,221,3.40771
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/16 parts",0.073728,0.07168,0.073728,4.23828e+07,hypothesis sample,0.00173957,0,0.257666
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/16 parts",0.073728,0.07168,0.073728,4.23828e+07,hypothesis sample,0.00173957,0,0.792694
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 TF32 K/16 parts",0.059392,0.0512,0.06144,4.23828e+07,hypothesis sample,0.00140132,0,296.772
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/16 atomicAdd",0.073728,0.073728,0.075776,4.23828e+07,hypothesis sample,0.00173957,1777,0.257666
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/16 atomicAdd",0.073728,0.073728,0.073728,4.23828e+07,hypothesis sample,0.00173957,1798,0.768219
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/64 parts",0.059424,0.057344,0.061472,4.23828e+07,hypothesis sample,0.00140208,0,0.157011
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/64 parts",0.06144,0.059392,0.063488,4.23828e+07,hypothesis sample,0.00144964,0,0.213051
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 TF32 K/64 parts",0.045056,0.045056,0.047104,4.23828e+07,hypothesis sample,0.00106307,0,296.139
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/64 atomicAdd",0.06144,0.057344,0.063488,4.23828e+07,hypothesis sample,0.00144964,2507,0.157011
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/64 atomicAdd",0.061504,0.05936,0.063488,4.23828e+07,hypothesis sample,0.00145115,2469,0.264926
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M1 fused",1.66605,1.62918,1.6681,4.23828e+07,hypothesis sample,0.0393095,0,165.263
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M1t fused, tables",1.43872,1.43462,1.58822,4.23828e+07,hypothesis sample,0.0339458,0,0.545551
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","E exact",0.227328,0.22528,0.229376,5.2576e+06,slice sample,0.043238,-1,-1
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","L live lists",0.014336,0.014336,0.014336,204800,hypothesis,0.07,-1,-1
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","P power",0.509952,0.507904,0.509952,4.20608e+07,pair sample,0.0121242,-1,-1
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","P power K/4",0.083968,0.083968,0.1536,4.20608e+07,pair sample,0.00199635,0,2.42371
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","P power K/16",0.036864,0.034816,0.036864,4.20608e+07,pair sample,0.000876446,0,2.41762
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","P power K/64",0.032768,0.032768,0.032768,4.20608e+07,pair sample,0.000779063,0,2.39936
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M0 floor",0.022528,0.022528,0.022528,5.31018e+06,row sample,0.00424242,-1,-1
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","F fold",0.006144,0.006144,0.006144,204800,hypothesis,0.03,-1,-1
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M2 cores 32x128",0.608256,0.575488,0.728064,1.68243e+08,hypothesis sample,0.00361534,0,2.39936
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 3xTF32 32x128",0.559104,0.557056,0.559104,1.68243e+08,hypothesis sample,0.00332319,0,13.7113
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 TF32 32x128",0.526336,0.524288,0.528384,1.68243e+08,hypothesis sample,0.00312842,0,312.102
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M2 cores K/4 parts",0.227328,0.200704,0.229376,1.68243e+08,hypothesis sample,0.00135119,0,0.631992
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 3xTF32 K/4 parts",0.188416,0.188416,0.188416,1.68243e+08,hypothesis sample,0.0011199,0,3.46402
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 TF32 K/4 parts",0.16384,0.16384,0.165888,1.68243e+08,hypothesis sample,0.000973828,0,304.367
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M2 cores K/4 atomicAdd",0.229376,0.202752,0.229376,1.68243e+08,hypothesis sample,0.00136336,514,0.631992
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 3xTF32 K/4 atomicAdd",0.188416,0.188416,0.190464,1.68243e+08,hypothesis sample,0.0011199,487,3.51285
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M2 cores K/16 parts",0.086016,0.083968,0.086016,1.68243e+08,hypothesis sample,0.00051126,0,0.279888
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 3xTF32 K/16 parts",0.079872,0.079872,0.08192,1.68243e+08,hypothesis sample,0.000474741,0,0.943244
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 TF32 K/16 parts",0.075776,0.065536,0.079872,1.68243e+08,hypothesis sample,0.000450396,0,302.933
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M2 cores K/16 atomicAdd",0.086016,0.085984,0.088064,1.68243e+08,hypothesis sample,0.00051126,7054,0.260914
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 3xTF32 K/16 atomicAdd",0.079904,0.079872,0.08192,1.68243e+08,hypothesis sample,0.000474932,7056,0.893364
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M2 cores K/64 parts",0.073728,0.069632,0.075808,1.68243e+08,hypothesis sample,0.000438223,0,0.14517
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 3xTF32 K/64 parts",0.077856,0.07376,0.077856,1.68243e+08,hypothesis sample,0.000462759,0,0.241305
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 TF32 K/64 parts",0.057344,0.055296,0.059392,1.68243e+08,hypothesis sample,0.00034084,0,302.611
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M2 cores K/64 atomicAdd",0.07376,0.071712,0.075808,1.68243e+08,hypothesis sample,0.000438413,10133,0.244564
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 3xTF32 K/64 atomicAdd",0.07376,0.069664,0.085024,1.68243e+08,hypothesis sample,0.000438413,9618,0.245471
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M1 fused",1.73978,1.73363,1.75002,1.68243e+08,hypothesis sample,0.0103408,0,171.273
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M1t fused, tables",1.57389,1.56979,1.58205,1.68243e+08,hypothesis sample,0.00935484,0,0.668103
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","E exact",2.43402,2.42586,2.43613,5.38378e+07,slice sample,0.0452101,-1,-1
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","L live lists",0.03072,0.028672,0.03072,2.09715e+06,hypothesis,0.0146484,-1,-1
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","P power",0.994304,0.97792,1.00659,4.30703e+08,pair sample,0.00230856,-1,-1
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","P power K/4",0.961536,0.955392,0.982016,4.30703e+08,pair sample,0.00223248,0,1.66183
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","P power K/16",1.31994,1.30355,1.32608,4.30703e+08,pair sample,0.00306461,0,1.62921
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","P power K/64",1.39366,1.38752,1.39571,4.30703e+08,pair sample,0.00323579,0,1.64393
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M0 floor",0.559104,0.557056,0.561152,5.38904e+07,row sample,0.0103748,-1,-1
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","F fold",0.024576,0.02048,0.024576,2.09715e+06,hypothesis,0.0117188,-1,-1
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M2 cores 32x128",1.26259,1.21344,1.88928,1.72281e+09,hypothesis sample,0.000732868,0,1.66183
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M3 3xTF32 32x128",1.6169,1.59437,2.03264,1.72281e+09,hypothesis sample,0.000938522,0,14.798
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M3 TF32 32x128",1.48582,1.42643,1.77459,1.72281e+09,hypothesis sample,0.000862442,0,337.52
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M2 cores K/4 parts",1.07827,0.98816,1.15405,1.72281e+09,hypothesis sample,0.00062588,0,0.599067
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M3 3xTF32 K/4 parts",1.45101,1.34451,1.47558,1.72281e+09,hypothesis sample,0.000842233,0,3.44516
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M3 TF32 K/4 parts",1.03322,1.01683,1.04141,1.72281e+09,hypothesis sample,0.000599727,0,329.62
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M2 cores K/4 atomicAdd",1.1008,0.992256,1.19501,1.72281e+09,hypothesis sample,0.000638956,21708,0.599067
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M3 3xTF32 K/4 atomicAdd",1.37728,1.35475,1.48582,1.72281e+09,hypothesis sample,0.000799438,19720,3.44516
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M2 cores K/16 parts",0.898048,0.887808,0.918528,1.72281e+09,hypothesis sample,0.000521269,0,0.281741
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M3 3xTF32 K/16 parts",1.19501,1.18886,1.20934,1.72281e+09,hypothesis sample,0.000693639,0,0.812855
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M3 TF32 K/16 parts",1.0455,1.03322,1.06189,1.72281e+09,hypothesis sample,0.00060686,0,328.116
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M2 cores K/16 atomicAdd",0.91648,0.88576,0.922624,1.72281e+09,hypothesis sample,0.000531968,38268,0.281741
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M3 3xTF32 K/16 atomicAdd",1.19296,1.18886,1.19706,1.72281e+09,hypothesis sample,0.00069245,27410,0.811279
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M2 cores K/64 parts",0.828448,0.828448,0.838688,1.72281e+09,hypothesis sample,0.00048087,0,0.131196
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M3 3xTF32 K/64 parts",1.17043,1.16429,1.17453,1.72281e+09,hypothesis sample,0.000679374,0,0.254277
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M3 TF32 K/64 parts",0.93696,0.930816,0.9472,1.72281e+09,hypothesis sample,0.000543856,0,327.658
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M2 cores K/64 atomicAdd",0.799776,0.787488,0.801824,1.72281e+09,hypothesis sample,0.000464228,55619,0.164412
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M3 3xTF32 K/64 atomicAdd",1.08851,1.08442,1.09466,1.72281e+09,hypothesis sample,0.000631823,54755,0.286601
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M1 fused",3.90554,3.84614,4.01203,1.72281e+09,hypothesis sample,0.00226696,0,167.293
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M1t fused, tables",4.41958,4.37453,4.46464,1.72281e+09,hypothesis sample,0.00256533,0,0.589442
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","E exact",0.943104,0.939008,0.945184,2.10304e+07,slice sample,0.0448448,-1,-1
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","Q image side",0.012288,0.01024,0.012288,420608,row sample,0.0292149,-1,-1
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","L live lists",0.034816,0.032768,0.03584,3.2768e+06,hypothesis,0.010625,-1,-1
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","P power",0.64512,0.626688,0.651264,6.72973e+08,pair sample,0.000958612,-1,-1
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","P power K/4",0.339968,0.33792,0.370688,6.72973e+08,pair sample,0.000505173,0,1.6467
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","P power K/16",0.438272,0.43008,0.468992,6.72973e+08,pair sample,0.000651248,0,1.69203
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","P power K/64",0.477184,0.464896,0.495616,6.72973e+08,pair sample,0.000709069,0,1.69203
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M0 floor",0.208896,0.208896,0.208896,2.12407e+07,row sample,0.0098347,-1,-1
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","F fold",0.028672,0.024576,0.028672,3.2768e+06,hypothesis,0.00875,-1,-1
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M2 cores 32x128",1.11718,1.1008,1.4121,6.72973e+08,hypothesis sample,0.00166007,0,1.6467
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M3 3xTF32 32x128",1.01274,0.9984,1.02912,6.72973e+08,hypothesis sample,0.00150487,0,15.1741
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M3 TF32 32x128",1.03936,0.963584,1.13562,6.72973e+08,hypothesis sample,0.00154443,0,384.756
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M2 cores K/4 parts",0.423936,0.415744,0.43008,6.72973e+08,hypothesis sample,0.000629945,0,0.505391
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M3 3xTF32 K/4 parts",0.528384,0.516096,0.534528,6.72973e+08,hypothesis sample,0.000785149,0,3.67629
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M3 TF32 K/4 parts",0.493568,0.45056,0.530432,6.72973e+08,hypothesis sample,0.000733414,0,377.547
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M2 cores K/4 atomicAdd",0.446464,0.440352,0.452608,6.72973e+08,hypothesis sample,0.000663421,9731,0.505391
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M3 3xTF32 K/4 atomicAdd",0.555008,0.54272,0.567296,6.72973e+08,hypothesis sample,0.000824711,10144,3.76976
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M2 cores K/16 parts",0.32768,0.319488,0.333824,6.72973e+08,hypothesis sample,0.000486914,0,0.225308
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M3 3xTF32 K/16 parts",0.479232,0.475136,0.483328,6.72973e+08,hypothesis sample,0.000712112,0,1.03293
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M3 TF32 K/16 parts",0.360448,0.3584,0.366592,6.72973e+08,hypothesis sample,0.000535606,0,375.144
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M2 cores K/16 atomicAdd",0.370688,0.366592,0.387072,6.72973e+08,hypothesis sample,0.000550822,20875,0.225308
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M3 3xTF32 K/16 atomicAdd",0.493568,0.489472,0.495616,6.72973e+08,hypothesis sample,0.000733414,19472,1.03293
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M2 cores K/64 parts",0.34,0.335904,0.346144,6.72973e+08,hypothesis sample,0.000505221,0,0.157646
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M3 3xTF32 K/64 parts",0.434208,0.43216,0.44032,6.72973e+08,hypothesis sample,0.000645209,0,0.26495
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M3 TF32 K/64 parts",0.33792,0.335872,0.342016,6.72973e+08,hypothesis sample,0.00050213,0,374.405
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M2 cores K/64 atomicAdd",0.348192,0.344096,0.352288,6.72973e+08,hypothesis sample,0.000517394,30708,0.154059
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M3 3xTF32 K/64 atomicAdd",0.411712,0.409632,0.428064,6.72973e+08,hypothesis sample,0.000611781,30950,0.293576
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M1 fused",2.49344,2.32141,2.80781,6.72973e+08,hypothesis sample,0.00370511,0,169.373
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M1t fused, tables",2.66752,2.38899,3.46317,6.72973e+08,hypothesis sample,0.00396379,0,0.556653
window,"n=128 N=256 box c64 I=8 R=1024 T=32","E exact",0.135168,0.13312,0.135168,6.72973e+06,slice sample,0.0200852,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","P power",0.52224,0.518144,0.524288,5.38378e+07,pair sample,0.00970024,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","P power K/4",0.083968,0.083936,0.165888,5.38378e+07,pair sample,0.00155965,0,1.47944
window,"n=128 N=256 box c64 I=8 R=1024 T=32","P power K/16",0.036864,0.036864,0.036864,5.38378e+07,pair sample,0.000684723,0,1.47944
window,"n=128 N=256 box c64 I=8 R=1024 T=32","P power K/64",0.04096,0.04096,0.04096,5.38378e+07,pair sample,0.000760803,0,1.45549
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M0 floor",0.028672,0.026592,0.028672,6.7823e+06,row sample,0.00422747,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","F fold",0.01024,0.008192,0.01024,262144,hypothesis,0.0390625,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores 128x64",1.67834,1.6681,1.68038,1.72281e+09,hypothesis sample,0.000974185,0,1.45549
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 128x64",1.03731,1.03731,1.04141,1.72281e+09,hypothesis sample,0.000602105,0,12.4986
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 TF32 128x64",0.754688,0.75264,0.754688,1.72281e+09,hypothesis sample,0.000438056,0,300.288
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores K/4 parts",0.479232,0.479232,0.479232,1.72281e+09,hypothesis sample,0.000278169,0,0.82922
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 K/4 parts",0.344064,0.331776,0.3584,1.72281e+09,hypothesis sample,0.000199711,0,3.35053
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 TF32 K/4 parts",0.264192,0.262144,0.26624,1.72281e+09,hypothesis sample,0.000153349,0,294.896
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",0.475136,0.475136,0.48128,1.72281e+09,hypothesis sample,0.000275791,6037,0.733837
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",0.333824,0.331776,0.344064,1.72281e+09,hypothesis sample,0.000193767,2470,3.3386
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores K/16 parts",0.507904,0.49152,0.516064,1.72281e+09,hypothesis sample,0.000294811,0,0.241054
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 K/16 parts",0.442368,0.44032,0.444416,1.72281e+09,hypothesis sample,0.000256771,0,0.704935
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 TF32 K/16 parts",0.303104,0.29696,0.321536,1.72281e+09,hypothesis sample,0.000175936,0,292.307
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",0.540672,0.516096,0.550912,1.72281e+09,hypothesis sample,0.000313831,23419,0.250883
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",0.354304,0.354304,0.366592,1.72281e+09,hypothesis sample,0.000205655,22899,0.772011
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores K/64 parts",0.55296,0.548864,0.555008,1.72281e+09,hypothesis sample,0.000320964,0,0.161844
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 K/64 parts",0.530432,0.526336,0.534528,1.72281e+09,hypothesis sample,0.000307888,0,0.219614
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 TF32 K/64 parts",0.36864,0.366592,0.372736,1.72281e+09,hypothesis sample,0.000213976,0,291.95
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",0.548864,0.546784,0.550912,1.72281e+09,hypothesis sample,0.000318586,33715,0.188229
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",0.446464,0.444416,0.448512,1.72281e+09,hypothesis sample,0.000259149,24497,0.241787
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M1 fused",2.20262,2.16371,2.2272,1.72281e+09,hypothesis sample,0.00127851,0,79.8839
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M1t fused, tables",2.47706,2.46682,2.52416,1.72281e+09,hypothesis sample,0.0014378,0,0.763434
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","E exact",0.825344,0.820224,0.831488,6.72973e+06,slice sample,0.122642,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","P power",0.524288,0.52224,0.526336,5.38378e+07,pair sample,0.00973828,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","P power K/4",0.083968,0.08192,0.169984,5.38378e+07,pair sample,0.00155965,0,1.54109
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","P power K/16",0.036864,0.036864,0.036864,5.38378e+07,pair sample,0.000684723,0,1.61
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","P power K/64",0.04096,0.04096,0.04096,5.38378e+07,pair sample,0.000760803,0,1.54109
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M0 floor",0.028672,0.026592,0.028672,6.7823e+06,row sample,0.00422747,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","F fold",0.01024,0.008192,0.01024,262144,hypothesis,0.0390625,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores 128x64",1.67837,1.66605,1.68038,1.72281e+09,hypothesis sample,0.000974204,0,1.58703
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 128x64",1.03731,1.03526,1.04141,1.72281e+09,hypothesis sample,0.000602105,0,13.2695
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 TF32 128x64",0.754688,0.75264,0.754688,1.72281e+09,hypothesis sample,0.000438056,0,318.875
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/4 parts",0.479264,0.479232,0.48128,1.72281e+09,hypothesis sample,0.000278187,0,0.635761
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/4 parts",0.346112,0.333824,0.354304,1.72281e+09,hypothesis sample,0.0002009,0,3.28314
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 TF32 K/4 parts",0.264192,0.264192,0.26624,1.72281e+09,hypothesis sample,0.000153349,0,312.636
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",0.477184,0.475136,0.483328,1.72281e+09,hypothesis sample,0.00027698,4372,0.635761
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",0.335872,0.331776,0.339968,1.72281e+09,hypothesis sample,0.000194956,3319,3.28314
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/16 parts",0.507904,0.489472,0.516096,1.72281e+09,hypothesis sample,0.000294811,0,0.300226
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/16 parts",0.442368,0.436224,0.444416,1.72281e+09,hypothesis sample,0.000256771,0,0.800914
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 TF32 K/16 parts",0.313344,0.29696,0.321536,1.72281e+09,hypothesis sample,0.00018188,0,311.118
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",0.544768,0.514048,0.550912,1.72281e+09,hypothesis sample,0.000316209,22392,0.300226
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",0.354304,0.354304,0.364544,1.72281e+09,hypothesis sample,0.000205655,21148,0.823318
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/64 parts",0.55296,0.548864,0.557056,1.72281e+09,hypothesis sample,0.000320964,0,0.167428
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/64 parts",0.530432,0.528384,0.536576,1.72281e+09,hypothesis sample,0.000307888,0,0.270596
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 TF32 K/64 parts",0.36864,0.364576,0.374784,1.72281e+09,hypothesis sample,0.000213976,0,310.837
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",0.548864,0.548864,0.55296,1.72281e+09,hypothesis sample,0.000318586,36784,0.170657
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",0.446464,0.444416,0.448512,1.72281e+09,hypothesis sample,0.000259149,24037,0.300226
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M1 fused",19.9987,19.8246,20.0581,1.72281e+09,hypothesis sample,0.0116082,0,71.7367
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M1t fused, tables",28.2685,27.946,28.6372,1.72281e+09,hypothesis sample,0.0164084,0,0.825147
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","E exact",1.34451,1.33837,1.35066,6.72973e+06,slice sample,0.199787,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","P power",0.524288,0.518144,0.526336,5.38378e+07,pair sample,0.00973828,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","P power K/4",0.083968,0.083968,0.172032,5.38378e+07,pair sample,0.00155965,0,1.37759
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","P power K/16",0.036864,0.036864,0.036864,5.38378e+07,pair sample,0.000684723,0,1.3917
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","P power K/64",0.04096,0.04096,0.04096,5.38378e+07,pair sample,0.000760803,0,1.45292
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M0 floor",0.028672,0.026624,0.028672,6.7823e+06,row sample,0.00422747,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","F fold",0.01024,0.008192,0.01024,262144,hypothesis,0.0390625,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores 128x64",1.67834,1.66608,1.68243,1.72281e+09,hypothesis sample,0.000974185,0,1.37759
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 128x64",1.03731,1.03731,1.04141,1.72281e+09,hypothesis sample,0.000602105,0,12.5686
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 TF32 128x64",0.754688,0.74752,0.756736,1.72281e+09,hypothesis sample,0.000438056,0,322.2
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores K/4 parts",0.48128,0.479232,0.48128,1.72281e+09,hypothesis sample,0.000279358,0,0.567546
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/4 parts",0.339968,0.329728,0.352256,1.72281e+09,hypothesis sample,0.000197333,0,3.21438
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 TF32 K/4 parts",0.264192,0.264192,0.26624,1.72281e+09,hypothesis sample,0.000153349,0,313.19
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",0.477184,0.475136,0.48128,1.72281e+09,hypothesis sample,0.00027698,3247,0.567546
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",0.333824,0.329728,0.346144,1.72281e+09,hypothesis sample,0.000193767,2109,3.17682
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores K/16 parts",0.507904,0.489472,0.514048,1.72281e+09,hypothesis sample,0.000294811,0,0.280572
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/16 parts",0.442368,0.44032,0.446464,1.72281e+09,hypothesis sample,0.000256771,0,0.885217
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 TF32 K/16 parts",0.305152,0.299008,0.319488,1.72281e+09,hypothesis sample,0.000177125,0,311.268
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",0.540672,0.509952,0.550912,1.72281e+09,hypothesis sample,0.000313831,17361,0.280572
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",0.356352,0.354304,0.364544,1.72281e+09,hypothesis sample,0.000206843,18288,0.84765
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores K/64 parts",0.55296,0.55296,0.557056,1.72281e+09,hypothesis sample,0.000320964,0,0.187363
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/64 parts",0.530432,0.528384,0.530432,1.72281e+09,hypothesis sample,0.000307888,0,0.262025
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 TF32 K/64 parts",0.36864,0.366592,0.370688,1.72281e+09,hypothesis sample,0.000213976,0,310.815
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",0.548864,0.546816,0.550912,1.72281e+09,hypothesis sample,0.000318586,27915,0.187363
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",0.446464,0.444416,0.448512,1.72281e+09,hypothesis sample,0.000259149,18769,0.280934
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M1 fused",22.0191,21.929,22.4123,1.72281e+09,hypothesis sample,0.0127809,0,66.4425
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M1t fused, tables",22.4532,22.2075,22.7133,1.72281e+09,hypothesis sample,0.0130329,0,0.895003
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","E exact",0.321536,0.319488,0.325632,6.72973e+06,slice sample,0.0477785,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","E coarse",0.23552,0.23552,0.237568,6.72973e+06,slice sample,0.034997,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","P power",0.52224,0.52224,0.524288,5.38378e+07,pair sample,0.00970024,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","P power K/4",0.083968,0.08192,0.167936,5.38378e+07,pair sample,0.00155965,0,1.97208
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","P power K/16",0.036864,0.036864,0.036864,5.38378e+07,pair sample,0.000684723,0,1.96327
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","P power K/64",0.04096,0.04096,0.04096,5.38378e+07,pair sample,0.000760803,0,1.96621
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M0 floor",0.028672,0.028672,0.028672,6.7823e+06,row sample,0.00422747,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","F fold",0.01024,0.008192,0.01024,262144,hypothesis,0.0390625,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores 128x64",1.67834,1.66605,1.68448,1.72281e+09,hypothesis sample,0.000974185,0,1.98383
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 128x64",1.03731,1.03117,1.05779,1.72281e+09,hypothesis sample,0.000602105,0,17.202
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 TF32 128x64",0.754688,0.74752,0.754688,1.72281e+09,hypothesis sample,0.000438056,0,318.747
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores K/4 parts",0.479232,0.475136,0.479232,1.72281e+09,hypothesis sample,0.000278169,0,0.967236
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 K/4 parts",0.346112,0.335872,0.362496,1.72281e+09,hypothesis sample,0.0002009,0,4.06797
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 TF32 K/4 parts",0.264192,0.262144,0.26624,1.72281e+09,hypothesis sample,0.000153349,0,308.975
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores K/4 atomicAdd",0.475136,0.47104,0.477184,1.72281e+09,hypothesis sample,0.000275791,10286,0.967236
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 K/4 atomicAdd",0.33792,0.333824,0.339968,1.72281e+09,hypothesis sample,0.000196145,6736,4.06797
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores K/16 parts",0.512,0.487424,0.514048,1.72281e+09,hypothesis sample,0.000297189,0,0.432143
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 K/16 parts",0.442368,0.44032,0.444416,1.72281e+09,hypothesis sample,0.000256771,0,0.94573
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 TF32 K/16 parts",0.315392,0.299008,0.321536,1.72281e+09,hypothesis sample,0.000183068,0,306.532
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores K/16 atomicAdd",0.54272,0.514048,0.550912,1.72281e+09,hypothesis sample,0.00031502,41600,0.432143
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 K/16 atomicAdd",0.356352,0.354304,0.362496,1.72281e+09,hypothesis sample,0.000206843,39199,0.956009
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores K/64 parts",0.550912,0.550912,0.557056,1.72281e+09,hypothesis sample,0.000319775,0,0.157355
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 K/64 parts",0.530432,0.528384,0.536576,1.72281e+09,hypothesis sample,0.000307888,0,0.285691
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 TF32 K/64 parts",0.36864,0.366592,0.374784,1.72281e+09,hypothesis sample,0.000213976,0,306.015
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores K/64 atomicAdd",0.548864,0.546816,0.550912,1.72281e+09,hypothesis sample,0.000318586,58227,0.189774
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 K/64 atomicAdd",0.446464,0.444416,0.448512,1.72281e+09,hypothesis sample,0.000259149,43567,0.285691
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M1 fused",4.02637,4.00179,4.0489,1.72281e+09,hypothesis sample,0.00233709,0,147.675
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M1t fused, tables",4.61824,4.59162,4.63462,1.72281e+09,hypothesis sample,0.00268064,0,0.79437
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M1 fused, coarse",2.96346,2.95117,2.97779,1.72281e+09,hypothesis sample,0.00172013,0,3473.52
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","E exact",1.47558,1.47149,1.47766,3.286e+07,slice sample,0.0449052,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","Q image side",0.006144,0.006144,0.006144,13144,row sample,0.467438,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","L live lists",0.01024,0.01024,0.01024,5000,hypothesis,2.048,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","P power",0.748544,0.713728,0.756736,3.286e+07,pair sample,0.0227798,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","P power K/4",0.546816,0.54272,0.55296,3.286e+07,pair sample,0.0166408,0,1.7889
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","P power K/16",0.777216,0.77312,0.779264,3.286e+07,pair sample,0.0236523,0,1.78271
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","P power K/64",0.80384,0.785408,0.805888,3.286e+07,pair sample,0.0244626,0,1.81056
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M0 floor",0.335872,0.331808,0.335904,3.28666e+07,row sample,0.0102193,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","F fold",0.004128,0.004096,0.006144,5000,hypothesis,0.8256,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores 8x128",0.473088,0.468992,0.475136,3.286e+07,hypothesis sample,0.0143971,0,1.80746
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 8x128",0.45056,0.448512,0.452608,3.286e+07,hypothesis sample,0.0137115,0,14.1779
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 TF32 8x128",0.649216,0.643072,0.651264,3.286e+07,hypothesis sample,0.019757,0,382.914
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores K/4 parts",0.475136,0.464896,0.48128,3.286e+07,hypothesis sample,0.0144594,0,0.616407
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 K/4 parts",0.452608,0.446464,0.4608,3.286e+07,hypothesis sample,0.0137738,0,3.20848
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 TF32 K/4 parts",0.60416,0.598016,0.606208,3.286e+07,hypothesis sample,0.0183859,0,373.567
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores K/4 atomicAdd",0.479232,0.47104,0.483328,3.286e+07,hypothesis sample,0.0145841,250,0.594751
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 K/4 atomicAdd",0.45056,0.444416,0.4608,3.286e+07,hypothesis sample,0.0137115,308,3.25852
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores K/16 parts",0.526336,0.518144,0.538624,3.286e+07,hypothesis sample,0.0160175,0,0.222158
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 K/16 parts",0.530432,0.526336,0.536576,3.286e+07,hypothesis sample,0.0161422,0,0.994782
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 TF32 K/16 parts",0.715744,0.713728,0.723968,3.286e+07,hypothesis sample,0.0217816,0,371.828
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores K/16 atomicAdd",0.536576,0.530432,0.54272,3.286e+07,hypothesis sample,0.0163292,1120,0.249496
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 K/16 atomicAdd",0.530432,0.526336,0.538624,3.286e+07,hypothesis sample,0.0161422,1118,0.945458
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores K/64 parts",0.520192,0.514048,0.526336,3.286e+07,hypothesis sample,0.0158306,0,0.126542
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 K/64 parts",0.518144,0.514048,0.524288,3.286e+07,hypothesis sample,0.0157682,0,0.230942
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 TF32 K/64 parts",0.667648,0.657408,0.671744,3.286e+07,hypothesis sample,0.020318,0,371.076
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores K/64 atomicAdd",0.520192,0.514048,0.52224,3.286e+07,hypothesis sample,0.0158306,1861,0.15312
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 K/64 atomicAdd",0.516096,0.514048,0.520192,3.286e+07,hypothesis sample,0.0157059,1905,0.243759
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M1 fused",2.13504,2.1248,2.14528,3.286e+07,hypothesis sample,0.0649738,0,56.6775
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M1t fused, tables",2.01626,2.01216,2.0265,3.286e+07,hypothesis sample,0.061359,0,0.288936
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","E exact",0.03072,0.030688,0.03072,657200,slice sample,0.0467438,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","Q image side",0.018432,0.016384,0.018432,1.5247e+06,row sample,0.0120889,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","L live lists",0.02048,0.018432,0.02048,640000,hypothesis,0.032,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","P power",0.407552,0.329728,0.446464,2.10304e+07,pair sample,0.0193792,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","P power K/4",0.075776,0.075776,0.106496,2.10304e+07,pair sample,0.00360317,0,1.50452
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","P power K/16",0.024576,0.024576,0.024576,2.10304e+07,pair sample,0.00116859,0,1.50452
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","P power K/64",0.022528,0.022528,0.022528,2.10304e+07,pair sample,0.00107121,0,1.50452
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M0 floor",0.008192,0.008192,0.008192,867504,row sample,0.00944318,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","F fold",0.014336,0.014336,0.014336,640000,hypothesis,0.0224,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores 128x64",2.05517,2.05107,2.10022,4.20608e+09,hypothesis sample,0.000488618,0,1.50452
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 128x64",1.37728,1.36704,1.38752,4.20608e+09,hypothesis sample,0.00032745,0,14.3994
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 TF32 128x64",1.13562,1.13357,1.13971,4.20608e+09,hypothesis sample,0.000269994,0,316.287
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores K/4 parts",1.62509,1.61894,1.63942,4.20608e+09,hypothesis sample,0.000386366,0,0.644793
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 K/4 parts",1.11923,1.0967,1.12947,4.20608e+09,hypothesis sample,0.000266099,0,3.04511
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 TF32 K/4 parts",0.90624,0.898048,0.922624,4.20608e+09,hypothesis sample,0.00021546,0,310.381
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores K/4 atomicAdd",1.61894,1.6128,1.63328,4.20608e+09,hypothesis sample,0.000384906,0,0.644793
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 K/4 atomicAdd",1.11718,1.10694,1.12538,4.20608e+09,hypothesis sample,0.000265612,274,3.04511
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores K/16 parts",1.43053,1.42438,1.43667,4.20608e+09,hypothesis sample,0.00034011,0,0.26684
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 K/16 parts",1.09875,1.0967,1.1008,4.20608e+09,hypothesis sample,0.000261229,0,0.833237
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 TF32 K/16 parts",0.898048,0.87552,0.902144,4.20608e+09,hypothesis sample,0.000213512,0,308.029
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores K/16 atomicAdd",1.41824,1.41414,1.42438,4.20608e+09,hypothesis sample,0.000337188,1608,0.26684
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 K/16 atomicAdd",1.08032,1.07622,1.08237,4.20608e+09,hypothesis sample,0.000256847,1084,0.845224
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores K/64 parts",1.65581,1.65376,1.6599,4.20608e+09,hypothesis sample,0.00039367,0,0.144613
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 K/64 parts",1.6128,1.61075,1.61485,4.20608e+09,hypothesis sample,0.000383445,0,0.266833
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 TF32 K/64 parts",1.1561,1.15405,1.16634,4.20608e+09,hypothesis sample,0.000274863,0,307.474
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores K/64 atomicAdd",1.6169,1.6128,1.62099,4.20608e+09,hypothesis sample,0.000384419,761,0.183194
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 K/64 atomicAdd",1.43462,1.43258,1.44691,4.20608e+09,hypothesis sample,0.000341083,3958,0.266833
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M1 fused",4.25779,4.24755,4.26598,4.20608e+09,hypothesis sample,0.00101229,0,836.284
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M1t fused, tables",6.45427,6.44608,6.46246,4.20608e+09,hypothesis sample,0.00153451,0,2.03071
split,"n=256 N=512 linear c64 I=1 R=128 T=9","E exact",0.497664,0.493568,0.505856,3.33133e+06,slice sample,0.149389,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","Q image side",0.008192,0.008192,0.008192,260260,row sample,0.0314762,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","L live lists",0.008192,0.008192,0.008192,1152,hypothesis,7.11111,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","P power",1.93024,1.92205,1.94048,3.33133e+06,pair sample,0.579421,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","P power K/4",0.3072,0.3072,0.497664,3.33133e+06,pair sample,0.0922155,0,1.55968
split,"n=256 N=512 linear c64 I=1 R=128 T=9","P power K/16",0.08192,0.08192,0.08192,3.33133e+06,pair sample,0.0245908,0,1.55968
split,"n=256 N=512 linear c64 I=1 R=128 T=9","P power K/64",0.028672,0.026624,0.032768,3.33133e+06,pair sample,0.00860678,0,1.55968
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M0 floor",0.016384,0.016384,0.016384,3.35735e+06,row sample,0.00488003,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","F fold",0.004096,0.004096,0.004128,1152,hypothesis,3.55556,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores 32x128",2.34803,2.348,2.97987,2.9982e+07,hypothesis sample,0.0783148,0,1.55968
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 32x128",2.29683,2.29274,2.30298,2.9982e+07,hypothesis sample,0.0766072,0,25.9023
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 TF32 32x128",2.16371,2.15552,2.16576,2.9982e+07,hypothesis sample,0.0721671,0,191.032
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/4 parts",0.59392,0.591872,0.59392,2.9982e+07,hypothesis sample,0.0198093,0,0.543608
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/4 parts",0.587776,0.58368,0.589824,2.9982e+07,hypothesis sample,0.0196043,0,6.15759
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 TF32 K/4 parts",0.548864,0.546784,0.550912,2.9982e+07,hypothesis sample,0.0183065,0,173.043
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/4 atomicAdd",0.595968,0.59392,0.595968,2.9982e+07,hypothesis sample,0.0198776,0,0.549308
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/4 atomicAdd",0.587776,0.585728,0.591872,2.9982e+07,hypothesis sample,0.0196043,138,6.16474
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/16 parts",0.155648,0.155648,0.155648,2.9982e+07,hypothesis sample,0.00519139,0,0.212028
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/16 parts",0.157696,0.155648,0.157696,2.9982e+07,hypothesis sample,0.0052597,0,1.68221
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 TF32 K/16 parts",0.147456,0.145408,0.147456,2.9982e+07,hypothesis sample,0.00491816,0,168.773
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/16 atomicAdd",0.157696,0.157664,0.157696,2.9982e+07,hypothesis sample,0.0052597,253,0.212028
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/16 atomicAdd",0.155648,0.155648,0.157696,2.9982e+07,hypothesis sample,0.00519139,286,1.67865
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/64 parts",0.047104,0.045056,0.047104,2.9982e+07,hypothesis sample,0.00157108,0,0.10929
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/64 parts",0.047104,0.047104,0.049152,2.9982e+07,hypothesis sample,0.00157108,0,0.361799
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 TF32 K/64 parts",0.045056,0.043008,0.045056,2.9982e+07,hypothesis sample,0.00150277,0,167.513
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/64 atomicAdd",0.047104,0.047104,0.047104,2.9982e+07,hypothesis sample,0.00157108,455,0.129144
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/64 atomicAdd",0.049152,0.049152,0.049152,2.9982e+07,hypothesis sample,0.00163939,475,0.358955
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M1 fused",5.92384,5.90336,5.94842,2.9982e+07,hypothesis sample,0.19758,0,169.376
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M1t fused, tables",5.84602,5.82758,5.8665,2.9982e+07,hypothesis sample,0.194985,0,0.20392
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","E exact",2.11251,2.11046,2.11251,6.72973e+06,slice sample,0.313908,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","Q image side",0.014336,0.014304,0.014336,262880,row sample,0.0545344,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.016384,262144,hypothesis,0.0546875,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","P power",2.05107,2.03878,2.05722,5.38378e+07,pair sample,0.0380972,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","P power K/4",0.555008,0.55296,0.598016,5.38378e+07,pair sample,0.0103089,0,2.01841
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","P power K/16",0.3072,0.303104,0.311296,5.38378e+07,pair sample,0.00570603,0,2.01841
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","P power K/64",0.309248,0.292864,0.313344,5.38378e+07,pair sample,0.00574407,0,1.97147
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M0 floor",0.137216,0.12288,0.14336,6.7823e+06,row sample,0.0202315,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","F fold",0.012288,0.01024,0.012288,262144,hypothesis,0.046875,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores 32x64",10.3967,10.3926,10.3987,1.72281e+09,hypothesis sample,0.00603472,0,2.06535
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M3d FP64 MMA 32x64",11.5098,11.4749,11.6019,1.72281e+09,hypothesis sample,0.0066808,0,2.06535
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores K/4 parts",8.97638,8.92518,9.01734,1.72281e+09,hypothesis sample,0.00521031,0,1.69661
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",8.95386,8.92109,9.02144,1.72281e+09,hypothesis sample,0.00519724,0,1.69661
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores K/16 parts",8.02611,7.95034,8.03021,1.72281e+09,hypothesis sample,0.00465873,0,1.51772
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",8.02816,7.95034,8.03226,1.72281e+09,hypothesis sample,0.00465992,0,1.51772
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores K/64 parts",8.00768,7.97082,8.05888,1.72281e+09,hypothesis sample,0.00464803,0,1.54143
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",8.06093,7.98925,8.06093,1.72281e+09,hypothesis sample,0.00467894,0,1.54143
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M1 fused",60.6833,60.628,60.7857,1.72281e+09,hypothesis sample,0.0352234,0,153.558
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M1t fused, tables",45.0376,44.713,45.056,1.72281e+09,hypothesis sample,0.0261419,0,1.56514
type,"n=256 N=512 linear c128 I=8 R=256 T=32","E exact",2.08794,2.08794,2.09408,6.66266e+06,slice sample,0.313379,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","Q image side",0.034784,0.034784,0.036864,1.04104e+06,row sample,0.0334127,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","L live lists",0.012288,0.012288,0.012288,65536,hypothesis,0.1875,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","P power",8.00154,7.99539,8.06298,5.33012e+07,pair sample,0.150119,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","P power K/4",2.01421,1.99578,2.05926,5.33012e+07,pair sample,0.0377891,0,3.15446
type,"n=256 N=512 linear c128 I=8 R=256 T=32","P power K/16",0.571392,0.555008,0.577536,5.33012e+07,pair sample,0.01072,0,3.15446
type,"n=256 N=512 linear c128 I=8 R=256 T=32","P power K/64",0.335872,0.331776,0.33792,5.33012e+07,pair sample,0.00630139,0,3.177
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M0 floor",0.126976,0.120832,0.129024,6.87086e+06,row sample,0.0184804,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","F fold",0.006144,0.006144,0.006144,65536,hypothesis,0.09375,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores 32x64",23.8653,23.8428,23.9186,1.70564e+09,hypothesis sample,0.013992,0,3.19953
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M3d FP64 MMA 32x64",24.617,24.6047,24.6292,1.70564e+09,hypothesis sample,0.0144327,0,3.19953
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores K/4 parts",10.0792,10.069,10.0874,1.70564e+09,hypothesis sample,0.00590936,0,2.07293
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores K/4 atomicAdd",10.1202,10.069,10.1325,1.70564e+09,hypothesis sample,0.00593337,2859,2.07293
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores K/16 parts",8.82893,8.79206,8.92518,1.70564e+09,hypothesis sample,0.00517631,0,1.57723
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores K/16 atomicAdd",8.83712,8.80845,8.93952,1.70564e+09,hypothesis sample,0.00518112,6407,1.57723
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores K/64 parts",7.87456,7.86227,7.95034,1.70564e+09,hypothesis sample,0.00461678,0,1.66736
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores K/64 atomicAdd",7.89709,7.86227,7.95238,1.70564e+09,hypothesis sample,0.00462999,10354,1.66736
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M1 fused",68.3243,68.2506,68.4083,1.70564e+09,hypothesis sample,0.0400579,0,664.109
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M1t fused, tables",52.7514,52.694,52.7821,1.70564e+09,hypothesis sample,0.0309276,0,1.96027
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K1 samples, atomicAdd",0.137216,0.13312,0.14336,4.23828e+07,hypothesis sample,0.00323754,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K2 samples, owner",0.159744,0.157696,0.159744,4.23828e+07,hypothesis sample,0.00376907,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","shells, segments",0.018432,0.018432,0.018432,52576,image sample,0.350578,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K1 whole",0.159744,0.157696,0.165888,4.23828e+07,hypothesis sample,0.00376907,540,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K2 whole",0.17408,0.17408,0.176128,4.23828e+07,hypothesis sample,0.00410732,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K3 whole",0.95744,0.920576,1.03117,4.23828e+07,hypothesis sample,0.0225903,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K1 samples, atomicAdd",0.135168,0.135168,0.137216,4.23828e+07,hypothesis sample,0.00318922,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K2 samples, owner",0.159744,0.157696,0.159744,4.23828e+07,hypothesis sample,0.00376907,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","shells, segments",0.120832,0.120832,0.120832,52576,image sample,2.29824,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K1 whole",0.319488,0.31744,0.321536,4.23828e+07,hypothesis sample,0.00753815,56,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K2 whole",0.27648,0.27648,0.278528,4.23828e+07,hypothesis sample,0.0065234,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K3 whole",0.973824,0.945152,0.9984,4.23828e+07,hypothesis sample,0.0229769,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","L live lists",0.01024,0.01024,0.01024,32768,hypothesis,0.3125,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K1 samples, atomicAdd",0.323584,0.305184,0.32768,2.15351e+08,hypothesis sample,0.00150259,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K2 samples, owner",0.53248,0.53248,0.534528,2.15351e+08,hypothesis sample,0.00247261,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","shells, segments",0.018432,0.018432,0.018432,52576,image sample,0.350578,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K1 whole",0.350208,0.329728,0.352256,2.15351e+08,hypothesis sample,0.00162622,557,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K2 whole",0.550912,0.548864,0.550912,2.15351e+08,hypothesis sample,0.0025582,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K3 whole",1.87494,1.86675,1.88723,2.15351e+08,hypothesis sample,0.00870644,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K1 samples, atomicAdd",0.137216,0.13312,0.139264,4.23828e+07,hypothesis sample,0.00323754,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K2 samples, owner",0.159744,0.157696,0.159744,4.23828e+07,hypothesis sample,0.00376907,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","shells, owner walk",0.026624,0.026624,0.028672,52576,image sample,0.506391,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K1 whole",0.16384,0.159744,0.167936,4.23828e+07,hypothesis sample,0.00386572,533,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K2 whole",0.18432,0.182272,0.18432,4.23828e+07,hypothesis sample,0.00434893,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K1 samples, atomicAdd",0.135168,0.135168,0.141312,4.23828e+07,hypothesis sample,0.00318922,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K2 samples, owner",0.159744,0.159744,0.159744,4.23828e+07,hypothesis sample,0.00376907,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","shells, owner walk",0.038912,0.036896,0.038912,52576,image sample,0.74011,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K1 whole",0.17408,0.172032,0.176128,4.23828e+07,hypothesis sample,0.00410732,60,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K2 whole",0.19456,0.19456,0.19456,4.23828e+07,hypothesis sample,0.00459054,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","L live lists",0.01024,0.01024,0.01024,32768,hypothesis,0.3125,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K1 samples, atomicAdd",0.325632,0.323584,0.329728,2.15351e+08,hypothesis sample,0.0015121,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K2 samples, owner",0.53248,0.53248,0.534528,2.15351e+08,hypothesis sample,0.00247261,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","shells, owner walk",0.028672,0.026624,0.028672,52576,image sample,0.545344,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K1 whole",0.352256,0.333824,0.354304,2.15351e+08,hypothesis sample,0.00163573,555,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K2 whole",0.559104,0.557056,0.559104,2.15351e+08,hypothesis sample,0.00259624,0,-1
```
