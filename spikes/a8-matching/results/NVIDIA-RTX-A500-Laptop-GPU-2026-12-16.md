# A8 matching spike: NVIDIA RTX A500 Laptop GPU, 2026-12-16

## Machine

- GPU: NVIDIA RTX A500 Laptop GPU
- Compute capability: 8.6
- Multiprocessors: 16
- Memory: 3904 MiB, 3826 MiB free
- CUDA runtime: 12.9, driver API: 12.2, compiled with CUDA 12.9
- TF32 MMA unit: built
- FP64 MMA unit: built
- cuBLAS mark: built
- Driver: 535.309.01
- Power limit: [N/A]
- Toolkit: Cuda compilation tools, release 12.9, V12.9.86 Build cuda_12.9.r12.9/compiler.36037853_0 
- Host compiler: g++-12 (Debian 12.2.0-14+deb12u1) 12.2.0
- CMake: cmake version 3.25.1
- Architectures: 86
- Commit: 2db778326 (with local changes)
- Host: Linux 6.1.0-58-amd64 x86_64
- The sweep took: 323 s

## Tensor-core units

- tf32: built, and a small product is right
- f64: built, and a small product is right

## Check

<details><summary>check: passed</summary>


#### check: n=32 N=64 box c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.009 | 0.009 | 1.00 | 0.9362 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 2.308 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 23.95 | hypothesis |  |  |
| P power | 0.028 | 0.028 | 1.00 | 0.5383 | pair sample |  |  |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.2904 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 8.533 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.638 | row sample |  |  |
| M2 cores 8x128 | 0.032 | 0.032 | 1.00 | 2.06 | hypothesis sample | 0 | 0.629 |
| M2 cores 8x128, Q p in scratch | 0.032 | 0.032 | 1.00 | 2.06 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 8x128 | 0.029 | 0.029 | 1.00 | 1.861 | hypothesis sample | 0 | 2.87 |
| M3 3xTF32 8x128, Q p in scratch | 0.028 | 0.028 | 1.00 | 1.794 | hypothesis sample | 0 | 2.87 |
| M3 TF32 8x128 | 0.025 | 0.025 | 1.00 | 1.595 | hypothesis sample | 0 | 861 |
| M3 TF32 8x128, Q p in scratch | 0.023 | 0.023 | 1.00 | 1.524 | hypothesis sample | 0 | 861 |
| M2 cores 32x128 | 0.058 | 0.058 | 1.00 | 3.788 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 32x128 | 0.070 | 0.070 | 1.00 | 4.515 | hypothesis sample | 0 | 2.87 |
| M3 TF32 32x128 | 0.049 | 0.049 | 1.00 | 3.171 | hypothesis sample | 0 | 861 |
| M2 cores 64x128 | 0.111 | 0.111 | 1.00 | 7.225 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 64x128 | 0.132 | 0.132 | 1.00 | 8.573 | hypothesis sample | 0 | 2.87 |
| M3 TF32 64x128 | 0.094 | 0.094 | 1.00 | 6.106 | hypothesis sample | 0 | 861 |
| M2 cores 128x64 | 0.119 | 0.119 | 1.00 | 7.709 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 128x64 | 0.141 | 0.141 | 1.00 | 9.171 | hypothesis sample | 0 | 2.87 |
| M3 TF32 128x64 | 0.101 | 0.101 | 1.00 | 6.579 | hypothesis sample | 0 | 861 |
| M2 cores 256x64 | 0.163 | 0.163 | 1.00 | 10.57 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 256x64 | 0.177 | 0.177 | 1.00 | 11.49 | hypothesis sample | 0 | 2.87 |
| M3 TF32 256x64 | 0.109 | 0.109 | 1.00 | 7.045 | hypothesis sample | 0 | 861 |
| M2 cores K/4 parts | 0.013 | 0.013 | 1.00 | 0.8536 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 K/4 parts | 0.012 | 0.012 | 1.00 | 0.7996 | hypothesis sample | 0 | 0.771 |
| M2 cores K/4 atomicAdd | 0.014 | 0.014 | 1.00 | 0.8827 | hypothesis sample | 1 | 0.522 |
| M3 3xTF32 K/4 atomicAdd | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 3 | 0.771 |
| M2 cores K/16 parts | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample | 0 | 0.511 |
| M2 cores K/16 atomicAdd | 0.011 | 0.011 | 1.00 | 0.731 | hypothesis sample | 8 | 0.522 |
| M3 3xTF32 K/16 atomicAdd | 0.011 | 0.011 | 1.00 | 0.731 | hypothesis sample | 6 | 0.511 |
| M2 cores K/64 parts | 0.014 | 0.014 | 1.00 | 0.9304 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 K/64 parts | 0.017 | 0.017 | 1.00 | 1.13 | hypothesis sample | 0 | 0.504 |
| M2 cores K/64 atomicAdd | 0.014 | 0.014 | 1.00 | 0.9304 | hypothesis sample | 10 | 0.522 |
| M3 3xTF32 K/64 atomicAdd | 0.017 | 0.017 | 1.00 | 1.13 | hypothesis sample | 4 | 0.511 |
| M2 cores K/3 parts | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 0.522 |
| M2 cores K/3 atomicAdd | 0.015 | 0.015 | 1.00 | 0.9907 | hypothesis sample | 0 | 0.522 |
| M2 cores per 32 then double | 0.040 | 0.040 | 1.00 | 2.592 | hypothesis sample | 0 | 0.522 |
| M2 cores, double products | 0.614 | 0.614 | 1.00 | 39.88 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 K/3 parts | 0.014 | 0.014 | 1.00 | 0.9304 | hypothesis sample | 0 | 1.13 |
| M3 3xTF32 per 32 then double | 0.048 | 0.048 | 1.00 | 3.124 | hypothesis sample | 0 | 0.511 |
| M1 fused | 0.105 | 0.105 | 1.00 | 6.845 | hypothesis sample | 0 | 6.6 |
| M1t fused, tables | 0.091 | 0.091 | 1.00 | 5.913 | hypothesis sample | 0 | 0.265 |

The whole, E + Q + L + P + X + F: M2 cores 0.07 ms (E 13 %); M3 3xTF32 0.07 ms (E 13 %); M3 TF32 0.09 ms (E 10 %); M1 fused + L + F 0.12 ms; M1t fused, tables + L + F 0.11 ms;

#### check: n=32 N=64 box c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.011 | 0.011 | 1.00 | 18.77 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.9117 | hypothesis sample |  |  |
| shells, owner walk | 0.029 | 0.029 | 1.00 | 22.33 | image sample |  |  |
| K1 whole | 0.037 | 0.037 | 1.00 | 2.393 | hypothesis sample | 41 | 0.608 |
| K2 whole | 0.041 | 0.041 | 1.00 | 2.658 | hypothesis sample | 0 | 0.608 |

#### check: n=32 N=64 box c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 20.48 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample |  |  |
| K2 samples, owner | 0.013 | 0.013 | 1.00 | 0.8577 | hypothesis sample |  |  |
| shells, owner walk | 0.031 | 0.031 | 1.00 | 23.83 | image sample |  |  |
| K1 whole | 0.038 | 0.038 | 1.00 | 2.459 | hypothesis sample | 11 | 0.446 |
| K2 whole | 0.043 | 0.043 | 1.00 | 2.785 | hypothesis sample | 0 | 0.411 |

#### check: n=32 N=64 linear c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.009 | 0.009 | 1.00 | 0.9069 | slice sample |  |  |
| E coarse | 0.009 | 0.009 | 1.00 | 0.9167 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.093 | row sample |  |  |
| L live lists | 0.012 | 0.012 | 1.00 | 20.11 | hypothesis |  |  |
| P power | 0.029 | 0.029 | 1.00 | 0.5583 | pair sample |  |  |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.2782 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 8.267 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.6231 | row sample |  |  |
| M2 cores 8x128 | 0.031 | 0.031 | 1.00 | 1.994 | hypothesis sample | 0 | 0.534 |
| M2 cores 8x128, Q p in scratch | 0.031 | 0.031 | 1.00 | 1.994 | hypothesis sample | 0 | 0.534 |
| M3 3xTF32 8x128 | 0.029 | 0.029 | 1.00 | 1.861 | hypothesis sample | 0 | 3.22 |
| M3 3xTF32 8x128, Q p in scratch | 0.028 | 0.028 | 1.00 | 1.794 | hypothesis sample | 0 | 3.22 |
| M3 TF32 8x128 | 0.024 | 0.024 | 1.00 | 1.576 | hypothesis sample | 0 | 632 |
| M3 TF32 8x128, Q p in scratch | 0.023 | 0.023 | 1.00 | 1.524 | hypothesis sample | 0 | 632 |
| M2 cores 32x128 | 0.057 | 0.057 | 1.00 | 3.722 | hypothesis sample | 0 | 0.534 |
| M3 3xTF32 32x128 | 0.069 | 0.069 | 1.00 | 4.453 | hypothesis sample | 0 | 3.22 |
| M3 TF32 32x128 | 0.048 | 0.048 | 1.00 | 3.124 | hypothesis sample | 0 | 632 |
| M2 cores 64x128 | 0.111 | 0.111 | 1.00 | 7.227 | hypothesis sample | 0 | 0.534 |
| M3 3xTF32 64x128 | 0.132 | 0.132 | 1.00 | 8.573 | hypothesis sample | 0 | 3.22 |
| M3 TF32 64x128 | 0.094 | 0.094 | 1.00 | 6.114 | hypothesis sample | 0 | 632 |
| M2 cores 128x64 | 0.117 | 0.117 | 1.00 | 7.591 | hypothesis sample | 0 | 0.534 |
| M3 3xTF32 128x64 | 0.141 | 0.141 | 1.00 | 9.163 | hypothesis sample | 0 | 3.22 |
| M3 TF32 128x64 | 0.102 | 0.102 | 1.00 | 6.646 | hypothesis sample | 0 | 632 |
| M2 cores 256x64 | 0.162 | 0.162 | 1.00 | 10.5 | hypothesis sample | 0 | 0.534 |
| M3 3xTF32 256x64 | 0.177 | 0.177 | 1.00 | 11.5 | hypothesis sample | 0 | 3.22 |
| M3 TF32 256x64 | 0.110 | 0.110 | 1.00 | 7.111 | hypothesis sample | 0 | 632 |
| M2 cores K/4 parts | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 K/4 parts | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 0.796 |
| M2 cores K/4 atomicAdd | 0.014 | 0.014 | 1.00 | 0.9263 | hypothesis sample | 0 | 0.374 |
| M3 3xTF32 K/4 atomicAdd | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 0.796 |
| M2 cores K/16 parts | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 K/16 parts | 0.010 | 0.010 | 1.00 | 0.6604 | hypothesis sample | 0 | 0.285 |
| M2 cores K/16 atomicAdd | 0.011 | 0.011 | 1.00 | 0.7207 | hypothesis sample | 6 | 0.321 |
| M3 3xTF32 K/16 atomicAdd | 0.011 | 0.011 | 1.00 | 0.731 | hypothesis sample | 7 | 0.285 |
| M2 cores K/64 parts | 0.014 | 0.014 | 1.00 | 0.9304 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 K/64 parts | 0.017 | 0.017 | 1.00 | 1.13 | hypothesis sample | 0 | 0.207 |
| M2 cores K/64 atomicAdd | 0.015 | 0.015 | 1.00 | 0.9969 | hypothesis sample | 6 | 0.285 |
| M3 3xTF32 K/64 atomicAdd | 0.018 | 0.018 | 1.00 | 1.196 | hypothesis sample | 9 | 0.285 |
| M2 cores K/3 parts | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 0.438 |
| M2 cores K/3 atomicAdd | 0.015 | 0.015 | 1.00 | 0.9969 | hypothesis sample | 2 | 0.376 |
| M2 cores per 32 then double | 0.041 | 0.041 | 1.00 | 2.642 | hypothesis sample | 0 | 0.321 |
| M2 cores, double products | 0.614 | 0.614 | 1.00 | 39.88 | hypothesis sample | 0 | 0.275 |
| M3 3xTF32 K/3 parts | 0.014 | 0.014 | 1.00 | 0.9304 | hypothesis sample | 0 | 1.31 |
| M3 3xTF32 per 32 then double | 0.048 | 0.048 | 1.00 | 3.124 | hypothesis sample | 0 | 0.31 |
| M1 fused | 0.112 | 0.112 | 1.00 | 7.244 | hypothesis sample | 0 | 9.62 |
| M1t fused, tables | 0.100 | 0.100 | 1.00 | 6.505 | hypothesis sample | 0 | 0.189 |
| M1 fused, coarse | 0.100 | 0.100 | 1.00 | 6.513 | hypothesis sample | 0 | 6.39e+03 |

The whole, E + Q + L + P + X + F: M2 cores 0.07 ms (E 13 %); M3 3xTF32 0.07 ms (E 12 %); M3 TF32 0.09 ms (E 10 %); with E coarse and M3 3xTF32 0.07 ms (E 13 %); M1 fused + L + F 0.13 ms; M1t fused, tables + L + F 0.12 ms;

#### check: n=32 N=64 linear c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.011 | 0.011 | 1.00 | 18.51 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample |  |  |
| K2 samples, owner | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample |  |  |
| shells, owner walk | 0.028 | 0.028 | 1.00 | 21.53 | image sample |  |  |
| K1 whole | 0.036 | 0.036 | 1.00 | 2.326 | hypothesis sample | 41 | 0.511 |
| K2 whole | 0.040 | 0.040 | 1.00 | 2.592 | hypothesis sample | 0 | 0.511 |

#### check: n=32 N=64 linear c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample |  |  |
| K2 samples, owner | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample |  |  |
| shells, owner walk | 0.031 | 0.031 | 1.00 | 23.93 | image sample |  |  |
| K1 whole | 0.039 | 0.039 | 1.00 | 2.525 | hypothesis sample | 10 | 0.469 |
| K2 whole | 0.042 | 0.042 | 1.00 | 2.725 | hypothesis sample | 0 | 0.565 |

#### check: n=32 N=64 kb1.5 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.017 | 0.017 | 1.00 | 1.755 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.00 | 1.85 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 18.77 | hypothesis |  |  |
| P power | 0.032 | 0.032 | 1.00 | 0.615 | pair sample |  |  |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.2782 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 8.533 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.638 | row sample |  |  |
| M2 cores 8x128 | 0.032 | 0.032 | 1.00 | 2.06 | hypothesis sample | 0 | 0.72 |
| M2 cores 8x128, Q p in scratch | 0.031 | 0.031 | 1.00 | 1.994 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 8x128 | 0.029 | 0.029 | 1.00 | 1.861 | hypothesis sample | 0 | 3.31 |
| M3 3xTF32 8x128, Q p in scratch | 0.028 | 0.028 | 1.00 | 1.794 | hypothesis sample | 0 | 3.31 |
| M3 TF32 8x128 | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample | 0 | 583 |
| M3 TF32 8x128, Q p in scratch | 0.024 | 0.024 | 1.00 | 1.535 | hypothesis sample | 0 | 583 |
| M2 cores 32x128 | 0.058 | 0.058 | 1.00 | 3.776 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 32x128 | 0.070 | 0.070 | 1.00 | 4.513 | hypothesis sample | 0 | 3.31 |
| M3 TF32 32x128 | 0.049 | 0.049 | 1.00 | 3.186 | hypothesis sample | 0 | 583 |
| M2 cores 64x128 | 0.111 | 0.111 | 1.00 | 7.178 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 64x128 | 0.132 | 0.132 | 1.00 | 8.569 | hypothesis sample | 0 | 3.31 |
| M3 TF32 64x128 | 0.094 | 0.094 | 1.00 | 6.114 | hypothesis sample | 0 | 583 |
| M2 cores 128x64 | 0.118 | 0.118 | 1.00 | 7.643 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 128x64 | 0.924 | 0.924 | 1.00 | 60 | hypothesis sample | 0 | 3.31 |
| M3 TF32 128x64 | 0.102 | 0.102 | 1.00 | 6.646 | hypothesis sample | 0 | 583 |
| M2 cores 256x64 | 0.163 | 0.163 | 1.00 | 10.57 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 256x64 | 0.177 | 0.177 | 1.00 | 11.5 | hypothesis sample | 0 | 3.31 |
| M3 TF32 256x64 | 0.109 | 0.109 | 1.00 | 7.045 | hypothesis sample | 0 | 583 |
| M2 cores K/4 parts | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 K/4 parts | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 1.19 |
| M2 cores K/4 atomicAdd | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 K/4 atomicAdd | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 1.19 |
| M2 cores K/16 parts | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample | 0 | 0.503 |
| M2 cores K/16 atomicAdd | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample | 6 | 0.464 |
| M3 3xTF32 K/16 atomicAdd | 0.010 | 0.010 | 1.00 | 0.6646 | hypothesis sample | 6 | 0.503 |
| M2 cores K/64 parts | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 K/64 parts | 0.017 | 0.017 | 1.00 | 1.13 | hypothesis sample | 0 | 0.486 |
| M2 cores K/64 atomicAdd | 0.014 | 0.014 | 1.00 | 0.9304 | hypothesis sample | 2 | 0.464 |
| M3 3xTF32 K/64 atomicAdd | 0.017 | 0.017 | 1.00 | 1.134 | hypothesis sample | 9 | 0.545 |
| M2 cores K/3 parts | 0.014 | 0.014 | 1.00 | 0.9221 | hypothesis sample | 0 | 0.486 |
| M2 cores K/3 atomicAdd | 0.014 | 0.014 | 1.00 | 0.9304 | hypothesis sample | 0 | 0.486 |
| M2 cores per 32 then double | 0.040 | 0.040 | 1.00 | 2.584 | hypothesis sample | 0 | 0.465 |
| M2 cores, double products | 0.614 | 0.614 | 1.00 | 39.86 | hypothesis sample | 0 | 0.428 |
| M3 3xTF32 K/3 parts | 0.013 | 0.013 | 1.00 | 0.8557 | hypothesis sample | 0 | 1.42 |
| M3 3xTF32 per 32 then double | 0.048 | 0.048 | 1.00 | 3.117 | hypothesis sample | 0 | 0.503 |
| M1 fused | 0.237 | 0.237 | 1.00 | 15.35 | hypothesis sample | 0 | 6.02 |
| M1t fused, tables | 0.173 | 0.173 | 1.00 | 11.23 | hypothesis sample | 0 | 0.464 |

The whole, E + Q + L + P + X + F: M2 cores 0.08 ms (E 21 %); M3 3xTF32 0.08 ms (E 21 %); M3 TF32 0.10 ms (E 18 %); M1 fused + L + F 0.25 ms; M1t fused, tables + L + F 0.19 ms;

#### check: n=32 N=64 kb1.5 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.011 | 0.011 | 1.00 | 18.77 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.008 | 0.008 | 1.00 | 0.5317 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.9138 | hypothesis sample |  |  |
| shells, owner walk | 0.028 | 0.028 | 1.00 | 21.53 | image sample |  |  |
| K1 whole | 0.036 | 0.036 | 1.00 | 2.305 | hypothesis sample | 41 | 0.615 |
| K2 whole | 0.040 | 0.040 | 1.00 | 2.586 | hypothesis sample | 0 | 0.615 |

#### check: n=32 N=64 kb1.5 c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.011 | 0.011 | 1.00 | 18.61 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample |  |  |
| K2 samples, owner | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample |  |  |
| shells, owner walk | 0.030 | 0.030 | 1.00 | 23.7 | image sample |  |  |
| K1 whole | 0.039 | 0.039 | 1.00 | 2.515 | hypothesis sample | 10 | 0.392 |
| K2 whole | 0.043 | 0.043 | 1.00 | 2.791 | hypothesis sample | 0 | 0.392 |

#### check: n=32 N=64 kb2 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.026 | 0.026 | 1.00 | 2.601 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.019 | row sample |  |  |
| L live lists | 0.012 | 0.012 | 1.00 | 20.16 | hypothesis |  |  |
| P power | 0.032 | 0.032 | 1.00 | 0.615 | pair sample |  |  |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.2156 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 6.827 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.638 | row sample |  |  |
| M2 cores 8x128 | 0.032 | 0.032 | 1.00 | 2.06 | hypothesis sample | 0 | 0.589 |
| M2 cores 8x128, Q p in scratch | 0.030 | 0.030 | 1.00 | 1.979 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 8x128 | 0.028 | 0.028 | 1.00 | 1.846 | hypothesis sample | 0 | 3.71 |
| M3 3xTF32 8x128, Q p in scratch | 0.027 | 0.027 | 1.00 | 1.728 | hypothesis sample | 0 | 3.71 |
| M3 TF32 8x128 | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample | 0 | 671 |
| M3 TF32 8x128, Q p in scratch | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample | 0 | 671 |
| M2 cores 32x128 | 0.057 | 0.057 | 1.00 | 3.722 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 32x128 | 0.069 | 0.069 | 1.00 | 4.503 | hypothesis sample | 0 | 3.71 |
| M3 TF32 32x128 | 0.049 | 0.049 | 1.00 | 3.19 | hypothesis sample | 0 | 671 |
| M2 cores 64x128 | 0.111 | 0.111 | 1.00 | 7.178 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 64x128 | 0.134 | 0.134 | 1.00 | 8.694 | hypothesis sample | 0 | 3.71 |
| M3 TF32 64x128 | 0.094 | 0.094 | 1.00 | 6.114 | hypothesis sample | 0 | 671 |
| M2 cores 128x64 | 0.118 | 0.118 | 1.00 | 7.643 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 128x64 | 0.141 | 0.141 | 1.00 | 9.171 | hypothesis sample | 0 | 3.71 |
| M3 TF32 128x64 | 0.103 | 0.103 | 1.00 | 6.712 | hypothesis sample | 0 | 671 |
| M2 cores 256x64 | 0.163 | 0.163 | 1.00 | 10.57 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 256x64 | 0.178 | 0.178 | 1.00 | 11.56 | hypothesis sample | 0 | 3.71 |
| M3 TF32 256x64 | 0.109 | 0.109 | 1.00 | 7.097 | hypothesis sample | 0 | 671 |
| M2 cores K/4 parts | 0.013 | 0.013 | 1.00 | 0.8515 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 K/4 parts | 0.012 | 0.012 | 1.00 | 0.8037 | hypothesis sample | 0 | 1.22 |
| M2 cores K/4 atomicAdd | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 K/4 atomicAdd | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 1.22 |
| M2 cores K/16 parts | 0.009 | 0.009 | 1.00 | 0.5919 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample | 0 | 0.644 |
| M2 cores K/16 atomicAdd | 0.010 | 0.010 | 1.00 | 0.6646 | hypothesis sample | 2 | 0.589 |
| M3 3xTF32 K/16 atomicAdd | 0.010 | 0.010 | 1.00 | 0.6646 | hypothesis sample | 3 | 0.644 |
| M2 cores K/64 parts | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 K/64 parts | 0.018 | 0.018 | 1.00 | 1.136 | hypothesis sample | 0 | 0.644 |
| M2 cores K/64 atomicAdd | 0.015 | 0.015 | 1.00 | 0.9969 | hypothesis sample | 4 | 0.589 |
| M3 3xTF32 K/64 atomicAdd | 0.018 | 0.018 | 1.00 | 1.186 | hypothesis sample | 3 | 0.644 |
| M2 cores K/3 parts | 0.014 | 0.014 | 1.00 | 0.9304 | hypothesis sample | 0 | 0.589 |
| M2 cores K/3 atomicAdd | 0.015 | 0.015 | 1.00 | 0.9969 | hypothesis sample | 3 | 0.589 |
| M2 cores per 32 then double | 0.040 | 0.040 | 1.00 | 2.592 | hypothesis sample | 0 | 0.589 |
| M2 cores, double products | 0.614 | 0.614 | 1.00 | 39.88 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 K/3 parts | 0.015 | 0.015 | 1.00 | 0.9823 | hypothesis sample | 0 | 1.79 |
| M3 3xTF32 per 32 then double | 0.048 | 0.048 | 1.00 | 3.119 | hypothesis sample | 0 | 0.644 |
| M1 fused | 0.272 | 0.272 | 1.00 | 17.68 | hypothesis sample | 0 | 3.93 |
| M1t fused, tables | 0.251 | 0.251 | 1.00 | 16.28 | hypothesis sample | 0 | 0.358 |

The whole, E + Q + L + P + X + F: M2 cores 0.09 ms (E 29 %); M3 3xTF32 0.09 ms (E 29 %); M3 TF32 0.10 ms (E 25 %); M1 fused + L + F 0.29 ms; M1t fused, tables + L + F 0.27 ms;

#### check: n=32 N=64 kb2 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.5857 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.92 | hypothesis sample |  |  |
| shells, owner walk | 0.028 | 0.028 | 1.00 | 22.11 | image sample |  |  |
| K1 whole | 0.036 | 0.036 | 1.00 | 2.326 | hypothesis sample | 39 | 0.996 |
| K2 whole | 0.040 | 0.040 | 1.00 | 2.592 | hypothesis sample | 0 | 0.863 |

#### check: n=32 N=64 kb2 c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.011 | 0.011 | 1.00 | 18.45 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample |  |  |
| K2 samples, owner | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample |  |  |
| shells, owner walk | 0.031 | 0.031 | 1.00 | 23.93 | image sample |  |  |
| K1 whole | 0.039 | 0.039 | 1.00 | 2.515 | hypothesis sample | 9 | 0.689 |
| K2 whole | 0.042 | 0.042 | 1.00 | 2.735 | hypothesis sample | 0 | 0.689 |

#### check: n=32 N=63 linear c64 I=2 R=140 T=37 (K = 428, live hypotheses = 10360)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.020 | 0.020 | 1.00 | 0.3402 | slice sample |  |  |
| E coarse | 0.021 | 0.021 | 1.00 | 0.3551 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.485 | row sample |  |  |
| L live lists | 0.013 | 0.013 | 1.00 | 1.285 | hypothesis |  |  |
| P power | 0.059 | 0.059 | 1.00 | 0.4956 | pair sample |  |  |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.08424 | row sample |  |  |
| F fold | 0.007 | 0.007 | 1.00 | 0.6734 | hypothesis |  |  |
| Q p into scratch | 0.005 | 0.005 | 1.00 | 0.1667 | row sample |  |  |
| M2 cores 8x128 | 0.083 | 0.083 | 1.00 | 0.01871 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 8x128 | 0.075 | 0.075 | 1.00 | 0.01689 | hypothesis sample | 0 | 5.86 |
| M3 TF32 8x128 | 0.062 | 0.062 | 1.00 | 0.01409 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 32x128 | 0.079 | 0.079 | 1.00 | 0.01778 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 32x128 | 0.080 | 0.080 | 1.00 | 0.01803 | hypothesis sample | 0 | 5.86 |
| M3 TF32 32x128 | 0.064 | 0.064 | 1.00 | 0.01453 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 64x128 | 0.120 | 0.120 | 1.00 | 0.02702 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 64x128 | 0.134 | 0.134 | 1.00 | 0.03025 | hypothesis sample | 0 | 5.86 |
| M3 TF32 64x128 | 0.094 | 0.094 | 1.00 | 0.02125 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 128x64 | 0.125 | 0.125 | 1.00 | 0.02817 | hypothesis sample | 0 | 1.73 |
| M2 cores 128x64, Q p in scratch | 0.136 | 0.136 | 1.00 | 0.03071 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 128x64 | 0.170 | 0.170 | 1.00 | 0.03826 | hypothesis sample | 0 | 5.86 |
| M3 3xTF32 128x64, Q p in scratch | 0.150 | 0.150 | 1.00 | 0.03372 | hypothesis sample | 0 | 5.86 |
| M3 TF32 128x64 | 0.133 | 0.133 | 1.00 | 0.03002 | hypothesis sample | 0 | 1.3e+03 |
| M3 TF32 128x64, Q p in scratch | 0.112 | 0.112 | 1.00 | 0.02517 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 256x64 | 0.174 | 0.174 | 1.00 | 0.03926 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 256x64 | 0.177 | 0.177 | 1.00 | 0.03995 | hypothesis sample | 0 | 5.86 |
| M3 TF32 256x64 | 0.116 | 0.116 | 1.00 | 0.02627 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores K/4 parts | 0.049 | 0.049 | 1.00 | 0.01109 | hypothesis sample | 0 | 0.638 |
| M3 3xTF32 K/4 parts | 0.071 | 0.071 | 1.00 | 0.016 | hypothesis sample | 0 | 1.39 |
| M2 cores K/4 atomicAdd | 0.049 | 0.049 | 1.00 | 0.01101 | hypothesis sample | 474 | 0.638 |
| M3 3xTF32 K/4 atomicAdd | 0.069 | 0.069 | 1.00 | 0.01547 | hypothesis sample | 1099 | 1.39 |
| M2 cores K/16 parts | 0.057 | 0.057 | 1.00 | 0.01293 | hypothesis sample | 0 | 0.503 |
| M3 3xTF32 K/16 parts | 0.104 | 0.104 | 1.00 | 0.02356 | hypothesis sample | 0 | 0.765 |
| M2 cores K/16 atomicAdd | 0.051 | 0.051 | 1.00 | 0.01155 | hypothesis sample | 2391 | 0.585 |
| M3 3xTF32 K/16 atomicAdd | 0.082 | 0.082 | 1.00 | 0.01848 | hypothesis sample | 2531 | 0.765 |
| M2 cores K/64 parts | 0.099 | 0.099 | 1.00 | 0.0224 | hypothesis sample | 0 | 0.473 |
| M3 3xTF32 K/64 parts | 0.244 | 0.244 | 1.00 | 0.05496 | hypothesis sample | 0 | 0.617 |
| M2 cores K/64 atomicAdd | 0.083 | 0.083 | 1.00 | 0.01871 | hypothesis sample | 1504 | 0.631 |
| M3 3xTF32 K/64 atomicAdd | 0.156 | 0.156 | 1.00 | 0.03515 | hypothesis sample | 1728 | 0.617 |
| M2 cores K/3 parts | 0.060 | 0.060 | 1.00 | 0.01363 | hypothesis sample | 0 | 0.878 |
| M2 cores K/3 atomicAdd | 0.051 | 0.051 | 1.00 | 0.01155 | hypothesis sample | 0 | 0.878 |
| M2 cores per 32 then double | 0.242 | 0.242 | 1.00 | 0.05447 | hypothesis sample | 0 | 0.502 |
| M2 cores, double products | 3.207 | 3.207 | 1.00 | 0.7233 | hypothesis sample | 0 | 0.469 |
| M3 3xTF32 K/3 parts | 0.083 | 0.083 | 1.00 | 0.01871 | hypothesis sample | 0 | 1.68 |
| M3 3xTF32 per 32 then double | 0.342 | 0.342 | 1.00 | 0.07713 | hypothesis sample | 0 | 0.713 |
| M1 fused | 0.158 | 0.158 | 1.00 | 0.03556 | hypothesis sample | 0 | 19.9 |
| M1t fused, tables | 0.164 | 0.164 | 1.00 | 0.03694 | hypothesis sample | 0 | 0.654 |
| M1 fused, coarse | 0.150 | 0.150 | 1.00 | 0.03372 | hypothesis sample | 0 | 1.08e+04 |

The whole, E + Q + L + P + X + F: M2 cores 0.16 ms (E 13 %); M3 3xTF32 0.18 ms (E 11 %); M3 TF32 0.17 ms (E 12 %); with E coarse and M3 3xTF32 0.18 ms (E 12 %); M1 fused + L + F 0.18 ms; M1t fused, tables + L + F 0.18 ms;

#### check: n=32 N=63 linear c64 I=2 R=140 T=37 mask=fine (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 1.208 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.012 | 0.012 | 1.00 | 0.1342 | hypothesis sample |  |  |
| K2 samples, owner | 0.029 | 0.029 | 1.00 | 0.313 | hypothesis sample |  |  |
| shells, owner walk | 0.029 | 0.029 | 1.00 | 33.5 | image sample |  |  |
| K1 whole | 0.041 | 0.041 | 1.00 | 0.4472 | hypothesis sample | 35 | 0.765 |
| K2 whole | 0.055 | 0.055 | 1.00 | 0.6037 | hypothesis sample | 0 | 0.765 |

#### check: n=32 N=63 linear c64 I=2 R=140 T=37 mask=fine one-pair (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 1.186 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.012 | 0.012 | 1.00 | 0.1342 | hypothesis sample |  |  |
| K2 samples, owner | 0.028 | 0.028 | 1.00 | 0.3109 | hypothesis sample |  |  |
| shells, owner walk | 0.030 | 0.030 | 1.00 | 34.69 | image sample |  |  |
| K1 whole | 0.041 | 0.041 | 1.00 | 0.4472 | hypothesis sample | 9 | 0.482 |
| K2 whole | 0.057 | 0.057 | 1.00 | 0.6247 | hypothesis sample | 0 | 0.482 |

#### check: n=33 N=66 linear c64 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.008 | 0.008 | 1.00 | 5.966 | slice sample |  |  |
| E coarse | 0.006 | 0.006 | 1.00 | 4.606 | slice sample |  |  |
| Q image side | 0.011 | 0.011 | 1.00 | 0.1625 | row sample |  |  |
| L live lists | 0.019 | 0.019 | 1.00 | 0.9143 | hypothesis |  |  |
| P power | 0.026 | 0.026 | 1.00 | 0.4075 | pair sample |  |  |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.1909 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 0.2438 | hypothesis |  |  |
| Q p into scratch | 0.022 | 0.022 | 1.00 | 0.1604 | row sample |  |  |
| M2 cores 8x128 | 0.044 | 0.044 | 1.00 | 0.4148 | hypothesis sample | 0 | 1.18 |
| M3 3xTF32 8x128 | 0.036 | 0.036 | 1.00 | 0.3369 | hypothesis sample | 0 | 3.73 |
| M3 TF32 8x128 | 0.029 | 0.029 | 1.00 | 0.2695 | hypothesis sample | 0 | 763 |
| M2 cores 32x128 | 0.060 | 0.060 | 1.00 | 0.5679 | hypothesis sample | 0 | 1.18 |
| M3 3xTF32 32x128 | 0.073 | 0.073 | 1.00 | 0.6906 | hypothesis sample | 0 | 3.73 |
| M3 TF32 32x128 | 0.052 | 0.052 | 1.00 | 0.4909 | hypothesis sample | 0 | 763 |
| M2 cores 64x128 | 0.118 | 0.118 | 1.00 | 1.105 | hypothesis sample | 0 | 1.18 |
| M3 3xTF32 64x128 | 0.138 | 0.138 | 1.00 | 1.299 | hypothesis sample | 0 | 3.73 |
| M3 TF32 64x128 | 0.098 | 0.098 | 1.00 | 0.924 | hypothesis sample | 0 | 763 |
| M2 cores 128x64 | 0.126 | 0.126 | 1.00 | 1.184 | hypothesis sample | 0 | 1.18 |
| M2 cores 128x64, Q p in scratch | 0.142 | 0.142 | 1.00 | 1.339 | hypothesis sample | 0 | 1.18 |
| M3 3xTF32 128x64 | 0.176 | 0.176 | 1.00 | 1.656 | hypothesis sample | 0 | 3.73 |
| M3 3xTF32 128x64, Q p in scratch | 0.152 | 0.152 | 1.00 | 1.432 | hypothesis sample | 0 | 3.73 |
| M3 TF32 128x64 | 0.136 | 0.136 | 1.00 | 1.28 | hypothesis sample | 0 | 763 |
| M3 TF32 128x64, Q p in scratch | 0.115 | 0.115 | 1.00 | 1.078 | hypothesis sample | 0 | 763 |
| M2 cores 256x64 | 0.209 | 0.209 | 1.00 | 1.966 | hypothesis sample | 0 | 1.18 |
| M3 3xTF32 256x64 | 0.214 | 0.214 | 1.00 | 2.012 | hypothesis sample | 0 | 3.73 |
| M3 TF32 256x64 | 0.141 | 0.141 | 1.00 | 1.328 | hypothesis sample | 0 | 763 |
| M2 cores K/4 parts | 0.061 | 0.061 | 1.00 | 0.5703 | hypothesis sample | 0 | 0.603 |
| M3 3xTF32 K/4 parts | 0.077 | 0.077 | 1.00 | 0.7192 | hypothesis sample | 0 | 1.04 |
| M2 cores K/4 atomicAdd | 0.056 | 0.056 | 1.00 | 0.5294 | hypothesis sample | 45 | 0.662 |
| M3 3xTF32 K/4 atomicAdd | 0.073 | 0.073 | 1.00 | 0.6825 | hypothesis sample | 3 | 1.01 |
| M2 cores K/16 parts | 0.026 | 0.026 | 1.00 | 0.2406 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 K/16 parts | 0.042 | 0.042 | 1.00 | 0.3952 | hypothesis sample | 0 | 0.515 |
| M2 cores K/16 atomicAdd | 0.030 | 0.030 | 1.00 | 0.2785 | hypothesis sample | 81 | 0.465 |
| M3 3xTF32 K/16 atomicAdd | 0.041 | 0.041 | 1.00 | 0.385 | hypothesis sample | 93 | 0.456 |
| M2 cores K/64 parts | 0.059 | 0.059 | 1.00 | 0.5583 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 K/64 parts | 0.115 | 0.115 | 1.00 | 1.078 | hypothesis sample | 0 | 0.398 |
| M2 cores K/64 atomicAdd | 0.058 | 0.058 | 1.00 | 0.5486 | hypothesis sample | 52 | 0.436 |
| M3 3xTF32 K/64 atomicAdd | 0.110 | 0.110 | 1.00 | 1.037 | hypothesis sample | 45 | 0.436 |
| M2 cores K/3 parts | 0.070 | 0.070 | 1.00 | 0.6542 | hypothesis sample | 0 | 0.654 |
| M2 cores K/3 atomicAdd | 0.070 | 0.070 | 1.00 | 0.6545 | hypothesis sample | 0 | 0.654 |
| M2 cores per 32 then double | 0.240 | 0.240 | 1.00 | 2.252 | hypothesis sample | 0 | 0.481 |
| M2 cores, double products | 3.343 | 3.343 | 1.00 | 31.43 | hypothesis sample | 0 | 0.377 |
| M3 3xTF32 K/3 parts | 0.080 | 0.080 | 1.00 | 0.7508 | hypothesis sample | 0 | 1.27 |
| M3 3xTF32 per 32 then double | 0.349 | 0.349 | 1.00 | 3.282 | hypothesis sample | 0 | 0.475 |
| M1 fused | 0.193 | 0.193 | 1.00 | 1.817 | hypothesis sample | 0 | 47.5 |
| M1t fused, tables | 0.195 | 0.195 | 1.00 | 1.829 | hypothesis sample | 0 | 1.45 |
| M1 fused, coarse | 0.187 | 0.187 | 1.00 | 1.759 | hypothesis sample | 0 | 8.44e+03 |

The whole, E + Q + L + P + X + F: M2 cores 0.09 ms (E 8 %); M3 3xTF32 0.10 ms (E 8 %); M3 TF32 0.10 ms (E 8 %); with E coarse and M3 3xTF32 0.10 ms (E 6 %); M1 fused + L + F 0.22 ms; M1t fused, tables + L + F 0.22 ms;

#### check: n=33 N=66 linear c64 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.015 | 0.015 | 1.00 | 0.7314 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.031 | 0.031 | 1.00 | 0.2888 | hypothesis sample |  |  |
| K2 samples, owner | 0.050 | 0.050 | 1.00 | 0.4716 | hypothesis sample |  |  |
| shells, segments | 0.010 | 0.010 | 1.00 | 11.45 | image sample |  |  |
| K1 whole | 0.040 | 0.040 | 1.00 | 0.3754 | hypothesis sample | 0 | 1.3 |
| K2 whole | 0.059 | 0.059 | 1.00 | 0.5583 | hypothesis sample | 0 | 1.3 |
| K3 whole | 0.646 | 0.646 | 1.00 | 6.073 | hypothesis sample | 0 | 1.3 |

#### check: n=33 N=66 linear c64 I=2 R=70 T=150 mask=fine one-pair by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.016 | 0.016 | 1.00 | 0.7741 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.032 | 0.032 | 1.00 | 0.2972 | hypothesis sample |  |  |
| K2 samples, owner | 0.050 | 0.050 | 1.00 | 0.4716 | hypothesis sample |  |  |
| shells, segments | 0.017 | 0.017 | 1.00 | 19.15 | image sample |  |  |
| K1 whole | 0.045 | 0.045 | 1.00 | 0.4232 | hypothesis sample | 3 | 1.41 |
| K2 whole | 0.066 | 0.066 | 1.00 | 0.616 | hypothesis sample | 0 | 1.11 |
| K3 whole | 0.645 | 0.645 | 1.00 | 6.061 | hypothesis sample | 0 | 1.11 |

#### check: n=32 N=64 linear c64 I=5 R=33 T=9 shell<=10 zero-shell by-shell (K = 185, live hypotheses = 1485)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.007 | 0.007 | 1.00 | 1.174 | slice sample |  |  |
| E coarse | 0.006 | 0.006 | 1.00 | 1.006 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.768 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 6.896 | hypothesis |  |  |
| P power | 0.015 | 0.015 | 1.00 | 0.5032 | pair sample |  |  |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.5826 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 3.34 | hypothesis |  |  |
| Q p into scratch | 0.005 | 0.005 | 1.00 | 0.615 | row sample |  |  |
| M2 cores 8x128 | 0.020 | 0.020 | 1.00 | 0.07455 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 8x128 | 0.018 | 0.018 | 1.00 | 0.06709 | hypothesis sample | 0 | 3.47 |
| M3 TF32 8x128 | 0.017 | 0.017 | 1.00 | 0.0601 | hypothesis sample | 0 | 1.38e+03 |
| M2 cores 32x128 | 0.034 | 0.034 | 1.00 | 0.123 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 32x128 | 0.045 | 0.045 | 1.00 | 0.164 | hypothesis sample | 0 | 3.47 |
| M3 TF32 32x128 | 0.036 | 0.036 | 1.00 | 0.1305 | hypothesis sample | 0 | 1.38e+03 |
| M2 cores 64x128 | 0.068 | 0.068 | 1.00 | 0.246 | hypothesis sample | 0 | 1.59 |
| M2 cores 64x128, Q p in scratch | 0.051 | 0.051 | 1.00 | 0.1864 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 64x128 | 0.088 | 0.088 | 1.00 | 0.3206 | hypothesis sample | 0 | 3.47 |
| M3 3xTF32 64x128, Q p in scratch | 0.063 | 0.063 | 1.00 | 0.2307 | hypothesis sample | 0 | 3.47 |
| M3 TF32 64x128 | 0.070 | 0.070 | 1.00 | 0.2532 | hypothesis sample | 0 | 1.38e+03 |
| M3 TF32 64x128, Q p in scratch | 0.045 | 0.045 | 1.00 | 0.164 | hypothesis sample | 0 | 1.38e+03 |
| M2 cores 128x64 | 0.071 | 0.071 | 1.00 | 0.2572 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 128x64 | 0.097 | 0.097 | 1.00 | 0.3541 | hypothesis sample | 0 | 3.47 |
| M3 TF32 128x64 | 0.076 | 0.076 | 1.00 | 0.2756 | hypothesis sample | 0 | 1.38e+03 |
| M2 cores 256x64 | 0.090 | 0.090 | 1.00 | 0.328 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 256x64 | 0.106 | 0.106 | 1.00 | 0.3876 | hypothesis sample | 0 | 3.47 |
| M3 TF32 256x64 | 0.079 | 0.079 | 1.00 | 0.287 | hypothesis sample | 0 | 1.38e+03 |
| M2 cores K/4 parts | 0.037 | 0.037 | 1.00 | 0.1342 | hypothesis sample | 0 | 0.909 |
| M3 3xTF32 K/4 parts | 0.057 | 0.057 | 1.00 | 0.2087 | hypothesis sample | 0 | 1.05 |
| M2 cores K/4 atomicAdd | 0.029 | 0.029 | 1.00 | 0.1044 | hypothesis sample | 159 | 0.909 |
| M3 3xTF32 K/4 atomicAdd | 0.053 | 0.053 | 1.00 | 0.1938 | hypothesis sample | 128 | 1.11 |
| M2 cores K/16 parts | 0.017 | 0.017 | 1.00 | 0.06337 | hypothesis sample | 0 | 0.631 |
| M3 3xTF32 K/16 parts | 0.028 | 0.028 | 1.00 | 0.1006 | hypothesis sample | 0 | 0.686 |
| M2 cores K/16 atomicAdd | 0.016 | 0.016 | 1.00 | 0.05964 | hypothesis sample | 342 | 0.662 |
| M3 3xTF32 K/16 atomicAdd | 0.028 | 0.028 | 1.00 | 0.1036 | hypothesis sample | 372 | 0.662 |
| M2 cores K/64 parts | 0.030 | 0.030 | 1.00 | 0.1081 | hypothesis sample | 0 | 0.631 |
| M3 3xTF32 K/64 parts | 0.046 | 0.046 | 1.00 | 0.1677 | hypothesis sample | 0 | 0.686 |
| M2 cores K/64 atomicAdd | 0.030 | 0.030 | 1.00 | 0.1109 | hypothesis sample | 267 | 0.698 |
| M3 3xTF32 K/64 atomicAdd | 0.046 | 0.046 | 1.00 | 0.1677 | hypothesis sample | 284 | 0.662 |
| M2 cores K/3 parts | 0.028 | 0.028 | 1.00 | 0.1006 | hypothesis sample | 0 | 0.939 |
| M2 cores K/3 atomicAdd | 0.026 | 0.026 | 1.00 | 0.09318 | hypothesis sample | 139 | 0.939 |
| M2 cores per 32 then double | 0.120 | 0.120 | 1.00 | 0.4361 | hypothesis sample | 0 | 0.853 |
| M2 cores, double products | 1.425 | 1.425 | 1.00 | 5.188 | hypothesis sample | 0 | 0.575 |
| M3 3xTF32 K/3 parts | 0.047 | 0.047 | 1.00 | 0.1703 | hypothesis sample | 0 | 1.42 |
| M3 3xTF32 per 32 then double | 0.171 | 0.171 | 1.00 | 0.6225 | hypothesis sample | 0 | 0.948 |
| M1 fused | 0.062 | 0.062 | 1.00 | 0.2274 | hypothesis sample | 0 | 8.98 |
| M1t fused, tables | 0.055 | 0.055 | 1.00 | 0.2009 | hypothesis sample | 0 | 0.418 |
| M1 fused, coarse | 0.054 | 0.054 | 1.00 | 0.1949 | hypothesis sample | 0 | 1.51e+04 |

The whole, E + Q + L + P + X + F: M2 cores 0.06 ms (E 12 %); M3 3xTF32 0.06 ms (E 11 %); M3 TF32 0.06 ms (E 12 %); with E coarse and M3 3xTF32 0.06 ms (E 10 %); M1 fused + L + F 0.08 ms; M1t fused, tables + L + F 0.07 ms;

#### check: n=32 N=64 linear c64 I=5 R=33 T=9 shell<=10 mask=fine zero-shell by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 6.896 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.007 | 0.007 | 1.00 | 1.14 | hypothesis sample |  |  |
| K2 samples, owner | 0.007 | 0.007 | 1.00 | 1.14 | hypothesis sample |  |  |
| shells, segments | 0.008 | 0.008 | 1.00 | 8.856 | image sample |  |  |
| K1 whole | 0.014 | 0.014 | 1.00 | 2.284 | hypothesis sample | 0 | 0.831 |
| K2 whole | 0.015 | 0.015 | 1.00 | 2.442 | hypothesis sample | 0 | 0.831 |
| K3 whole | 0.038 | 0.038 | 1.00 | 6.024 | hypothesis sample | 0 | 0.831 |

#### check: n=32 N=64 linear c64 I=5 R=33 T=9 shell<=10 mask=fine zero-shell one-pair by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 6.896 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.007 | 0.007 | 1.00 | 1.14 | hypothesis sample |  |  |
| K2 samples, owner | 0.007 | 0.007 | 1.00 | 1.084 | hypothesis sample |  |  |
| shells, segments | 0.025 | 0.025 | 1.00 | 26.57 | image sample |  |  |
| K1 whole | 0.027 | 0.027 | 1.00 | 4.365 | hypothesis sample | 0 | 0.354 |
| K2 whole | 0.031 | 0.031 | 1.00 | 4.869 | hypothesis sample | 0 | 0.354 |
| K3 whole | 0.036 | 0.036 | 1.00 | 5.698 | hypothesis sample | 0 | 0.354 |

#### check: n=32 N=64 kb1.5 c64 I=5 R=33 T=1 shell<=10 own-lists zero-shell (K = 185, live hypotheses = 165)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.012 | 0.012 | 1.00 | 2.013 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.00 | 5.535 | row sample |  |  |
| L live lists | 0.009 | 0.009 | 1.00 | 54.88 | hypothesis |  |  |
| P power | 0.013 | 0.013 | 1.00 | 0.4361 | pair sample |  |  |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.5781 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 22.69 | hypothesis |  |  |
| Q p into scratch | 0.003 | 0.003 | 1.00 | 3.321 | row sample |  |  |
| M2 cores 8x128 | 0.017 | 0.017 | 1.00 | 0.5692 | hypothesis sample | 0 | 1.19 |
| M2 cores 8x128, Q p in scratch | 0.017 | 0.017 | 1.00 | 0.5703 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 8x128 | 0.017 | 0.017 | 1.00 | 0.5598 | hypothesis sample | 0 | 2.31 |
| M3 3xTF32 8x128, Q p in scratch | 0.016 | 0.016 | 1.00 | 0.5273 | hypothesis sample | 0 | 2.31 |
| M3 TF32 8x128 | 0.015 | 0.015 | 1.00 | 0.4801 | hypothesis sample | 0 | 1.05e+03 |
| M3 TF32 8x128, Q p in scratch | 0.014 | 0.014 | 1.00 | 0.4466 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 32x128 | 0.030 | 0.030 | 1.00 | 0.9686 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 32x128 | 0.041 | 0.041 | 1.00 | 1.342 | hypothesis sample | 0 | 2.31 |
| M3 TF32 32x128 | 0.033 | 0.033 | 1.00 | 1.066 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 64x128 | 0.060 | 0.060 | 1.00 | 1.979 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 64x128 | 0.081 | 0.081 | 1.00 | 2.65 | hypothesis sample | 0 | 2.31 |
| M3 TF32 64x128 | 0.063 | 0.063 | 1.00 | 2.08 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 128x64 | 0.065 | 0.065 | 1.00 | 2.113 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 128x64 | 0.086 | 0.086 | 1.00 | 2.818 | hypothesis sample | 0 | 2.31 |
| M3 TF32 128x64 | 0.069 | 0.069 | 1.00 | 2.271 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 256x64 | 0.082 | 0.082 | 1.00 | 2.688 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 256x64 | 0.100 | 0.100 | 1.00 | 3.288 | hypothesis sample | 0 | 2.31 |
| M3 TF32 256x64 | 0.073 | 0.073 | 1.00 | 2.382 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores K/4 parts | 0.010 | 0.010 | 1.00 | 0.3355 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 K/4 parts | 0.010 | 0.010 | 1.00 | 0.3292 | hypothesis sample | 0 | 1.19 |
| M2 cores K/4 atomicAdd | 0.010 | 0.010 | 1.00 | 0.3355 | hypothesis sample | 10 | 1.19 |
| M3 3xTF32 K/4 atomicAdd | 0.010 | 0.010 | 1.00 | 0.3355 | hypothesis sample | 3 | 1.19 |
| M2 cores K/16 parts | 0.009 | 0.009 | 1.00 | 0.3019 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 K/16 parts | 0.011 | 0.011 | 1.00 | 0.369 | hypothesis sample | 0 | 0.93 |
| M2 cores K/16 atomicAdd | 0.010 | 0.010 | 1.00 | 0.3355 | hypothesis sample | 11 | 0.969 |
| M3 3xTF32 K/16 atomicAdd | 0.011 | 0.011 | 1.00 | 0.369 | hypothesis sample | 18 | 0.93 |
| M2 cores K/64 parts | 0.017 | 0.017 | 1.00 | 0.5598 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 K/64 parts | 0.022 | 0.022 | 1.00 | 0.7045 | hypothesis sample | 0 | 0.93 |
| M2 cores K/64 atomicAdd | 0.017 | 0.017 | 1.00 | 0.5703 | hypothesis sample | 2 | 0.969 |
| M3 3xTF32 K/64 atomicAdd | 0.023 | 0.023 | 1.00 | 0.738 | hypothesis sample | 2 | 0.93 |
| M2 cores K/3 parts | 0.009 | 0.009 | 1.00 | 0.3019 | hypothesis sample | 0 | 0.969 |
| M2 cores K/3 atomicAdd | 0.009 | 0.009 | 1.00 | 0.3019 | hypothesis sample | 6 | 0.969 |
| M2 cores per 32 then double | 0.020 | 0.020 | 1.00 | 0.6709 | hypothesis sample | 0 | 1.19 |
| M2 cores, double products | 0.240 | 0.240 | 1.00 | 7.849 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 K/3 parts | 0.009 | 0.009 | 1.00 | 0.3019 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 per 32 then double | 0.025 | 0.025 | 1.00 | 0.8062 | hypothesis sample | 0 | 1.19 |
| M1 fused | 0.180 | 0.180 | 1.00 | 5.903 | hypothesis sample | 0 | 4 |
| M1t fused, tables | 0.142 | 0.142 | 1.00 | 4.663 | hypothesis sample | 0 | 0.698 |

The whole, E + Q + L + P + X + F: M2 cores 0.05 ms (E 23 %); M3 3xTF32 0.05 ms (E 23 %); M3 TF32 0.06 ms (E 21 %); M1 fused + L + F 0.19 ms; M1t fused, tables + L + F 0.16 ms;

#### check: n=32 N=64 kb1.5 c64 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.009 | 0.009 | 1.00 | 54.69 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 11.98 | hypothesis sample |  |  |
| K2 samples, owner | 0.005 | 0.005 | 1.00 | 6.919 | hypothesis sample |  |  |
| shells, owner walk | 0.024 | 0.024 | 1.00 | 25.46 | image sample |  |  |
| K1 whole | 0.029 | 0.029 | 1.00 | 38.75 | hypothesis sample | 5 | 1.02 |
| K2 whole | 0.028 | 0.028 | 1.00 | 37.36 | hypothesis sample | 0 | 1.02 |

#### check: n=32 N=64 kb1.5 c64 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell one-pair (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.009 | 0.009 | 1.00 | 55.47 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.007 | 0.007 | 1.00 | 9.427 | hypothesis sample |  |  |
| K2 samples, owner | 0.005 | 0.005 | 1.00 | 6.443 | hypothesis sample |  |  |
| shells, owner walk | 0.029 | 0.029 | 1.00 | 31 | image sample |  |  |
| K1 whole | 0.034 | 0.034 | 1.00 | 45.54 | hypothesis sample | 0 | 0.549 |
| K2 whole | 0.033 | 0.033 | 1.00 | 44.06 | hypothesis sample | 0 | 0.549 |

#### check: n=32 N=64 box c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.034 | 0.034 | 1.00 | 3.426 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 2.692 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 18.77 | hypothesis |  |  |
| P power | 0.103 | 0.103 | 1.00 | 2.014 | pair sample |  |  |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.3338 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 8.267 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.638 | row sample |  |  |
| M2 cores 32x64 | 0.608 | 0.608 | 1.00 | 39.48 | hypothesis sample | 0 | 0.99 |
| M2 cores 32x64, Q p in scratch | 0.607 | 0.607 | 1.00 | 39.41 | hypothesis sample | 0 | 0.99 |
| M3d FP64 MMA 32x64 | 0.653 | 0.653 | 1.00 | 42.38 | hypothesis sample | 0 | 0.99 |
| M2 cores K/4 parts | 0.152 | 0.152 | 1.00 | 9.892 | hypothesis sample | 0 | 1.05 |
| M2 cores K/4 atomicAdd | 0.154 | 0.154 | 1.00 | 9.971 | hypothesis sample | 1 | 1.05 |
| M2 cores K/16 parts | 0.130 | 0.130 | 1.00 | 8.417 | hypothesis sample | 0 | 1.05 |
| M2 cores K/16 atomicAdd | 0.130 | 0.130 | 1.00 | 8.44 | hypothesis sample | 6 | 1.05 |
| M2 cores K/64 parts | 0.123 | 0.123 | 1.00 | 7.958 | hypothesis sample | 0 | 0.785 |
| M2 cores K/64 atomicAdd | 0.124 | 0.124 | 1.00 | 8.042 | hypothesis sample | 9 | 0.906 |
| M2 cores K/3 parts | 0.194 | 0.194 | 1.00 | 12.62 | hypothesis sample | 0 | 1.05 |
| M2 cores K/3 atomicAdd | 0.196 | 0.196 | 1.00 | 12.69 | hypothesis sample | 0 | 1.05 |
| M1 fused | 0.348 | 0.348 | 1.00 | 22.6 | hypothesis sample | 0 | 4.54 |
| M1t fused, tables | 0.307 | 0.307 | 1.00 | 19.94 | hypothesis sample | 0 | 1.05 |

The whole, E + Q + L + P + X + F: M2 cores 0.29 ms (E 12 %); M3d FP64 MMA 0.82 ms (E 4 %); M1 fused + L + F 0.36 ms; M1t fused, tables + L + F 0.32 ms;

#### check: n=32 N=64 box c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.023 | 0.023 | 1.00 | 1.518 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.448 | hypothesis sample |  |  |
| shells, owner walk | 0.025 | 0.025 | 1.00 | 19.84 | image sample |  |  |
| K1 whole | 0.047 | 0.047 | 1.00 | 3.057 | hypothesis sample | 28 | 6.08 |
| K2 whole | 0.046 | 0.046 | 1.00 | 2.991 | hypothesis sample | 0 | 6.08 |

#### check: n=32 N=64 box c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.009 | 0.009 | 1.00 | 15.36 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.396 | hypothesis sample |  |  |
| shells, owner walk | 0.028 | 0.028 | 1.00 | 21.53 | image sample |  |  |
| K1 whole | 0.050 | 0.050 | 1.00 | 3.256 | hypothesis sample | 7 | 10.3 |
| K2 whole | 0.048 | 0.048 | 1.00 | 3.132 | hypothesis sample | 0 | 10.3 |

#### check: n=32 N=64 linear c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.052 | 0.052 | 1.00 | 5.286 | slice sample |  |  |
| Q image side | 0.010 | 0.010 | 1.00 | 2.991 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 17.65 | hypothesis |  |  |
| P power | 0.109 | 0.109 | 1.00 | 2.113 | pair sample |  |  |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.3338 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 6.827 | hypothesis |  |  |
| Q p into scratch | 0.005 | 0.005 | 1.00 | 0.7576 | row sample |  |  |
| M2 cores 32x64 | 0.609 | 0.609 | 1.00 | 39.54 | hypothesis sample | 0 | 1 |
| M2 cores 32x64, Q p in scratch | 0.609 | 0.609 | 1.00 | 39.53 | hypothesis sample | 0 | 1 |
| M3d FP64 MMA 32x64 | 0.692 | 0.692 | 1.00 | 44.92 | hypothesis sample | 0 | 1 |
| M2 cores K/4 parts | 0.153 | 0.153 | 1.00 | 9.902 | hypothesis sample | 0 | 0.831 |
| M2 cores K/4 atomicAdd | 0.154 | 0.154 | 1.00 | 9.969 | hypothesis sample | 2 | 0.831 |
| M2 cores K/16 parts | 0.129 | 0.129 | 1.00 | 8.374 | hypothesis sample | 0 | 0.692 |
| M2 cores K/16 atomicAdd | 0.131 | 0.131 | 1.00 | 8.507 | hypothesis sample | 1 | 0.692 |
| M2 cores K/64 parts | 0.124 | 0.124 | 1.00 | 8.042 | hypothesis sample | 0 | 0.692 |
| M2 cores K/64 atomicAdd | 0.124 | 0.124 | 1.00 | 8.042 | hypothesis sample | 16 | 0.692 |
| M2 cores K/3 parts | 0.194 | 0.194 | 1.00 | 12.61 | hypothesis sample | 0 | 0.692 |
| M2 cores K/3 atomicAdd | 0.196 | 0.196 | 1.00 | 12.69 | hypothesis sample | 3 | 0.692 |
| M1 fused | 0.472 | 0.472 | 1.00 | 30.64 | hypothesis sample | 0 | 11.5 |
| M1t fused, tables | 0.425 | 0.425 | 1.00 | 27.58 | hypothesis sample | 0 | 0.692 |

The whole, E + Q + L + P + X + F: M2 cores 0.31 ms (E 17 %); M3d FP64 MMA 0.88 ms (E 6 %); M1 fused + L + F 0.49 ms; M1t fused, tables + L + F 0.44 ms;

#### check: n=32 N=64 linear c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.023 | 0.023 | 1.00 | 1.516 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.445 | hypothesis sample |  |  |
| shells, owner walk | 0.025 | 0.025 | 1.00 | 19.14 | image sample |  |  |
| K1 whole | 0.047 | 0.047 | 1.00 | 3.057 | hypothesis sample | 31 | 4.86 |
| K2 whole | 0.047 | 0.047 | 1.00 | 3.057 | hypothesis sample | 0 | 4.86 |

#### check: n=32 N=64 linear c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 16.64 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.023 | 0.023 | 1.00 | 1.52 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.448 | hypothesis sample |  |  |
| shells, owner walk | 0.028 | 0.028 | 1.00 | 21.58 | image sample |  |  |
| K1 whole | 0.050 | 0.050 | 1.00 | 3.252 | hypothesis sample | 9 | 8.78 |
| K2 whole | 0.049 | 0.049 | 1.00 | 3.19 | hypothesis sample | 0 | 8.78 |

#### check: n=32 N=64 kb1.5 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.079 | 0.079 | 1.00 | 7.98 | slice sample |  |  |
| Q image side | 0.010 | 0.010 | 1.00 | 2.794 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 18.24 | hypothesis |  |  |
| P power | 0.113 | 0.113 | 1.00 | 2.207 | pair sample |  |  |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.2782 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 8.533 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.638 | row sample |  |  |
| M2 cores 32x64 | 0.572 | 0.572 | 1.00 | 37.15 | hypothesis sample | 0 | 1.2 |
| M2 cores 32x64, Q p in scratch | 0.608 | 0.608 | 1.00 | 39.47 | hypothesis sample | 0 | 1.2 |
| M3d FP64 MMA 32x64 | 0.654 | 0.654 | 1.00 | 42.45 | hypothesis sample | 0 | 1.2 |
| M2 cores K/4 parts | 0.153 | 0.153 | 1.00 | 9.902 | hypothesis sample | 0 | 1.2 |
| M2 cores K/4 atomicAdd | 0.154 | 0.154 | 1.00 | 9.969 | hypothesis sample | 2 | 1.2 |
| M2 cores K/16 parts | 0.129 | 0.129 | 1.00 | 8.374 | hypothesis sample | 0 | 1.2 |
| M2 cores K/16 atomicAdd | 0.131 | 0.131 | 1.00 | 8.501 | hypothesis sample | 2 | 1.2 |
| M2 cores K/64 parts | 0.123 | 0.123 | 1.00 | 7.975 | hypothesis sample | 0 | 1.2 |
| M2 cores K/64 atomicAdd | 0.125 | 0.125 | 1.00 | 8.106 | hypothesis sample | 8 | 1.2 |
| M2 cores K/3 parts | 0.195 | 0.195 | 1.00 | 12.63 | hypothesis sample | 0 | 1.2 |
| M2 cores K/3 atomicAdd | 0.196 | 0.196 | 1.00 | 12.69 | hypothesis sample | 2 | 1.2 |
| M1 fused | 0.837 | 0.837 | 1.00 | 54.3 | hypothesis sample | 0 | 5.05 |
| M1t fused, tables | 0.794 | 0.794 | 1.00 | 51.51 | hypothesis sample | 0 | 1.32 |

The whole, E + Q + L + P + X + F: M2 cores 0.34 ms (E 23 %); M3d FP64 MMA 0.87 ms (E 9 %); M1 fused + L + F 0.85 ms; M1t fused, tables + L + F 0.81 ms;

#### check: n=32 N=64 kb1.5 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.396 | hypothesis sample |  |  |
| shells, owner walk | 0.026 | 0.026 | 1.00 | 19.94 | image sample |  |  |
| K1 whole | 0.047 | 0.047 | 1.00 | 3.057 | hypothesis sample | 33 | 5.86 |
| K2 whole | 0.047 | 0.047 | 1.00 | 3.038 | hypothesis sample | 0 | 5.86 |

#### check: n=32 N=64 kb1.5 c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 16.91 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample |  |  |
| K2 samples, owner | 0.023 | 0.023 | 1.00 | 1.462 | hypothesis sample |  |  |
| shells, owner walk | 0.028 | 0.028 | 1.00 | 21.53 | image sample |  |  |
| K1 whole | 0.049 | 0.049 | 1.00 | 3.196 | hypothesis sample | 10 | 11.9 |
| K2 whole | 0.049 | 0.049 | 1.00 | 3.186 | hypothesis sample | 0 | 13.1 |

#### check: n=32 N=64 kb2 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.117 | 0.117 | 1.00 | 11.86 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 2.692 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| P power | 0.113 | 0.113 | 1.00 | 2.209 | pair sample |  |  |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.3269 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 6.827 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.638 | row sample |  |  |
| M2 cores 32x64 | 0.609 | 0.609 | 1.00 | 39.53 | hypothesis sample | 0 | 1.25 |
| M2 cores 32x64, Q p in scratch | 0.569 | 0.569 | 1.00 | 36.95 | hypothesis sample | 0 | 1.25 |
| M3d FP64 MMA 32x64 | 0.690 | 0.690 | 1.00 | 44.79 | hypothesis sample | 0 | 1.25 |
| M2 cores K/4 parts | 0.152 | 0.152 | 1.00 | 9.886 | hypothesis sample | 0 | 1.33 |
| M2 cores K/4 atomicAdd | 0.154 | 0.154 | 1.00 | 9.969 | hypothesis sample | 1 | 1.33 |
| M2 cores K/16 parts | 0.129 | 0.129 | 1.00 | 8.363 | hypothesis sample | 0 | 1.33 |
| M2 cores K/16 atomicAdd | 0.131 | 0.131 | 1.00 | 8.49 | hypothesis sample | 2 | 1.33 |
| M2 cores K/64 parts | 0.123 | 0.123 | 1.00 | 7.975 | hypothesis sample | 0 | 1.33 |
| M2 cores K/64 atomicAdd | 0.124 | 0.124 | 1.00 | 8.042 | hypothesis sample | 12 | 1.33 |
| M2 cores K/3 parts | 0.194 | 0.194 | 1.00 | 12.61 | hypothesis sample | 0 | 1.33 |
| M2 cores K/3 atomicAdd | 0.195 | 0.195 | 1.00 | 12.63 | hypothesis sample | 0 | 1.33 |
| M1 fused | 1.263 | 1.263 | 1.00 | 81.99 | hypothesis sample | 0 | 3.22 |
| M1t fused, tables | 1.223 | 1.223 | 1.00 | 79.36 | hypothesis sample | 0 | 1.14 |

The whole, E + Q + L + P + X + F: M2 cores 0.38 ms (E 31 %); M3d FP64 MMA 0.94 ms (E 12 %); M1 fused + L + F 1.28 ms; M1t fused, tables + L + F 1.24 ms;

#### check: n=32 N=64 kb2 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.45 | hypothesis sample |  |  |
| shells, owner walk | 0.026 | 0.026 | 1.00 | 19.94 | image sample |  |  |
| K1 whole | 0.047 | 0.047 | 1.00 | 3.057 | hypothesis sample | 38 | 5.07 |
| K2 whole | 0.046 | 0.046 | 1.00 | 2.991 | hypothesis sample | 0 | 5.07 |

#### check: n=32 N=64 kb2 c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample |  |  |
| K2 samples, owner | 0.023 | 0.023 | 1.00 | 1.462 | hypothesis sample |  |  |
| shells, owner walk | 0.028 | 0.028 | 1.00 | 21.53 | image sample |  |  |
| K1 whole | 0.050 | 0.050 | 1.00 | 3.256 | hypothesis sample | 11 | 9.01 |
| K2 whole | 0.048 | 0.048 | 1.00 | 3.128 | hypothesis sample | 0 | 9.01 |

#### check: n=32 N=63 linear c128 I=2 R=140 T=37 (K = 428, live hypotheses = 10360)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.171 | 0.171 | 1.00 | 2.85 | slice sample |  |  |
| Q image side | 0.011 | 0.011 | 1.00 | 0.6556 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 1.384 | hypothesis |  |  |
| P power | 0.186 | 0.186 | 1.00 | 1.555 | pair sample |  |  |
| M0 floor | 0.007 | 0.007 | 1.00 | 0.1179 | row sample |  |  |
| F fold | 0.007 | 0.007 | 1.00 | 0.6919 | hypothesis |  |  |
| Q p into scratch | 0.007 | 0.007 | 1.00 | 0.2334 | row sample |  |  |
| M2 cores 32x64 | 0.575 | 0.575 | 1.00 | 0.1298 | hypothesis sample | 0 | 1.95 |
| M2 cores 32x64, Q p in scratch | 0.577 | 0.577 | 1.00 | 0.13 | hypothesis sample | 0 | 1.95 |
| M3d FP64 MMA 32x64 | 0.657 | 0.657 | 1.00 | 0.1482 | hypothesis sample | 0 | 1.95 |
| M2 cores K/4 parts | 0.421 | 0.421 | 1.00 | 0.09492 | hypothesis sample | 0 | 1.89 |
| M2 cores K/4 atomicAdd | 0.423 | 0.423 | 1.00 | 0.09538 | hypothesis sample | 29 | 1.89 |
| M2 cores K/16 parts | 0.353 | 0.353 | 1.00 | 0.07967 | hypothesis sample | 0 | 1.75 |
| M2 cores K/16 atomicAdd | 0.359 | 0.359 | 1.00 | 0.08106 | hypothesis sample | 969 | 1.75 |
| M2 cores K/64 parts | 0.342 | 0.342 | 1.00 | 0.07713 | hypothesis sample | 0 | 1.75 |
| M2 cores K/64 atomicAdd | 0.345 | 0.345 | 1.00 | 0.07783 | hypothesis sample | 3045 | 1.75 |
| M2 cores K/3 parts | 0.371 | 0.371 | 1.00 | 0.08358 | hypothesis sample | 0 | 1.89 |
| M2 cores K/3 atomicAdd | 0.373 | 0.373 | 1.00 | 0.0842 | hypothesis sample | 0 | 1.89 |
| M1 fused | 2.185 | 2.185 | 1.00 | 0.4928 | hypothesis sample | 0 | 22.8 |
| M1t fused, tables | 1.629 | 1.629 | 1.00 | 0.3674 | hypothesis sample | 0 | 1.99 |

The whole, E + Q + L + P + X + F: M2 cores 0.73 ms (E 23 %); M3d FP64 MMA 1.05 ms (E 16 %); M1 fused + L + F 2.21 ms; M1t fused, tables + L + F 1.65 ms;

#### check: n=32 N=63 linear c128 I=2 R=140 T=37 mask=fine (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 1.285 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.080 | 0.080 | 1.00 | 0.8717 | hypothesis sample |  |  |
| K2 samples, owner | 0.055 | 0.055 | 1.00 | 0.5999 | hypothesis sample |  |  |
| shells, owner walk | 0.025 | 0.025 | 1.00 | 28.71 | image sample |  |  |
| K1 whole | 0.079 | 0.079 | 1.00 | 0.8595 | hypothesis sample | 20 | 20.7 |
| K2 whole | 0.078 | 0.078 | 1.00 | 0.8497 | hypothesis sample | 0 | 20.7 |

#### check: n=32 N=63 linear c128 I=2 R=140 T=37 mask=fine one-pair (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 1.303 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.079 | 0.079 | 1.00 | 0.8609 | hypothesis sample |  |  |
| K2 samples, owner | 0.055 | 0.055 | 1.00 | 0.6016 | hypothesis sample |  |  |
| shells, owner walk | 0.026 | 0.026 | 1.00 | 29.91 | image sample |  |  |
| K1 whole | 0.080 | 0.080 | 1.00 | 0.8717 | hypothesis sample | 14 | 17.6 |
| K2 whole | 0.080 | 0.080 | 1.00 | 0.8717 | hypothesis sample | 0 | 18.1 |

#### check: n=33 N=66 linear c128 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.022 | 0.022 | 1.00 | 16.04 | slice sample |  |  |
| Q image side | 0.015 | 0.015 | 1.00 | 0.2242 | row sample |  |  |
| L live lists | 0.022 | 0.022 | 1.00 | 1.024 | hypothesis |  |  |
| P power | 0.101 | 0.101 | 1.00 | 1.618 | pair sample |  |  |
| M0 floor | 0.010 | 0.010 | 1.00 | 0.3182 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 0.2438 | hypothesis |  |  |
| Q p into scratch | 0.054 | 0.054 | 1.00 | 0.4047 | row sample |  |  |
| M2 cores 32x64 | 0.599 | 0.599 | 1.00 | 5.63 | hypothesis sample | 0 | 1.44 |
| M2 cores 32x64, Q p in scratch | 0.598 | 0.598 | 1.00 | 5.618 | hypothesis sample | 0 | 1.44 |
| M3d FP64 MMA 32x64 | 0.684 | 0.684 | 1.00 | 6.43 | hypothesis sample | 0 | 1.44 |
| M2 cores K/4 parts | 0.430 | 0.430 | 1.00 | 4.043 | hypothesis sample | 0 | 1.21 |
| M2 cores K/4 atomicAdd | 0.433 | 0.433 | 1.00 | 4.072 | hypothesis sample | 0 | 1.21 |
| M2 cores K/16 parts | 0.198 | 0.198 | 1.00 | 1.866 | hypothesis sample | 0 | 1.33 |
| M2 cores K/16 atomicAdd | 0.203 | 0.203 | 1.00 | 1.906 | hypothesis sample | 75 | 1.22 |
| M2 cores K/64 parts | 0.194 | 0.194 | 1.00 | 1.819 | hypothesis sample | 0 | 1.33 |
| M2 cores K/64 atomicAdd | 0.197 | 0.197 | 1.00 | 1.851 | hypothesis sample | 118 | 1.22 |
| M2 cores K/3 parts | 0.571 | 0.571 | 1.00 | 5.371 | hypothesis sample | 0 | 1.21 |
| M2 cores K/3 atomicAdd | 0.573 | 0.573 | 1.00 | 5.39 | hypothesis sample | 0 | 1.21 |
| M1 fused | 3.274 | 3.274 | 1.00 | 30.77 | hypothesis sample | 0 | 56.1 |
| M1t fused, tables | 2.137 | 2.137 | 1.00 | 20.09 | hypothesis sample | 0 | 0.725 |

The whole, E + Q + L + P + X + F: M2 cores 0.36 ms (E 6 %); M3d FP64 MMA 0.85 ms (E 3 %); M1 fused + L + F 3.30 ms; M1t fused, tables + L + F 2.16 ms;

#### check: n=33 N=66 linear c128 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.022 | 0.022 | 1.00 | 1.024 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.195 | 0.195 | 1.00 | 1.838 | hypothesis sample |  |  |
| K2 samples, owner | 0.089 | 0.089 | 1.00 | 0.8374 | hypothesis sample |  |  |
| shells, segments | 0.011 | 0.011 | 1.00 | 12.24 | image sample |  |  |
| K1 whole | 0.207 | 0.207 | 1.00 | 1.943 | hypothesis sample | 0 | 34.8 |
| K2 whole | 0.096 | 0.096 | 1.00 | 0.9048 | hypothesis sample | 0 | 34.8 |
| K3 whole | 1.287 | 1.287 | 1.00 | 12.1 | hypothesis sample | 0 | 35.5 |

#### check: n=33 N=66 linear c128 I=2 R=70 T=150 mask=fine one-pair by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.020 | 0.020 | 1.00 | 0.9707 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.195 | 0.195 | 1.00 | 1.829 | hypothesis sample |  |  |
| K2 samples, owner | 0.088 | 0.088 | 1.00 | 0.8278 | hypothesis sample |  |  |
| shells, segments | 0.016 | 0.016 | 1.00 | 18.33 | image sample |  |  |
| K1 whole | 0.212 | 0.212 | 1.00 | 1.99 | hypothesis sample | 0 | 34.8 |
| K2 whole | 0.102 | 0.102 | 1.00 | 0.9625 | hypothesis sample | 0 | 34.8 |
| K3 whole | 1.286 | 1.286 | 1.00 | 12.09 | hypothesis sample | 0 | 35.5 |

#### check: n=32 N=64 linear c128 I=5 R=33 T=9 shell<=10 zero-shell by-shell (K = 185, live hypotheses = 1485)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.027 | 0.027 | 1.00 | 4.361 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 3.422 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 9.654 | hypothesis |  |  |
| P power | 0.047 | 0.047 | 1.00 | 1.548 | pair sample |  |  |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.61 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 2.564 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.4843 | row sample |  |  |
| M2 cores 32x64 | 0.255 | 0.255 | 1.00 | 0.9279 | hypothesis sample | 0 | 2.01 |
| M2 cores 32x64, Q p in scratch | 0.253 | 0.253 | 1.00 | 0.9197 | hypothesis sample | 0 | 2.01 |
| M3d FP64 MMA 32x64 | 0.291 | 0.291 | 1.00 | 1.059 | hypothesis sample | 0 | 2.01 |
| M2 cores K/4 parts | 0.068 | 0.068 | 1.00 | 0.249 | hypothesis sample | 0 | 1.21 |
| M2 cores K/4 atomicAdd | 0.071 | 0.071 | 1.00 | 0.257 | hypothesis sample | 7 | 1.21 |
| M2 cores K/16 parts | 0.047 | 0.047 | 1.00 | 0.1715 | hypothesis sample | 0 | 1.28 |
| M2 cores K/16 atomicAdd | 0.048 | 0.048 | 1.00 | 0.1752 | hypothesis sample | 321 | 1.35 |
| M2 cores K/64 parts | 0.059 | 0.059 | 1.00 | 0.2162 | hypothesis sample | 0 | 1.35 |
| M2 cores K/64 atomicAdd | 0.061 | 0.061 | 1.00 | 0.2234 | hypothesis sample | 452 | 1.21 |
| M2 cores K/3 parts | 0.089 | 0.089 | 1.00 | 0.3243 | hypothesis sample | 0 | 1.28 |
| M2 cores K/3 atomicAdd | 0.091 | 0.091 | 1.00 | 0.331 | hypothesis sample | 0 | 1.28 |
| M1 fused | 0.247 | 0.247 | 1.00 | 0.8983 | hypothesis sample | 0 | 9.12 |
| M1t fused, tables | 0.212 | 0.212 | 1.00 | 0.7716 | hypothesis sample | 0 | 1.29 |

The whole, E + Q + L + P + X + F: M2 cores 0.15 ms (E 18 %); M3d FP64 MMA 0.39 ms (E 7 %); M1 fused + L + F 0.26 ms; M1t fused, tables + L + F 0.23 ms;

#### check: n=32 N=64 linear c128 I=5 R=33 T=9 shell<=10 mask=fine zero-shell by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 6.896 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.012 | 0.012 | 1.00 | 1.954 | hypothesis sample |  |  |
| K2 samples, owner | 0.010 | 0.010 | 1.00 | 1.623 | hypothesis sample |  |  |
| shells, segments | 0.008 | 0.008 | 1.00 | 8.856 | image sample |  |  |
| K1 whole | 0.020 | 0.020 | 1.00 | 3.256 | hypothesis sample | 0 | 4.01 |
| K2 whole | 0.016 | 0.016 | 1.00 | 2.554 | hypothesis sample | 0 | 4.01 |
| K3 whole | 0.067 | 0.067 | 1.00 | 10.58 | hypothesis sample | 0 | 4.01 |

#### check: n=32 N=64 linear c128 I=5 R=33 T=9 shell<=10 mask=fine zero-shell one-pair by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 6.788 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.015 | 0.015 | 1.00 | 2.442 | hypothesis sample |  |  |
| K2 samples, owner | 0.010 | 0.010 | 1.00 | 1.628 | hypothesis sample |  |  |
| shells, segments | 0.024 | 0.024 | 1.00 | 25.46 | image sample |  |  |
| K1 whole | 0.036 | 0.036 | 1.00 | 5.667 | hypothesis sample | 1 | 6.49 |
| K2 whole | 0.033 | 0.033 | 1.00 | 5.21 | hypothesis sample | 0 | 6.49 |
| K3 whole | 0.068 | 0.068 | 1.00 | 10.74 | hypothesis sample | 0 | 7.3 |

#### check: n=32 N=64 kb1.5 c128 I=5 R=33 T=1 shell<=10 own-lists zero-shell (K = 185, live hypotheses = 165)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.058 | 0.058 | 1.00 | 9.424 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 7.207 | row sample |  |  |
| L live lists | 0.008 | 0.008 | 1.00 | 49.65 | hypothesis |  |  |
| P power | 0.047 | 0.047 | 1.00 | 1.543 | pair sample |  |  |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.5826 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 24.82 | hypothesis |  |  |
| Q p into scratch | 0.003 | 0.003 | 1.00 | 3.321 | row sample |  |  |
| M2 cores 32x64 | 0.254 | 0.254 | 1.00 | 8.319 | hypothesis sample | 0 | 1.25 |
| M2 cores 32x64, Q p in scratch | 0.253 | 0.253 | 1.00 | 8.293 | hypothesis sample | 0 | 1.25 |
| M3d FP64 MMA 32x64 | 0.290 | 0.290 | 1.00 | 9.491 | hypothesis sample | 0 | 1.25 |
| M2 cores K/4 parts | 0.127 | 0.127 | 1.00 | 4.167 | hypothesis sample | 0 | 1.06 |
| M2 cores K/4 atomicAdd | 0.129 | 0.129 | 1.00 | 4.218 | hypothesis sample | 0 | 1.06 |
| M2 cores K/16 parts | 0.109 | 0.109 | 1.00 | 3.556 | hypothesis sample | 0 | 1.21 |
| M2 cores K/16 atomicAdd | 0.110 | 0.110 | 1.00 | 3.589 | hypothesis sample | 12 | 1.21 |
| M2 cores K/64 parts | 0.106 | 0.106 | 1.00 | 3.489 | hypothesis sample | 0 | 1.41 |
| M2 cores K/64 atomicAdd | 0.105 | 0.105 | 1.00 | 3.424 | hypothesis sample | 42 | 1.21 |
| M2 cores K/3 parts | 0.089 | 0.089 | 1.00 | 2.919 | hypothesis sample | 0 | 1.21 |
| M2 cores K/3 atomicAdd | 0.089 | 0.089 | 1.00 | 2.919 | hypothesis sample | 2 | 1.21 |
| M1 fused | 0.452 | 0.452 | 1.00 | 14.82 | hypothesis sample | 0 | 3.83 |
| M1t fused, tables | 0.439 | 0.439 | 1.00 | 14.39 | hypothesis sample | 0 | 1.05 |

The whole, E + Q + L + P + X + F: M2 cores 0.21 ms (E 27 %); M3d FP64 MMA 0.41 ms (E 14 %); M1 fused + L + F 0.46 ms; M1t fused, tables + L + F 0.45 ms;

#### check: n=32 N=64 kb1.5 c128 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.009 | 0.009 | 1.00 | 55.85 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.008 | 0.008 | 1.00 | 11.07 | hypothesis sample |  |  |
| K2 samples, owner | 0.006 | 0.006 | 1.00 | 8.303 | hypothesis sample |  |  |
| shells, owner walk | 0.024 | 0.024 | 1.00 | 25.46 | image sample |  |  |
| K1 whole | 0.030 | 0.030 | 1.00 | 40.39 | hypothesis sample | 0 | 1.69 |
| K2 whole | 0.029 | 0.029 | 1.00 | 38.66 | hypothesis sample | 0 | 1.69 |

#### check: n=32 N=64 kb1.5 c128 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell one-pair (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.009 | 0.009 | 1.00 | 55.85 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.008 | 0.008 | 1.00 | 11.03 | hypothesis sample |  |  |
| K2 samples, owner | 0.006 | 0.006 | 1.00 | 8.303 | hypothesis sample |  |  |
| shells, owner walk | 0.028 | 0.028 | 1.00 | 29.89 | image sample |  |  |
| K1 whole | 0.035 | 0.035 | 1.00 | 47.05 | hypothesis sample | 0 | 2.32 |
| K2 whole | 0.033 | 0.033 | 1.00 | 44.15 | hypothesis sample | 0 | 2.32 |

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
| E exact | 15.041 | 14.726 | 1.04 | 2.235 | slice sample |  |  |
| E coarse | 7.935 | 7.902 | 1.03 | 1.179 | slice sample |  |  |
| Q image side | 0.036 | 0.035 | 1.06 | 0.1363 | row sample |  |  |
| L live lists | 0.036 | 0.035 | 1.06 | 0.1367 | hypothesis |  |  |
| P power | 2.013 | 2.004 | 1.03 | 0.03739 | pair sample |  |  |
| M0 floor | 0.637 | 0.636 | 1.00 | 0.09391 | row sample |  |  |
| F fold | 0.053 | 0.052 | 1.04 | 0.2031 | hypothesis |  |  |
| Q p into scratch | 0.309 | 0.307 | 1.01 | 0.1838 | row sample |  |  |
| M2 cores 8x128 | 25.488 | 24.908 | 1.08 | 0.01479 | hypothesis sample | 0 | 1.43 |
| M3 3xTF32 8x128 | 34.565 | 33.810 | 1.08 | 0.02006 | hypothesis sample | 0 | 18.7 |
| M3 TF32 8x128 | 30.214 | 29.498 | 1.05 | 0.01754 | hypothesis sample | 0 | 315 |
| M2 cores 32x128 | 6.506 | 6.391 | 1.09 | 0.003777 | hypothesis sample | 0 | 1.43 |
| M3 3xTF32 32x128 | 5.851 | 5.707 | 1.09 | 0.003396 | hypothesis sample | 0 | 18.7 |
| M3 TF32 32x128 | 7.272 | 6.930 | 1.16 | 0.004221 | hypothesis sample | 0 | 315 |
| M2 cores 64x128 | 4.675 | 4.591 | 1.03 | 0.002713 | hypothesis sample | 0 | 1.43 |
| M3 3xTF32 64x128 | 4.319 | 4.287 | 1.02 | 0.002507 | hypothesis sample | 0 | 18.7 |
| M3 TF32 64x128 | 2.536 | 2.517 | 1.02 | 0.001472 | hypothesis sample | 0 | 315 |
| M2 cores 128x64 | 3.895 | 3.824 | 1.02 | 0.002261 | hypothesis sample | 0 | 1.43 |
| M2 cores 128x64, Q p in scratch | 3.999 | 3.969 | 1.01 | 0.002321 | hypothesis sample | 0 | 1.43 |
| M3 3xTF32 128x64 | 3.525 | 3.501 | 1.02 | 0.002046 | hypothesis sample | 0 | 18.7 |
| M3 3xTF32 128x64, Q p in scratch | 3.798 | 3.729 | 1.03 | 0.002205 | hypothesis sample | 0 | 18.7 |
| M3 TF32 128x64 | 2.409 | 2.399 | 1.01 | 0.001398 | hypothesis sample | 0 | 315 |
| M3 TF32 128x64, Q p in scratch | 3.501 | 3.427 | 1.05 | 0.002032 | hypothesis sample | 0 | 315 |
| M2 cores 256x64 | 4.538 | 4.464 | 1.05 | 0.002634 | hypothesis sample | 0 | 1.43 |
| M3 3xTF32 256x64 | 4.781 | 4.744 | 1.01 | 0.002775 | hypothesis sample | 0 | 18.7 |
| M3 TF32 256x64 | 2.992 | 2.967 | 1.02 | 0.001737 | hypothesis sample | 0 | 315 |
| M2 cores per 64 then double | 5.751 | 5.729 | 1.02 | 0.003338 | hypothesis sample | 0 | 0.115 |
| M3 3xTF32 per 64 then double | 7.561 | 7.493 | 1.01 | 0.004389 | hypothesis sample | 0 | 0.225 |
| M2 cores per 256 then double | 4.392 | 4.352 | 1.02 | 0.002549 | hypothesis sample | 0 | 0.275 |
| M3 3xTF32 per 256 then double | 4.156 | 4.136 | 1.01 | 0.002413 | hypothesis sample | 0 | 0.838 |
| M2 cores per 1024 then double | 4.112 | 4.094 | 1.02 | 0.002387 | hypothesis sample | 0 | 0.409 |
| M3 3xTF32 per 1024 then double | 3.363 | 3.295 | 1.14 | 0.001952 | hypothesis sample | 0 | 2.74 |
| M2 cores, double products | 101.241 | 100.841 | 1.01 | 0.05876 | hypothesis sample | 0 | 0.0834 |
| M1 fused | 142.479 | 141.448 | 1.01 | 0.0827 | hypothesis sample | 0 | 164 |
| M1t fused, tables | 157.852 | 157.171 | 1.01 | 0.09162 | hypothesis sample | 0 | 0.48 |
| M1 fused, coarse | 85.193 | 82.680 | 1.06 | 0.04945 | hypothesis sample | 0 | 3.46e+03 |
| T' materialised | 0.310 | 0.309 | 1.01 | 0.1844 | row sample |  |  |
| cuBLAS sgemm | 3.163 | 2.400 | 2.36 | 0.001836 | hypothesis sample |  |  |
| cuBLAS sgemm, TF32 allowed | 0.926 | 0.919 | 1.02 | 0.0005373 | hypothesis sample |  |  |

The whole, E + Q + L + P + X + F: M2 cores 21.07 ms (E 71 %); M3 3xTF32 20.70 ms (E 73 %); M3 TF32 19.59 ms (E 77 %); with E coarse and M3 3xTF32 13.60 ms (E 58 %); M1 fused + L + F 142.57 ms; M1t fused, tables + L + F 157.94 ms;

### Sizes

#### size: n=256 N=512 linear c64 I=8 R=1024 T=32 (K = 26026, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 55.169 | 54.582 | 1.03 | 2.07 | slice sample |  |  |
| Q image side | 0.139 | 0.137 | 1.02 | 0.1338 | row sample |  |  |
| L live lists | 0.037 | 0.036 | 1.09 | 0.1406 | hypothesis |  |  |
| P power | 8.344 | 8.321 | 1.00 | 0.03913 | pair sample |  |  |
| M0 floor | 2.506 | 2.503 | 1.00 | 0.09329 | row sample |  |  |
| F fold | 0.053 | 0.053 | 1.04 | 0.2031 | hypothesis |  |  |
| M2 cores 8x128 | 166.707 | 139.417 | 1.24 | 0.02443 | hypothesis sample | 0 | 2.12 |
| M3 3xTF32 8x128 | 161.287 | 159.498 | 1.08 | 0.02364 | hypothesis sample | 0 | 40.5 |
| M3 TF32 8x128 | 138.702 | 137.197 | 1.03 | 0.02033 | hypothesis sample | 0 | 198 |
| M2 cores 32x128 | 27.062 | 26.204 | 1.08 | 0.003967 | hypothesis sample | 0 | 2.12 |
| M3 3xTF32 32x128 | 27.914 | 25.270 | 1.16 | 0.004091 | hypothesis sample | 0 | 40.5 |
| M3 TF32 32x128 | 42.340 | 41.258 | 1.08 | 0.006206 | hypothesis sample | 0 | 198 |
| M2 cores 64x128 | 20.124 | 19.943 | 1.03 | 0.00295 | hypothesis sample | 0 | 2.12 |
| M3 3xTF32 64x128 | 17.884 | 17.684 | 1.02 | 0.002621 | hypothesis sample | 0 | 40.5 |
| M3 TF32 64x128 | 10.395 | 10.366 | 1.04 | 0.001524 | hypothesis sample | 0 | 198 |
| M2 cores 128x64 | 15.975 | 15.763 | 1.03 | 0.002342 | hypothesis sample | 0 | 2.12 |
| M3 3xTF32 128x64 | 14.649 | 14.502 | 1.02 | 0.002147 | hypothesis sample | 0 | 40.5 |
| M3 TF32 128x64 | 9.856 | 9.739 | 1.04 | 0.001445 | hypothesis sample | 0 | 198 |
| M2 cores 256x64 | 18.850 | 18.673 | 1.01 | 0.002763 | hypothesis sample | 0 | 2.12 |
| M3 3xTF32 256x64 | 20.593 | 20.480 | 1.02 | 0.003018 | hypothesis sample | 0 | 40.5 |
| M3 TF32 256x64 | 12.452 | 12.112 | 1.05 | 0.001825 | hypothesis sample | 0 | 198 |
| M2 cores per 64 then double | 22.966 | 22.799 | 1.01 | 0.003366 | hypothesis sample | 0 | 0.0554 |
| M3 3xTF32 per 64 then double | 31.818 | 31.571 | 1.01 | 0.004664 | hypothesis sample | 0 | 0.113 |
| M2 cores per 256 then double | 18.518 | 18.487 | 1.02 | 0.002714 | hypothesis sample | 0 | 0.114 |
| M3 3xTF32 per 256 then double | 17.108 | 16.998 | 1.09 | 0.002508 | hypothesis sample | 0 | 0.414 |
| M2 cores per 1024 then double | 17.385 | 17.273 | 1.02 | 0.002548 | hypothesis sample | 0 | 0.173 |
| M3 3xTF32 per 1024 then double | 15.518 | 14.863 | 1.07 | 0.002274 | hypothesis sample | 0 | 1.54 |
| M2 cores, double products | 369.627 | 368.036 | 1.01 | 0.05418 | hypothesis sample | 0 | 0.0285 |
| M1 fused | 635.158 | 633.185 | 1.01 | 0.0931 | hypothesis sample | 0 | 739 |
| M1t fused, tables | 673.460 | 671.465 | 1.01 | 0.09871 | hypothesis sample | 0 | 0.733 |

The whole, E + Q + L + P + X + F: M2 cores 79.72 ms (E 69 %); M3 3xTF32 78.39 ms (E 70 %); M3 TF32 73.60 ms (E 75 %); M1 fused + L + F 635.25 ms; M1t fused, tables + L + F 673.55 ms;

#### size: n=128 N=128 linear c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 2.582 | 2.560 | 1.03 | 0.3836 | slice sample |  |  |
| Q image side | 0.037 | 0.036 | 1.06 | 0.1402 | row sample |  |  |
| L live lists | 0.038 | 0.036 | 1.11 | 0.1445 | hypothesis |  |  |
| P power | 2.040 | 2.007 | 1.04 | 0.03789 | pair sample |  |  |
| M0 floor | 0.637 | 0.636 | 1.00 | 0.09391 | row sample |  |  |
| F fold | 0.054 | 0.053 | 1.02 | 0.207 | hypothesis |  |  |
| M2 cores 128x64 | 3.887 | 3.871 | 1.02 | 0.002256 | hypothesis sample | 0 | 1.62 |
| M3 3xTF32 128x64 | 3.595 | 3.547 | 1.02 | 0.002087 | hypothesis sample | 0 | 19 |
| M3 TF32 128x64 | 2.420 | 2.410 | 1.01 | 0.001405 | hypothesis sample | 0 | 300 |
| M1 fused | 50.420 | 46.502 | 1.15 | 0.02927 | hypothesis sample | 0 | 98.7 |
| M1t fused, tables | 68.931 | 68.025 | 1.09 | 0.04001 | hypothesis sample | 0 | 0.727 |

The whole, E + Q + L + P + X + F: M2 cores 8.64 ms (E 30 %); M3 3xTF32 8.35 ms (E 31 %); M3 TF32 7.17 ms (E 36 %); M1 fused + L + F 50.51 ms; M1t fused, tables + L + F 69.02 ms;

#### size: n=129 N=257 linear c64 I=8 R=1024 T=32 (K = 6607, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 14.574 | 13.594 | 1.10 | 2.154 | slice sample |  |  |
| Q image side | 0.037 | 0.034 | 1.15 | 0.1395 | row sample |  |  |
| L live lists | 0.036 | 0.036 | 1.09 | 0.1373 | hypothesis |  |  |
| P power | 2.042 | 2.015 | 1.04 | 0.03773 | pair sample |  |  |
| M0 floor | 0.641 | 0.640 | 1.01 | 0.09401 | row sample |  |  |
| F fold | 0.053 | 0.053 | 1.04 | 0.2031 | hypothesis |  |  |
| M2 cores 128x64 | 3.900 | 3.881 | 1.01 | 0.002252 | hypothesis sample | 0 | 1.56 |
| M3 3xTF32 128x64 | 3.568 | 3.512 | 1.02 | 0.00206 | hypothesis sample | 0 | 18.4 |
| M3 TF32 128x64 | 2.434 | 2.392 | 1.03 | 0.001405 | hypothesis sample | 0 | 319 |
| M1 fused | 142.677 | 141.970 | 1.02 | 0.08238 | hypothesis sample | 0 | 151 |
| M1t fused, tables | 159.140 | 157.175 | 1.03 | 0.09188 | hypothesis sample | 0 | 0.523 |

The whole, E + Q + L + P + X + F: M2 cores 20.64 ms (E 71 %); M3 3xTF32 20.31 ms (E 72 %); M3 TF32 19.18 ms (E 76 %); M1 fused + L + F 142.77 ms; M1t fused, tables + L + F 159.23 ms;

### Last shell

#### shell: n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15 (K = 390, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.128 | 0.126 | 1.07 | 0.3205 | slice sample |  |  |
| Q image side | 0.010 | 0.009 | 1.22 | 0.6564 | row sample |  |  |
| L live lists | 0.035 | 0.033 | 1.09 | 0.1323 | hypothesis |  |  |
| P power | 0.096 | 0.095 | 1.04 | 0.03013 | pair sample |  |  |
| M0 floor | 0.043 | 0.042 | 1.03 | 0.1069 | row sample |  |  |
| F fold | 0.052 | 0.052 | 1.04 | 0.1992 | hypothesis |  |  |
| M2 cores 128x64 | 0.257 | 0.251 | 1.06 | 0.002514 | hypothesis sample | 0 | 1.25 |
| M3 3xTF32 128x64 | 0.256 | 0.253 | 1.04 | 0.002504 | hypothesis sample | 0 | 4.34 |
| M3 TF32 128x64 | 0.197 | 0.196 | 1.05 | 0.001923 | hypothesis sample | 0 | 1.14e+03 |
| M1 fused | 1.274 | 1.268 | 1.06 | 0.01246 | hypothesis sample | 0 | 14 |
| M1t fused, tables | 1.654 | 1.610 | 1.10 | 0.01618 | hypothesis sample | 0 | 0.41 |

The whole, E + Q + L + P + X + F: M2 cores 0.58 ms (E 22 %); M3 3xTF32 0.58 ms (E 22 %); M3 TF32 0.52 ms (E 25 %); M1 fused + L + F 1.36 ms; M1t fused, tables + L + F 1.74 ms;

#### shell: n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32 (K = 1689, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 2.809 | 2.724 | 1.04 | 1.624 | slice sample |  |  |
| Q image side | 0.015 | 0.014 | 1.21 | 0.2274 | row sample |  |  |
| L live lists | 0.037 | 0.036 | 1.11 | 0.1406 | hypothesis |  |  |
| P power | 0.489 | 0.483 | 1.02 | 0.03538 | pair sample |  |  |
| M0 floor | 0.168 | 0.167 | 1.01 | 0.09635 | row sample |  |  |
| F fold | 0.053 | 0.053 | 1.04 | 0.2031 | hypothesis |  |  |
| M2 cores 128x64 | 1.007 | 1.000 | 1.02 | 0.002273 | hypothesis sample | 0 | 1.31 |
| M3 3xTF32 128x64 | 0.933 | 0.927 | 1.02 | 0.002107 | hypothesis sample | 0 | 10.3 |
| M3 TF32 128x64 | 0.654 | 0.651 | 1.01 | 0.001478 | hypothesis sample | 0 | 626 |
| M1 fused | 22.075 | 21.065 | 1.06 | 0.04986 | hypothesis sample | 0 | 43 |
| M1t fused, tables | 24.813 | 24.180 | 1.11 | 0.05604 | hypothesis sample | 0 | 0.456 |

The whole, E + Q + L + P + X + F: M2 cores 4.41 ms (E 64 %); M3 3xTF32 4.34 ms (E 65 %); M3 TF32 4.06 ms (E 69 %); M1 fused + L + F 22.17 ms; M1t fused, tables + L + F 24.90 ms;

### Images

#### images: n=128 N=256 linear c64 I=1 R=1024 T=32 (K = 6572, live hypotheses = 32768)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 14.204 | 13.231 | 1.12 | 2.111 | slice sample |  |  |
| Q image side | 0.028 | 0.027 | 1.08 | 0.1275 | row sample |  |  |
| L live lists | 0.022 | 0.020 | 1.10 | 0.6562 | hypothesis |  |  |
| P power | 2.030 | 2.006 | 1.02 | 0.3016 | pair sample |  |  |
| M0 floor | 0.634 | 0.632 | 1.01 | 0.0941 | row sample |  |  |
| F fold | 0.013 | 0.012 | 1.17 | 0.4062 | hypothesis |  |  |
| M2 cores 32x128 | 2.933 | 2.829 | 1.05 | 0.01362 | hypothesis sample | 0 | 1.38 |
| M3 3xTF32 32x128 | 2.926 | 2.856 | 1.03 | 0.01359 | hypothesis sample | 0 | 18.8 |
| M3 TF32 32x128 | 1.698 | 1.618 | 1.06 | 0.007884 | hypothesis sample | 0 | 340 |
| M2 cores K/4 parts | 1.341 | 1.282 | 1.10 | 0.006229 | hypothesis sample | 0 | 0.55 |
| M3 3xTF32 K/4 parts | 1.442 | 1.395 | 1.08 | 0.006695 | hypothesis sample | 0 | 4.44 |
| M2 cores K/4 atomicAdd | 1.356 | 1.282 | 1.08 | 0.006296 | hypothesis sample | 587 | 0.55 |
| M3 3xTF32 K/4 atomicAdd | 1.459 | 1.420 | 1.08 | 0.006776 | hypothesis sample | 138 | 4.44 |
| M2 cores K/16 parts | 1.303 | 1.265 | 1.04 | 0.006048 | hypothesis sample | 0 | 0.293 |
| M3 3xTF32 K/16 parts | 1.464 | 1.446 | 1.02 | 0.0068 | hypothesis sample | 0 | 1.09 |
| M2 cores K/16 atomicAdd | 1.298 | 1.280 | 1.08 | 0.006029 | hypothesis sample | 5852 | 0.276 |
| M3 3xTF32 K/16 atomicAdd | 1.457 | 1.448 | 1.02 | 0.006766 | hypothesis sample | 3658 | 1.09 |
| M2 cores K/64 parts | 1.158 | 1.146 | 1.05 | 0.005378 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 K/64 parts | 1.378 | 1.347 | 1.04 | 0.0064 | hypothesis sample | 0 | 0.298 |
| M2 cores K/64 atomicAdd | 1.193 | 1.171 | 1.03 | 0.00554 | hypothesis sample | 8528 | 0.149 |
| M3 3xTF32 K/64 atomicAdd | 1.369 | 1.353 | 1.03 | 0.006357 | hypothesis sample | 8372 | 0.348 |
| M1 fused | 11.872 | 11.814 | 1.01 | 0.05513 | hypothesis sample | 0 | 179 |
| M1t fused, tables | 14.382 | 13.716 | 1.10 | 0.06678 | hypothesis sample | 0 | 0.624 |

The whole, E + Q + L + P + X + F: M2 cores 17.45 ms (E 81 %); M3 3xTF32 17.67 ms (E 80 %); M3 TF32 17.99 ms (E 79 %); M1 fused + L + F 11.91 ms; M1t fused, tables + L + F 14.42 ms;

#### images: n=128 N=256 linear c64 I=32 R=1024 T=32 (K = 6572, live hypotheses = 1048576)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 14.205 | 13.712 | 1.09 | 2.111 | slice sample |  |  |
| Q image side | 0.074 | 0.071 | 1.07 | 0.1753 | row sample |  |  |
| L live lists | 0.095 | 0.092 | 1.13 | 0.09082 | hypothesis |  |  |
| P power | 2.076 | 2.057 | 1.02 | 0.009638 | pair sample |  |  |
| M0 floor | 0.654 | 0.653 | 1.01 | 0.09428 | row sample |  |  |
| F fold | 0.194 | 0.193 | 1.03 | 0.1846 | hypothesis |  |  |
| M2 cores 128x64 | 15.740 | 15.516 | 1.02 | 0.002284 | hypothesis sample | 0 | 1.76 |
| M3 3xTF32 128x64 | 14.679 | 13.415 | 1.12 | 0.00213 | hypothesis sample | 0 | 22 |
| M3 TF32 128x64 | 9.228 | 9.066 | 1.12 | 0.001339 | hypothesis sample | 0 | 392 |
| M1 fused | 607.115 | 601.271 | 1.01 | 0.0881 | hypothesis sample | 0 | 183 |
| M1t fused, tables | 669.214 | 665.140 | 1.03 | 0.09711 | hypothesis sample | 0 | 0.571 |

The whole, E + Q + L + P + X + F: M2 cores 32.38 ms (E 44 %); M3 3xTF32 31.32 ms (E 45 %); M3 TF32 25.87 ms (E 55 %); M1 fused + L + F 607.40 ms; M1t fused, tables + L + F 669.50 ms;

### Transforms

#### transforms: n=128 N=256 linear c64 I=8 R=100 T=32 (K = 6572, live hypotheses = 25600)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 1.141 | 1.083 | 1.11 | 1.736 | slice sample |  |  |
| Q image side | 0.036 | 0.035 | 1.09 | 0.1366 | row sample |  |  |
| L live lists | 0.020 | 0.019 | 1.11 | 0.8 | hypothesis |  |  |
| P power | 1.033 | 1.021 | 1.03 | 0.1966 | pair sample |  |  |
| M0 floor | 0.072 | 0.070 | 1.07 | 0.101 | row sample |  |  |
| F fold | 0.011 | 0.011 | 1.09 | 0.44 | hypothesis |  |  |
| M2 cores 128x64 | 2.473 | 2.452 | 1.03 | 0.0147 | hypothesis sample | 0 | 1.53 |
| M3 3xTF32 128x64 | 2.468 | 2.431 | 1.03 | 0.01467 | hypothesis sample | 0 | 18.6 |
| M3 TF32 128x64 | 1.757 | 1.742 | 1.02 | 0.01044 | hypothesis sample | 0 | 359 |
| M2 cores K/4 parts | 0.659 | 0.653 | 1.02 | 0.00392 | hypothesis sample | 0 | 0.657 |
| M3 3xTF32 K/4 parts | 0.686 | 0.675 | 1.03 | 0.004078 | hypothesis sample | 0 | 4.44 |
| M2 cores K/4 atomicAdd | 0.665 | 0.656 | 1.03 | 0.00395 | hypothesis sample | 174 | 0.657 |
| M3 3xTF32 K/4 atomicAdd | 0.687 | 0.683 | 1.02 | 0.004084 | hypothesis sample | 1687 | 4.44 |
| M2 cores K/16 parts | 0.503 | 0.498 | 1.02 | 0.002988 | hypothesis sample | 0 | 0.288 |
| M3 3xTF32 K/16 parts | 0.473 | 0.464 | 1.03 | 0.002812 | hypothesis sample | 0 | 1.12 |
| M2 cores K/16 atomicAdd | 0.485 | 0.478 | 1.03 | 0.00288 | hypothesis sample | 5514 | 0.288 |
| M3 3xTF32 K/16 atomicAdd | 0.459 | 0.455 | 1.02 | 0.002727 | hypothesis sample | 5583 | 1.12 |
| M2 cores K/64 parts | 0.571 | 0.564 | 1.04 | 0.003396 | hypothesis sample | 0 | 0.133 |
| M3 3xTF32 K/64 parts | 0.811 | 0.807 | 1.01 | 0.00482 | hypothesis sample | 0 | 0.317 |
| M2 cores K/64 atomicAdd | 0.546 | 0.536 | 1.05 | 0.003244 | hypothesis sample | 8473 | 0.167 |
| M3 3xTF32 K/64 atomicAdd | 0.679 | 0.673 | 1.03 | 0.004035 | hypothesis sample | 9165 | 0.357 |
| M1 fused | 3.921 | 3.879 | 1.04 | 0.0233 | hypothesis sample | 0 | 160 |
| M1t fused, tables | 4.678 | 4.382 | 1.11 | 0.0278 | hypothesis sample | 0 | 0.533 |

The whole, E + Q + L + P + X + F: M2 cores 2.74 ms (E 42 %); M3 3xTF32 2.71 ms (E 42 %); M3 TF32 4.00 ms (E 29 %); M1 fused + L + F 3.95 ms; M1t fused, tables + L + F 4.71 ms;

#### transforms: n=128 N=256 linear c64 I=8 R=5000 T=32 (K = 6572, live hypotheses = 1280000)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 75.816 | 72.903 | 1.06 | 2.307 | slice sample |  |  |
| Q image side | 0.038 | 0.036 | 1.17 | 0.1441 | row sample |  |  |
| L live lists | 0.125 | 0.120 | 1.29 | 0.0976 | hypothesis |  |  |
| P power | 8.061 | 7.979 | 1.06 | 0.03066 | pair sample |  |  |
| M0 floor | 3.070 | 3.068 | 1.00 | 0.09328 | row sample |  |  |
| F fold | 0.242 | 0.237 | 1.04 | 0.1888 | hypothesis |  |  |
| M2 cores 128x64 | 27.802 | 27.453 | 1.04 | 0.003305 | hypothesis sample | 0 | 1.66 |
| M3 3xTF32 128x64 | 22.562 | 21.064 | 1.09 | 0.002682 | hypothesis sample | 0 | 17.3 |
| M3 TF32 128x64 | 14.207 | 13.672 | 1.09 | 0.001689 | hypothesis sample | 0 | 339 |
| M1 fused | 753.776 | 751.660 | 1.01 | 0.08961 | hypothesis sample | 0 | 165 |
| M1t fused, tables | 829.078 | 825.429 | 1.01 | 0.09856 | hypothesis sample | 0 | 0.516 |

The whole, E + Q + L + P + X + F: M2 cores 112.08 ms (E 68 %); M3 3xTF32 106.84 ms (E 71 %); M3 TF32 98.49 ms (E 77 %); M1 fused + L + F 754.14 ms; M1t fused, tables + L + F 829.44 ms;

### Shifts

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=1 (K = 6572, live hypotheses = 8192)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 15.148 | 14.468 | 1.09 | 2.251 | slice sample |  |  |
| Q image side | 0.019 | 0.018 | 1.11 | 0.3289 | row sample |  |  |
| L live lists | 0.020 | 0.020 | 1.10 | 2.5 | hypothesis |  |  |
| P power | 2.026 | 2.011 | 1.02 | 0.03764 | pair sample |  |  |
| M0 floor | 0.637 | 0.636 | 1.01 | 0.09391 | row sample |  |  |
| F fold | 0.007 | 0.006 | 1.33 | 0.875 | hypothesis |  |  |
| M2 cores 8x128 | 1.397 | 1.389 | 1.03 | 0.02594 | hypothesis sample | 0 | 1.95 |
| M3 3xTF32 8x128 | 1.367 | 1.354 | 1.02 | 0.02539 | hypothesis sample | 0 | 22.1 |
| M3 TF32 8x128 | 0.812 | 0.810 | 1.01 | 0.01508 | hypothesis sample | 0 | 365 |
| M2 cores 32x128 | 2.052 | 2.020 | 1.03 | 0.03812 | hypothesis sample | 0 | 1.95 |
| M3 3xTF32 32x128 | 1.995 | 1.960 | 1.03 | 0.03705 | hypothesis sample | 0 | 22.1 |
| M3 TF32 32x128 | 1.486 | 1.453 | 1.09 | 0.0276 | hypothesis sample | 0 | 365 |
| M2 cores 64x128 | 3.526 | 3.505 | 1.02 | 0.06549 | hypothesis sample | 0 | 1.95 |
| M3 3xTF32 64x128 | 3.598 | 3.548 | 1.02 | 0.06684 | hypothesis sample | 0 | 22.1 |
| M3 TF32 64x128 | 2.177 | 2.167 | 1.01 | 0.04044 | hypothesis sample | 0 | 365 |
| M2 cores 128x64 | 3.262 | 3.209 | 1.03 | 0.0606 | hypothesis sample | 0 | 1.95 |
| M3 3xTF32 128x64 | 3.343 | 3.303 | 1.03 | 0.0621 | hypothesis sample | 0 | 22.1 |
| M3 TF32 128x64 | 2.690 | 2.662 | 1.02 | 0.04997 | hypothesis sample | 0 | 365 |
| M2 cores 256x64 | 3.059 | 3.003 | 1.03 | 0.05681 | hypothesis sample | 0 | 1.95 |
| M3 3xTF32 256x64 | 3.293 | 3.259 | 1.02 | 0.06117 | hypothesis sample | 0 | 22.1 |
| M3 TF32 256x64 | 2.687 | 2.638 | 1.03 | 0.04991 | hypothesis sample | 0 | 365 |
| M2 cores K/4 parts | 1.229 | 1.218 | 1.02 | 0.02282 | hypothesis sample | 0 | 0.885 |
| M3 3xTF32 K/4 parts | 1.241 | 1.230 | 1.02 | 0.02305 | hypothesis sample | 0 | 5.55 |
| M2 cores K/4 atomicAdd | 1.243 | 1.232 | 1.02 | 0.02309 | hypothesis sample | 19 | 0.885 |
| M3 3xTF32 K/4 atomicAdd | 1.247 | 1.240 | 1.01 | 0.02317 | hypothesis sample | 53 | 5.56 |
| M2 cores K/16 parts | 0.949 | 0.941 | 1.02 | 0.01763 | hypothesis sample | 0 | 0.259 |
| M3 3xTF32 K/16 parts | 1.053 | 1.035 | 1.03 | 0.01955 | hypothesis sample | 0 | 1.17 |
| M2 cores K/16 atomicAdd | 0.958 | 0.943 | 1.02 | 0.0178 | hypothesis sample | 1335 | 0.259 |
| M3 3xTF32 K/16 atomicAdd | 1.051 | 1.044 | 1.02 | 0.01951 | hypothesis sample | 1576 | 1.15 |
| M2 cores K/64 parts | 0.956 | 0.945 | 1.02 | 0.01776 | hypothesis sample | 0 | 0.155 |
| M3 3xTF32 K/64 parts | 1.039 | 1.030 | 1.02 | 0.01931 | hypothesis sample | 0 | 0.316 |
| M2 cores K/64 atomicAdd | 0.958 | 0.952 | 1.02 | 0.0178 | hypothesis sample | 2827 | 0.168 |
| M3 3xTF32 K/64 atomicAdd | 1.029 | 1.017 | 1.02 | 0.01912 | hypothesis sample | 2915 | 0.363 |
| M1 fused | 146.914 | 145.951 | 1.02 | 2.729 | hypothesis sample | 0 | 47.6 |
| M1t fused, tables | 149.673 | 148.755 | 1.02 | 2.78 | hypothesis sample | 0 | 0.231 |

The whole, E + Q + L + P + X + F: M2 cores 18.17 ms (E 83 %); M3 3xTF32 18.26 ms (E 83 %); M3 TF32 18.03 ms (E 84 %); M1 fused + L + F 146.94 ms; M1t fused, tables + L + F 149.70 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=9 (K = 6572, live hypotheses = 73728)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 15.369 | 13.501 | 1.16 | 2.284 | slice sample |  |  |
| Q image side | 0.024 | 0.023 | 1.18 | 0.2108 | row sample |  |  |
| L live lists | 0.024 | 0.023 | 1.09 | 0.3194 | hypothesis |  |  |
| P power | 2.037 | 2.019 | 1.04 | 0.03783 | pair sample |  |  |
| M0 floor | 0.638 | 0.636 | 1.01 | 0.09406 | row sample |  |  |
| F fold | 0.020 | 0.019 | 1.11 | 0.2778 | hypothesis |  |  |
| M2 cores 8x128 | 5.071 | 4.685 | 1.19 | 0.01047 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 8x128 | 7.663 | 7.250 | 1.09 | 0.01581 | hypothesis sample | 0 | 20.7 |
| M3 TF32 8x128 | 6.734 | 6.553 | 1.09 | 0.0139 | hypothesis sample | 0 | 307 |
| M2 cores 32x128 | 3.217 | 3.055 | 1.08 | 0.00664 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 32x128 | 2.298 | 2.273 | 1.02 | 0.004742 | hypothesis sample | 0 | 20.7 |
| M3 TF32 32x128 | 1.573 | 1.560 | 1.15 | 0.003246 | hypothesis sample | 0 | 307 |
| M2 cores 64x128 | 3.644 | 3.618 | 1.02 | 0.007521 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 64x128 | 3.688 | 3.668 | 1.02 | 0.007612 | hypothesis sample | 0 | 20.7 |
| M3 TF32 64x128 | 2.373 | 2.349 | 1.02 | 0.004897 | hypothesis sample | 0 | 307 |
| M2 cores 128x64 | 3.641 | 3.614 | 1.01 | 0.007515 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 128x64 | 3.737 | 3.709 | 1.01 | 0.007712 | hypothesis sample | 0 | 20.7 |
| M3 TF32 128x64 | 3.021 | 2.998 | 1.01 | 0.006234 | hypothesis sample | 0 | 307 |
| M2 cores 256x64 | 3.620 | 3.549 | 1.04 | 0.007471 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 256x64 | 3.668 | 3.645 | 1.02 | 0.00757 | hypothesis sample | 0 | 20.7 |
| M3 TF32 256x64 | 3.072 | 3.048 | 1.02 | 0.00634 | hypothesis sample | 0 | 307 |
| M2 cores K/4 parts | 2.376 | 2.326 | 1.04 | 0.004903 | hypothesis sample | 0 | 0.668 |
| M3 3xTF32 K/4 parts | 2.437 | 2.242 | 1.10 | 0.00503 | hypothesis sample | 0 | 4.5 |
| M2 cores K/4 atomicAdd | 2.396 | 2.324 | 1.05 | 0.004945 | hypothesis sample | 2909 | 0.674 |
| M3 3xTF32 K/4 atomicAdd | 2.128 | 2.065 | 1.04 | 0.004392 | hypothesis sample | 2736 | 4.52 |
| M2 cores K/16 parts | 2.458 | 2.313 | 1.08 | 0.005072 | hypothesis sample | 0 | 0.255 |
| M3 3xTF32 K/16 parts | 2.988 | 2.905 | 1.03 | 0.006167 | hypothesis sample | 0 | 1.12 |
| M2 cores K/16 atomicAdd | 2.409 | 2.229 | 1.12 | 0.004973 | hypothesis sample | 8794 | 0.255 |
| M3 3xTF32 K/16 atomicAdd | 2.429 | 2.383 | 1.04 | 0.005013 | hypothesis sample | 8558 | 1.17 |
| M2 cores K/64 parts | 2.472 | 2.389 | 1.06 | 0.005102 | hypothesis sample | 0 | 0.134 |
| M3 3xTF32 K/64 parts | 4.415 | 4.385 | 1.01 | 0.009113 | hypothesis sample | 0 | 0.308 |
| M2 cores K/64 atomicAdd | 2.322 | 2.264 | 1.06 | 0.004793 | hypothesis sample | 11295 | 0.191 |
| M3 3xTF32 K/64 atomicAdd | 3.751 | 3.708 | 1.02 | 0.007741 | hypothesis sample | 13272 | 0.357 |
| M1 fused | 146.995 | 145.006 | 1.02 | 0.3034 | hypothesis sample | 0 | 52.6 |
| M1t fused, tables | 150.598 | 149.231 | 1.02 | 0.3108 | hypothesis sample | 0 | 0.242 |

The whole, E + Q + L + P + X + F: M2 cores 19.85 ms (E 77 %); M3 3xTF32 19.77 ms (E 78 %); M3 TF32 19.05 ms (E 81 %); M1 fused + L + F 147.04 ms; M1t fused, tables + L + F 150.64 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=200 (K = 6572, live hypotheses = 1638400)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 15.118 | 14.785 | 1.04 | 2.247 | slice sample |  |  |
| Q image side | 0.138 | 0.138 | 1.02 | 0.1011 | row sample |  |  |
| L live lists | 0.156 | 0.154 | 1.06 | 0.095 | hypothesis |  |  |
| P power | 2.019 | 2.007 | 1.02 | 0.03751 | pair sample |  |  |
| M0 floor | 0.638 | 0.637 | 1.00 | 0.09406 | row sample |  |  |
| F fold | 0.301 | 0.296 | 1.02 | 0.1837 | hypothesis |  |  |
| M2 cores 8x128 | 229.588 | 228.062 | 1.04 | 0.02132 | hypothesis sample | 0 | 1.44 |
| M3 3xTF32 8x128 | 255.564 | 254.789 | 1.01 | 0.02373 | hypothesis sample | 0 | 19.2 |
| M3 TF32 8x128 | 228.985 | 227.318 | 1.01 | 0.02127 | hypothesis sample | 0 | 339 |
| M2 cores 32x128 | 90.033 | 85.772 | 1.13 | 0.008362 | hypothesis sample | 0 | 1.44 |
| M3 3xTF32 32x128 | 91.822 | 89.099 | 1.05 | 0.008528 | hypothesis sample | 0 | 19.2 |
| M3 TF32 32x128 | 78.531 | 76.838 | 1.09 | 0.007293 | hypothesis sample | 0 | 339 |
| M2 cores 64x128 | 33.239 | 33.070 | 1.08 | 0.003087 | hypothesis sample | 0 | 1.44 |
| M3 3xTF32 64x128 | 30.606 | 30.271 | 1.02 | 0.002842 | hypothesis sample | 0 | 19.2 |
| M3 TF32 64x128 | 38.921 | 36.287 | 1.15 | 0.003615 | hypothesis sample | 0 | 339 |
| M2 cores 128x64 | 31.379 | 30.963 | 1.06 | 0.002914 | hypothesis sample | 0 | 1.44 |
| M3 3xTF32 128x64 | 28.147 | 27.629 | 1.04 | 0.002614 | hypothesis sample | 0 | 19.2 |
| M3 TF32 128x64 | 20.236 | 18.610 | 1.14 | 0.001879 | hypothesis sample | 0 | 339 |
| M2 cores 256x64 | 34.520 | 34.006 | 1.07 | 0.003206 | hypothesis sample | 0 | 1.44 |
| M3 3xTF32 256x64 | 37.005 | 36.846 | 1.01 | 0.003437 | hypothesis sample | 0 | 19.2 |
| M3 TF32 256x64 | 25.689 | 25.487 | 1.01 | 0.002386 | hypothesis sample | 0 | 339 |
| M1 fused | 187.670 | 184.783 | 1.03 | 0.01743 | hypothesis sample | 0 | 611 |
| M1t fused, tables | 403.309 | 389.522 | 1.09 | 0.03746 | hypothesis sample | 0 | 1.72 |

The whole, E + Q + L + P + X + F: M2 cores 49.11 ms (E 31 %); M3 3xTF32 45.88 ms (E 33 %); M3 TF32 37.97 ms (E 40 %); M1 fused + L + F 188.13 ms; M1t fused, tables + L + F 403.77 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists (K = 6572, live hypotheses = 8192)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 13.867 | 13.321 | 1.18 | 2.061 | slice sample |  |  |
| Q image side | 0.019 | 0.018 | 1.11 | 0.3289 | row sample |  |  |
| L live lists | 0.020 | 0.020 | 1.10 | 2.5 | hypothesis |  |  |
| P power | 2.038 | 2.019 | 1.02 | 0.03785 | pair sample |  |  |
| M0 floor | 0.638 | 0.637 | 1.01 | 0.09406 | row sample |  |  |
| F fold | 0.007 | 0.007 | 1.14 | 0.875 | hypothesis |  |  |
| M2 cores 8x128 | 3.319 | 3.119 | 1.12 | 0.06164 | hypothesis sample | 0 | 1.95 |
| M3 3xTF32 8x128 | 6.124 | 5.657 | 1.12 | 0.1137 | hypothesis sample | 0 | 22.1 |
| M3 TF32 8x128 | 3.763 | 3.328 | 1.38 | 0.0699 | hypothesis sample | 0 | 365 |
| M1 fused | 147.514 | 146.231 | 1.01 | 2.74 | hypothesis sample | 0 | 47.6 |
| M1t fused, tables | 145.092 | 143.707 | 1.03 | 2.695 | hypothesis sample | 0 | 0.231 |

The whole, E + Q + L + P + X + F: M2 cores 19.27 ms (E 72 %); M3 3xTF32 22.08 ms (E 63 %); M3 TF32 19.72 ms (E 70 %); M1 fused + L + F 147.54 ms; M1t fused, tables + L + F 145.12 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 14.419 | 13.937 | 1.11 | 2.143 | slice sample |  |  |
| Q image side | 0.037 | 0.035 | 1.12 | 0.1402 | row sample |  |  |
| L live lists | 0.036 | 0.035 | 1.09 | 0.1367 | hypothesis |  |  |
| P power | 2.029 | 2.004 | 1.03 | 0.03768 | pair sample |  |  |
| M0 floor | 0.638 | 0.637 | 1.00 | 0.09406 | row sample |  |  |
| F fold | 0.054 | 0.052 | 1.05 | 0.207 | hypothesis |  |  |
| M2 cores 32x128 | 5.369 | 5.289 | 1.07 | 0.003116 | hypothesis sample | 0 | 1.43 |
| M3 3xTF32 32x128 | 5.518 | 5.199 | 1.08 | 0.003203 | hypothesis sample | 0 | 18.7 |
| M3 TF32 32x128 | 7.638 | 6.304 | 1.26 | 0.004433 | hypothesis sample | 0 | 315 |
| M1 fused | 143.611 | 143.033 | 1.01 | 0.08336 | hypothesis sample | 0 | 164 |
| M1t fused, tables | 159.003 | 157.850 | 1.01 | 0.09229 | hypothesis sample | 0 | 0.48 |

The whole, E + Q + L + P + X + F: M2 cores 21.94 ms (E 66 %); M3 3xTF32 22.09 ms (E 65 %); M3 TF32 24.21 ms (E 60 %); M1 fused + L + F 143.70 ms; M1t fused, tables + L + F 159.09 ms;

### Masks

#### mask: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform (K = 6572, live hypotheses = 13108, live transforms = 1024)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 14.305 | 13.386 | 1.08 | 2.126 | slice sample |  |  |
| Q image side | 0.036 | 0.035 | 1.12 | 0.1363 | row sample |  |  |
| L live lists | 0.040 | 0.039 | 1.03 | 0.1523 | hypothesis |  |  |
| P power | 2.020 | 2.003 | 1.02 | 0.03753 | pair sample |  |  |
| M0 floor | 0.638 | 0.636 | 1.01 | 0.09406 | row sample |  |  |
| F fold | 0.045 | 0.044 | 1.05 | 0.1719 | hypothesis |  |  |
| M2 cores 32x128 | 5.156 | 4.718 | 1.11 | 0.05985 | hypothesis sample | 0 | 1.87 |
| M3 3xTF32 32x128 | 4.884 | 4.458 | 1.13 | 0.0567 | hypothesis sample | 0 | 18.5 |
| M3 TF32 32x128 | 6.214 | 5.574 | 1.13 | 0.07213 | hypothesis sample | 0 | 327 |
| M1 fused | 114.668 | 113.928 | 1.02 | 1.331 | hypothesis sample | 0 | 164 |
| M1t fused, tables | 126.526 | 125.186 | 1.02 | 1.469 | hypothesis sample | 0 | 0.519 |

The whole, E + Q + L + P + X + F: M2 cores 21.60 ms (E 66 %); M3 3xTF32 21.33 ms (E 67 %); M3 TF32 22.66 ms (E 63 %); M1 fused + L + F 114.75 ms; M1t fused, tables + L + F 126.61 ms;

#### mask: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 3.744 | 3.713 | 1.28 | 1.671 | slice sample |  |  |
| Q image side | 0.036 | 0.035 | 1.09 | 0.1363 | row sample |  |  |
| L live lists | 0.038 | 0.037 | 1.06 | 0.1445 | hypothesis |  |  |
| P power | 1.051 | 1.039 | 1.03 | 0.01951 | pair sample |  |  |
| M0 floor | 0.638 | 0.636 | 1.01 | 0.09406 | row sample |  |  |
| F fold | 0.027 | 0.026 | 1.08 | 0.1016 | hypothesis |  |  |
| M2 cores 32x128 | 1.861 | 1.840 | 1.36 | 0.0439 | hypothesis sample | 0 | 1.64 |
| M3 3xTF32 32x128 | 1.430 | 1.395 | 1.54 | 0.03373 | hypothesis sample | 0 | 19.1 |
| M3 TF32 32x128 | 1.423 | 1.406 | 1.05 | 0.03358 | hypothesis sample | 0 | 308 |
| M2 cores K/4 parts | 0.632 | 0.612 | 1.06 | 0.01491 | hypothesis sample | 0 | 0.656 |
| M3 3xTF32 K/4 parts | 0.571 | 0.560 | 1.04 | 0.01348 | hypothesis sample | 0 | 5.05 |
| M2 cores K/4 atomicAdd | 0.649 | 0.637 | 1.04 | 0.01532 | hypothesis sample | 672 | 0.63 |
| M3 3xTF32 K/4 atomicAdd | 0.582 | 0.567 | 1.05 | 0.01372 | hypothesis sample | 447 | 5.06 |
| M2 cores K/16 parts | 0.490 | 0.487 | 1.03 | 0.01157 | hypothesis sample | 0 | 0.258 |
| M3 3xTF32 K/16 parts | 0.415 | 0.410 | 1.05 | 0.009788 | hypothesis sample | 0 | 1.19 |
| M2 cores K/16 atomicAdd | 0.505 | 0.496 | 1.04 | 0.01191 | hypothesis sample | 1228 | 0.243 |
| M3 3xTF32 K/16 atomicAdd | 0.426 | 0.420 | 1.03 | 0.01005 | hypothesis sample | 1070 | 1.15 |
| M2 cores K/64 parts | 0.528 | 0.521 | 1.04 | 0.01247 | hypothesis sample | 0 | 0.131 |
| M3 3xTF32 K/64 parts | 0.522 | 0.518 | 1.03 | 0.01232 | hypothesis sample | 0 | 0.279 |
| M2 cores K/64 atomicAdd | 0.529 | 0.522 | 1.05 | 0.01249 | hypothesis sample | 1400 | 0.154 |
| M3 3xTF32 K/64 atomicAdd | 0.526 | 0.522 | 1.02 | 0.01242 | hypothesis sample | 1038 | 0.304 |
| M1 fused | 4.988 | 4.698 | 1.19 | 0.1177 | hypothesis sample | 0 | 177 |
| M1t fused, tables | 6.488 | 5.807 | 1.16 | 0.1531 | hypothesis sample | 0 | 0.546 |

The whole, E + Q + L + P + X + F: M2 cores 5.39 ms (E 70 %); M3 3xTF32 5.31 ms (E 71 %); M3 TF32 6.32 ms (E 59 %); M1 fused + L + F 5.05 ms; M1t fused, tables + L + F 6.55 ms;

### Windows, weights and packing

#### window: n=128 N=256 box c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 4.949 | 4.833 | 1.03 | 0.7354 | slice sample |  |  |
| Q image side | 0.037 | 0.036 | 1.03 | 0.1402 | row sample |  |  |
| L live lists | 0.036 | 0.036 | 1.11 | 0.1367 | hypothesis |  |  |
| P power | 2.023 | 2.002 | 1.02 | 0.03758 | pair sample |  |  |
| M0 floor | 0.637 | 0.637 | 1.00 | 0.09394 | row sample |  |  |
| F fold | 0.054 | 0.053 | 1.02 | 0.207 | hypothesis |  |  |
| M2 cores 128x64 | 3.850 | 3.833 | 1.02 | 0.002235 | hypothesis sample | 0 | 1.46 |
| M3 3xTF32 128x64 | 3.491 | 3.439 | 1.03 | 0.002026 | hypothesis sample | 0 | 17.1 |
| M3 TF32 128x64 | 2.398 | 2.395 | 1.01 | 0.001392 | hypothesis sample | 0 | 303 |
| M1 fused | 36.842 | 35.258 | 1.08 | 0.02139 | hypothesis sample | 0 | 79.9 |
| M1t fused, tables | 58.275 | 57.260 | 1.02 | 0.03383 | hypothesis sample | 0 | 0.763 |

The whole, E + Q + L + P + X + F: M2 cores 10.95 ms (E 45 %); M3 3xTF32 10.59 ms (E 47 %); M3 TF32 9.50 ms (E 52 %); M1 fused + L + F 36.93 ms; M1t fused, tables + L + F 58.36 ms;

#### window: n=128 N=256 kb1.5 c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 39.584 | 38.649 | 1.03 | 5.882 | slice sample |  |  |
| Q image side | 0.037 | 0.036 | 1.06 | 0.1402 | row sample |  |  |
| L live lists | 0.038 | 0.037 | 1.06 | 0.1445 | hypothesis |  |  |
| P power | 2.041 | 2.012 | 1.04 | 0.03791 | pair sample |  |  |
| M0 floor | 0.638 | 0.637 | 1.01 | 0.09407 | row sample |  |  |
| F fold | 0.054 | 0.053 | 1.06 | 0.207 | hypothesis |  |  |
| M2 cores 128x64 | 3.840 | 3.825 | 1.02 | 0.002229 | hypothesis sample | 0 | 1.54 |
| M3 3xTF32 128x64 | 3.502 | 3.478 | 1.01 | 0.002033 | hypothesis sample | 0 | 17.7 |
| M3 TF32 128x64 | 2.397 | 2.359 | 1.02 | 0.001391 | hypothesis sample | 0 | 322 |
| M1 fused | 494.623 | 494.086 | 1.00 | 0.2871 | hypothesis sample | 0 | 71.7 |
| M1t fused, tables | 460.288 | 458.419 | 1.01 | 0.2672 | hypothesis sample | 0 | 0.825 |

The whole, E + Q + L + P + X + F: M2 cores 45.59 ms (E 87 %); M3 3xTF32 45.26 ms (E 87 %); M3 TF32 44.15 ms (E 90 %); M1 fused + L + F 494.71 ms; M1t fused, tables + L + F 460.38 ms;

#### window: n=128 N=256 kb2 c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 36.832 | 36.335 | 1.03 | 5.473 | slice sample |  |  |
| Q image side | 0.039 | 0.037 | 1.06 | 0.148 | row sample |  |  |
| L live lists | 0.039 | 0.039 | 1.16 | 0.1484 | hypothesis |  |  |
| P power | 2.026 | 2.012 | 1.03 | 0.03762 | pair sample |  |  |
| M0 floor | 0.638 | 0.637 | 1.00 | 0.09406 | row sample |  |  |
| F fold | 0.055 | 0.053 | 1.06 | 0.2109 | hypothesis |  |  |
| M2 cores 128x64 | 3.905 | 3.826 | 1.03 | 0.002266 | hypothesis sample | 0 | 1.38 |
| M3 3xTF32 128x64 | 3.512 | 3.480 | 1.01 | 0.002039 | hypothesis sample | 0 | 17.1 |
| M3 TF32 128x64 | 2.400 | 2.394 | 1.01 | 0.001393 | hypothesis sample | 0 | 327 |
| M1 fused | 931.566 | 929.046 | 1.01 | 0.5407 | hypothesis sample | 0 | 66.4 |
| M1t fused, tables | 938.723 | 935.743 | 1.01 | 0.5449 | hypothesis sample | 0 | 0.895 |

The whole, E + Q + L + P + X + F: M2 cores 42.90 ms (E 86 %); M3 3xTF32 42.50 ms (E 87 %); M3 TF32 41.39 ms (E 89 %); M1 fused + L + F 931.66 ms; M1t fused, tables + L + F 938.82 ms;

#### packing: n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 16.183 | 16.006 | 1.04 | 2.405 | slice sample |  |  |
| E coarse | 8.145 | 8.129 | 1.04 | 1.21 | slice sample |  |  |
| Q image side | 0.037 | 0.036 | 1.06 | 0.1402 | row sample |  |  |
| L live lists | 0.036 | 0.036 | 1.06 | 0.1367 | hypothesis |  |  |
| P power | 2.021 | 2.011 | 1.02 | 0.03755 | pair sample |  |  |
| M0 floor | 0.637 | 0.636 | 1.00 | 0.09391 | row sample |  |  |
| F fold | 0.053 | 0.053 | 1.02 | 0.2031 | hypothesis |  |  |
| M2 cores 128x64 | 3.835 | 3.827 | 1.01 | 0.002226 | hypothesis sample | 0 | 1.96 |
| M3 3xTF32 128x64 | 3.517 | 3.459 | 1.02 | 0.002042 | hypothesis sample | 0 | 22.6 |
| M3 TF32 128x64 | 2.403 | 2.390 | 1.01 | 0.001395 | hypothesis sample | 0 | 323 |
| M1 fused | 146.306 | 144.989 | 1.01 | 0.08492 | hypothesis sample | 0 | 148 |
| M1t fused, tables | 157.610 | 156.676 | 1.03 | 0.09148 | hypothesis sample | 0 | 0.794 |
| M1 fused, coarse | 76.716 | 74.038 | 1.05 | 0.04453 | hypothesis sample | 0 | 3.47e+03 |

The whole, E + Q + L + P + X + F: M2 cores 22.17 ms (E 73 %); M3 3xTF32 21.85 ms (E 74 %); M3 TF32 20.73 ms (E 78 %); with E coarse and M3 3xTF32 13.81 ms (E 59 %); M1 fused + L + F 146.40 ms; M1t fused, tables + L + F 157.70 ms;

### Crossings

#### crossing: n=128 N=256 linear c64 I=1 R=5000 T=1 (K = 6572, live hypotheses = 5000)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 72.208 | 71.115 | 1.04 | 2.197 | slice sample |  |  |
| Q image side | 0.012 | 0.011 | 1.09 | 0.9349 | row sample |  |  |
| L live lists | 0.019 | 0.018 | 1.11 | 3.891 | hypothesis |  |  |
| P power | 7.962 | 7.931 | 1.02 | 0.2423 | pair sample |  |  |
| M0 floor | 3.064 | 3.063 | 1.00 | 0.09322 | row sample |  |  |
| F fold | 0.007 | 0.006 | 1.33 | 1.434 | hypothesis |  |  |
| M2 cores 8x128 | 5.245 | 5.193 | 1.02 | 0.1596 | hypothesis sample | 0 | 1.76 |
| M3 3xTF32 8x128 | 5.473 | 5.407 | 1.03 | 0.1666 | hypothesis sample | 0 | 19.1 |
| M3 TF32 8x128 | 3.836 | 3.807 | 1.02 | 0.1167 | hypothesis sample | 0 | 388 |
| M1 fused | 87.331 | 86.715 | 1.02 | 2.658 | hypothesis sample | 0 | 56.7 |
| M1t fused, tables | 87.533 | 86.252 | 1.03 | 2.664 | hypothesis sample | 0 | 0.289 |

The whole, E + Q + L + P + X + F: M2 cores 85.45 ms (E 84 %); M3 3xTF32 85.68 ms (E 84 %); M3 TF32 84.04 ms (E 86 %); M1 fused + L + F 87.36 ms; M1t fused, tables + L + F 87.56 ms;

#### crossing: n=128 N=256 linear c64 I=32 R=100 T=200 (K = 6572, live hypotheses = 640000)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 1.373 | 1.343 | 1.04 | 2.089 | slice sample |  |  |
| Q image side | 0.176 | 0.174 | 1.03 | 0.1155 | row sample |  |  |
| L live lists | 0.058 | 0.055 | 1.11 | 0.0912 | hypothesis |  |  |
| P power | 1.052 | 1.044 | 1.02 | 0.05001 | pair sample |  |  |
| M0 floor | 0.086 | 0.085 | 1.02 | 0.09915 | row sample |  |  |
| F fold | 0.121 | 0.119 | 1.03 | 0.1888 | hypothesis |  |  |
| M2 cores 128x64 | 14.211 | 13.269 | 1.08 | 0.003379 | hypothesis sample | 0 | 1.5 |
| M3 3xTF32 128x64 | 11.538 | 11.273 | 1.05 | 0.002743 | hypothesis sample | 0 | 19.9 |
| M3 TF32 128x64 | 8.186 | 7.606 | 1.11 | 0.001946 | hypothesis sample | 0 | 319 |
| M1 fused | 56.806 | 52.673 | 1.14 | 0.01351 | hypothesis sample | 0 | 836 |
| M1t fused, tables | 152.697 | 147.332 | 1.05 | 0.0363 | hypothesis sample | 0 | 2.03 |

The whole, E + Q + L + P + X + F: M2 cores 16.99 ms (E 8 %); M3 3xTF32 14.32 ms (E 10 %); M3 TF32 10.97 ms (E 13 %); M1 fused + L + F 56.99 ms; M1t fused, tables + L + F 152.88 ms;

#### split: n=256 N=512 linear c64 I=1 R=128 T=9 (K = 26026, live hypotheses = 1152)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 5.864 | 5.773 | 1.04 | 1.76 | slice sample |  |  |
| Q image side | 0.035 | 0.033 | 1.09 | 0.1338 | row sample |  |  |
| L live lists | 0.013 | 0.011 | 1.17 | 11.56 | hypothesis |  |  |
| P power | 4.240 | 4.205 | 1.03 | 1.273 | pair sample |  |  |
| M0 floor | 0.318 | 0.317 | 1.02 | 0.09486 | row sample |  |  |
| F fold | 0.006 | 0.005 | 1.21 | 5.333 | hypothesis |  |  |
| M2 cores 32x128 | 5.878 | 5.805 | 1.03 | 0.196 | hypothesis sample | 0 | 1.54 |
| M3 3xTF32 32x128 | 5.646 | 5.589 | 1.05 | 0.1883 | hypothesis sample | 0 | 34.4 |
| M3 TF32 32x128 | 4.417 | 4.328 | 1.04 | 0.1473 | hypothesis sample | 0 | 200 |
| M2 cores K/4 parts | 1.484 | 1.470 | 1.02 | 0.0495 | hypothesis sample | 0 | 0.549 |
| M3 3xTF32 K/4 parts | 1.519 | 1.457 | 1.06 | 0.05065 | hypothesis sample | 0 | 8.48 |
| M2 cores K/4 atomicAdd | 1.543 | 1.524 | 1.02 | 0.05147 | hypothesis sample | 126 | 0.561 |
| M3 3xTF32 K/4 atomicAdd | 1.532 | 1.511 | 1.02 | 0.05109 | hypothesis sample | 0 | 8.49 |
| M2 cores K/16 parts | 0.860 | 0.838 | 1.06 | 0.02869 | hypothesis sample | 0 | 0.212 |
| M3 3xTF32 K/16 parts | 0.842 | 0.808 | 1.11 | 0.02807 | hypothesis sample | 0 | 2.22 |
| M2 cores K/16 atomicAdd | 0.866 | 0.839 | 1.07 | 0.02889 | hypothesis sample | 305 | 0.212 |
| M3 3xTF32 K/16 atomicAdd | 0.846 | 0.828 | 1.04 | 0.02821 | hypothesis sample | 288 | 2.22 |
| M2 cores K/64 parts | 0.752 | 0.732 | 1.04 | 0.02507 | hypothesis sample | 0 | 0.107 |
| M3 3xTF32 K/64 parts | 0.777 | 0.756 | 1.06 | 0.02592 | hypothesis sample | 0 | 0.499 |
| M2 cores K/64 atomicAdd | 0.741 | 0.725 | 1.06 | 0.02473 | hypothesis sample | 485 | 0.109 |
| M3 3xTF32 K/64 atomicAdd | 0.758 | 0.752 | 1.04 | 0.02527 | hypothesis sample | 482 | 0.522 |
| M1 fused | 9.772 | 9.441 | 1.06 | 0.3259 | hypothesis sample | 0 | 146 |
| M1t fused, tables | 9.271 | 9.203 | 1.02 | 0.3092 | hypothesis sample | 0 | 0.204 |

The whole, E + Q + L + P + X + F: M2 cores 10.91 ms (E 54 %); M3 3xTF32 10.94 ms (E 54 %); M3 TF32 14.58 ms (E 40 %); M1 fused + L + F 9.79 ms; M1t fused, tables + L + F 9.29 ms;

### complex128

#### type: n=128 N=256 linear c128 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 23.568 | 23.306 | 1.02 | 3.502 | slice sample |  |  |
| Q image side | 0.108 | 0.098 | 1.22 | 0.409 | row sample |  |  |
| L live lists | 0.049 | 0.048 | 1.09 | 0.1875 | hypothesis |  |  |
| P power | 4.167 | 3.993 | 1.11 | 0.07739 | pair sample |  |  |
| M0 floor | 1.367 | 1.318 | 1.11 | 0.2016 | row sample |  |  |
| F fold | 0.073 | 0.072 | 1.01 | 0.2773 | hypothesis |  |  |
| M2 cores 32x64 | 82.799 | 82.548 | 1.01 | 0.04806 | hypothesis sample | 0 | 2.02 |
| M3d FP64 MMA 32x64 | 89.105 | 87.902 | 1.04 | 0.05172 | hypothesis sample | 0 | 2.02 |
| M1 fused | 555.975 | 551.027 | 1.02 | 0.3227 | hypothesis sample | 0 | 144 |
| M1t fused, tables | 486.955 | 475.889 | 1.03 | 0.2827 | hypothesis sample | 0 | 1.57 |

The whole, E + Q + L + P + X + F: M2 cores 110.76 ms (E 21 %); M3d FP64 MMA 117.07 ms (E 20 %); M1 fused + L + F 556.10 ms; M1t fused, tables + L + F 487.08 ms;

#### type: n=256 N=512 linear c128 I=8 R=256 T=32 (K = 26026, live hypotheses = 65536)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 23.277 | 22.755 | 1.05 | 3.494 | slice sample |  |  |
| Q image side | 0.410 | 0.372 | 1.22 | 0.3935 | row sample |  |  |
| L live lists | 0.024 | 0.020 | 1.25 | 0.3594 | hypothesis |  |  |
| P power | 15.787 | 14.703 | 1.11 | 0.2962 | pair sample |  |  |
| M0 floor | 1.374 | 1.347 | 1.05 | 0.2 | row sample |  |  |
| F fold | 0.019 | 0.018 | 1.17 | 0.2969 | hypothesis |  |  |
| M2 cores 32x64 | 81.176 | 80.505 | 1.01 | 0.04759 | hypothesis sample | 0 | 3.15 |
| M3d FP64 MMA 32x64 | 84.724 | 83.649 | 1.06 | 0.04967 | hypothesis sample | 0 | 3.15 |
| M1 fused | 525.839 | 523.679 | 1.01 | 0.3083 | hypothesis sample | 0 | 644 |
| M1t fused, tables | 460.583 | 458.219 | 1.01 | 0.27 | hypothesis sample | 0 | 1.96 |

The whole, E + Q + L + P + X + F: M2 cores 120.69 ms (E 19 %); M3d FP64 MMA 124.24 ms (E 19 %); M1 fused + L + F 525.88 ms; M1t fused, tables + L + F 460.63 ms;

### The correlation

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.041 | 0.035 | 1.26 | 0.1562 | hypothesis |  |  |
| K1 samples, atomicAdd | 1.236 | 1.157 | 1.11 | 0.02916 | hypothesis sample |  |  |
| K2 samples, owner | 2.107 | 2.096 | 1.02 | 0.04972 | hypothesis sample |  |  |
| shells, segments | 0.068 | 0.067 | 1.03 | 1.285 | image sample |  |  |
| K1 whole | 1.190 | 1.149 | 1.05 | 0.02807 | hypothesis sample | 492 |  |
| K2 whole | 2.171 | 2.160 | 1.01 | 0.05122 | hypothesis sample | 0 |  |
| K3 whole | 14.543 | 14.028 | 1.07 | 0.3431 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.039 | 0.036 | 1.26 | 0.1484 | hypothesis |  |  |
| K1 samples, atomicAdd | 1.193 | 1.101 | 1.20 | 0.02815 | hypothesis sample |  |  |
| K2 samples, owner | 2.115 | 2.105 | 1.02 | 0.04989 | hypothesis sample |  |  |
| shells, segments | 0.477 | 0.473 | 1.02 | 9.076 | image sample |  |  |
| K1 whole | 1.448 | 1.399 | 1.05 | 0.03416 | hypothesis sample | 53 |  |
| K2 whole | 2.573 | 2.561 | 1.01 | 0.06072 | hypothesis sample | 0 |  |
| K3 whole | 14.531 | 14.054 | 1.06 | 0.3428 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=128 T=32 by-shell (K = 6572, live hypotheses = 32768)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.026 | 0.023 | 1.27 | 0.7812 | hypothesis |  |  |
| K1 samples, atomicAdd | 4.197 | 3.632 | 1.44 | 0.01949 | hypothesis sample |  |  |
| K2 samples, owner | 7.126 | 6.951 | 1.13 | 0.03309 | hypothesis sample |  |  |
| shells, segments | 0.072 | 0.070 | 1.04 | 1.363 | image sample |  |  |
| K1 whole | 3.829 | 3.399 | 1.15 | 0.01778 | hypothesis sample | 516 |  |
| K2 whole | 7.088 | 6.704 | 1.07 | 0.03291 | hypothesis sample | 0 |  |
| K3 whole | 39.868 | 38.398 | 1.05 | 0.1851 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.036 | 0.035 | 1.41 | 0.1367 | hypothesis |  |  |
| K1 samples, atomicAdd | 1.124 | 1.090 | 1.15 | 0.02653 | hypothesis sample |  |  |
| K2 samples, owner | 2.105 | 2.096 | 1.01 | 0.04967 | hypothesis sample |  |  |
| shells, owner walk | 0.085 | 0.084 | 1.04 | 1.617 | image sample |  |  |
| K1 whole | 1.223 | 1.177 | 1.06 | 0.02885 | hypothesis sample | 482 |  |
| K2 whole | 2.190 | 2.181 | 1.01 | 0.05168 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.036 | 0.035 | 1.32 | 0.1367 | hypothesis |  |  |
| K1 samples, atomicAdd | 1.138 | 1.091 | 1.15 | 0.02684 | hypothesis sample |  |  |
| K2 samples, owner | 2.114 | 2.096 | 1.02 | 0.04987 | hypothesis sample |  |  |
| shells, owner walk | 0.126 | 0.124 | 1.07 | 2.396 | image sample |  |  |
| K1 whole | 1.236 | 1.217 | 1.06 | 0.02916 | hypothesis sample | 53 |  |
| K2 whole | 2.231 | 2.226 | 1.01 | 0.05265 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=128 T=32 (K = 6572, live hypotheses = 32768)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.022 | 0.019 | 1.58 | 0.6562 | hypothesis |  |  |
| K1 samples, atomicAdd | 3.645 | 3.512 | 1.19 | 0.01693 | hypothesis sample |  |  |
| K2 samples, owner | 6.870 | 6.250 | 1.16 | 0.0319 | hypothesis sample |  |  |
| shells, owner walk | 0.093 | 0.088 | 1.08 | 1.772 | image sample |  |  |
| K1 whole | 3.661 | 3.544 | 1.13 | 0.017 | hypothesis sample | 525 |  |
| K2 whole | 7.014 | 6.579 | 1.09 | 0.03257 | hypothesis sample | 0 |  |

## nvidia-smi before the sweep

```

==============NVSMI LOG==============

Timestamp                                 : Wed Dec 16 14:01:22 2026
Driver Version                            : 535.309.01
CUDA Version                              : 12.2

Attached GPUs                             : 1
GPU 00000000:03:00.0
    Temperature
        GPU Current Temp                  : 60 C
        GPU T.Limit Temp                  : N/A
        GPU Shutdown Temp                 : 100 C
        GPU Slowdown Temp                 : 97 C
        GPU Max Operating Temp            : 105 C
        GPU Target Temperature            : 85 C
        Memory Current Temp               : N/A
        Memory Max Operating Temp         : N/A
    GPU Power Readings
        Power Draw                        : 15.19 W
        Current Power Limit               : 20.00 W
        Requested Power Limit             : 30.00 W
        Default Power Limit               : 30.00 W
        Min Power Limit                   : 1.00 W
        Max Power Limit                   : 30.00 W
    Power Samples
        Duration                          : Not Found
        Number of Samples                 : Not Found
        Max                               : Not Found
        Min                               : Not Found
        Avg                               : Not Found
    Module Power Readings
        Power Draw                        : N/A
        Current Power Limit               : N/A
        Requested Power Limit             : N/A
        Default Power Limit               : N/A
        Min Power Limit                   : N/A
        Max Power Limit                   : N/A
    Clocks
        Graphics                          : 1725 MHz
        SM                                : 1725 MHz
        Memory                            : 6000 MHz
        Video                             : 1515 MHz
    Applications Clocks
        Graphics                          : 1537 MHz
        Memory                            : 6001 MHz
    Default Applications Clocks
        Graphics                          : 1537 MHz
        Memory                            : 6001 MHz
    Deferred Clocks
        Memory                            : N/A
    Max Clocks
        Graphics                          : 2100 MHz
        SM                                : 2100 MHz
        Memory                            : 6001 MHz
        Video                             : 1950 MHz
    Max Customer Boost Clocks
        Graphics                          : N/A
    SM Clock Samples
        Duration                          : Not Found
        Number of Samples                 : Not Found
        Max                               : Not Found
        Min                               : Not Found
        Avg                               : Not Found
    Memory Clock Samples
        Duration                          : Not Found
        Number of Samples                 : Not Found
        Max                               : Not Found
        Min                               : Not Found
        Avg                               : Not Found
    Clock Policy
        Auto Boost                        : N/A
        Auto Boost Default                : N/A

```

## nvidia-smi after the sweep (throttle reasons)

```

==============NVSMI LOG==============

Timestamp                                 : Wed Dec 16 14:06:45 2026
Driver Version                            : 535.309.01
CUDA Version                              : 12.2

Attached GPUs                             : 1
GPU 00000000:03:00.0
    Performance State                     : P0
    Clocks Event Reasons
        Idle                              : Not Active
        Applications Clocks Setting       : Not Active
        SW Power Cap                      : Active
        HW Slowdown                       : Not Active
            HW Thermal Slowdown           : Not Active
            HW Power Brake Slowdown       : Not Active
        Sync Boost                        : Not Active
        SW Thermal Slowdown               : Not Active
        Display Clock Setting             : Not Active
    Sparse Operation Mode                 : N/A
    Temperature
        GPU Current Temp                  : 65 C
        GPU T.Limit Temp                  : N/A
        GPU Shutdown Temp                 : 100 C
        GPU Slowdown Temp                 : 97 C
        GPU Max Operating Temp            : 105 C
        GPU Target Temperature            : 85 C
        Memory Current Temp               : N/A
        Memory Max Operating Temp         : N/A
    Clocks
        Graphics                          : 1485 MHz
        SM                                : 1485 MHz
        Memory                            : 6000 MHz
        Video                             : 1312 MHz
    Applications Clocks
        Graphics                          : 1537 MHz
        Memory                            : 6001 MHz
    Default Applications Clocks
        Graphics                          : 1537 MHz
        Memory                            : 6001 MHz
    Deferred Clocks
        Memory                            : N/A
    Max Clocks
        Graphics                          : 2100 MHz
        SM                                : 2100 MHz
        Memory                            : 6001 MHz
        Video                             : 1950 MHz
    Max Customer Boost Clocks
        Graphics                          : N/A
    SM Clock Samples
        Duration                          : Not Found
        Number of Samples                 : Not Found
        Max                               : Not Found
        Min                               : Not Found
        Avg                               : Not Found
    Memory Clock Samples
        Duration                          : Not Found
        Number of Samples                 : Not Found
        Max                               : Not Found
        Min                               : Not Found
        Avg                               : Not Found
    Clock Policy
        Auto Boost                        : N/A
        Auto Boost Default                : N/A

```

## CSV

```csv
group,case,variant,median_ms,best_ms,worst_ms,work,unit,ns_per_unit,differing,error_eps
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","E exact",15.0405,14.7261,15.3743,6.72973e+06,slice sample,2.23494,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","E coarse",7.93498,7.90221,8.17562,6.72973e+06,slice sample,1.17909,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","Q image side",0.03584,0.034816,0.036864,262880,row sample,0.136336,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","L live lists",0.03584,0.034816,0.036864,262144,hypothesis,0.136719,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","P power",2.01322,2.00397,2.06848,5.38378e+07,pair sample,0.0373941,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M0 floor",0.636928,0.635904,0.638976,6.7823e+06,row sample,0.0939103,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","F fold",0.053248,0.052224,0.054272,262144,hypothesis,0.203125,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","Q p into scratch",0.309248,0.3072,0.310272,1.68243e+06,row sample,0.18381,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 8x128",25.4884,24.9078,26.8718,1.72281e+09,hypothesis sample,0.0147947,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128",34.5651,33.8104,36.4227,1.72281e+09,hypothesis sample,0.0200632,0,18.7334
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 8x128",30.2141,29.4984,30.8983,1.72281e+09,hypothesis sample,0.0175377,0,315.353
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 32x128",6.5065,6.39078,6.97453,1.72281e+09,hypothesis sample,0.00377668,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128",5.85114,5.70675,6.20134,1.72281e+09,hypothesis sample,0.00339627,0,18.7334
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 32x128",7.27245,6.93043,8.02714,1.72281e+09,hypothesis sample,0.00422127,0,315.353
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 64x128",4.67456,4.59059,4.71142,1.72281e+09,hypothesis sample,0.00271333,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128",4.31923,4.28749,4.3561,1.72281e+09,hypothesis sample,0.00250708,0,18.7334
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 64x128",2.53645,2.51699,2.56,1.72281e+09,hypothesis sample,0.00147227,0,315.353
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 128x64",3.8953,3.82362,3.9127,1.72281e+09,hypothesis sample,0.00226101,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 128x64, Q p in scratch",3.99872,3.96902,4.01408,1.72281e+09,hypothesis sample,0.00232104,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",3.52477,3.50106,3.56147,1.72281e+09,hypothesis sample,0.00204594,0,18.7334
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64, Q p in scratch",3.79802,3.72941,3.83795,1.72281e+09,hypothesis sample,0.00220455,0,18.7334
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",2.40867,2.39923,2.41971,1.72281e+09,hypothesis sample,0.00139811,0,315.353
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 128x64, Q p in scratch",3.50106,3.42733,3.59424,1.72281e+09,hypothesis sample,0.00203218,0,315.353
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 256x64",4.53837,4.46362,4.67456,1.72281e+09,hypothesis sample,0.00263428,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64",4.78106,4.74419,4.81075,1.72281e+09,hypothesis sample,0.00277515,0,18.7334
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 256x64",2.99213,2.96653,3.03718,1.72281e+09,hypothesis sample,0.00173677,0,315.353
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores per 64 then double",5.75078,5.72928,5.85552,1.72281e+09,hypothesis sample,0.00333802,0,0.115499
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 64 then double",7.56122,7.49261,7.59808,1.72281e+09,hypothesis sample,0.00438888,0,0.225105
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores per 256 then double",4.39194,4.352,4.44826,1.72281e+09,hypothesis sample,0.00254929,0,0.274764
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 256 then double",4.15642,4.13594,4.18099,1.72281e+09,hypothesis sample,0.00241258,0,0.837698
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores per 1024 then double",4.11238,4.09395,4.15642,1.72281e+09,hypothesis sample,0.00238702,0,0.409313
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 1024 then double",3.36282,3.29523,3.77037,1.72281e+09,hypothesis sample,0.00195194,0,2.73636
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores, double products",101.241,100.841,101.535,1.72281e+09,hypothesis sample,0.0587649,0,0.0833663
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M1 fused",142.479,141.448,143.016,1.72281e+09,hypothesis sample,0.0827017,0,163.991
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M1t fused, tables",157.852,157.171,158.329,1.72281e+09,hypothesis sample,0.0916245,0,0.480401
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M1 fused, coarse",85.1927,82.6798,87.3236,1.72281e+09,hypothesis sample,0.0494498,0,3461.46
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","T' materialised",0.310272,0.309248,0.311296,1.68243e+06,row sample,0.184419,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","cuBLAS sgemm",3.16314,2.40026,5.6576,1.72281e+09,hypothesis sample,0.00183603,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","cuBLAS sgemm, TF32 allowed",0.925696,0.918528,0.932864,1.72281e+09,hypothesis sample,0.000537317,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","E exact",55.169,54.5823,56.3743,2.66506e+07,slice sample,2.07008,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","Q image side",0.139264,0.137216,0.140288,1.04104e+06,row sample,0.133774,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","L live lists",0.036864,0.03584,0.038912,262144,hypothesis,0.140625,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","P power",8.34355,8.32102,8.35789,2.13205e+08,pair sample,0.0391339,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M0 floor",2.50573,2.50266,2.50778,2.68588e+07,row sample,0.0932925,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","F fold",0.053248,0.053248,0.055296,262144,hypothesis,0.203125,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 8x128",166.707,139.417,173.123,6.82256e+09,hypothesis sample,0.0244347,0,2.11764
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128",161.287,159.498,172.34,6.82256e+09,hypothesis sample,0.0236403,0,40.5328
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 8x128",138.702,137.197,141.362,6.82256e+09,hypothesis sample,0.0203299,0,198.122
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 32x128",27.0623,26.2042,28.4191,6.82256e+09,hypothesis sample,0.00396659,0,2.11764
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128",27.9142,25.2703,29.3294,6.82256e+09,hypothesis sample,0.00409146,0,40.5328
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 32x128",42.3404,41.258,44.4324,6.82256e+09,hypothesis sample,0.00620593,0,198.122
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 64x128",20.1236,19.9434,20.5527,6.82256e+09,hypothesis sample,0.00294957,0,2.11764
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128",17.8843,17.6845,18.0818,6.82256e+09,hypothesis sample,0.00262135,0,40.5328
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 64x128",10.3946,10.366,10.7479,6.82256e+09,hypothesis sample,0.00152357,0,198.122
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 128x64",15.9754,15.7635,16.2776,6.82256e+09,hypothesis sample,0.00234156,0,2.11764
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",14.6493,14.5019,14.8152,6.82256e+09,hypothesis sample,0.00214719,0,40.5328
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",9.856,9.73926,10.1069,6.82256e+09,hypothesis sample,0.00144462,0,198.122
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 256x64",18.8498,18.6726,18.9297,6.82256e+09,hypothesis sample,0.00276286,0,2.11764
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64",20.5926,20.48,20.8077,6.82256e+09,hypothesis sample,0.00301832,0,40.5328
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 256x64",12.4518,12.1119,12.7406,6.82256e+09,hypothesis sample,0.0018251,0,198.122
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores per 64 then double",22.9663,22.7994,23.1209,6.82256e+09,hypothesis sample,0.00336623,0,0.0553717
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 64 then double",31.8177,31.5709,31.9887,6.82256e+09,hypothesis sample,0.00466361,0,0.112741
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores per 256 then double",18.518,18.4873,18.9143,6.82256e+09,hypothesis sample,0.00271423,0,0.113654
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 256 then double",17.108,16.9984,18.4433,6.82256e+09,hypothesis sample,0.00250756,0,0.413877
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores per 1024 then double",17.3853,17.2728,17.6394,6.82256e+09,hypothesis sample,0.00254821,0,0.17303
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 1024 then double",15.5177,14.8634,15.9396,6.82256e+09,hypothesis sample,0.00227447,0,1.54047
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores, double products",369.627,368.036,370.116,6.82256e+09,hypothesis sample,0.0541772,0,0.0284546
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M1 fused",635.158,633.185,640.583,6.82256e+09,hypothesis sample,0.0930967,0,738.8
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M1t fused, tables",673.46,671.465,675.386,6.82256e+09,hypothesis sample,0.0987108,0,0.733126
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","E exact",2.5815,2.56,2.64294,6.72973e+06,slice sample,0.383597,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","Q image side",0.036864,0.03584,0.037888,262880,row sample,0.140231,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","L live lists",0.037888,0.03584,0.039936,262144,hypothesis,0.144531,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","P power",2.03981,2.00704,2.09306,5.38378e+07,pair sample,0.037888,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M0 floor",0.636928,0.635904,0.638976,6.7823e+06,row sample,0.0939103,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","F fold",0.054272,0.053248,0.054272,262144,hypothesis,0.207031,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores 128x64",3.8871,3.87072,3.93114,1.72281e+09,hypothesis sample,0.00225626,0,1.6235
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",3.59526,3.54714,3.61472,1.72281e+09,hypothesis sample,0.00208686,0,19.0482
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",2.41984,2.4105,2.42893,1.72281e+09,hypothesis sample,0.00140459,0,300.113
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M1 fused",50.4197,46.5019,53.2982,1.72281e+09,hypothesis sample,0.029266,0,98.7073
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M1t fused, tables",68.9306,68.0253,74.0567,1.72281e+09,hypothesis sample,0.0400105,0,0.727052
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","E exact",14.5736,13.5936,14.9555,6.76557e+06,slice sample,2.15408,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","Q image side",0.036864,0.033792,0.038912,264280,row sample,0.139488,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","L live lists",0.036,0.03584,0.038912,262144,hypothesis,0.137329,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","P power",2.04186,2.01523,2.09306,5.41245e+07,pair sample,0.0377251,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M0 floor",0.641024,0.64,0.644096,6.81842e+06,row sample,0.0940135,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","F fold",0.053248,0.053248,0.055296,262144,hypothesis,0.203125,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores 128x64",3.90042,3.88096,3.9127,1.73199e+09,hypothesis sample,0.00225199,0,1.55863
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",3.56762,3.51232,3.5881,1.73199e+09,hypothesis sample,0.00205984,0,18.4016
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",2.43405,2.39206,2.45555,1.73199e+09,hypothesis sample,0.00140535,0,319.019
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M1 fused",142.677,141.97,144.24,1.73199e+09,hypothesis sample,0.0823777,0,151.32
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M1t fused, tables",159.14,157.175,161.164,1.73199e+09,hypothesis sample,0.0918829,0,0.522579
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","E exact",0.128,0.125952,0.135168,399360,slice sample,0.320513,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","Q image side",0.01024,0.009216,0.011264,15600,row sample,0.65641,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","L live lists",0.034688,0.032768,0.03584,262144,hypothesis,0.132324,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","P power",0.096256,0.095232,0.099328,3.19488e+06,pair sample,0.0301282,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M0 floor",0.043008,0.041984,0.0432,402480,row sample,0.106857,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","F fold",0.052224,0.052224,0.054272,262144,hypothesis,0.199219,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores 128x64",0.257024,0.25088,0.26624,1.02236e+08,hypothesis sample,0.00251402,0,1.25129
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 128x64",0.256,0.252928,0.264192,1.02236e+08,hypothesis sample,0.00250401,0,4.33614
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 TF32 128x64",0.196608,0.19584,0.2048,1.02236e+08,hypothesis sample,0.00192308,0,1143.73
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M1 fused",1.27386,1.26771,1.34349,1.02236e+08,hypothesis sample,0.0124599,0,13.9888
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M1t fused, tables",1.65376,1.60973,1.77357,1.02236e+08,hypothesis sample,0.0161759,0,0.410402
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","E exact",2.80883,2.72384,2.84467,1.72954e+06,slice sample,1.62404,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","Q image side",0.01536,0.014336,0.017408,67560,row sample,0.227353,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","L live lists",0.036864,0.03584,0.039936,262144,hypothesis,0.140625,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","P power",0.489472,0.483328,0.494592,1.38363e+07,pair sample,0.035376,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M0 floor",0.167936,0.166912,0.16816,1.74305e+06,row sample,0.0963462,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","F fold",0.053248,0.053248,0.055296,262144,hypothesis,0.203125,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores 128x64",1.00659,1.00045,1.02298,4.42761e+08,hypothesis sample,0.00227344,0,1.31002
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 128x64",0.932864,0.92672,0.94208,4.42761e+08,hypothesis sample,0.00210692,0,10.3391
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 TF32 128x64",0.654336,0.651264,0.658432,4.42761e+08,hypothesis sample,0.00147785,0,626.088
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M1 fused",22.0754,21.0649,22.2966,4.42761e+08,hypothesis sample,0.0498585,0,43.008
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M1t fused, tables",24.8125,24.1797,26.7991,4.42761e+08,hypothesis sample,0.0560405,0,0.455593
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","E exact",14.2039,13.2311,14.7651,6.72973e+06,slice sample,2.11062,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","Q image side",0.027648,0.026624,0.028672,216876,row sample,0.127483,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","L live lists",0.021504,0.02048,0.022528,32768,hypothesis,0.65625,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","P power",2.02957,2.00602,2.05517,6.72973e+06,pair sample,0.301582,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M0 floor",0.633856,0.631808,0.635904,6.7363e+06,row sample,0.0940956,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","F fold",0.013312,0.012288,0.014336,32768,hypothesis,0.40625,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores 32x128",2.93283,2.82931,2.95936,2.15351e+08,hypothesis sample,0.0136188,0,1.37877
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 32x128",2.92557,2.85594,2.95014,2.15351e+08,hypothesis sample,0.0135851,0,18.8171
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 TF32 32x128",1.69779,1.61792,1.7193,2.15351e+08,hypothesis sample,0.00788383,0,339.78
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/4 parts",1.34144,1.28205,1.40493,2.15351e+08,hypothesis sample,0.00622908,0,0.549595
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/4 parts",1.44179,1.39469,1.51142,2.15351e+08,hypothesis sample,0.00669507,0,4.44033
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/4 atomicAdd",1.35578,1.28205,1.39059,2.15351e+08,hypothesis sample,0.00629565,587,0.549595
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",1.4592,1.42038,1.52986,2.15351e+08,hypothesis sample,0.00677591,138,4.44033
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/16 parts",1.30253,1.26464,1.31686,2.15351e+08,hypothesis sample,0.00604839,0,0.293276
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/16 parts",1.46432,1.44589,1.4807,2.15351e+08,hypothesis sample,0.00679968,0,1.09379
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/16 atomicAdd",1.29843,1.27984,1.37728,2.15351e+08,hypothesis sample,0.00602937,5852,0.27634
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",1.45715,1.44794,1.47763,2.15351e+08,hypothesis sample,0.0067664,3658,1.09379
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/64 parts",1.15814,1.14586,1.20218,2.15351e+08,hypothesis sample,0.00537793,0,0.14336
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/64 parts",1.3783,1.34656,1.39373,2.15351e+08,hypothesis sample,0.00640026,0,0.297984
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/64 atomicAdd",1.19296,1.17146,1.20934,2.15351e+08,hypothesis sample,0.0055396,8528,0.148625
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",1.36909,1.3527,1.38771,2.15351e+08,hypothesis sample,0.00635746,8372,0.348306
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M1 fused",11.8723,11.8139,11.9798,2.15351e+08,hypothesis sample,0.0551297,0,179.13
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M1t fused, tables",14.3821,13.7165,15.1398,2.15351e+08,hypothesis sample,0.0667843,0,0.624368
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","E exact",14.2049,13.7124,14.9259,6.72973e+06,slice sample,2.11077,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","Q image side",0.073728,0.070656,0.075776,420608,row sample,0.175289,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","L live lists",0.095232,0.09216,0.104448,1.04858e+06,hypothesis,0.0908203,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","P power",2.07565,2.05722,2.10842,2.15351e+08,pair sample,0.00963843,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M0 floor",0.654336,0.653312,0.657408,6.94003e+06,row sample,0.0942843,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","F fold",0.193536,0.192768,0.198656,1.04858e+06,hypothesis,0.18457,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores 128x64",15.7401,15.5156,15.8566,6.89124e+09,hypothesis sample,0.00228407,0,1.75546
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 128x64",14.679,13.4154,15.0794,6.89124e+09,hypothesis sample,0.0021301,0,21.9708
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 TF32 128x64",9.22829,9.0665,10.1396,6.89124e+09,hypothesis sample,0.00133913,0,391.907
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M1 fused",607.115,601.271,607.958,6.89124e+09,hypothesis sample,0.0880995,0,182.733
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M1t fused, tables",669.214,665.14,685.613,6.89124e+09,hypothesis sample,0.0971108,0,0.570808
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","E exact",1.14074,1.08339,1.2073,657200,slice sample,1.73575,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","Q image side",0.035904,0.034816,0.037888,262880,row sample,0.136579,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","L live lists",0.02048,0.019456,0.021504,25600,hypothesis,0.8,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","P power",1.03341,1.02093,1.04858,5.2576e+06,pair sample,0.196555,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M0 floor",0.07168,0.069632,0.074752,709776,row sample,0.10099,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","F fold",0.011264,0.011264,0.012288,25600,hypothesis,0.44,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores 128x64",2.47296,2.45248,2.52211,1.68243e+08,hypothesis sample,0.0146987,0,1.53099
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 128x64",2.46784,2.43098,2.50061,1.68243e+08,hypothesis sample,0.0146683,0,18.5731
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 TF32 128x64",1.75718,1.74189,1.77152,1.68243e+08,hypothesis sample,0.0104443,0,359.416
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/4 parts",0.659456,0.653312,0.668672,1.68243e+08,hypothesis sample,0.00391966,0,0.656745
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/4 parts",0.68608,0.674816,0.698368,1.68243e+08,hypothesis sample,0.00407791,0,4.44219
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/4 atomicAdd",0.664576,0.656384,0.675936,1.68243e+08,hypothesis sample,0.00395009,174,0.656745
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/4 atomicAdd",0.687104,0.683008,0.69632,1.68243e+08,hypothesis sample,0.00408399,1687,4.44219
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/16 parts",0.502784,0.497664,0.508928,1.68243e+08,hypothesis sample,0.00298844,0,0.288444
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/16 parts",0.473088,0.463872,0.47616,1.68243e+08,hypothesis sample,0.00281193,0,1.12386
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/16 atomicAdd",0.484544,0.478208,0.490496,1.68243e+08,hypothesis sample,0.00288002,5514,0.288444
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/16 atomicAdd",0.458752,0.454848,0.462848,1.68243e+08,hypothesis sample,0.00272672,5583,1.12386
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/64 parts",0.571392,0.564224,0.5888,1.68243e+08,hypothesis sample,0.00339623,0,0.132823
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/64 parts",0.811008,0.806912,0.817152,1.68243e+08,hypothesis sample,0.00482045,0,0.316624
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/64 atomicAdd",0.545792,0.535552,0.5632,1.68243e+08,hypothesis sample,0.00324407,8473,0.167109
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/64 atomicAdd",0.678912,0.672768,0.690176,1.68243e+08,hypothesis sample,0.0040353,9165,0.356553
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M1 fused",3.9209,3.87891,4.04992,1.68243e+08,hypothesis sample,0.0233049,0,159.626
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M1t fused, tables",4.67763,4.3817,4.85274,1.68243e+08,hypothesis sample,0.0278028,0,0.532715
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","E exact",75.8159,72.9027,77.484,3.286e+07,slice sample,2.30724,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","Q image side",0.037888,0.03584,0.041984,262880,row sample,0.144127,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","L live lists",0.124928,0.119808,0.154624,1.28e+06,hypothesis,0.0976,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","P power",8.06093,7.9792,8.47565,2.6288e+08,pair sample,0.0306639,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M0 floor",3.06995,3.0679,3.07302,3.29126e+07,row sample,0.093276,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","F fold",0.241664,0.236544,0.246784,1.28e+06,hypothesis,0.1888,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores 128x64",27.8016,27.4534,28.6833,8.41216e+09,hypothesis sample,0.00330493,0,1.66013
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 128x64",22.5618,21.0637,22.8741,8.41216e+09,hypothesis sample,0.00268205,0,17.3069
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 TF32 128x64",14.207,13.6724,14.9094,8.41216e+09,hypothesis sample,0.00168886,0,338.86
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M1 fused",753.776,751.66,756.414,8.41216e+09,hypothesis sample,0.0896055,0,165.153
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M1t fused, tables",829.078,825.429,831.662,8.41216e+09,hypothesis sample,0.098557,0,0.515678
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","E exact",15.148,14.4681,15.6979,6.72973e+06,slice sample,2.25091,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","Q image side",0.019456,0.018432,0.02048,59148,row sample,0.328938,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","L live lists",0.02048,0.02048,0.022528,8192,hypothesis,2.5,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","P power",2.0265,2.01114,2.04698,5.38378e+07,pair sample,0.0376407,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M0 floor",0.636928,0.635904,0.64,6.7823e+06,row sample,0.0939103,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","F fold",0.007168,0.006144,0.008192,8192,hypothesis,0.875,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 8x128",1.39674,1.38854,1.42362,5.38378e+07,hypothesis sample,0.0259434,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 8x128",1.36704,1.35373,1.37933,5.38378e+07,hypothesis sample,0.0253918,0,22.0888
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 8x128",0.812032,0.809984,0.8192,5.38378e+07,hypothesis sample,0.0150829,0,365.486
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 32x128",2.0521,2.02035,2.07667,5.38378e+07,hypothesis sample,0.0381162,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 32x128",1.99475,1.95994,2.01421,5.38378e+07,hypothesis sample,0.0370511,0,22.0888
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 32x128",1.48582,1.45306,1.58003,5.38378e+07,hypothesis sample,0.0275981,0,365.486
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 64x128",3.52563,3.50515,3.56147,5.38378e+07,hypothesis sample,0.0654862,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 64x128",3.59834,3.54816,3.61882,5.38378e+07,hypothesis sample,0.0668366,0,22.0888
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 64x128",2.17702,2.16678,2.19341,5.38378e+07,hypothesis sample,0.0404367,0,365.486
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 128x64",3.26246,3.20922,3.31469,5.38378e+07,hypothesis sample,0.060598,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 128x64",3.34323,3.30342,3.40275,5.38378e+07,hypothesis sample,0.0620982,0,22.0888
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 128x64",2.69005,2.6624,2.7177,5.38378e+07,hypothesis sample,0.0499658,0,365.486
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 256x64",3.05869,3.00339,3.08224,5.38378e+07,hypothesis sample,0.056813,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 256x64",3.29318,3.25939,3.31469,5.38378e+07,hypothesis sample,0.0611686,0,22.0888
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 256x64",2.68698,2.63782,2.72282,5.38378e+07,hypothesis sample,0.0499087,0,365.486
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/4 parts",1.2288,1.21754,1.24214,5.38378e+07,hypothesis sample,0.0228241,0,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/4 parts",1.24109,1.22982,1.25338,5.38378e+07,hypothesis sample,0.0230523,0,5.54901
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/4 atomicAdd",1.24314,1.23187,1.25766,5.38378e+07,hypothesis sample,0.0230904,19,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/4 atomicAdd",1.24723,1.24006,1.25338,5.38378e+07,hypothesis sample,0.0231665,53,5.56153
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/16 parts",0.949248,0.941056,0.96256,5.38378e+07,hypothesis sample,0.0176316,0,0.25915
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/16 parts",1.05267,1.03526,1.06394,5.38378e+07,hypothesis sample,0.0195526,0,1.16677
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/16 atomicAdd",0.958464,0.943104,0.964832,5.38378e+07,hypothesis sample,0.0178028,1335,0.25915
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/16 atomicAdd",1.05062,1.04448,1.07008,5.38378e+07,hypothesis sample,0.0195146,1576,1.15425
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/64 parts",0.956416,0.945152,0.96768,5.38378e+07,hypothesis sample,0.0177648,0,0.155355
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/64 parts",1.03936,1.03014,1.0496,5.38378e+07,hypothesis sample,0.0193054,0,0.316018
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/64 atomicAdd",0.958464,0.95232,0.966656,5.38378e+07,hypothesis sample,0.0178028,2827,0.168259
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/64 atomicAdd",1.02912,1.0169,1.03731,5.38378e+07,hypothesis sample,0.0191152,2915,0.362777
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M1 fused",146.914,145.951,148.837,5.38378e+07,hypothesis sample,2.72883,0,47.6103
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M1t fused, tables",149.673,148.755,151,5.38378e+07,hypothesis sample,2.78007,0,0.231414
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","E exact",15.3692,13.5014,15.6631,6.72973e+06,slice sample,2.28378,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","Q image side",0.023552,0.022528,0.026624,111724,row sample,0.210805,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","L live lists",0.023552,0.022528,0.024576,73728,hypothesis,0.319444,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","P power",2.03674,2.01933,2.09408,5.38378e+07,pair sample,0.0378309,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M0 floor",0.637952,0.635904,0.64,6.7823e+06,row sample,0.0940613,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","F fold",0.02048,0.019456,0.021504,73728,hypothesis,0.277778,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 8x128",5.07085,4.6848,5.57056,4.8454e+08,hypothesis sample,0.0104653,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 8x128",7.66259,7.24992,7.91347,4.8454e+08,hypothesis sample,0.0158141,0,20.6552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 8x128",6.73382,6.55258,7.13318,4.8454e+08,hypothesis sample,0.0138973,0,307.251
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 32x128",3.21741,3.05459,3.29933,4.8454e+08,hypothesis sample,0.00664012,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 32x128",2.29786,2.27328,2.31834,4.8454e+08,hypothesis sample,0.00474234,0,20.6552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 32x128",1.57286,1.55955,1.80122,4.8454e+08,hypothesis sample,0.00324609,0,307.251
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 64x128",3.64442,3.61779,3.67923,4.8454e+08,hypothesis sample,0.00752139,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 64x128",3.68845,3.66797,3.73043,4.8454e+08,hypothesis sample,0.00761226,0,20.6552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 64x128",2.37261,2.34915,2.38899,4.8454e+08,hypothesis sample,0.00489662,0,307.251
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 128x64",3.64134,3.6137,3.66694,4.8454e+08,hypothesis sample,0.00751505,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 128x64",3.73658,3.70893,3.7591,4.8454e+08,hypothesis sample,0.00771159,0,20.6552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 128x64",3.0208,2.99827,3.03309,4.8454e+08,hypothesis sample,0.00623436,0,307.251
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 256x64",3.61984,3.54918,3.67616,4.8454e+08,hypothesis sample,0.00747067,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 256x64",3.66797,3.64544,3.72634,4.8454e+08,hypothesis sample,0.00756999,0,20.6552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 256x64",3.072,3.04845,3.09658,4.8454e+08,hypothesis sample,0.00634003,0,307.251
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/4 parts",2.37568,2.3255,2.41562,4.8454e+08,hypothesis sample,0.00490296,0,0.667861
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/4 parts",2.43712,2.24154,2.46067,4.8454e+08,hypothesis sample,0.00502976,0,4.50351
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/4 atomicAdd",2.39616,2.32448,2.44122,4.8454e+08,hypothesis sample,0.00494522,2909,0.674237
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/4 atomicAdd",2.12787,2.06541,2.14528,4.8454e+08,hypothesis sample,0.00439153,2736,4.52278
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/16 parts",2.4576,2.31322,2.50163,4.8454e+08,hypothesis sample,0.00507202,0,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/16 parts",2.98803,2.90509,3.00646,4.8454e+08,hypothesis sample,0.00616673,0,1.11801
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/16 atomicAdd",2.40947,2.22925,2.49344,4.8454e+08,hypothesis sample,0.0049727,8794,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/16 atomicAdd",2.42893,2.38285,2.46682,4.8454e+08,hypothesis sample,0.00501285,8558,1.16772
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/64 parts",2.472,2.38899,2.52211,4.8454e+08,hypothesis sample,0.00510174,0,0.133747
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/64 parts",4.41549,4.38477,4.43392,4.8454e+08,hypothesis sample,0.00911273,0,0.307999
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/64 atomicAdd",2.32243,2.26406,2.39411,4.8454e+08,hypothesis sample,0.00479306,11295,0.191255
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/64 atomicAdd",3.75091,3.7079,3.79085,4.8454e+08,hypothesis sample,0.00774117,13272,0.357183
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M1 fused",146.995,145.006,147.905,4.8454e+08,hypothesis sample,0.30337,0,52.5961
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M1t fused, tables",150.598,149.231,152.304,4.8454e+08,hypothesis sample,0.310805,0,0.241641
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","E exact",15.1183,14.7845,15.3928,6.72973e+06,slice sample,2.2465,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","Q image side",0.13824,0.13824,0.141312,1.36698e+06,row sample,0.101128,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","L live lists",0.155648,0.1536,0.162816,1.6384e+06,hypothesis,0.095,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","P power",2.01933,2.00704,2.03878,5.38378e+07,pair sample,0.0375076,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M0 floor",0.637952,0.636928,0.64,6.7823e+06,row sample,0.0940613,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","F fold",0.301056,0.295936,0.303072,1.6384e+06,hypothesis,0.18375,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 8x128",229.588,228.062,238.1,1.07676e+10,hypothesis sample,0.0213222,0,1.44119
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 8x128",255.564,254.789,256.761,1.07676e+10,hypothesis sample,0.0237346,0,19.2347
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 8x128",228.985,227.318,230.109,1.07676e+10,hypothesis sample,0.0212662,0,338.918
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 32x128",90.0331,85.7723,96.8468,1.07676e+10,hypothesis sample,0.00836151,0,1.44119
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 32x128",91.8221,89.0993,93.868,1.07676e+10,hypothesis sample,0.00852766,0,19.2347
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 32x128",78.5306,76.8379,84.0407,1.07676e+10,hypothesis sample,0.00729325,0,338.918
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 64x128",33.239,33.0701,35.627,1.07676e+10,hypothesis sample,0.00308696,0,1.44119
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 64x128",30.6063,30.2715,30.9402,1.07676e+10,hypothesis sample,0.00284246,0,19.2347
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 64x128",38.9212,36.2875,41.6266,1.07676e+10,hypothesis sample,0.00361467,0,338.918
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 128x64",31.3795,30.9627,32.8448,1.07676e+10,hypothesis sample,0.00291426,0,1.44119
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 128x64",28.1467,27.6285,28.6341,1.07676e+10,hypothesis sample,0.00261403,0,19.2347
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 128x64",20.2364,18.6102,21.2388,1.07676e+10,hypothesis sample,0.00187938,0,338.918
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 256x64",34.5201,34.006,36.2537,1.07676e+10,hypothesis sample,0.00320593,0,1.44119
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 256x64",37.0053,36.8456,37.375,1.07676e+10,hypothesis sample,0.00343674,0,19.2347
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 256x64",25.6891,25.4875,25.7976,1.07676e+10,hypothesis sample,0.00238578,0,338.918
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M1 fused",187.67,184.783,189.745,1.07676e+10,hypothesis sample,0.0174292,0,610.568
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M1t fused, tables",403.309,389.522,425.357,1.07676e+10,hypothesis sample,0.0374559,0,1.72238
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","E exact",13.867,13.3212,15.7501,6.72973e+06,slice sample,2.06056,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","Q image side",0.019456,0.018432,0.02048,59148,row sample,0.328938,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","L live lists",0.02048,0.02048,0.022592,8192,hypothesis,2.5,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","P power",2.03776,2.01933,2.05312,5.38378e+07,pair sample,0.03785,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M0 floor",0.637952,0.636928,0.641024,6.7823e+06,row sample,0.0940613,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","F fold",0.007168,0.007168,0.008192,8192,hypothesis,0.875,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores 8x128",3.31878,3.1191,3.49491,5.38378e+07,hypothesis sample,0.0616441,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 8x128",6.12352,5.65658,6.30989,5.38378e+07,hypothesis sample,0.11374,0,22.0888
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 TF32 8x128",3.7632,3.328,4.59571,5.38378e+07,hypothesis sample,0.0698988,0,365.486
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M1 fused",147.514,146.231,148.171,5.38378e+07,hypothesis sample,2.73998,0,47.6103
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M1t fused, tables",145.092,143.707,147.909,5.38378e+07,hypothesis sample,2.69497,0,0.231414
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","E exact",14.4189,13.9366,15.53,6.72973e+06,slice sample,2.14257,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","Q image side",0.036864,0.034816,0.038912,262880,row sample,0.140231,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","L live lists",0.03584,0.034816,0.037888,262144,hypothesis,0.136719,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","P power",2.02854,2.00397,2.06438,5.38378e+07,pair sample,0.0376788,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M0 floor",0.637952,0.636928,0.638976,6.7823e+06,row sample,0.0940613,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","F fold",0.054272,0.052224,0.05504,262144,hypothesis,0.207031,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores 32x128",5.3689,5.28896,5.67501,1.72281e+09,hypothesis sample,0.00311636,0,1.43367
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 32x128",5.51834,5.19885,5.60435,1.72281e+09,hypothesis sample,0.0032031,0,18.7334
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 TF32 32x128",7.63802,6.30374,7.9616,1.72281e+09,hypothesis sample,0.00443346,0,315.353
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M1 fused",143.611,143.033,144.889,1.72281e+09,hypothesis sample,0.0833585,0,163.991
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M1t fused, tables",159.003,157.85,160.006,1.72281e+09,hypothesis sample,0.0922926,0,0.480401
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","E exact",14.3053,13.3857,14.4927,6.72973e+06,slice sample,2.12568,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","Q image side",0.03584,0.034816,0.038912,262880,row sample,0.136336,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","L live lists",0.039936,0.038912,0.039936,262144,hypothesis,0.152344,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","P power",2.02035,2.00294,2.04083,5.38378e+07,pair sample,0.0375266,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M0 floor",0.637952,0.635904,0.64,6.7823e+06,row sample,0.0940613,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","F fold",0.045056,0.044032,0.046208,262144,hypothesis,0.171875,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores 32x128",5.15584,4.71757,5.21523,8.61458e+07,hypothesis sample,0.0598502,0,1.86599
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 32x128",4.88448,4.4585,5.04013,8.61458e+07,hypothesis sample,0.0567002,0,18.4577
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 TF32 32x128",6.21376,5.57363,6.29677,8.61458e+07,hypothesis sample,0.0721308,0,327.265
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M1 fused",114.668,113.928,115.946,8.61458e+07,hypothesis sample,1.33109,0,163.979
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M1t fused, tables",126.526,125.186,127.559,8.61458e+07,hypothesis sample,1.46875,0,0.519186
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","E exact",3.74374,3.71302,4.75648,2.24105e+06,slice sample,1.67053,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","Q image side",0.03584,0.034816,0.037888,262880,row sample,0.136336,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","L live lists",0.037888,0.036896,0.038976,262144,hypothesis,0.144531,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","P power",1.05062,1.03936,1.07008,5.38378e+07,pair sample,0.0195146,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M0 floor",0.637952,0.635904,0.64,6.7823e+06,row sample,0.0940613,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","F fold",0.026624,0.0256,0.027648,262144,hypothesis,0.101562,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores 32x128",1.86061,1.84029,2.50266,4.23828e+07,hypothesis sample,0.0439,0,1.64484
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 32x128",1.4295,1.39469,2.14221,4.23828e+07,hypothesis sample,0.0337284,0,19.0859
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 TF32 32x128",1.42336,1.40595,1.47354,4.23828e+07,hypothesis sample,0.0335834,0,308.229
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/4 parts",0.631808,0.612352,0.646144,4.23828e+07,hypothesis sample,0.0149072,0,0.656383
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/4 parts",0.571392,0.560128,0.580608,4.23828e+07,hypothesis sample,0.0134817,0,5.04526
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/4 atomicAdd",0.649216,0.636928,0.66048,4.23828e+07,hypothesis sample,0.0153179,672,0.6299
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/4 atomicAdd",0.581632,0.567296,0.598016,4.23828e+07,hypothesis sample,0.0137233,447,5.05556
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/16 parts",0.490496,0.487424,0.502784,4.23828e+07,hypothesis sample,0.011573,0,0.257666
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/16 parts",0.414848,0.4096,0.428032,4.23828e+07,hypothesis sample,0.00978812,0,1.19395
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/16 atomicAdd",0.504832,0.495616,0.515072,4.23828e+07,hypothesis sample,0.0119112,1228,0.243327
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/16 atomicAdd",0.425984,0.41984,0.432128,4.23828e+07,hypothesis sample,0.0100509,1070,1.14661
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/64 parts",0.528384,0.521216,0.539776,4.23828e+07,hypothesis sample,0.0124669,0,0.131068
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/64 parts",0.52224,0.518144,0.531456,4.23828e+07,hypothesis sample,0.012322,0,0.278857
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/64 atomicAdd",0.529408,0.52224,0.545792,4.23828e+07,hypothesis sample,0.0124911,1400,0.153522
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/64 atomicAdd",0.526336,0.52224,0.530432,4.23828e+07,hypothesis sample,0.0124186,1038,0.304023
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M1 fused",4.9879,4.69811,5.59923,4.23828e+07,hypothesis sample,0.117687,0,177.474
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M1t fused, tables",6.48806,5.8071,6.7328,4.23828e+07,hypothesis sample,0.153082,0,0.545551
window,"n=128 N=256 box c64 I=8 R=1024 T=32","E exact",4.94899,4.83328,4.97766,6.72973e+06,slice sample,0.735393,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","Q image side",0.036864,0.03584,0.036864,262880,row sample,0.140231,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","L live lists",0.03584,0.03584,0.039936,262144,hypothesis,0.136719,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","P power",2.02342,2.00192,2.048,5.38378e+07,pair sample,0.0375837,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M0 floor",0.637152,0.636928,0.638976,6.7823e+06,row sample,0.0939433,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","F fold",0.054272,0.053248,0.054272,262144,hypothesis,0.207031,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores 128x64",3.85024,3.83283,3.90966,1.72281e+09,hypothesis sample,0.00223486,0,1.45549
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 128x64",3.49082,3.43859,3.53997,1.72281e+09,hypothesis sample,0.00202623,0,17.148
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 TF32 128x64",2.39821,2.39514,2.41357,1.72281e+09,hypothesis sample,0.00139203,0,302.841
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M1 fused",36.8425,35.2584,38.2228,1.72281e+09,hypothesis sample,0.0213851,0,79.8839
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M1t fused, tables",58.2748,57.26,58.6015,1.72281e+09,hypothesis sample,0.0338254,0,0.763434
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","E exact",39.5837,38.6488,39.9411,6.72973e+06,slice sample,5.88192,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","Q image side",0.036864,0.03584,0.038048,262880,row sample,0.140231,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","L live lists",0.037888,0.036864,0.038912,262144,hypothesis,0.144531,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","P power",2.04083,2.01216,2.08691,5.38378e+07,pair sample,0.037907,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M0 floor",0.637984,0.636928,0.641024,6.7823e+06,row sample,0.094066,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","F fold",0.054272,0.053248,0.05632,262144,hypothesis,0.207031,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores 128x64",3.84,3.82464,3.91373,1.72281e+09,hypothesis sample,0.00222892,0,1.54109
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 128x64",3.50208,3.4775,3.51949,1.72281e+09,hypothesis sample,0.00203277,0,17.7161
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 TF32 128x64",2.39718,2.3593,2.41766,1.72281e+09,hypothesis sample,0.00139144,0,322.029
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M1 fused",494.623,494.086,496.529,1.72281e+09,hypothesis sample,0.287102,0,71.7367
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M1t fused, tables",460.288,458.419,461.13,1.72281e+09,hypothesis sample,0.267173,0,0.825147
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","E exact",36.8323,36.3346,37.4088,6.72973e+06,slice sample,5.47307,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","Q image side",0.038912,0.036864,0.038912,262880,row sample,0.148022,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","L live lists",0.038912,0.038912,0.045056,262144,hypothesis,0.148437,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","P power",2.0256,2.01216,2.07462,5.38378e+07,pair sample,0.0376241,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M0 floor",0.637952,0.636928,0.638976,6.7823e+06,row sample,0.0940613,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","F fold",0.055296,0.053248,0.05632,262144,hypothesis,0.210938,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores 128x64",3.90451,3.82566,3.92909,1.72281e+09,hypothesis sample,0.00226636,0,1.37759
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 128x64",3.51232,3.47955,3.52666,1.72281e+09,hypothesis sample,0.00203872,0,17.1143
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 TF32 128x64",2.40026,2.39411,2.41664,1.72281e+09,hypothesis sample,0.00139322,0,326.536
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M1 fused",931.566,929.046,934.296,1.72281e+09,hypothesis sample,0.540724,0,66.4425
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M1t fused, tables",938.723,935.743,940.432,1.72281e+09,hypothesis sample,0.544879,0,0.895003
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","E exact",16.1833,16.0061,16.6595,6.72973e+06,slice sample,2.40475,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","E coarse",8.1449,8.12851,8.47667,6.72973e+06,slice sample,1.21029,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","Q image side",0.036864,0.03584,0.037888,262880,row sample,0.140231,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","L live lists",0.03584,0.03584,0.037888,262144,hypothesis,0.136719,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","P power",2.02138,2.01114,2.06131,5.38378e+07,pair sample,0.0375456,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M0 floor",0.636928,0.635904,0.637952,6.7823e+06,row sample,0.0939103,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","F fold",0.053248,0.053248,0.054336,262144,hypothesis,0.203125,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores 128x64",3.83488,3.82669,3.85638,1.72281e+09,hypothesis sample,0.00222594,0,1.96034
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 128x64",3.51744,3.45907,3.53059,1.72281e+09,hypothesis sample,0.00204169,0,22.6166
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 TF32 128x64",2.40333,2.39002,2.42198,1.72281e+09,hypothesis sample,0.001395,0,323.398
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M1 fused",146.306,144.989,146.941,1.72281e+09,hypothesis sample,0.0849229,0,147.675
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M1t fused, tables",157.61,156.676,160.637,1.72281e+09,hypothesis sample,0.0914842,0,0.79437
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M1 fused, coarse",76.716,74.0383,77.5404,1.72281e+09,hypothesis sample,0.0445296,0,3473.52
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","E exact",72.2084,71.1148,73.6942,3.286e+07,slice sample,2.19746,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","Q image side",0.012288,0.011264,0.012288,13144,row sample,0.934875,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","L live lists",0.019456,0.018432,0.02048,5000,hypothesis,3.8912,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","P power",7.9616,7.93088,8.05683,3.286e+07,pair sample,0.242288,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M0 floor",3.06381,3.06278,3.07098,3.28666e+07,row sample,0.0932196,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","F fold",0.007168,0.006144,0.008192,5000,hypothesis,1.4336,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores 8x128",5.24493,5.1927,5.28998,3.286e+07,hypothesis sample,0.159614,0,1.75797
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 8x128",5.47334,5.40672,5.54803,3.286e+07,hypothesis sample,0.166566,0,19.1158
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 TF32 8x128",3.8359,3.80723,3.87379,3.286e+07,hypothesis sample,0.116735,0,388.339
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M1 fused",87.3308,86.7154,88.3753,3.286e+07,hypothesis sample,2.65766,0,56.6775
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M1t fused, tables",87.5325,86.2515,88.8136,3.286e+07,hypothesis sample,2.6638,0,0.288936
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","E exact",1.37318,1.34349,1.40186,657200,slice sample,2.08945,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","Q image side",0.176128,0.17408,0.1792,1.5247e+06,row sample,0.115516,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","L live lists",0.058368,0.055296,0.06144,640000,hypothesis,0.0912,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","P power",1.05165,1.04448,1.06496,2.10304e+07,pair sample,0.0500061,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M0 floor",0.086016,0.08512,0.08704,867504,row sample,0.0991534,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","F fold",0.120832,0.118784,0.12288,640000,hypothesis,0.1888,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores 128x64",14.2111,13.269,14.3913,4.20608e+09,hypothesis sample,0.0033787,0,1.50452
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 128x64",11.5376,11.2732,11.8518,4.20608e+09,hypothesis sample,0.00274308,0,19.9137
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 TF32 128x64",8.18586,7.60627,8.43264,4.20608e+09,hypothesis sample,0.0019462,0,319.102
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M1 fused",56.8064,52.6725,60.1047,4.20608e+09,hypothesis sample,0.0135058,0,836.284
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M1t fused, tables",152.697,147.332,154.644,4.20608e+09,hypothesis sample,0.0363038,0,2.03071
split,"n=256 N=512 linear c64 I=1 R=128 T=9","E exact",5.86445,5.77331,5.97606,3.33133e+06,slice sample,1.76039,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","Q image side",0.034816,0.032768,0.03584,260260,row sample,0.133774,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","L live lists",0.013312,0.011424,0.013312,1152,hypothesis,11.5556,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","P power",4.24038,4.20454,4.31514,3.33133e+06,pair sample,1.27288,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M0 floor",0.318464,0.316608,0.32256,3.35735e+06,row sample,0.0948557,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","F fold",0.006144,0.00512,0.006176,1152,hypothesis,5.33333,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores 32x128",5.87776,5.80506,5.98938,2.9982e+07,hypothesis sample,0.196043,0,1.53693
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 32x128",5.64634,5.58899,5.85626,2.9982e+07,hypothesis sample,0.188324,0,34.3624
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 TF32 32x128",4.41651,4.32845,4.49638,2.9982e+07,hypothesis sample,0.147306,0,199.542
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/4 parts",1.48397,1.47046,1.50016,2.9982e+07,hypothesis sample,0.0494954,0,0.549308
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/4 parts",1.51859,1.45715,1.54726,2.9982e+07,hypothesis sample,0.0506502,0,8.48463
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/4 atomicAdd",1.54317,1.52371,1.55546,2.9982e+07,hypothesis sample,0.0514699,126,0.560709
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/4 atomicAdd",1.5319,1.51142,1.54112,2.9982e+07,hypothesis sample,0.0510942,0,8.48534
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/16 parts",0.86016,0.837632,0.884768,2.9982e+07,hypothesis sample,0.0286893,0,0.212028
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/16 parts",0.841728,0.807936,0.896,2.9982e+07,hypothesis sample,0.0280745,0,2.22047
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/16 atomicAdd",0.866304,0.838656,0.896,2.9982e+07,hypothesis sample,0.0288942,305,0.212028
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/16 atomicAdd",0.845824,0.828416,0.862208,2.9982e+07,hypothesis sample,0.0282111,288,2.22473
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/64 parts",0.751616,0.73216,0.759808,2.9982e+07,hypothesis sample,0.0250689,0,0.106529
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/64 parts",0.777216,0.755712,0.802816,2.9982e+07,hypothesis sample,0.0259228,0,0.499062
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/64 atomicAdd",0.741376,0.724992,0.768,2.9982e+07,hypothesis sample,0.0247274,485,0.10929
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/64 atomicAdd",0.75776,0.751616,0.784384,2.9982e+07,hypothesis sample,0.0252739,482,0.521782
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M1 fused",9.77219,9.44128,10.0209,2.9982e+07,hypothesis sample,0.325936,0,146.1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M1t fused, tables",9.2713,9.20269,9.40032,2.9982e+07,hypothesis sample,0.309229,0,0.20392
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","E exact",23.5684,23.3062,23.8643,6.72973e+06,slice sample,3.50213,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","Q image side",0.10752,0.098304,0.119808,262880,row sample,0.409008,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","L live lists",0.049152,0.048128,0.052224,262144,hypothesis,0.1875,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","P power",4.16666,3.99258,4.44928,5.38378e+07,pair sample,0.0773927,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M0 floor",1.36704,1.31789,1.46138,6.7823e+06,row sample,0.20156,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","F fold",0.072704,0.07168,0.072704,262144,hypothesis,0.277344,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores 32x64",82.7986,82.5477,83.4714,1.72281e+09,hypothesis sample,0.0480602,0,2.01841
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M3d FP64 MMA 32x64",89.1054,87.9022,91.0909,1.72281e+09,hypothesis sample,0.051721,0,2.01841
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M1 fused",555.975,551.027,562.659,1.72281e+09,hypothesis sample,0.322714,0,144.462
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M1t fused, tables",486.955,475.889,491.036,1.72281e+09,hypothesis sample,0.282652,0,1.56514
type,"n=256 N=512 linear c128 I=8 R=256 T=32","E exact",23.2765,22.7553,23.7937,6.66266e+06,slice sample,3.49358,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","Q image side",0.4096,0.371712,0.452608,1.04104e+06,row sample,0.393453,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","L live lists",0.023552,0.02048,0.0256,65536,hypothesis,0.359375,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","P power",15.787,14.7026,16.3389,5.33012e+07,pair sample,0.296185,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M0 floor",1.37421,1.34656,1.42029,6.87086e+06,row sample,0.200005,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","F fold",0.019456,0.018432,0.021504,65536,hypothesis,0.296875,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores 32x64",81.1756,80.5048,81.5084,1.70564e+09,hypothesis sample,0.0475924,0,3.15446
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M3d FP64 MMA 32x64",84.7237,83.6485,88.3866,1.70564e+09,hypothesis sample,0.0496727,0,3.15446
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M1 fused",525.839,523.679,528.195,1.70564e+09,hypothesis sample,0.308294,0,643.66
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M1t fused, tables",460.583,458.219,463.928,1.70564e+09,hypothesis sample,0.270035,0,1.96027
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","L live lists",0.04096,0.034816,0.044032,262144,hypothesis,0.15625,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K1 samples, atomicAdd",1.23597,1.15712,1.28205,4.23828e+07,hypothesis sample,0.029162,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K2 samples, owner",2.10739,2.09613,2.13709,4.23828e+07,hypothesis sample,0.0497228,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","shells, segments",0.067584,0.06656,0.068608,52576,image sample,1.28545,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K1 whole",1.18989,1.14893,1.20832,4.23828e+07,hypothesis sample,0.0280748,492,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K2 whole",2.17088,2.15962,2.18342,4.23828e+07,hypothesis sample,0.0512207,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K3 whole",14.5428,14.0278,14.9781,4.23828e+07,hypothesis sample,0.343131,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","L live lists",0.038912,0.03584,0.045056,262144,hypothesis,0.148437,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K1 samples, atomicAdd",1.19309,1.10093,1.32403,4.23828e+07,hypothesis sample,0.0281503,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K2 samples, owner",2.11456,2.10534,2.14016,4.23828e+07,hypothesis sample,0.0498919,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","shells, segments",0.477184,0.473088,0.48128,52576,image sample,9.07608,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K1 whole",1.44794,1.39878,1.46739,4.23828e+07,hypothesis sample,0.0341633,53,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K2 whole",2.57331,2.56102,2.5897,4.23828e+07,hypothesis sample,0.0607159,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K3 whole",14.5306,14.0544,14.9197,4.23828e+07,hypothesis sample,0.342841,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","L live lists",0.0256,0.022528,0.028672,32768,hypothesis,0.78125,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K1 samples, atomicAdd",4.19738,3.63213,5.22752,2.15351e+08,hypothesis sample,0.0194908,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K2 samples, owner",7.12602,6.95091,7.85818,2.15351e+08,hypothesis sample,0.0330902,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","shells, segments",0.07168,0.069632,0.072704,52576,image sample,1.36336,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K1 whole",3.82874,3.39866,3.92192,2.15351e+08,hypothesis sample,0.017779,516,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K2 whole",7.08813,6.70413,7.16493,2.15351e+08,hypothesis sample,0.0329143,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K3 whole",39.8684,38.398,40.3814,2.15351e+08,hypothesis sample,0.185132,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","L live lists",0.03584,0.034816,0.049152,262144,hypothesis,0.136719,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K1 samples, atomicAdd",1.12435,1.08954,1.24928,4.23828e+07,hypothesis sample,0.0265285,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K2 samples, owner",2.10534,2.09613,2.12582,4.23828e+07,hypothesis sample,0.0496745,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","shells, owner walk",0.084992,0.083968,0.08704,52576,image sample,1.61656,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K1 whole",1.22266,1.17658,1.24826,4.23828e+07,hypothesis sample,0.0288479,482,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K2 whole",2.19034,2.18112,2.20992,4.23828e+07,hypothesis sample,0.0516798,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","L live lists",0.03584,0.034816,0.04608,262144,hypothesis,0.136719,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K1 samples, atomicAdd",1.13766,1.09056,1.25952,4.23828e+07,hypothesis sample,0.0268426,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K2 samples, owner",2.11354,2.09613,2.13299,4.23828e+07,hypothesis sample,0.0498677,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","shells, owner walk",0.125952,0.123904,0.132096,52576,image sample,2.39562,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K1 whole",1.23597,1.21651,1.29024,4.23828e+07,hypothesis sample,0.029162,53,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K2 whole",2.2313,2.22618,2.25894,4.23828e+07,hypothesis sample,0.0526462,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","L live lists",0.021504,0.019456,0.03072,32768,hypothesis,0.65625,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K1 samples, atomicAdd",3.64544,3.51232,4.18509,2.15351e+08,hypothesis sample,0.0169279,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K2 samples, owner",6.87002,6.2505,7.28166,2.15351e+08,hypothesis sample,0.0319014,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","shells, owner walk",0.093184,0.088064,0.095232,52576,image sample,1.77237,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K1 whole",3.6608,3.54406,4.00179,2.15351e+08,hypothesis sample,0.0169992,525,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K2 whole",7.0144,6.5792,7.14957,2.15351e+08,hypothesis sample,0.0325719,0,-1
```
