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
- Commit: 00f63d9d9 (with local changes)
- Host: Linux 6.1.0-58-amd64 x86_64
- The sweep took: 545 s

## Tensor-core units

- tf32: built, and a small product is right
- f64: built, and a small product is right

## Check

<details><summary>check: passed</summary>


#### check: n=32 N=64 box c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.008 | 0.008 | 1.00 | 0.8322 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.028 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 18.77 | hypothesis |  |  |
| P power | 0.024 | 0.024 | 1.00 | 0.4586 | pair sample |  |  |
| P power K/4 | 0.012 | 0.012 | 1.00 | 0.2393 | pair sample | 0 | 0.519 |
| P power K/16 | 0.009 | 0.009 | 1.00 | 0.1794 | pair sample | 0 | 0.58 |
| P power K/64 | 0.012 | 0.012 | 1.00 | 0.2393 | pair sample | 0 | 0.58 |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.2782 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 8.533 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.638 | row sample |  |  |
| M2 cores 8x128 | 0.032 | 0.032 | 1.00 | 2.06 | hypothesis sample | 0 | 0.629 |
| M2 cores 8x128, Q p in scratch | 0.031 | 0.031 | 1.00 | 1.994 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 8x128 | 0.029 | 0.029 | 1.00 | 1.861 | hypothesis sample | 0 | 2.87 |
| M3 3xTF32 8x128, Q p in scratch | 0.028 | 0.028 | 1.00 | 1.794 | hypothesis sample | 0 | 2.87 |
| M3 TF32 8x128 | 0.025 | 0.025 | 1.00 | 1.595 | hypothesis sample | 0 | 861 |
| M3 TF32 8x128, Q p in scratch | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample | 0 | 861 |
| M2 cores 32x128 | 0.057 | 0.057 | 1.00 | 3.722 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 32x128 | 0.068 | 0.068 | 1.00 | 4.438 | hypothesis sample | 0 | 2.87 |
| M3 TF32 32x128 | 0.048 | 0.048 | 1.00 | 3.124 | hypothesis sample | 0 | 861 |
| M2 cores 64x128 | 0.111 | 0.111 | 1.00 | 7.178 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 64x128 | 0.133 | 0.133 | 1.00 | 8.64 | hypothesis sample | 0 | 2.87 |
| M3 TF32 64x128 | 0.094 | 0.094 | 1.00 | 6.098 | hypothesis sample | 0 | 861 |
| M2 cores 128x64 | 0.117 | 0.117 | 1.00 | 7.576 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 128x64 | 0.142 | 0.142 | 1.00 | 9.238 | hypothesis sample | 0 | 2.87 |
| M3 TF32 128x64 | 0.102 | 0.102 | 1.00 | 6.642 | hypothesis sample | 0 | 861 |
| M2 cores 256x64 | 0.162 | 0.162 | 1.00 | 10.48 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 256x64 | 0.177 | 0.177 | 1.00 | 11.5 | hypothesis sample | 0 | 2.87 |
| M3 TF32 256x64 | 0.109 | 0.109 | 1.00 | 7.045 | hypothesis sample | 0 | 861 |
| M2 cores 8x128 K/4 parts | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 8x128 K/4 parts | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 0.771 |
| M3 TF32 8x128 K/4 parts | 0.011 | 0.011 | 1.00 | 0.731 | hypothesis sample | 0 | 859 |
| M2 cores 32x128 K/4 parts | 0.020 | 0.020 | 1.00 | 1.329 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 32x128 K/4 parts | 0.033 | 0.033 | 1.00 | 2.127 | hypothesis sample | 0 | 0.771 |
| M3 TF32 32x128 K/4 parts | 0.028 | 0.028 | 1.00 | 1.794 | hypothesis sample | 0 | 859 |
| M2 cores 64x128 K/4 parts | 0.046 | 0.046 | 1.00 | 2.991 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 64x128 K/4 parts | 0.069 | 0.069 | 1.00 | 4.453 | hypothesis sample | 0 | 0.771 |
| M3 TF32 64x128 K/4 parts | 0.059 | 0.059 | 1.00 | 3.848 | hypothesis sample | 0 | 859 |
| M2 cores 128x64 K/4 parts | 0.047 | 0.047 | 1.00 | 3.057 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 128x64 K/4 parts | 0.071 | 0.071 | 1.00 | 4.586 | hypothesis sample | 0 | 0.771 |
| M3 TF32 128x64 K/4 parts | 0.060 | 0.060 | 1.00 | 3.921 | hypothesis sample | 0 | 859 |
| M2 cores 256x64 K/4 parts | 0.056 | 0.056 | 1.00 | 3.655 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 256x64 K/4 parts | 0.080 | 0.080 | 1.00 | 5.175 | hypothesis sample | 0 | 0.771 |
| M3 TF32 256x64 K/4 parts | 0.062 | 0.062 | 1.00 | 4.054 | hypothesis sample | 0 | 859 |
| M2 cores K/4 atomicAdd | 0.015 | 0.015 | 1.00 | 0.9844 | hypothesis sample | 4 | 0.522 |
| M3 3xTF32 K/4 atomicAdd | 0.013 | 0.013 | 1.00 | 0.8411 | hypothesis sample | 0 | 0.771 |
| M2 cores 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5794 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5877 | hypothesis sample | 0 | 0.511 |
| M3 TF32 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5919 | hypothesis sample | 0 | 859 |
| M2 cores 32x128 K/16 parts | 0.016 | 0.016 | 1.00 | 1.065 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 32x128 K/16 parts | 0.026 | 0.026 | 1.00 | 1.661 | hypothesis sample | 0 | 0.511 |
| M3 TF32 32x128 K/16 parts | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample | 0 | 859 |
| M2 cores 64x128 K/16 parts | 0.045 | 0.045 | 1.00 | 2.924 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 64x128 K/16 parts | 0.078 | 0.078 | 1.00 | 5.04 | hypothesis sample | 0 | 0.511 |
| M3 TF32 64x128 K/16 parts | 0.051 | 0.051 | 1.00 | 3.317 | hypothesis sample | 0 | 859 |
| M2 cores 128x64 K/16 parts | 0.049 | 0.049 | 1.00 | 3.19 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 128x64 K/16 parts | 0.079 | 0.079 | 1.00 | 5.105 | hypothesis sample | 0 | 0.511 |
| M3 TF32 128x64 K/16 parts | 0.052 | 0.052 | 1.00 | 3.389 | hypothesis sample | 0 | 859 |
| M2 cores 256x64 K/16 parts | 0.069 | 0.069 | 1.00 | 4.453 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 256x64 K/16 parts | 0.110 | 0.110 | 1.00 | 7.111 | hypothesis sample | 0 | 0.511 |
| M3 TF32 256x64 K/16 parts | 0.102 | 0.102 | 1.00 | 6.646 | hypothesis sample | 0 | 859 |
| M2 cores K/16 atomicAdd | 0.011 | 0.011 | 1.00 | 0.731 | hypothesis sample | 2 | 0.522 |
| M3 3xTF32 K/16 atomicAdd | 0.011 | 0.011 | 1.00 | 0.731 | hypothesis sample | 4 | 0.51 |
| M2 cores 8x128 K/64 parts | 0.014 | 0.014 | 1.00 | 0.9304 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 8x128 K/64 parts | 0.016 | 0.016 | 1.00 | 1.063 | hypothesis sample | 0 | 0.504 |
| M3 TF32 8x128 K/64 parts | 0.016 | 0.016 | 1.00 | 1.053 | hypothesis sample | 0 | 859 |
| M2 cores 32x128 K/64 parts | 0.032 | 0.032 | 1.00 | 2.06 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 32x128 K/64 parts | 0.059 | 0.059 | 1.00 | 3.855 | hypothesis sample | 0 | 0.504 |
| M3 TF32 32x128 K/64 parts | 0.045 | 0.045 | 1.00 | 2.924 | hypothesis sample | 0 | 859 |
| M2 cores 64x128 K/64 parts | 0.082 | 0.082 | 1.00 | 5.317 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 64x128 K/64 parts | 0.157 | 0.157 | 1.00 | 10.17 | hypothesis sample | 0 | 0.504 |
| M3 TF32 64x128 K/64 parts | 0.110 | 0.110 | 1.00 | 7.111 | hypothesis sample | 0 | 859 |
| M2 cores 128x64 K/64 parts | 0.083 | 0.083 | 1.00 | 5.383 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 128x64 K/64 parts | 0.159 | 0.159 | 1.00 | 10.3 | hypothesis sample | 0 | 0.504 |
| M3 TF32 128x64 K/64 parts | 0.114 | 0.114 | 1.00 | 7.367 | hypothesis sample | 0 | 859 |
| M2 cores 256x64 K/64 parts | 0.141 | 0.141 | 1.00 | 9.153 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 256x64 K/64 parts | 0.296 | 0.296 | 1.00 | 19.21 | hypothesis sample | 0 | 0.504 |
| M3 TF32 256x64 K/64 parts | 0.280 | 0.280 | 1.00 | 18.14 | hypothesis sample | 0 | 859 |
| M2 cores K/64 atomicAdd | 0.015 | 0.015 | 1.00 | 0.9969 | hypothesis sample | 7 | 0.522 |
| M3 3xTF32 K/64 atomicAdd | 0.018 | 0.018 | 1.00 | 1.196 | hypothesis sample | 9 | 0.395 |
| M2 cores K/3 parts | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 0.522 |
| M2 cores K/3 atomicAdd | 0.015 | 0.015 | 1.00 | 0.9886 | hypothesis sample | 0 | 0.522 |
| M2 cores per 32 then double | 0.040 | 0.040 | 1.00 | 2.592 | hypothesis sample | 0 | 0.522 |
| M2 cores, double products | 0.614 | 0.614 | 1.00 | 39.88 | hypothesis sample | 0 | 0.522 |
| M3 TF32 K/3 parts | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 859 |
| M3 3xTF32 K/3 parts | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 1.13 |
| M3 3xTF32 per 32 then double | 0.048 | 0.048 | 1.00 | 3.111 | hypothesis sample | 0 | 0.511 |
| M1 fused | 0.105 | 0.105 | 1.00 | 6.845 | hypothesis sample | 0 | 6.6 |
| M1t fused, tables | 0.090 | 0.090 | 1.00 | 5.848 | hypothesis sample | 0 | 0.265 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.05 ms (E 16 %); M3 3xTF32 0.05 ms (E 16 %); M3 TF32 0.05 ms (E 16 %); M1 fused + L + F 0.12 ms; M1t fused, tables + L + F 0.11 ms;

#### check: n=32 N=64 box c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.011 | 0.011 | 1.00 | 18.45 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.5898 | hypothesis sample |  |  |
| K2 samples, owner | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample |  |  |
| shells, owner walk | 0.029 | 0.029 | 1.00 | 22.26 | image sample |  |  |
| K1 whole | 0.036 | 0.036 | 1.00 | 2.326 | hypothesis sample | 33 | 0.449 |
| K2 whole | 0.040 | 0.040 | 1.00 | 2.592 | hypothesis sample | 0 | 0.608 |

#### check: n=32 N=64 box c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.5919 | hypothesis sample |  |  |
| K2 samples, owner | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample |  |  |
| shells, owner walk | 0.031 | 0.031 | 1.00 | 23.93 | image sample |  |  |
| K1 whole | 0.038 | 0.038 | 1.00 | 2.459 | hypothesis sample | 12 | 0.446 |
| K2 whole | 0.043 | 0.043 | 1.00 | 2.777 | hypothesis sample | 0 | 0.411 |

#### check: n=32 N=64 linear c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.008 | 0.008 | 1.00 | 0.8614 | slice sample |  |  |
| E coarse | 0.008 | 0.008 | 1.00 | 0.8322 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.093 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 18.77 | hypothesis |  |  |
| P power | 0.024 | 0.024 | 1.00 | 0.4723 | pair sample |  |  |
| P power K/4 | 0.012 | 0.012 | 1.00 | 0.2393 | pair sample | 0 | 0.595 |
| P power K/16 | 0.009 | 0.009 | 1.00 | 0.1794 | pair sample | 0 | 0.539 |
| P power K/64 | 0.012 | 0.012 | 1.00 | 0.2393 | pair sample | 0 | 0.595 |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.2782 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 6.827 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.6679 | row sample |  |  |
| M2 cores 8x128 | 0.031 | 0.031 | 1.00 | 1.994 | hypothesis sample | 0 | 0.534 |
| M2 cores 8x128, Q p in scratch | 0.031 | 0.031 | 1.00 | 1.983 | hypothesis sample | 0 | 0.534 |
| M3 3xTF32 8x128 | 0.029 | 0.029 | 1.00 | 1.853 | hypothesis sample | 0 | 3.22 |
| M3 3xTF32 8x128, Q p in scratch | 0.027 | 0.027 | 1.00 | 1.78 | hypothesis sample | 0 | 3.22 |
| M3 TF32 8x128 | 0.024 | 0.024 | 1.00 | 1.58 | hypothesis sample | 0 | 632 |
| M3 TF32 8x128, Q p in scratch | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample | 0 | 632 |
| M2 cores 32x128 | 0.057 | 0.057 | 1.00 | 3.722 | hypothesis sample | 0 | 0.534 |
| M3 3xTF32 32x128 | 0.069 | 0.069 | 1.00 | 4.449 | hypothesis sample | 0 | 3.22 |
| M3 TF32 32x128 | 0.049 | 0.049 | 1.00 | 3.188 | hypothesis sample | 0 | 632 |
| M2 cores 64x128 | 0.111 | 0.111 | 1.00 | 7.178 | hypothesis sample | 0 | 0.534 |
| M3 3xTF32 64x128 | 0.133 | 0.133 | 1.00 | 8.64 | hypothesis sample | 0 | 3.22 |
| M3 TF32 64x128 | 0.093 | 0.093 | 1.00 | 6.048 | hypothesis sample | 0 | 632 |
| M2 cores 128x64 | 0.117 | 0.117 | 1.00 | 7.576 | hypothesis sample | 0 | 0.534 |
| M3 3xTF32 128x64 | 0.141 | 0.141 | 1.00 | 9.171 | hypothesis sample | 0 | 3.22 |
| M3 TF32 128x64 | 0.103 | 0.103 | 1.00 | 6.698 | hypothesis sample | 0 | 632 |
| M2 cores 256x64 | 0.163 | 0.163 | 1.00 | 10.55 | hypothesis sample | 0 | 0.534 |
| M3 3xTF32 256x64 | 0.178 | 0.178 | 1.00 | 11.56 | hypothesis sample | 0 | 3.22 |
| M3 TF32 256x64 | 0.109 | 0.109 | 1.00 | 7.045 | hypothesis sample | 0 | 632 |
| M2 cores 8x128 K/4 parts | 0.012 | 0.012 | 1.00 | 0.785 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 8x128 K/4 parts | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 0.796 |
| M3 TF32 8x128 K/4 parts | 0.011 | 0.011 | 1.00 | 0.731 | hypothesis sample | 0 | 631 |
| M2 cores 32x128 K/4 parts | 0.020 | 0.020 | 1.00 | 1.325 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 32x128 K/4 parts | 0.033 | 0.033 | 1.00 | 2.125 | hypothesis sample | 0 | 0.796 |
| M3 TF32 32x128 K/4 parts | 0.027 | 0.027 | 1.00 | 1.747 | hypothesis sample | 0 | 631 |
| M2 cores 64x128 K/4 parts | 0.045 | 0.045 | 1.00 | 2.924 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 64x128 K/4 parts | 0.069 | 0.069 | 1.00 | 4.453 | hypothesis sample | 0 | 0.796 |
| M3 TF32 64x128 K/4 parts | 0.059 | 0.059 | 1.00 | 3.84 | hypothesis sample | 0 | 631 |
| M2 cores 128x64 K/4 parts | 0.047 | 0.047 | 1.00 | 3.057 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 128x64 K/4 parts | 0.071 | 0.071 | 1.00 | 4.586 | hypothesis sample | 0 | 0.796 |
| M3 TF32 128x64 K/4 parts | 0.060 | 0.060 | 1.00 | 3.921 | hypothesis sample | 0 | 631 |
| M2 cores 256x64 K/4 parts | 0.057 | 0.057 | 1.00 | 3.711 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 256x64 K/4 parts | 0.080 | 0.080 | 1.00 | 5.178 | hypothesis sample | 0 | 0.796 |
| M3 TF32 256x64 K/4 parts | 0.063 | 0.063 | 1.00 | 4.069 | hypothesis sample | 0 | 631 |
| M2 cores K/4 atomicAdd | 0.013 | 0.013 | 1.00 | 0.8453 | hypothesis sample | 0 | 0.374 |
| M3 3xTF32 K/4 atomicAdd | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 1 | 0.796 |
| M2 cores 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample | 0 | 0.285 |
| M3 TF32 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample | 0 | 631 |
| M2 cores 32x128 K/16 parts | 0.016 | 0.016 | 1.00 | 1.063 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 32x128 K/16 parts | 0.026 | 0.026 | 1.00 | 1.661 | hypothesis sample | 0 | 0.285 |
| M3 TF32 32x128 K/16 parts | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample | 0 | 631 |
| M2 cores 64x128 K/16 parts | 0.045 | 0.045 | 1.00 | 2.939 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 64x128 K/16 parts | 0.077 | 0.077 | 1.00 | 5.028 | hypothesis sample | 0 | 0.285 |
| M3 TF32 64x128 K/16 parts | 0.051 | 0.051 | 1.00 | 3.319 | hypothesis sample | 0 | 631 |
| M2 cores 128x64 K/16 parts | 0.050 | 0.050 | 1.00 | 3.248 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 128x64 K/16 parts | 0.080 | 0.080 | 1.00 | 5.175 | hypothesis sample | 0 | 0.285 |
| M3 TF32 128x64 K/16 parts | 0.054 | 0.054 | 1.00 | 3.522 | hypothesis sample | 0 | 631 |
| M2 cores 256x64 K/16 parts | 0.069 | 0.069 | 1.00 | 4.453 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 256x64 K/16 parts | 0.115 | 0.115 | 1.00 | 7.443 | hypothesis sample | 0 | 0.285 |
| M3 TF32 256x64 K/16 parts | 0.101 | 0.101 | 1.00 | 6.579 | hypothesis sample | 0 | 631 |
| M2 cores K/16 atomicAdd | 0.011 | 0.011 | 1.00 | 0.731 | hypothesis sample | 4 | 0.321 |
| M3 3xTF32 K/16 atomicAdd | 0.011 | 0.011 | 1.00 | 0.731 | hypothesis sample | 7 | 0.285 |
| M2 cores 8x128 K/64 parts | 0.014 | 0.014 | 1.00 | 0.9221 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 8x128 K/64 parts | 0.016 | 0.016 | 1.00 | 1.063 | hypothesis sample | 0 | 0.207 |
| M3 TF32 8x128 K/64 parts | 0.016 | 0.016 | 1.00 | 1.007 | hypothesis sample | 0 | 631 |
| M2 cores 32x128 K/64 parts | 0.034 | 0.034 | 1.00 | 2.185 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 32x128 K/64 parts | 0.058 | 0.058 | 1.00 | 3.788 | hypothesis sample | 0 | 0.207 |
| M3 TF32 32x128 K/64 parts | 0.046 | 0.046 | 1.00 | 2.984 | hypothesis sample | 0 | 631 |
| M2 cores 64x128 K/64 parts | 0.081 | 0.081 | 1.00 | 5.261 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 64x128 K/64 parts | 0.156 | 0.156 | 1.00 | 10.1 | hypothesis sample | 0 | 0.207 |
| M3 TF32 64x128 K/64 parts | 0.110 | 0.110 | 1.00 | 7.109 | hypothesis sample | 0 | 631 |
| M2 cores 128x64 K/64 parts | 0.083 | 0.083 | 1.00 | 5.383 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 128x64 K/64 parts | 0.159 | 0.159 | 1.00 | 10.3 | hypothesis sample | 0 | 0.207 |
| M3 TF32 128x64 K/64 parts | 0.111 | 0.111 | 1.00 | 7.227 | hypothesis sample | 0 | 631 |
| M2 cores 256x64 K/64 parts | 0.141 | 0.141 | 1.00 | 9.171 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 256x64 K/64 parts | 0.293 | 0.293 | 1.00 | 19.01 | hypothesis sample | 0 | 0.207 |
| M3 TF32 256x64 K/64 parts | 0.279 | 0.279 | 1.00 | 18.08 | hypothesis sample | 0 | 631 |
| M2 cores K/64 atomicAdd | 0.015 | 0.015 | 1.00 | 0.9969 | hypothesis sample | 9 | 0.285 |
| M3 3xTF32 K/64 atomicAdd | 0.018 | 0.018 | 1.00 | 1.196 | hypothesis sample | 7 | 0.285 |
| M2 cores K/3 parts | 0.014 | 0.014 | 1.00 | 0.8827 | hypothesis sample | 0 | 0.438 |
| M2 cores K/3 atomicAdd | 0.014 | 0.014 | 1.00 | 0.9304 | hypothesis sample | 3 | 0.376 |
| M2 cores per 32 then double | 0.040 | 0.040 | 1.00 | 2.592 | hypothesis sample | 0 | 0.321 |
| M2 cores, double products | 0.614 | 0.614 | 1.00 | 39.88 | hypothesis sample | 0 | 0.275 |
| M3 TF32 K/3 parts | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 632 |
| M3 3xTF32 K/3 parts | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 1.31 |
| M3 3xTF32 per 32 then double | 0.047 | 0.047 | 1.00 | 3.057 | hypothesis sample | 0 | 0.31 |
| M1 fused | 0.113 | 0.113 | 1.00 | 7.31 | hypothesis sample | 0 | 9.62 |
| M1t fused, tables | 0.102 | 0.102 | 1.00 | 6.594 | hypothesis sample | 0 | 0.189 |
| M1 fused, coarse | 0.099 | 0.099 | 1.00 | 6.438 | hypothesis sample | 0 | 6.39e+03 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.05 ms (E 17 %); M3 3xTF32 0.05 ms (E 17 %); M3 TF32 0.05 ms (E 17 %); with E coarse and M3 3xTF32 0.05 ms (E 17 %); M1 fused + L + F 0.13 ms; M1t fused, tables + L + F 0.12 ms;

#### check: n=32 N=64 linear c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.008 | 0.008 | 1.00 | 0.5317 | hypothesis sample |  |  |
| K2 samples, owner | 0.013 | 0.013 | 1.00 | 0.8619 | hypothesis sample |  |  |
| shells, owner walk | 0.029 | 0.029 | 1.00 | 22.31 | image sample |  |  |
| K1 whole | 0.036 | 0.036 | 1.00 | 2.326 | hypothesis sample | 33 | 0.886 |
| K2 whole | 0.040 | 0.040 | 1.00 | 2.592 | hypothesis sample | 0 | 0.511 |

#### check: n=32 N=64 linear c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample |  |  |
| K2 samples, owner | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample |  |  |
| shells, owner walk | 0.031 | 0.031 | 1.00 | 23.93 | image sample |  |  |
| K1 whole | 0.038 | 0.038 | 1.00 | 2.459 | hypothesis sample | 12 | 0.469 |
| K2 whole | 0.043 | 0.043 | 1.00 | 2.787 | hypothesis sample | 0 | 0.565 |

#### check: n=32 N=64 kb1.5 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.016 | 0.016 | 1.00 | 1.658 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.093 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 18.77 | hypothesis |  |  |
| P power | 0.025 | 0.025 | 1.00 | 0.4785 | pair sample |  |  |
| P power K/4 | 0.012 | 0.012 | 1.00 | 0.2393 | pair sample | 0 | 0.616 |
| P power K/16 | 0.009 | 0.009 | 1.00 | 0.1794 | pair sample | 0 | 0.735 |
| P power K/64 | 0.012 | 0.012 | 1.00 | 0.2393 | pair sample | 0 | 0.735 |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.2226 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 6.827 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.5882 | row sample |  |  |
| M2 cores 8x128 | 0.032 | 0.032 | 1.00 | 2.06 | hypothesis sample | 0 | 0.72 |
| M2 cores 8x128, Q p in scratch | 0.031 | 0.031 | 1.00 | 1.994 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 8x128 | 0.029 | 0.029 | 1.00 | 1.861 | hypothesis sample | 0 | 3.31 |
| M3 3xTF32 8x128, Q p in scratch | 0.027 | 0.027 | 1.00 | 1.728 | hypothesis sample | 0 | 3.31 |
| M3 TF32 8x128 | 0.025 | 0.025 | 1.00 | 1.595 | hypothesis sample | 0 | 583 |
| M3 TF32 8x128, Q p in scratch | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample | 0 | 583 |
| M2 cores 32x128 | 0.057 | 0.057 | 1.00 | 3.722 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 32x128 | 0.069 | 0.069 | 1.00 | 4.453 | hypothesis sample | 0 | 3.31 |
| M3 TF32 32x128 | 0.049 | 0.049 | 1.00 | 3.19 | hypothesis sample | 0 | 583 |
| M2 cores 64x128 | 0.111 | 0.111 | 1.00 | 7.178 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 64x128 | 0.133 | 0.133 | 1.00 | 8.642 | hypothesis sample | 0 | 3.31 |
| M3 TF32 64x128 | 0.094 | 0.094 | 1.00 | 6.112 | hypothesis sample | 0 | 583 |
| M2 cores 128x64 | 0.119 | 0.119 | 1.00 | 7.709 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 128x64 | 0.141 | 0.141 | 1.00 | 9.173 | hypothesis sample | 0 | 3.31 |
| M3 TF32 128x64 | 0.103 | 0.103 | 1.00 | 6.698 | hypothesis sample | 0 | 583 |
| M2 cores 256x64 | 0.162 | 0.162 | 1.00 | 10.5 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 256x64 | 0.177 | 0.177 | 1.00 | 11.5 | hypothesis sample | 0 | 3.31 |
| M3 TF32 256x64 | 0.109 | 0.109 | 1.00 | 7.045 | hypothesis sample | 0 | 583 |
| M2 cores 8x128 K/4 parts | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 8x128 K/4 parts | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 1.19 |
| M3 TF32 8x128 K/4 parts | 0.011 | 0.011 | 1.00 | 0.731 | hypothesis sample | 0 | 581 |
| M2 cores 32x128 K/4 parts | 0.020 | 0.020 | 1.00 | 1.329 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 32x128 K/4 parts | 0.033 | 0.033 | 1.00 | 2.127 | hypothesis sample | 0 | 1.19 |
| M3 TF32 32x128 K/4 parts | 0.028 | 0.028 | 1.00 | 1.794 | hypothesis sample | 0 | 581 |
| M2 cores 64x128 K/4 parts | 0.047 | 0.047 | 1.00 | 3.057 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 64x128 K/4 parts | 0.068 | 0.068 | 1.00 | 4.434 | hypothesis sample | 0 | 1.19 |
| M3 TF32 64x128 K/4 parts | 0.058 | 0.058 | 1.00 | 3.788 | hypothesis sample | 0 | 581 |
| M2 cores 128x64 K/4 parts | 0.047 | 0.047 | 1.00 | 3.057 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 128x64 K/4 parts | 0.071 | 0.071 | 1.00 | 4.586 | hypothesis sample | 0 | 1.19 |
| M3 TF32 128x64 K/4 parts | 0.061 | 0.061 | 1.00 | 3.988 | hypothesis sample | 0 | 581 |
| M2 cores 256x64 K/4 parts | 0.057 | 0.057 | 1.00 | 3.722 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 256x64 K/4 parts | 0.079 | 0.079 | 1.00 | 5.117 | hypothesis sample | 0 | 1.19 |
| M3 TF32 256x64 K/4 parts | 0.063 | 0.063 | 1.00 | 4.12 | hypothesis sample | 0 | 581 |
| M2 cores K/4 atomicAdd | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 1 | 0.581 |
| M3 3xTF32 K/4 atomicAdd | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 1.19 |
| M2 cores 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5753 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5961 | hypothesis sample | 0 | 0.503 |
| M3 TF32 8x128 K/16 parts | 0.008 | 0.008 | 1.00 | 0.5317 | hypothesis sample | 0 | 581 |
| M2 cores 32x128 K/16 parts | 0.016 | 0.016 | 1.00 | 1.063 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 32x128 K/16 parts | 0.026 | 0.026 | 1.00 | 1.661 | hypothesis sample | 0 | 0.503 |
| M3 TF32 32x128 K/16 parts | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample | 0 | 581 |
| M2 cores 64x128 K/16 parts | 0.046 | 0.046 | 1.00 | 2.97 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 64x128 K/16 parts | 0.078 | 0.078 | 1.00 | 5.051 | hypothesis sample | 0 | 0.503 |
| M3 TF32 64x128 K/16 parts | 0.051 | 0.051 | 1.00 | 3.302 | hypothesis sample | 0 | 581 |
| M2 cores 128x64 K/16 parts | 0.047 | 0.047 | 1.00 | 3.049 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 128x64 K/16 parts | 0.079 | 0.079 | 1.00 | 5.117 | hypothesis sample | 0 | 0.503 |
| M3 TF32 128x64 K/16 parts | 0.053 | 0.053 | 1.00 | 3.456 | hypothesis sample | 0 | 581 |
| M2 cores 256x64 K/16 parts | 0.069 | 0.069 | 1.00 | 4.453 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 256x64 K/16 parts | 0.116 | 0.116 | 1.00 | 7.51 | hypothesis sample | 0 | 0.503 |
| M3 TF32 256x64 K/16 parts | 0.100 | 0.100 | 1.00 | 6.494 | hypothesis sample | 0 | 581 |
| M2 cores K/16 atomicAdd | 0.010 | 0.010 | 1.00 | 0.6521 | hypothesis sample | 8 | 0.464 |
| M3 3xTF32 K/16 atomicAdd | 0.011 | 0.011 | 1.00 | 0.731 | hypothesis sample | 6 | 0.503 |
| M2 cores 8x128 K/64 parts | 0.014 | 0.014 | 1.00 | 0.9304 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 8x128 K/64 parts | 0.017 | 0.017 | 1.00 | 1.13 | hypothesis sample | 0 | 0.486 |
| M3 TF32 8x128 K/64 parts | 0.016 | 0.016 | 1.00 | 1.043 | hypothesis sample | 0 | 581 |
| M2 cores 32x128 K/64 parts | 0.031 | 0.031 | 1.00 | 1.994 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 32x128 K/64 parts | 0.059 | 0.059 | 1.00 | 3.85 | hypothesis sample | 0 | 0.486 |
| M3 TF32 32x128 K/64 parts | 0.045 | 0.045 | 1.00 | 2.924 | hypothesis sample | 0 | 581 |
| M2 cores 64x128 K/64 parts | 0.082 | 0.082 | 1.00 | 5.317 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 64x128 K/64 parts | 0.156 | 0.156 | 1.00 | 10.1 | hypothesis sample | 0 | 0.486 |
| M3 TF32 64x128 K/64 parts | 0.111 | 0.111 | 1.00 | 7.178 | hypothesis sample | 0 | 581 |
| M2 cores 128x64 K/64 parts | 0.083 | 0.083 | 1.00 | 5.383 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 128x64 K/64 parts | 0.159 | 0.159 | 1.00 | 10.29 | hypothesis sample | 0 | 0.486 |
| M3 TF32 128x64 K/64 parts | 0.113 | 0.113 | 1.00 | 7.31 | hypothesis sample | 0 | 581 |
| M2 cores 256x64 K/64 parts | 0.141 | 0.141 | 1.00 | 9.171 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 256x64 K/64 parts | 0.285 | 0.285 | 1.00 | 18.48 | hypothesis sample | 0 | 0.486 |
| M3 TF32 256x64 K/64 parts | 0.279 | 0.279 | 1.00 | 18.08 | hypothesis sample | 0 | 581 |
| M2 cores K/64 atomicAdd | 0.015 | 0.015 | 1.00 | 0.9927 | hypothesis sample | 11 | 0.545 |
| M3 3xTF32 K/64 atomicAdd | 0.019 | 0.019 | 1.00 | 1.261 | hypothesis sample | 5 | 0.486 |
| M2 cores K/3 parts | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 0.486 |
| M2 cores K/3 atomicAdd | 0.015 | 0.015 | 1.00 | 0.9803 | hypothesis sample | 3 | 0.486 |
| M2 cores per 32 then double | 0.040 | 0.040 | 1.00 | 2.592 | hypothesis sample | 0 | 0.465 |
| M2 cores, double products | 0.614 | 0.614 | 1.00 | 39.88 | hypothesis sample | 0 | 0.428 |
| M3 TF32 K/3 parts | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 582 |
| M3 3xTF32 K/3 parts | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 1.42 |
| M3 3xTF32 per 32 then double | 0.047 | 0.047 | 1.00 | 3.057 | hypothesis sample | 0 | 0.503 |
| M1 fused | 0.238 | 0.238 | 1.00 | 15.42 | hypothesis sample | 0 | 6.02 |
| M1t fused, tables | 0.169 | 0.169 | 1.00 | 10.97 | hypothesis sample | 0 | 0.464 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.06 ms (E 29 %); M3 3xTF32 0.06 ms (E 29 %); M3 TF32 0.06 ms (E 29 %); M1 fused + L + F 0.25 ms; M1t fused, tables + L + F 0.18 ms;

#### check: n=32 N=64 kb1.5 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.9076 | hypothesis sample |  |  |
| shells, owner walk | 0.028 | 0.028 | 1.00 | 22.11 | image sample |  |  |
| K1 whole | 0.036 | 0.036 | 1.00 | 2.326 | hypothesis sample | 42 | 0.731 |
| K2 whole | 0.040 | 0.040 | 1.00 | 2.592 | hypothesis sample | 0 | 0.615 |

#### check: n=32 N=64 kb1.5 c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.011 | 0.011 | 1.00 | 18.4 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample |  |  |
| K2 samples, owner | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample |  |  |
| shells, owner walk | 0.031 | 0.031 | 1.00 | 23.93 | image sample |  |  |
| K1 whole | 0.038 | 0.038 | 1.00 | 2.459 | hypothesis sample | 7 | 0.392 |
| K2 whole | 0.043 | 0.043 | 1.00 | 2.777 | hypothesis sample | 0 | 0.392 |

#### check: n=32 N=64 kb2 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.026 | 0.026 | 1.00 | 2.601 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.00 | 1.794 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 18.67 | hypothesis |  |  |
| P power | 0.026 | 0.026 | 1.00 | 0.5153 | pair sample |  |  |
| P power K/4 | 0.012 | 0.012 | 1.00 | 0.2393 | pair sample | 0 | 0.479 |
| P power K/16 | 0.009 | 0.009 | 1.00 | 0.1794 | pair sample | 0 | 0.662 |
| P power K/64 | 0.012 | 0.012 | 1.00 | 0.2393 | pair sample | 0 | 0.57 |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.2226 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 8.16 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.638 | row sample |  |  |
| M2 cores 8x128 | 0.032 | 0.032 | 1.00 | 2.06 | hypothesis sample | 0 | 0.589 |
| M2 cores 8x128, Q p in scratch | 0.030 | 0.030 | 1.00 | 1.927 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 8x128 | 0.028 | 0.028 | 1.00 | 1.844 | hypothesis sample | 0 | 3.71 |
| M3 3xTF32 8x128, Q p in scratch | 0.028 | 0.028 | 1.00 | 1.794 | hypothesis sample | 0 | 3.71 |
| M3 TF32 8x128 | 0.025 | 0.025 | 1.00 | 1.595 | hypothesis sample | 0 | 671 |
| M3 TF32 8x128, Q p in scratch | 0.023 | 0.023 | 1.00 | 1.462 | hypothesis sample | 0 | 671 |
| M2 cores 32x128 | 0.058 | 0.058 | 1.00 | 3.788 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 32x128 | 0.069 | 0.069 | 1.00 | 4.507 | hypothesis sample | 0 | 3.71 |
| M3 TF32 32x128 | 0.049 | 0.049 | 1.00 | 3.19 | hypothesis sample | 0 | 671 |
| M2 cores 64x128 | 0.111 | 0.111 | 1.00 | 7.178 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 64x128 | 0.133 | 0.133 | 1.00 | 8.64 | hypothesis sample | 0 | 3.71 |
| M3 TF32 64x128 | 0.094 | 0.094 | 1.00 | 6.114 | hypothesis sample | 0 | 671 |
| M2 cores 128x64 | 0.117 | 0.117 | 1.00 | 7.576 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 128x64 | 0.141 | 0.141 | 1.00 | 9.171 | hypothesis sample | 0 | 3.71 |
| M3 TF32 128x64 | 0.101 | 0.101 | 1.00 | 6.579 | hypothesis sample | 0 | 671 |
| M2 cores 256x64 | 0.162 | 0.162 | 1.00 | 10.55 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 256x64 | 0.177 | 0.177 | 1.00 | 11.5 | hypothesis sample | 0 | 3.71 |
| M3 TF32 256x64 | 0.109 | 0.109 | 1.00 | 7.045 | hypothesis sample | 0 | 671 |
| M2 cores 8x128 K/4 parts | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 8x128 K/4 parts | 0.012 | 0.012 | 1.00 | 0.7975 | hypothesis sample | 0 | 1.22 |
| M3 TF32 8x128 K/4 parts | 0.011 | 0.011 | 1.00 | 0.731 | hypothesis sample | 0 | 669 |
| M2 cores 32x128 K/4 parts | 0.021 | 0.021 | 1.00 | 1.389 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 32x128 K/4 parts | 0.032 | 0.032 | 1.00 | 2.06 | hypothesis sample | 0 | 1.22 |
| M3 TF32 32x128 K/4 parts | 0.027 | 0.027 | 1.00 | 1.784 | hypothesis sample | 0 | 669 |
| M2 cores 64x128 K/4 parts | 0.045 | 0.045 | 1.00 | 2.924 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 64x128 K/4 parts | 0.069 | 0.069 | 1.00 | 4.453 | hypothesis sample | 0 | 1.22 |
| M3 TF32 64x128 K/4 parts | 0.058 | 0.058 | 1.00 | 3.788 | hypothesis sample | 0 | 669 |
| M2 cores 128x64 K/4 parts | 0.047 | 0.047 | 1.00 | 3.07 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 128x64 K/4 parts | 0.071 | 0.071 | 1.00 | 4.582 | hypothesis sample | 0 | 1.22 |
| M3 TF32 128x64 K/4 parts | 0.061 | 0.061 | 1.00 | 3.988 | hypothesis sample | 0 | 669 |
| M2 cores 256x64 K/4 parts | 0.056 | 0.056 | 1.00 | 3.657 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 256x64 K/4 parts | 0.080 | 0.080 | 1.00 | 5.178 | hypothesis sample | 0 | 1.22 |
| M3 TF32 256x64 K/4 parts | 0.063 | 0.063 | 1.00 | 4.12 | hypothesis sample | 0 | 669 |
| M2 cores K/4 atomicAdd | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 K/4 atomicAdd | 0.014 | 0.014 | 1.00 | 0.9138 | hypothesis sample | 0 | 1.22 |
| M2 cores 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample | 0 | 0.644 |
| M3 TF32 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample | 0 | 668 |
| M2 cores 32x128 K/16 parts | 0.016 | 0.016 | 1.00 | 1.063 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 32x128 K/16 parts | 0.026 | 0.026 | 1.00 | 1.661 | hypothesis sample | 0 | 0.644 |
| M3 TF32 32x128 K/16 parts | 0.024 | 0.024 | 1.00 | 1.533 | hypothesis sample | 0 | 668 |
| M2 cores 64x128 K/16 parts | 0.046 | 0.046 | 1.00 | 2.972 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 64x128 K/16 parts | 0.078 | 0.078 | 1.00 | 5.051 | hypothesis sample | 0 | 0.644 |
| M3 TF32 64x128 K/16 parts | 0.052 | 0.052 | 1.00 | 3.389 | hypothesis sample | 0 | 668 |
| M2 cores 128x64 K/16 parts | 0.047 | 0.047 | 1.00 | 3.057 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 128x64 K/16 parts | 0.081 | 0.081 | 1.00 | 5.25 | hypothesis sample | 0 | 0.644 |
| M3 TF32 128x64 K/16 parts | 0.052 | 0.052 | 1.00 | 3.389 | hypothesis sample | 0 | 668 |
| M2 cores 256x64 K/16 parts | 0.069 | 0.069 | 1.00 | 4.453 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 256x64 K/16 parts | 0.115 | 0.115 | 1.00 | 7.443 | hypothesis sample | 0 | 0.644 |
| M3 TF32 256x64 K/16 parts | 0.102 | 0.102 | 1.00 | 6.646 | hypothesis sample | 0 | 668 |
| M2 cores K/16 atomicAdd | 0.010 | 0.010 | 1.00 | 0.6646 | hypothesis sample | 3 | 0.589 |
| M3 3xTF32 K/16 atomicAdd | 0.011 | 0.011 | 1.00 | 0.731 | hypothesis sample | 5 | 0.644 |
| M2 cores 8x128 K/64 parts | 0.014 | 0.014 | 1.00 | 0.9304 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 8x128 K/64 parts | 0.016 | 0.016 | 1.00 | 1.063 | hypothesis sample | 0 | 0.644 |
| M3 TF32 8x128 K/64 parts | 0.016 | 0.016 | 1.00 | 1.047 | hypothesis sample | 0 | 668 |
| M2 cores 32x128 K/64 parts | 0.033 | 0.033 | 1.00 | 2.127 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 32x128 K/64 parts | 0.057 | 0.057 | 1.00 | 3.722 | hypothesis sample | 0 | 0.644 |
| M3 TF32 32x128 K/64 parts | 0.045 | 0.045 | 1.00 | 2.924 | hypothesis sample | 0 | 668 |
| M2 cores 64x128 K/64 parts | 0.081 | 0.081 | 1.00 | 5.244 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 64x128 K/64 parts | 0.156 | 0.156 | 1.00 | 10.15 | hypothesis sample | 0 | 0.644 |
| M3 TF32 64x128 K/64 parts | 0.109 | 0.109 | 1.00 | 7.045 | hypothesis sample | 0 | 668 |
| M2 cores 128x64 K/64 parts | 0.083 | 0.083 | 1.00 | 5.383 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 128x64 K/64 parts | 0.159 | 0.159 | 1.00 | 10.3 | hypothesis sample | 0 | 0.644 |
| M3 TF32 128x64 K/64 parts | 0.113 | 0.113 | 1.00 | 7.364 | hypothesis sample | 0 | 668 |
| M2 cores 256x64 K/64 parts | 0.141 | 0.141 | 1.00 | 9.171 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 256x64 K/64 parts | 0.290 | 0.290 | 1.00 | 18.81 | hypothesis sample | 0 | 0.644 |
| M3 TF32 256x64 K/64 parts | 0.280 | 0.280 | 1.00 | 18.2 | hypothesis sample | 0 | 668 |
| M2 cores K/64 atomicAdd | 0.016 | 0.016 | 1.00 | 1.063 | hypothesis sample | 4 | 0.644 |
| M3 3xTF32 K/64 atomicAdd | 0.018 | 0.018 | 1.00 | 1.196 | hypothesis sample | 5 | 0.644 |
| M2 cores K/3 parts | 0.014 | 0.014 | 1.00 | 0.9221 | hypothesis sample | 0 | 0.589 |
| M2 cores K/3 atomicAdd | 0.015 | 0.015 | 1.00 | 0.9969 | hypothesis sample | 2 | 0.589 |
| M2 cores per 32 then double | 0.040 | 0.040 | 1.00 | 2.592 | hypothesis sample | 0 | 0.589 |
| M2 cores, double products | 0.614 | 0.614 | 1.00 | 39.87 | hypothesis sample | 0 | 0.589 |
| M3 TF32 K/3 parts | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample | 0 | 669 |
| M3 3xTF32 K/3 parts | 0.014 | 0.014 | 1.00 | 0.9304 | hypothesis sample | 0 | 1.79 |
| M3 3xTF32 per 32 then double | 0.048 | 0.048 | 1.00 | 3.124 | hypothesis sample | 0 | 0.644 |
| M1 fused | 0.272 | 0.272 | 1.00 | 17.68 | hypothesis sample | 0 | 3.93 |
| M1t fused, tables | 0.252 | 0.252 | 1.00 | 16.35 | hypothesis sample | 0 | 0.358 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.07 ms (E 39 %); M3 3xTF32 0.07 ms (E 39 %); M3 TF32 0.07 ms (E 39 %); M1 fused + L + F 0.29 ms; M1t fused, tables + L + F 0.27 ms;

#### check: n=32 N=64 kb2 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.011 | 0.011 | 1.00 | 18.56 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.5815 | hypothesis sample |  |  |
| K2 samples, owner | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample |  |  |
| shells, owner walk | 0.029 | 0.029 | 1.00 | 22.33 | image sample |  |  |
| K1 whole | 0.036 | 0.036 | 1.00 | 2.326 | hypothesis sample | 38 | 0.863 |
| K2 whole | 0.040 | 0.040 | 1.00 | 2.592 | hypothesis sample | 0 | 0.863 |

#### check: n=32 N=64 kb2 c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.011 | 0.011 | 1.00 | 18.77 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 0.5981 | hypothesis sample |  |  |
| K2 samples, owner | 0.013 | 0.013 | 1.00 | 0.864 | hypothesis sample |  |  |
| shells, owner walk | 0.031 | 0.031 | 1.00 | 23.93 | image sample |  |  |
| K1 whole | 0.039 | 0.039 | 1.00 | 2.525 | hypothesis sample | 11 | 0.689 |
| K2 whole | 0.043 | 0.043 | 1.00 | 2.791 | hypothesis sample | 0 | 0.689 |

#### check: n=32 N=63 linear c64 I=2 R=140 T=37 (K = 428, live hypotheses = 10360)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.020 | 0.020 | 1.00 | 0.3418 | slice sample |  |  |
| E coarse | 0.020 | 0.020 | 1.00 | 0.3418 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 0.5368 | row sample |  |  |
| L live lists | 0.012 | 0.012 | 1.00 | 1.186 | hypothesis |  |  |
| P power | 0.047 | 0.047 | 1.00 | 0.3925 | pair sample |  |  |
| P power K/4 | 0.014 | 0.014 | 1.00 | 0.1196 | pair sample | 0 | 1.73 |
| P power K/16 | 0.012 | 0.012 | 1.00 | 0.1025 | pair sample | 0 | 1.73 |
| P power K/64 | 0.016 | 0.016 | 1.00 | 0.1367 | pair sample | 0 | 1.73 |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.08108 | row sample |  |  |
| F fold | 0.007 | 0.007 | 1.00 | 0.6795 | hypothesis |  |  |
| Q p into scratch | 0.006 | 0.006 | 1.00 | 0.1839 | row sample |  |  |
| M2 cores 8x128 | 0.081 | 0.081 | 1.00 | 0.01824 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 8x128 | 0.073 | 0.073 | 1.00 | 0.0164 | hypothesis sample | 0 | 5.86 |
| M3 TF32 8x128 | 0.062 | 0.062 | 1.00 | 0.01409 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 32x128 | 0.078 | 0.078 | 1.00 | 0.01755 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 32x128 | 0.078 | 0.078 | 1.00 | 0.01755 | hypothesis sample | 0 | 5.86 |
| M3 TF32 32x128 | 0.063 | 0.063 | 1.00 | 0.01432 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 64x128 | 0.120 | 0.120 | 1.00 | 0.02702 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 64x128 | 0.133 | 0.133 | 1.00 | 0.03002 | hypothesis sample | 0 | 5.86 |
| M3 TF32 64x128 | 0.093 | 0.093 | 1.00 | 0.02096 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 128x64 | 0.124 | 0.124 | 1.00 | 0.02794 | hypothesis sample | 0 | 1.73 |
| M2 cores 128x64, Q p in scratch | 0.137 | 0.137 | 1.00 | 0.03091 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 128x64 | 0.170 | 0.170 | 1.00 | 0.03834 | hypothesis sample | 0 | 5.86 |
| M3 3xTF32 128x64, Q p in scratch | 0.147 | 0.147 | 1.00 | 0.03318 | hypothesis sample | 0 | 5.86 |
| M3 TF32 128x64 | 0.132 | 0.132 | 1.00 | 0.02979 | hypothesis sample | 0 | 1.3e+03 |
| M3 TF32 128x64, Q p in scratch | 0.112 | 0.112 | 1.00 | 0.02517 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 256x64 | 0.174 | 0.174 | 1.00 | 0.03922 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 256x64 | 0.177 | 0.177 | 1.00 | 0.03993 | hypothesis sample | 0 | 5.86 |
| M3 TF32 256x64 | 0.117 | 0.117 | 1.00 | 0.02633 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 8x128 K/4 parts | 0.046 | 0.046 | 1.00 | 0.01039 | hypothesis sample | 0 | 0.638 |
| M3 3xTF32 8x128 K/4 parts | 0.044 | 0.044 | 1.00 | 0.009923 | hypothesis sample | 0 | 1.39 |
| M3 TF32 8x128 K/4 parts | 0.033 | 0.033 | 1.00 | 0.00739 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 32x128 K/4 parts | 0.039 | 0.039 | 1.00 | 0.008776 | hypothesis sample | 0 | 0.638 |
| M3 3xTF32 32x128 K/4 parts | 0.036 | 0.036 | 1.00 | 0.008083 | hypothesis sample | 0 | 1.39 |
| M3 TF32 32x128 K/4 parts | 0.034 | 0.034 | 1.00 | 0.007578 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 64x128 K/4 parts | 0.046 | 0.046 | 1.00 | 0.01039 | hypothesis sample | 0 | 0.638 |
| M3 3xTF32 64x128 K/4 parts | 0.068 | 0.068 | 1.00 | 0.01524 | hypothesis sample | 0 | 1.39 |
| M3 TF32 64x128 K/4 parts | 0.056 | 0.056 | 1.00 | 0.01272 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 128x64 K/4 parts | 0.049 | 0.049 | 1.00 | 0.01109 | hypothesis sample | 0 | 0.638 |
| M3 3xTF32 128x64 K/4 parts | 0.072 | 0.072 | 1.00 | 0.01617 | hypothesis sample | 0 | 1.39 |
| M3 TF32 128x64 K/4 parts | 0.065 | 0.065 | 1.00 | 0.01455 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 256x64 K/4 parts | 0.058 | 0.058 | 1.00 | 0.01316 | hypothesis sample | 0 | 0.638 |
| M3 3xTF32 256x64 K/4 parts | 0.079 | 0.079 | 1.00 | 0.01771 | hypothesis sample | 0 | 1.39 |
| M3 TF32 256x64 K/4 parts | 0.067 | 0.067 | 1.00 | 0.01501 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores K/4 atomicAdd | 0.048 | 0.048 | 1.00 | 0.01085 | hypothesis sample | 1351 | 0.638 |
| M3 3xTF32 K/4 atomicAdd | 0.070 | 0.070 | 1.00 | 0.0157 | hypothesis sample | 1219 | 1.39 |
| M2 cores 8x128 K/16 parts | 0.048 | 0.048 | 1.00 | 0.01083 | hypothesis sample | 0 | 0.503 |
| M3 3xTF32 8x128 K/16 parts | 0.048 | 0.048 | 1.00 | 0.01085 | hypothesis sample | 0 | 0.765 |
| M3 TF32 8x128 K/16 parts | 0.046 | 0.046 | 1.00 | 0.01036 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 32x128 K/16 parts | 0.039 | 0.039 | 1.00 | 0.008776 | hypothesis sample | 0 | 0.503 |
| M3 3xTF32 32x128 K/16 parts | 0.052 | 0.052 | 1.00 | 0.01178 | hypothesis sample | 0 | 0.765 |
| M3 TF32 32x128 K/16 parts | 0.049 | 0.049 | 1.00 | 0.01103 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 64x128 K/16 parts | 0.063 | 0.063 | 1.00 | 0.01432 | hypothesis sample | 0 | 0.503 |
| M3 3xTF32 64x128 K/16 parts | 0.104 | 0.104 | 1.00 | 0.0234 | hypothesis sample | 0 | 0.765 |
| M3 TF32 64x128 K/16 parts | 0.083 | 0.083 | 1.00 | 0.01871 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 128x64 K/16 parts | 0.061 | 0.061 | 1.00 | 0.01386 | hypothesis sample | 0 | 0.503 |
| M3 3xTF32 128x64 K/16 parts | 0.101 | 0.101 | 1.00 | 0.02286 | hypothesis sample | 0 | 0.765 |
| M3 TF32 128x64 K/16 parts | 0.060 | 0.060 | 1.00 | 0.01363 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 256x64 K/16 parts | 0.079 | 0.079 | 1.00 | 0.01778 | hypothesis sample | 0 | 0.503 |
| M3 3xTF32 256x64 K/16 parts | 0.122 | 0.122 | 1.00 | 0.02748 | hypothesis sample | 0 | 0.765 |
| M3 TF32 256x64 K/16 parts | 0.112 | 0.112 | 1.00 | 0.02517 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores K/16 atomicAdd | 0.050 | 0.050 | 1.00 | 0.01132 | hypothesis sample | 2131 | 0.528 |
| M3 3xTF32 K/16 atomicAdd | 0.084 | 0.084 | 1.00 | 0.01894 | hypothesis sample | 2556 | 0.765 |
| M2 cores 8x128 K/64 parts | 0.088 | 0.088 | 1.00 | 0.01986 | hypothesis sample | 0 | 0.473 |
| M3 3xTF32 8x128 K/64 parts | 0.101 | 0.101 | 1.00 | 0.02285 | hypothesis sample | 0 | 0.617 |
| M3 TF32 8x128 K/64 parts | 0.087 | 0.087 | 1.00 | 0.01961 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 32x128 K/64 parts | 0.078 | 0.078 | 1.00 | 0.01755 | hypothesis sample | 0 | 0.473 |
| M3 3xTF32 32x128 K/64 parts | 0.116 | 0.116 | 1.00 | 0.0261 | hypothesis sample | 0 | 0.617 |
| M3 TF32 32x128 K/64 parts | 0.099 | 0.099 | 1.00 | 0.02236 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 64x128 K/64 parts | 0.125 | 0.125 | 1.00 | 0.02817 | hypothesis sample | 0 | 0.473 |
| M3 3xTF32 64x128 K/64 parts | 0.212 | 0.212 | 1.00 | 0.0478 | hypothesis sample | 0 | 0.617 |
| M3 TF32 64x128 K/64 parts | 0.210 | 0.210 | 1.00 | 0.04734 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 128x64 K/64 parts | 0.106 | 0.106 | 1.00 | 0.02379 | hypothesis sample | 0 | 0.473 |
| M3 3xTF32 128x64 K/64 parts | 0.243 | 0.243 | 1.00 | 0.05473 | hypothesis sample | 0 | 0.617 |
| M3 TF32 128x64 K/64 parts | 0.211 | 0.211 | 1.00 | 0.04757 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores 256x64 K/64 parts | 0.163 | 0.163 | 1.00 | 0.03672 | hypothesis sample | 0 | 0.473 |
| M3 3xTF32 256x64 K/64 parts | 0.288 | 0.288 | 1.00 | 0.06489 | hypothesis sample | 0 | 0.617 |
| M3 TF32 256x64 K/64 parts | 0.274 | 0.274 | 1.00 | 0.06189 | hypothesis sample | 0 | 1.29e+03 |
| M2 cores K/64 atomicAdd | 0.083 | 0.083 | 1.00 | 0.01871 | hypothesis sample | 943 | 0.631 |
| M3 3xTF32 K/64 atomicAdd | 0.156 | 0.156 | 1.00 | 0.03528 | hypothesis sample | 1868 | 0.617 |
| M2 cores K/3 parts | 0.059 | 0.059 | 1.00 | 0.01339 | hypothesis sample | 0 | 0.878 |
| M2 cores K/3 atomicAdd | 0.050 | 0.050 | 1.00 | 0.01132 | hypothesis sample | 428 | 0.878 |
| M2 cores per 32 then double | 0.241 | 0.241 | 1.00 | 0.05427 | hypothesis sample | 0 | 0.502 |
| M2 cores, double products | 3.205 | 3.205 | 1.00 | 0.7228 | hypothesis sample | 0 | 0.469 |
| M3 TF32 K/3 parts | 0.068 | 0.068 | 1.00 | 0.01542 | hypothesis sample | 0 | 1.29e+03 |
| M3 3xTF32 K/3 parts | 0.082 | 0.082 | 1.00 | 0.01848 | hypothesis sample | 0 | 1.68 |
| M3 3xTF32 per 32 then double | 0.342 | 0.342 | 1.00 | 0.07713 | hypothesis sample | 0 | 0.713 |
| M1 fused | 0.159 | 0.159 | 1.00 | 0.0358 | hypothesis sample | 0 | 19.9 |
| M1t fused, tables | 0.164 | 0.164 | 1.00 | 0.03692 | hypothesis sample | 0 | 0.654 |
| M1 fused, coarse | 0.152 | 0.152 | 1.00 | 0.03418 | hypothesis sample | 0 | 1.08e+04 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.10 ms (E 20 %); M3 3xTF32 0.10 ms (E 21 %); M3 TF32 0.09 ms (E 22 %); with E coarse and M3 3xTF32 0.10 ms (E 21 %); M1 fused + L + F 0.18 ms; M1t fused, tables + L + F 0.18 ms;

#### check: n=32 N=63 linear c64 I=2 R=140 T=37 mask=fine (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 1.285 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.012 | 0.012 | 1.00 | 0.1342 | hypothesis sample |  |  |
| K2 samples, owner | 0.029 | 0.029 | 1.00 | 0.3113 | hypothesis sample |  |  |
| shells, owner walk | 0.029 | 0.029 | 1.00 | 33.5 | image sample |  |  |
| K1 whole | 0.041 | 0.041 | 1.00 | 0.4472 | hypothesis sample | 26 | 0.765 |
| K2 whole | 0.055 | 0.055 | 1.00 | 0.6037 | hypothesis sample | 0 | 0.765 |

#### check: n=32 N=63 linear c64 I=2 R=140 T=37 mask=fine one-pair (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 1.285 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.013 | 0.013 | 1.00 | 0.1453 | hypothesis sample |  |  |
| K2 samples, owner | 0.029 | 0.029 | 1.00 | 0.313 | hypothesis sample |  |  |
| shells, owner walk | 0.030 | 0.030 | 1.00 | 34.69 | image sample |  |  |
| K1 whole | 0.041 | 0.041 | 1.00 | 0.4472 | hypothesis sample | 12 | 0.482 |
| K2 whole | 0.056 | 0.056 | 1.00 | 0.6149 | hypothesis sample | 0 | 0.482 |

#### check: n=33 N=66 linear c64 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.007 | 0.007 | 1.00 | 5.345 | slice sample |  |  |
| E coarse | 0.006 | 0.006 | 1.00 | 4.582 | slice sample |  |  |
| Q image side | 0.010 | 0.010 | 1.00 | 0.1526 | row sample |  |  |
| L live lists | 0.018 | 0.018 | 1.00 | 0.8777 | hypothesis |  |  |
| P power | 0.023 | 0.023 | 1.00 | 0.3636 | pair sample |  |  |
| P power K/4 | 0.012 | 0.012 | 1.00 | 0.1964 | pair sample | 0 | 1.01 |
| P power K/16 | 0.008 | 0.008 | 1.00 | 0.1309 | pair sample | 0 | 1.06 |
| P power K/64 | 0.010 | 0.010 | 1.00 | 0.1636 | pair sample | 0 | 1.06 |
| M0 floor | 0.007 | 0.007 | 1.00 | 0.2227 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 0.2438 | hypothesis |  |  |
| Q p into scratch | 0.022 | 0.022 | 1.00 | 0.167 | row sample |  |  |
| M2 cores 8x128 | 0.045 | 0.045 | 1.00 | 0.4235 | hypothesis sample | 0 | 1.18 |
| M3 3xTF32 8x128 | 0.036 | 0.036 | 1.00 | 0.3369 | hypothesis sample | 0 | 3.73 |
| M3 TF32 8x128 | 0.029 | 0.029 | 1.00 | 0.2695 | hypothesis sample | 0 | 763 |
| M2 cores 32x128 | 0.060 | 0.060 | 1.00 | 0.5679 | hypothesis sample | 0 | 1.18 |
| M3 3xTF32 32x128 | 0.073 | 0.073 | 1.00 | 0.6828 | hypothesis sample | 0 | 3.73 |
| M3 TF32 32x128 | 0.051 | 0.051 | 1.00 | 0.4813 | hypothesis sample | 0 | 763 |
| M2 cores 64x128 | 0.117 | 0.117 | 1.00 | 1.097 | hypothesis sample | 0 | 1.18 |
| M3 3xTF32 64x128 | 0.138 | 0.138 | 1.00 | 1.298 | hypothesis sample | 0 | 3.73 |
| M3 TF32 64x128 | 0.097 | 0.097 | 1.00 | 0.9144 | hypothesis sample | 0 | 763 |
| M2 cores 128x64 | 0.127 | 0.127 | 1.00 | 1.194 | hypothesis sample | 0 | 1.18 |
| M2 cores 128x64, Q p in scratch | 0.142 | 0.142 | 1.00 | 1.338 | hypothesis sample | 0 | 1.18 |
| M3 3xTF32 128x64 | 0.177 | 0.177 | 1.00 | 1.665 | hypothesis sample | 0 | 3.73 |
| M3 3xTF32 128x64, Q p in scratch | 0.150 | 0.150 | 1.00 | 1.415 | hypothesis sample | 0 | 3.73 |
| M3 TF32 128x64 | 0.136 | 0.136 | 1.00 | 1.28 | hypothesis sample | 0 | 763 |
| M3 TF32 128x64, Q p in scratch | 0.115 | 0.115 | 1.00 | 1.078 | hypothesis sample | 0 | 763 |
| M2 cores 256x64 | 0.209 | 0.209 | 1.00 | 1.964 | hypothesis sample | 0 | 1.18 |
| M3 3xTF32 256x64 | 0.213 | 0.213 | 1.00 | 2.005 | hypothesis sample | 0 | 3.73 |
| M3 TF32 256x64 | 0.141 | 0.141 | 1.00 | 1.328 | hypothesis sample | 0 | 763 |
| M2 cores 8x128 K/4 parts | 0.031 | 0.031 | 1.00 | 0.2888 | hypothesis sample | 0 | 0.603 |
| M3 3xTF32 8x128 K/4 parts | 0.025 | 0.025 | 1.00 | 0.231 | hypothesis sample | 0 | 1.04 |
| M3 TF32 8x128 K/4 parts | 0.018 | 0.018 | 1.00 | 0.1733 | hypothesis sample | 0 | 761 |
| M2 cores 32x128 K/4 parts | 0.035 | 0.035 | 1.00 | 0.3273 | hypothesis sample | 0 | 0.603 |
| M3 3xTF32 32x128 K/4 parts | 0.041 | 0.041 | 1.00 | 0.385 | hypothesis sample | 0 | 1.04 |
| M3 TF32 32x128 K/4 parts | 0.029 | 0.029 | 1.00 | 0.2695 | hypothesis sample | 0 | 761 |
| M2 cores 64x128 K/4 parts | 0.049 | 0.049 | 1.00 | 0.462 | hypothesis sample | 0 | 0.603 |
| M3 3xTF32 64x128 K/4 parts | 0.072 | 0.072 | 1.00 | 0.6729 | hypothesis sample | 0 | 1.04 |
| M3 TF32 64x128 K/4 parts | 0.060 | 0.060 | 1.00 | 0.5679 | hypothesis sample | 0 | 761 |
| M2 cores 128x64 K/4 parts | 0.061 | 0.061 | 1.00 | 0.576 | hypothesis sample | 0 | 0.603 |
| M3 3xTF32 128x64 K/4 parts | 0.076 | 0.076 | 1.00 | 0.7123 | hypothesis sample | 0 | 1.04 |
| M3 TF32 128x64 K/4 parts | 0.065 | 0.065 | 1.00 | 0.6064 | hypothesis sample | 0 | 761 |
| M2 cores 256x64 K/4 parts | 0.066 | 0.066 | 1.00 | 0.6247 | hypothesis sample | 0 | 0.603 |
| M3 3xTF32 256x64 K/4 parts | 0.090 | 0.090 | 1.00 | 0.847 | hypothesis sample | 0 | 1.04 |
| M3 TF32 256x64 K/4 parts | 0.072 | 0.072 | 1.00 | 0.6738 | hypothesis sample | 0 | 761 |
| M2 cores K/4 atomicAdd | 0.056 | 0.056 | 1.00 | 0.5279 | hypothesis sample | 16 | 0.662 |
| M3 3xTF32 K/4 atomicAdd | 0.076 | 0.076 | 1.00 | 0.7117 | hypothesis sample | 12 | 1.01 |
| M2 cores 8x128 K/16 parts | 0.033 | 0.033 | 1.00 | 0.3071 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 8x128 K/16 parts | 0.033 | 0.033 | 1.00 | 0.308 | hypothesis sample | 0 | 0.515 |
| M3 TF32 8x128 K/16 parts | 0.028 | 0.028 | 1.00 | 0.2599 | hypothesis sample | 0 | 761 |
| M2 cores 32x128 K/16 parts | 0.028 | 0.028 | 1.00 | 0.2599 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 32x128 K/16 parts | 0.042 | 0.042 | 1.00 | 0.3946 | hypothesis sample | 0 | 0.515 |
| M3 TF32 32x128 K/16 parts | 0.036 | 0.036 | 1.00 | 0.3369 | hypothesis sample | 0 | 761 |
| M2 cores 64x128 K/16 parts | 0.048 | 0.048 | 1.00 | 0.4524 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 64x128 K/16 parts | 0.081 | 0.081 | 1.00 | 0.7607 | hypothesis sample | 0 | 0.515 |
| M3 TF32 64x128 K/16 parts | 0.051 | 0.051 | 1.00 | 0.4813 | hypothesis sample | 0 | 761 |
| M2 cores 128x64 K/16 parts | 0.032 | 0.032 | 1.00 | 0.2984 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 128x64 K/16 parts | 0.054 | 0.054 | 1.00 | 0.5101 | hypothesis sample | 0 | 0.515 |
| M3 TF32 128x64 K/16 parts | 0.051 | 0.051 | 1.00 | 0.4813 | hypothesis sample | 0 | 761 |
| M2 cores 256x64 K/16 parts | 0.034 | 0.034 | 1.00 | 0.3176 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 256x64 K/16 parts | 0.056 | 0.056 | 1.00 | 0.5294 | hypothesis sample | 0 | 0.515 |
| M3 TF32 256x64 K/16 parts | 0.053 | 0.053 | 1.00 | 0.5005 | hypothesis sample | 0 | 761 |
| M2 cores K/16 atomicAdd | 0.029 | 0.029 | 1.00 | 0.268 | hypothesis sample | 79 | 0.465 |
| M3 3xTF32 K/16 atomicAdd | 0.053 | 0.053 | 1.00 | 0.5005 | hypothesis sample | 89 | 0.515 |
| M2 cores 8x128 K/64 parts | 0.068 | 0.068 | 1.00 | 0.6353 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 8x128 K/64 parts | 0.083 | 0.083 | 1.00 | 0.7797 | hypothesis sample | 0 | 0.398 |
| M3 TF32 8x128 K/64 parts | 0.068 | 0.068 | 1.00 | 0.6353 | hypothesis sample | 0 | 761 |
| M2 cores 32x128 K/64 parts | 0.051 | 0.051 | 1.00 | 0.4813 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 32x128 K/64 parts | 0.089 | 0.089 | 1.00 | 0.8374 | hypothesis sample | 0 | 0.398 |
| M3 TF32 32x128 K/64 parts | 0.070 | 0.070 | 1.00 | 0.6545 | hypothesis sample | 0 | 761 |
| M2 cores 64x128 K/64 parts | 0.087 | 0.087 | 1.00 | 0.8182 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 64x128 K/64 parts | 0.157 | 0.157 | 1.00 | 1.472 | hypothesis sample | 0 | 0.398 |
| M3 TF32 64x128 K/64 parts | 0.112 | 0.112 | 1.00 | 1.05 | hypothesis sample | 0 | 761 |
| M2 cores 128x64 K/64 parts | 0.069 | 0.069 | 1.00 | 0.644 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 128x64 K/64 parts | 0.121 | 0.121 | 1.00 | 1.136 | hypothesis sample | 0 | 0.398 |
| M3 TF32 128x64 K/64 parts | 0.092 | 0.092 | 1.00 | 0.8654 | hypothesis sample | 0 | 761 |
| M2 cores 256x64 K/64 parts | 0.070 | 0.070 | 1.00 | 0.6545 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 256x64 K/64 parts | 0.128 | 0.128 | 1.00 | 1.203 | hypothesis sample | 0 | 0.398 |
| M3 TF32 256x64 K/64 parts | 0.117 | 0.117 | 1.00 | 1.096 | hypothesis sample | 0 | 761 |
| M2 cores K/64 atomicAdd | 0.060 | 0.060 | 1.00 | 0.5661 | hypothesis sample | 55 | 0.48 |
| M3 3xTF32 K/64 atomicAdd | 0.116 | 0.116 | 1.00 | 1.088 | hypothesis sample | 41 | 0.408 |
| M2 cores K/3 parts | 0.070 | 0.070 | 1.00 | 0.6545 | hypothesis sample | 0 | 0.654 |
| M2 cores K/3 atomicAdd | 0.069 | 0.069 | 1.00 | 0.6449 | hypothesis sample | 0 | 0.654 |
| M2 cores per 32 then double | 0.240 | 0.240 | 1.00 | 2.252 | hypothesis sample | 0 | 0.481 |
| M2 cores, double products | 3.285 | 3.285 | 1.00 | 30.88 | hypothesis sample | 0 | 0.377 |
| M3 TF32 K/3 parts | 0.069 | 0.069 | 1.00 | 0.6449 | hypothesis sample | 0 | 761 |
| M3 3xTF32 K/3 parts | 0.082 | 0.082 | 1.00 | 0.77 | hypothesis sample | 0 | 1.27 |
| M3 3xTF32 per 32 then double | 0.347 | 0.347 | 1.00 | 3.263 | hypothesis sample | 0 | 0.475 |
| M1 fused | 0.193 | 0.193 | 1.00 | 1.81 | hypothesis sample | 0 | 47.5 |
| M1t fused, tables | 0.196 | 0.196 | 1.00 | 1.838 | hypothesis sample | 0 | 1.45 |
| M1 fused, coarse | 0.188 | 0.188 | 1.00 | 1.771 | hypothesis sample | 0 | 8.44e+03 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.08 ms (E 9 %); M3 3xTF32 0.07 ms (E 10 %); M3 TF32 0.07 ms (E 11 %); with E coarse and M3 3xTF32 0.07 ms (E 8 %); M1 fused + L + F 0.22 ms; M1t fused, tables + L + F 0.22 ms;

#### check: n=33 N=66 linear c64 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.015 | 0.015 | 1.00 | 0.7314 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.030 | 0.030 | 1.00 | 0.2791 | hypothesis sample |  |  |
| K2 samples, owner | 0.050 | 0.050 | 1.00 | 0.4731 | hypothesis sample |  |  |
| shells, segments | 0.011 | 0.011 | 1.00 | 12.56 | image sample |  |  |
| K1 whole | 0.040 | 0.040 | 1.00 | 0.3754 | hypothesis sample | 3 | 1.3 |
| K2 whole | 0.060 | 0.060 | 1.00 | 0.567 | hypothesis sample | 0 | 1.3 |
| K3 whole | 0.645 | 0.645 | 1.00 | 6.064 | hypothesis sample | 0 | 1.3 |

#### check: n=33 N=66 linear c64 I=2 R=70 T=150 mask=fine one-pair by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.015 | 0.015 | 1.00 | 0.7375 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.031 | 0.031 | 1.00 | 0.2888 | hypothesis sample |  |  |
| K2 samples, owner | 0.051 | 0.051 | 1.00 | 0.4813 | hypothesis sample |  |  |
| shells, segments | 0.016 | 0.016 | 1.00 | 18.33 | image sample |  |  |
| K1 whole | 0.044 | 0.044 | 1.00 | 0.4139 | hypothesis sample | 0 | 1.41 |
| K2 whole | 0.066 | 0.066 | 1.00 | 0.616 | hypothesis sample | 0 | 1.11 |
| K3 whole | 0.645 | 0.645 | 1.00 | 6.064 | hypothesis sample | 0 | 1.11 |

#### check: n=32 N=64 linear c64 I=5 R=33 T=9 shell<=10 zero-shell by-shell (K = 185, live hypotheses = 1485)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.007 | 0.007 | 1.00 | 1.174 | slice sample |  |  |
| E coarse | 0.006 | 0.006 | 1.00 | 1.006 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.768 | row sample |  |  |
| L live lists | 0.009 | 0.009 | 1.00 | 6.206 | hypothesis |  |  |
| P power | 0.013 | 0.013 | 1.00 | 0.4246 | pair sample |  |  |
| P power K/4 | 0.008 | 0.008 | 1.00 | 0.261 | pair sample | 0 | 1.59 |
| P power K/16 | 0.008 | 0.008 | 1.00 | 0.2663 | pair sample | 0 | 1.59 |
| P power K/64 | 0.011 | 0.011 | 1.00 | 0.369 | pair sample | 0 | 1.59 |
| M0 floor | 0.003 | 0.003 | 1.00 | 0.437 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 2.801 | hypothesis |  |  |
| Q p into scratch | 0.005 | 0.005 | 1.00 | 0.6073 | row sample |  |  |
| M2 cores 8x128 | 0.017 | 0.017 | 1.00 | 0.06337 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 8x128 | 0.017 | 0.017 | 1.00 | 0.0622 | hypothesis sample | 0 | 3.47 |
| M3 TF32 8x128 | 0.014 | 0.014 | 1.00 | 0.05218 | hypothesis sample | 0 | 1.38e+03 |
| M2 cores 32x128 | 0.030 | 0.030 | 1.00 | 0.1104 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 32x128 | 0.042 | 0.042 | 1.00 | 0.1521 | hypothesis sample | 0 | 3.47 |
| M3 TF32 32x128 | 0.032 | 0.032 | 1.00 | 0.1155 | hypothesis sample | 0 | 1.38e+03 |
| M2 cores 64x128 | 0.062 | 0.062 | 1.00 | 0.227 | hypothesis sample | 0 | 1.59 |
| M2 cores 64x128, Q p in scratch | 0.047 | 0.047 | 1.00 | 0.1704 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 64x128 | 0.081 | 0.081 | 1.00 | 0.2945 | hypothesis sample | 0 | 3.47 |
| M3 3xTF32 64x128, Q p in scratch | 0.056 | 0.056 | 1.00 | 0.205 | hypothesis sample | 0 | 3.47 |
| M3 TF32 64x128 | 0.065 | 0.065 | 1.00 | 0.2348 | hypothesis sample | 0 | 1.38e+03 |
| M3 TF32 64x128, Q p in scratch | 0.041 | 0.041 | 1.00 | 0.1477 | hypothesis sample | 0 | 1.38e+03 |
| M2 cores 128x64 | 0.065 | 0.065 | 1.00 | 0.2373 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 128x64 | 0.087 | 0.087 | 1.00 | 0.3165 | hypothesis sample | 0 | 3.47 |
| M3 TF32 128x64 | 0.071 | 0.071 | 1.00 | 0.257 | hypothesis sample | 0 | 1.38e+03 |
| M2 cores 256x64 | 0.082 | 0.082 | 1.00 | 0.2982 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 256x64 | 0.098 | 0.098 | 1.00 | 0.3578 | hypothesis sample | 0 | 3.47 |
| M3 TF32 256x64 | 0.074 | 0.074 | 1.00 | 0.2684 | hypothesis sample | 0 | 1.38e+03 |
| M2 cores 8x128 K/4 parts | 0.010 | 0.010 | 1.00 | 0.03727 | hypothesis sample | 0 | 0.909 |
| M3 3xTF32 8x128 K/4 parts | 0.010 | 0.010 | 1.00 | 0.03727 | hypothesis sample | 0 | 1.05 |
| M3 TF32 8x128 K/4 parts | 0.009 | 0.009 | 1.00 | 0.03355 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 32x128 K/4 parts | 0.013 | 0.013 | 1.00 | 0.04846 | hypothesis sample | 0 | 0.909 |
| M3 3xTF32 32x128 K/4 parts | 0.026 | 0.026 | 1.00 | 0.0961 | hypothesis sample | 0 | 1.05 |
| M3 TF32 32x128 K/4 parts | 0.023 | 0.023 | 1.00 | 0.082 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 64x128 K/4 parts | 0.035 | 0.035 | 1.00 | 0.1257 | hypothesis sample | 0 | 0.909 |
| M3 3xTF32 64x128 K/4 parts | 0.054 | 0.054 | 1.00 | 0.1972 | hypothesis sample | 0 | 1.05 |
| M3 TF32 64x128 K/4 parts | 0.049 | 0.049 | 1.00 | 0.1784 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 128x64 K/4 parts | 0.035 | 0.035 | 1.00 | 0.1267 | hypothesis sample | 0 | 0.909 |
| M3 3xTF32 128x64 K/4 parts | 0.056 | 0.056 | 1.00 | 0.205 | hypothesis sample | 0 | 1.05 |
| M3 TF32 128x64 K/4 parts | 0.051 | 0.051 | 1.00 | 0.1864 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 256x64 K/4 parts | 0.040 | 0.040 | 1.00 | 0.1454 | hypothesis sample | 0 | 0.909 |
| M3 3xTF32 256x64 K/4 parts | 0.060 | 0.060 | 1.00 | 0.2197 | hypothesis sample | 0 | 1.05 |
| M3 TF32 256x64 K/4 parts | 0.052 | 0.052 | 1.00 | 0.1901 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores K/4 atomicAdd | 0.028 | 0.028 | 1.00 | 0.1006 | hypothesis sample | 85 | 0.909 |
| M3 3xTF32 K/4 atomicAdd | 0.052 | 0.052 | 1.00 | 0.1901 | hypothesis sample | 73 | 1.11 |
| M2 cores 8x128 K/16 parts | 0.011 | 0.011 | 1.00 | 0.041 | hypothesis sample | 0 | 0.631 |
| M3 3xTF32 8x128 K/16 parts | 0.012 | 0.012 | 1.00 | 0.04333 | hypothesis sample | 0 | 0.686 |
| M3 TF32 8x128 K/16 parts | 0.010 | 0.010 | 1.00 | 0.03727 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 32x128 K/16 parts | 0.011 | 0.011 | 1.00 | 0.04088 | hypothesis sample | 0 | 0.631 |
| M3 3xTF32 32x128 K/16 parts | 0.022 | 0.022 | 1.00 | 0.07827 | hypothesis sample | 0 | 0.686 |
| M3 TF32 32x128 K/16 parts | 0.019 | 0.019 | 1.00 | 0.07082 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 64x128 K/16 parts | 0.025 | 0.025 | 1.00 | 0.08946 | hypothesis sample | 0 | 0.631 |
| M3 3xTF32 64x128 K/16 parts | 0.042 | 0.042 | 1.00 | 0.1526 | hypothesis sample | 0 | 0.686 |
| M3 TF32 64x128 K/16 parts | 0.043 | 0.043 | 1.00 | 0.1565 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 128x64 K/16 parts | 0.026 | 0.026 | 1.00 | 0.09295 | hypothesis sample | 0 | 0.631 |
| M3 3xTF32 128x64 K/16 parts | 0.045 | 0.045 | 1.00 | 0.164 | hypothesis sample | 0 | 0.686 |
| M3 TF32 128x64 K/16 parts | 0.045 | 0.045 | 1.00 | 0.164 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 256x64 K/16 parts | 0.027 | 0.027 | 1.00 | 0.09668 | hypothesis sample | 0 | 0.631 |
| M3 3xTF32 256x64 K/16 parts | 0.047 | 0.047 | 1.00 | 0.1709 | hypothesis sample | 0 | 0.686 |
| M3 TF32 256x64 K/16 parts | 0.046 | 0.046 | 1.00 | 0.1667 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores K/16 atomicAdd | 0.016 | 0.016 | 1.00 | 0.05964 | hypothesis sample | 335 | 0.662 |
| M3 3xTF32 K/16 atomicAdd | 0.043 | 0.043 | 1.00 | 0.1565 | hypothesis sample | 365 | 0.686 |
| M2 cores 8x128 K/64 parts | 0.019 | 0.019 | 1.00 | 0.07082 | hypothesis sample | 0 | 0.631 |
| M3 3xTF32 8x128 K/64 parts | 0.025 | 0.025 | 1.00 | 0.08946 | hypothesis sample | 0 | 0.686 |
| M3 TF32 8x128 K/64 parts | 0.022 | 0.022 | 1.00 | 0.07827 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 32x128 K/64 parts | 0.020 | 0.020 | 1.00 | 0.07338 | hypothesis sample | 0 | 0.631 |
| M3 3xTF32 32x128 K/64 parts | 0.040 | 0.040 | 1.00 | 0.1454 | hypothesis sample | 0 | 0.686 |
| M3 TF32 32x128 K/64 parts | 0.030 | 0.030 | 1.00 | 0.1081 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 64x128 K/64 parts | 0.038 | 0.038 | 1.00 | 0.1369 | hypothesis sample | 0 | 0.631 |
| M3 3xTF32 64x128 K/64 parts | 0.066 | 0.066 | 1.00 | 0.2386 | hypothesis sample | 0 | 0.686 |
| M3 TF32 64x128 K/64 parts | 0.060 | 0.060 | 1.00 | 0.2199 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 128x64 K/64 parts | 0.038 | 0.038 | 1.00 | 0.1379 | hypothesis sample | 0 | 0.631 |
| M3 3xTF32 128x64 K/64 parts | 0.069 | 0.069 | 1.00 | 0.2497 | hypothesis sample | 0 | 0.686 |
| M3 TF32 128x64 K/64 parts | 0.062 | 0.062 | 1.00 | 0.2263 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 256x64 K/64 parts | 0.059 | 0.059 | 1.00 | 0.2162 | hypothesis sample | 0 | 0.631 |
| M3 3xTF32 256x64 K/64 parts | 0.107 | 0.107 | 1.00 | 0.3904 | hypothesis sample | 0 | 0.686 |
| M3 TF32 256x64 K/64 parts | 0.099 | 0.099 | 1.00 | 0.3616 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores K/64 atomicAdd | 0.028 | 0.028 | 1.00 | 0.1034 | hypothesis sample | 361 | 0.637 |
| M3 3xTF32 K/64 atomicAdd | 0.066 | 0.066 | 1.00 | 0.2386 | hypothesis sample | 382 | 0.662 |
| M2 cores K/3 parts | 0.037 | 0.037 | 1.00 | 0.1342 | hypothesis sample | 0 | 0.939 |
| M2 cores K/3 atomicAdd | 0.024 | 0.024 | 1.00 | 0.08573 | hypothesis sample | 9 | 0.939 |
| M2 cores per 32 then double | 0.109 | 0.109 | 1.00 | 0.3951 | hypothesis sample | 0 | 0.853 |
| M2 cores, double products | 1.318 | 1.318 | 1.00 | 4.797 | hypothesis sample | 0 | 0.575 |
| M3 TF32 K/3 parts | 0.050 | 0.050 | 1.00 | 0.1826 | hypothesis sample | 0 | 1.37e+03 |
| M3 3xTF32 K/3 parts | 0.053 | 0.053 | 1.00 | 0.1938 | hypothesis sample | 0 | 1.42 |
| M3 3xTF32 per 32 then double | 0.156 | 0.156 | 1.00 | 0.5666 | hypothesis sample | 0 | 0.948 |
| M1 fused | 0.055 | 0.055 | 1.00 | 0.2013 | hypothesis sample | 0 | 8.98 |
| M1t fused, tables | 0.048 | 0.048 | 1.00 | 0.1752 | hypothesis sample | 0 | 0.418 |
| M1 fused, coarse | 0.048 | 0.048 | 1.00 | 0.1745 | hypothesis sample | 0 | 1.51e+04 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 0.05 ms (E 16 %); M3 3xTF32 0.05 ms (E 16 %); M3 TF32 0.04 ms (E 16 %); with E coarse and M3 3xTF32 0.04 ms (E 14 %); M1 fused + L + F 0.07 ms; M1t fused, tables + L + F 0.06 ms;

#### check: n=32 N=64 linear c64 I=5 R=33 T=9 shell<=10 mask=fine zero-shell by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.009 | 0.009 | 1.00 | 6.206 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.007 | 0.007 | 1.00 | 1.14 | hypothesis sample |  |  |
| K2 samples, owner | 0.006 | 0.006 | 1.00 | 0.987 | hypothesis sample |  |  |
| shells, segments | 0.008 | 0.008 | 1.00 | 8.718 | image sample |  |  |
| K1 whole | 0.013 | 0.013 | 1.00 | 2.116 | hypothesis sample | 2 | 0.831 |
| K2 whole | 0.013 | 0.013 | 1.00 | 2.081 | hypothesis sample | 0 | 0.831 |
| K3 whole | 0.035 | 0.035 | 1.00 | 5.505 | hypothesis sample | 0 | 0.831 |

#### check: n=32 N=64 linear c64 I=5 R=33 T=9 shell<=10 mask=fine zero-shell one-pair by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.009 | 0.009 | 1.00 | 6.206 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.006 | 0.006 | 1.00 | 0.9768 | hypothesis sample |  |  |
| K2 samples, owner | 0.007 | 0.007 | 1.00 | 1.124 | hypothesis sample |  |  |
| shells, segments | 0.025 | 0.025 | 1.00 | 26.57 | image sample |  |  |
| K1 whole | 0.027 | 0.027 | 1.00 | 4.233 | hypothesis sample | 3 | 0.354 |
| K2 whole | 0.030 | 0.030 | 1.00 | 4.721 | hypothesis sample | 0 | 0.354 |
| K3 whole | 0.036 | 0.036 | 1.00 | 5.698 | hypothesis sample | 0 | 0.354 |

#### check: n=32 N=64 kb1.5 c64 I=5 R=33 T=1 shell<=10 own-lists zero-shell (K = 185, live hypotheses = 165)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.012 | 0.012 | 1.00 | 2.013 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.00 | 5.535 | row sample |  |  |
| L live lists | 0.008 | 0.008 | 1.00 | 49.65 | hypothesis |  |  |
| P power | 0.012 | 0.012 | 1.00 | 0.4078 | pair sample |  |  |
| P power K/4 | 0.008 | 0.008 | 1.00 | 0.2621 | pair sample | 0 | 0.801 |
| P power K/16 | 0.007 | 0.007 | 1.00 | 0.2348 | pair sample | 0 | 0.598 |
| P power K/64 | 0.011 | 0.011 | 1.00 | 0.369 | pair sample | 0 | 0.598 |
| M0 floor | 0.003 | 0.003 | 1.00 | 0.437 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 24.82 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 4.082 | row sample |  |  |
| M2 cores 8x128 | 0.017 | 0.017 | 1.00 | 0.5462 | hypothesis sample | 0 | 1.19 |
| M2 cores 8x128, Q p in scratch | 0.017 | 0.017 | 1.00 | 0.5661 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 8x128 | 0.015 | 0.015 | 1.00 | 0.5032 | hypothesis sample | 0 | 2.31 |
| M3 3xTF32 8x128, Q p in scratch | 0.015 | 0.015 | 1.00 | 0.5032 | hypothesis sample | 0 | 2.31 |
| M3 TF32 8x128 | 0.014 | 0.014 | 1.00 | 0.4696 | hypothesis sample | 0 | 1.05e+03 |
| M3 TF32 8x128, Q p in scratch | 0.014 | 0.014 | 1.00 | 0.4696 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 32x128 | 0.029 | 0.029 | 1.00 | 0.9393 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 32x128 | 0.040 | 0.040 | 1.00 | 1.308 | hypothesis sample | 0 | 2.31 |
| M3 TF32 32x128 | 0.033 | 0.033 | 1.00 | 1.073 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 64x128 | 0.059 | 0.059 | 1.00 | 1.938 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 64x128 | 0.081 | 0.081 | 1.00 | 2.643 | hypothesis sample | 0 | 2.31 |
| M3 TF32 64x128 | 0.063 | 0.063 | 1.00 | 2.08 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 128x64 | 0.063 | 0.063 | 1.00 | 2.08 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 128x64 | 0.085 | 0.085 | 1.00 | 2.777 | hypothesis sample | 0 | 2.31 |
| M3 TF32 128x64 | 0.068 | 0.068 | 1.00 | 2.243 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 256x64 | 0.081 | 0.081 | 1.00 | 2.644 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 256x64 | 0.099 | 0.099 | 1.00 | 3.254 | hypothesis sample | 0 | 2.31 |
| M3 TF32 256x64 | 0.073 | 0.073 | 1.00 | 2.382 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 8x128 K/4 parts | 0.010 | 0.010 | 1.00 | 0.3302 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 8x128 K/4 parts | 0.009 | 0.009 | 1.00 | 0.3019 | hypothesis sample | 0 | 1.19 |
| M3 TF32 8x128 K/4 parts | 0.009 | 0.009 | 1.00 | 0.2956 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 32x128 K/4 parts | 0.015 | 0.015 | 1.00 | 0.499 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 32x128 K/4 parts | 0.026 | 0.026 | 1.00 | 0.8355 | hypothesis sample | 0 | 1.19 |
| M3 TF32 32x128 K/4 parts | 0.023 | 0.023 | 1.00 | 0.738 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 64x128 K/4 parts | 0.034 | 0.034 | 1.00 | 1.105 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 64x128 K/4 parts | 0.054 | 0.054 | 1.00 | 1.778 | hypothesis sample | 0 | 1.19 |
| M3 TF32 64x128 K/4 parts | 0.050 | 0.050 | 1.00 | 1.637 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 128x64 K/4 parts | 0.036 | 0.036 | 1.00 | 1.174 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 128x64 K/4 parts | 0.057 | 0.057 | 1.00 | 1.87 | hypothesis sample | 0 | 1.19 |
| M3 TF32 128x64 K/4 parts | 0.050 | 0.050 | 1.00 | 1.644 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 256x64 K/4 parts | 0.061 | 0.061 | 1.00 | 2.009 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 256x64 K/4 parts | 0.093 | 0.093 | 1.00 | 3.053 | hypothesis sample | 0 | 1.19 |
| M3 TF32 256x64 K/4 parts | 0.079 | 0.079 | 1.00 | 2.581 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores K/4 atomicAdd | 0.011 | 0.011 | 1.00 | 0.3669 | hypothesis sample | 6 | 1.19 |
| M3 3xTF32 K/4 atomicAdd | 0.010 | 0.010 | 1.00 | 0.3355 | hypothesis sample | 3 | 1.19 |
| M2 cores 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.3019 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 8x128 K/16 parts | 0.011 | 0.011 | 1.00 | 0.3575 | hypothesis sample | 0 | 0.93 |
| M3 TF32 8x128 K/16 parts | 0.009 | 0.009 | 1.00 | 0.3019 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 32x128 K/16 parts | 0.017 | 0.017 | 1.00 | 0.5703 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 32x128 K/16 parts | 0.033 | 0.033 | 1.00 | 1.073 | hypothesis sample | 0 | 0.93 |
| M3 TF32 32x128 K/16 parts | 0.030 | 0.030 | 1.00 | 0.9949 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 64x128 K/16 parts | 0.048 | 0.048 | 1.00 | 1.577 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 64x128 K/16 parts | 0.087 | 0.087 | 1.00 | 2.851 | hypothesis sample | 0 | 0.93 |
| M3 TF32 64x128 K/16 parts | 0.062 | 0.062 | 1.00 | 2.046 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 128x64 K/16 parts | 0.049 | 0.049 | 1.00 | 1.604 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 128x64 K/16 parts | 0.090 | 0.090 | 1.00 | 2.952 | hypothesis sample | 0 | 0.93 |
| M3 TF32 128x64 K/16 parts | 0.066 | 0.066 | 1.00 | 2.174 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 256x64 K/16 parts | 0.074 | 0.074 | 1.00 | 2.418 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 256x64 K/16 parts | 0.130 | 0.130 | 1.00 | 4.26 | hypothesis sample | 0 | 0.93 |
| M3 TF32 256x64 K/16 parts | 0.128 | 0.128 | 1.00 | 4.185 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores K/16 atomicAdd | 0.010 | 0.010 | 1.00 | 0.3355 | hypothesis sample | 20 | 0.969 |
| M3 3xTF32 K/16 atomicAdd | 0.011 | 0.011 | 1.00 | 0.369 | hypothesis sample | 21 | 0.93 |
| M2 cores 8x128 K/64 parts | 0.016 | 0.016 | 1.00 | 0.5367 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 8x128 K/64 parts | 0.022 | 0.022 | 1.00 | 0.7045 | hypothesis sample | 0 | 0.93 |
| M3 TF32 8x128 K/64 parts | 0.019 | 0.019 | 1.00 | 0.6374 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 32x128 K/64 parts | 0.040 | 0.040 | 1.00 | 1.308 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 32x128 K/64 parts | 0.077 | 0.077 | 1.00 | 2.516 | hypothesis sample | 0 | 0.93 |
| M3 TF32 32x128 K/64 parts | 0.061 | 0.061 | 1.00 | 2.003 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 64x128 K/64 parts | 0.102 | 0.102 | 1.00 | 3.353 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 64x128 K/64 parts | 0.216 | 0.216 | 1.00 | 7.078 | hypothesis sample | 0 | 0.93 |
| M3 TF32 64x128 K/64 parts | 0.154 | 0.154 | 1.00 | 5.032 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 128x64 K/64 parts | 0.106 | 0.106 | 1.00 | 3.481 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 128x64 K/64 parts | 0.223 | 0.223 | 1.00 | 7.312 | hypothesis sample | 0 | 0.93 |
| M3 TF32 128x64 K/64 parts | 0.161 | 0.161 | 1.00 | 5.267 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 256x64 K/64 parts | 0.187 | 0.187 | 1.00 | 6.112 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 256x64 K/64 parts | 0.390 | 0.390 | 1.00 | 12.78 | hypothesis sample | 0 | 0.93 |
| M3 TF32 256x64 K/64 parts | 0.403 | 0.403 | 1.00 | 13.21 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores K/64 atomicAdd | 0.017 | 0.017 | 1.00 | 0.5703 | hypothesis sample | 6 | 0.969 |
| M3 3xTF32 K/64 atomicAdd | 0.023 | 0.023 | 1.00 | 0.738 | hypothesis sample | 0 | 0.93 |
| M2 cores K/3 parts | 0.009 | 0.009 | 1.00 | 0.3019 | hypothesis sample | 0 | 0.969 |
| M2 cores K/3 atomicAdd | 0.010 | 0.010 | 1.00 | 0.3271 | hypothesis sample | 7 | 0.969 |
| M2 cores per 32 then double | 0.020 | 0.020 | 1.00 | 0.6709 | hypothesis sample | 0 | 1.19 |
| M2 cores, double products | 0.234 | 0.234 | 1.00 | 7.682 | hypothesis sample | 0 | 0.969 |
| M3 TF32 K/3 parts | 0.008 | 0.008 | 1.00 | 0.2684 | hypothesis sample | 0 | 1.05e+03 |
| M3 3xTF32 K/3 parts | 0.009 | 0.009 | 1.00 | 0.3019 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 per 32 then double | 0.025 | 0.025 | 1.00 | 0.803 | hypothesis sample | 0 | 1.19 |
| M1 fused | 0.177 | 0.177 | 1.00 | 5.804 | hypothesis sample | 0 | 4 |
| M1t fused, tables | 0.139 | 0.139 | 1.00 | 4.562 | hypothesis sample | 0 | 0.698 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.05 ms (E 26 %); M3 3xTF32 0.05 ms (E 26 %); M3 TF32 0.05 ms (E 27 %); M1 fused + L + F 0.19 ms; M1t fused, tables + L + F 0.15 ms;

#### check: n=32 N=64 kb1.5 c64 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.009 | 0.009 | 1.00 | 55.85 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.006 | 0.006 | 1.00 | 8.476 | hypothesis sample |  |  |
| K2 samples, owner | 0.005 | 0.005 | 1.00 | 6.919 | hypothesis sample |  |  |
| shells, owner walk | 0.024 | 0.024 | 1.00 | 26.19 | image sample |  |  |
| K1 whole | 0.029 | 0.029 | 1.00 | 38.75 | hypothesis sample | 1 | 1.02 |
| K2 whole | 0.028 | 0.028 | 1.00 | 37.36 | hypothesis sample | 0 | 1.02 |

#### check: n=32 N=64 kb1.5 c64 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell one-pair (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.008 | 0.008 | 1.00 | 49.65 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.006 | 0.006 | 1.00 | 8.303 | hypothesis sample |  |  |
| K2 samples, owner | 0.004 | 0.004 | 1.00 | 5.535 | hypothesis sample |  |  |
| shells, owner walk | 0.029 | 0.029 | 1.00 | 31 | image sample |  |  |
| K1 whole | 0.033 | 0.033 | 1.00 | 45.23 | hypothesis sample | 0 | 0.549 |
| K2 whole | 0.032 | 0.032 | 1.00 | 42.9 | hypothesis sample | 0 | 0.549 |

#### check: n=32 N=64 linear c64 I=5 R=290 T=9 shell<=10 mask=own zero-shell (K = 185, live hypotheses = 2610, live transforms = 290)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.015 | 0.015 | 1.00 | 0.2863 | slice sample |  |  |
| E coarse | 0.013 | 0.013 | 1.00 | 0.2481 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.731 | row sample |  |  |
| L live lists | 0.012 | 0.012 | 1.00 | 0.9416 | hypothesis |  |  |
| P power | 0.019 | 0.019 | 1.00 | 0.07253 | pair sample |  |  |
| P power K/4 | 0.010 | 0.010 | 1.00 | 0.03817 | pair sample | 0 | 1.37 |
| P power K/16 | 0.009 | 0.009 | 1.00 | 0.03436 | pair sample | 0 | 1.42 |
| P power K/64 | 0.018 | 0.018 | 1.00 | 0.06871 | pair sample | 0 | 1.42 |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.1108 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 0.3923 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.4805 | row sample |  |  |
| M2 cores 8x128 | 0.020 | 0.020 | 1.00 | 0.04241 | hypothesis sample | 0 | 1.42 |
| M3 3xTF32 8x128 | 0.018 | 0.018 | 1.00 | 0.03758 | hypothesis sample | 0 | 2.95 |
| M3 TF32 8x128 | 0.016 | 0.016 | 1.00 | 0.03393 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 32x128 | 0.031 | 0.031 | 1.00 | 0.06362 | hypothesis sample | 0 | 1.42 |
| M2 cores 32x128, Q p in scratch | 0.030 | 0.030 | 1.00 | 0.06124 | hypothesis sample | 0 | 1.42 |
| M3 3xTF32 32x128 | 0.043 | 0.043 | 1.00 | 0.08861 | hypothesis sample | 0 | 2.95 |
| M3 3xTF32 32x128, Q p in scratch | 0.032 | 0.032 | 1.00 | 0.06707 | hypothesis sample | 0 | 2.95 |
| M3 TF32 32x128 | 0.034 | 0.034 | 1.00 | 0.06979 | hypothesis sample | 0 | 1.51e+03 |
| M3 TF32 32x128, Q p in scratch | 0.025 | 0.025 | 1.00 | 0.0509 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 64x128 | 0.061 | 0.061 | 1.00 | 0.1272 | hypothesis sample | 0 | 1.42 |
| M3 3xTF32 64x128 | 0.083 | 0.083 | 1.00 | 0.1718 | hypothesis sample | 0 | 2.95 |
| M3 TF32 64x128 | 0.066 | 0.066 | 1.00 | 0.1357 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 128x64 | 0.067 | 0.067 | 1.00 | 0.1378 | hypothesis sample | 0 | 1.42 |
| M3 3xTF32 128x64 | 0.087 | 0.087 | 1.00 | 0.1803 | hypothesis sample | 0 | 2.95 |
| M3 TF32 128x64 | 0.072 | 0.072 | 1.00 | 0.1482 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 256x64 | 0.082 | 0.082 | 1.00 | 0.1696 | hypothesis sample | 0 | 1.42 |
| M3 3xTF32 256x64 | 0.099 | 0.099 | 1.00 | 0.2056 | hypothesis sample | 0 | 2.95 |
| M3 TF32 256x64 | 0.076 | 0.076 | 1.00 | 0.1569 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 8x128 K/4 parts | 0.015 | 0.015 | 1.00 | 0.03022 | hypothesis sample | 0 | 0.654 |
| M3 3xTF32 8x128 K/4 parts | 0.014 | 0.014 | 1.00 | 0.02962 | hypothesis sample | 0 | 1.11 |
| M3 TF32 8x128 K/4 parts | 0.014 | 0.014 | 1.00 | 0.02969 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 32x128 K/4 parts | 0.020 | 0.020 | 1.00 | 0.04241 | hypothesis sample | 0 | 0.654 |
| M3 3xTF32 32x128 K/4 parts | 0.027 | 0.027 | 1.00 | 0.05514 | hypothesis sample | 0 | 1.11 |
| M3 TF32 32x128 K/4 parts | 0.023 | 0.023 | 1.00 | 0.04831 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 64x128 K/4 parts | 0.035 | 0.035 | 1.00 | 0.07197 | hypothesis sample | 0 | 0.654 |
| M3 3xTF32 64x128 K/4 parts | 0.055 | 0.055 | 1.00 | 0.1145 | hypothesis sample | 0 | 1.11 |
| M3 TF32 64x128 K/4 parts | 0.050 | 0.050 | 1.00 | 0.1039 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 128x64 K/4 parts | 0.036 | 0.036 | 1.00 | 0.07423 | hypothesis sample | 0 | 0.654 |
| M3 3xTF32 128x64 K/4 parts | 0.057 | 0.057 | 1.00 | 0.117 | hypothesis sample | 0 | 1.11 |
| M3 TF32 128x64 K/4 parts | 0.052 | 0.052 | 1.00 | 0.1082 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 256x64 K/4 parts | 0.063 | 0.063 | 1.00 | 0.1309 | hypothesis sample | 0 | 0.654 |
| M3 3xTF32 256x64 K/4 parts | 0.094 | 0.094 | 1.00 | 0.1951 | hypothesis sample | 0 | 1.11 |
| M3 TF32 256x64 K/4 parts | 0.082 | 0.082 | 1.00 | 0.1694 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores K/4 atomicAdd | 0.022 | 0.022 | 1.00 | 0.04454 | hypothesis sample | 307 | 0.679 |
| M3 3xTF32 K/4 atomicAdd | 0.026 | 0.026 | 1.00 | 0.05481 | hypothesis sample | 120 | 1.06 |
| M2 cores 8x128 K/16 parts | 0.016 | 0.016 | 1.00 | 0.03387 | hypothesis sample | 0 | 0.575 |
| M3 3xTF32 8x128 K/16 parts | 0.019 | 0.019 | 1.00 | 0.04029 | hypothesis sample | 0 | 0.639 |
| M3 TF32 8x128 K/16 parts | 0.016 | 0.016 | 1.00 | 0.03347 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 32x128 K/16 parts | 0.020 | 0.020 | 1.00 | 0.04241 | hypothesis sample | 0 | 0.575 |
| M3 3xTF32 32x128 K/16 parts | 0.035 | 0.035 | 1.00 | 0.07211 | hypothesis sample | 0 | 0.639 |
| M3 TF32 32x128 K/16 parts | 0.031 | 0.031 | 1.00 | 0.06362 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 64x128 K/16 parts | 0.049 | 0.049 | 1.00 | 0.1018 | hypothesis sample | 0 | 0.575 |
| M3 3xTF32 64x128 K/16 parts | 0.087 | 0.087 | 1.00 | 0.1803 | hypothesis sample | 0 | 0.639 |
| M3 TF32 64x128 K/16 parts | 0.066 | 0.066 | 1.00 | 0.1357 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 128x64 K/16 parts | 0.052 | 0.052 | 1.00 | 0.1082 | hypothesis sample | 0 | 0.575 |
| M3 3xTF32 128x64 K/16 parts | 0.090 | 0.090 | 1.00 | 0.1866 | hypothesis sample | 0 | 0.639 |
| M3 TF32 128x64 K/16 parts | 0.069 | 0.069 | 1.00 | 0.1421 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 256x64 K/16 parts | 0.083 | 0.083 | 1.00 | 0.1718 | hypothesis sample | 0 | 0.575 |
| M3 3xTF32 256x64 K/16 parts | 0.138 | 0.138 | 1.00 | 0.2863 | hypothesis sample | 0 | 0.639 |
| M3 TF32 256x64 K/16 parts | 0.132 | 0.132 | 1.00 | 0.2736 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores K/16 atomicAdd | 0.021 | 0.021 | 1.00 | 0.04275 | hypothesis sample | 588 | 0.679 |
| M3 3xTF32 K/16 atomicAdd | 0.036 | 0.036 | 1.00 | 0.07416 | hypothesis sample | 674 | 0.644 |
| M2 cores 8x128 K/64 parts | 0.038 | 0.038 | 1.00 | 0.07807 | hypothesis sample | 0 | 0.575 |
| M3 3xTF32 8x128 K/64 parts | 0.048 | 0.048 | 1.00 | 0.09967 | hypothesis sample | 0 | 0.639 |
| M3 TF32 8x128 K/64 parts | 0.043 | 0.043 | 1.00 | 0.08854 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 32x128 K/64 parts | 0.048 | 0.048 | 1.00 | 0.09921 | hypothesis sample | 0 | 0.575 |
| M3 3xTF32 32x128 K/64 parts | 0.085 | 0.085 | 1.00 | 0.176 | hypothesis sample | 0 | 0.639 |
| M3 TF32 32x128 K/64 parts | 0.071 | 0.071 | 1.00 | 0.1461 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 64x128 K/64 parts | 0.114 | 0.114 | 1.00 | 0.2352 | hypothesis sample | 0 | 0.575 |
| M3 3xTF32 64x128 K/64 parts | 0.215 | 0.215 | 1.00 | 0.4454 | hypothesis sample | 0 | 0.639 |
| M3 TF32 64x128 K/64 parts | 0.156 | 0.156 | 1.00 | 0.3224 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 128x64 K/64 parts | 0.126 | 0.126 | 1.00 | 0.2602 | hypothesis sample | 0 | 0.575 |
| M3 3xTF32 128x64 K/64 parts | 0.236 | 0.236 | 1.00 | 0.4878 | hypothesis sample | 0 | 0.639 |
| M3 TF32 128x64 K/64 parts | 0.164 | 0.164 | 1.00 | 0.3393 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores 256x64 K/64 parts | 0.227 | 0.227 | 1.00 | 0.4702 | hypothesis sample | 0 | 0.575 |
| M3 3xTF32 256x64 K/64 parts | 0.419 | 0.419 | 1.00 | 0.8674 | hypothesis sample | 0 | 0.639 |
| M3 TF32 256x64 K/64 parts | 0.419 | 0.419 | 1.00 | 0.8674 | hypothesis sample | 0 | 1.51e+03 |
| M2 cores K/64 atomicAdd | 0.045 | 0.045 | 1.00 | 0.09358 | hypothesis sample | 0 | 0.613 |
| M3 3xTF32 K/64 atomicAdd | 0.084 | 0.084 | 1.00 | 0.1738 | hypothesis sample | 0 | 0.744 |
| M2 cores K/3 parts | 0.019 | 0.019 | 1.00 | 0.04029 | hypothesis sample | 0 | 0.725 |
| M2 cores K/3 atomicAdd | 0.020 | 0.020 | 1.00 | 0.04241 | hypothesis sample | 94 | 0.725 |
| M2 cores per 32 then double | 0.047 | 0.047 | 1.00 | 0.09755 | hypothesis sample | 0 | 0.619 |
| M2 cores, double products | 0.743 | 0.743 | 1.00 | 1.539 | hypothesis sample | 0 | 0.531 |
| M3 TF32 K/3 parts | 0.025 | 0.025 | 1.00 | 0.05083 | hypothesis sample | 0 | 1.51e+03 |
| M3 3xTF32 K/3 parts | 0.027 | 0.027 | 1.00 | 0.05514 | hypothesis sample | 0 | 1.77 |
| M3 3xTF32 per 32 then double | 0.076 | 0.076 | 1.00 | 0.1569 | hypothesis sample | 0 | 0.896 |
| M1 fused | 0.061 | 0.061 | 1.00 | 0.1272 | hypothesis sample | 0 | 8.3 |
| M1t fused, tables | 0.057 | 0.057 | 1.00 | 0.1184 | hypothesis sample | 0 | 0.477 |
| M1 fused, coarse | 0.058 | 0.058 | 1.00 | 0.1209 | hypothesis sample | 0 | 1.6e+04 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.06 ms (E 24 %); M3 3xTF32 0.06 ms (E 24 %); M3 TF32 0.06 ms (E 24 %); with E coarse and M3 3xTF32 0.06 ms (E 22 %); M1 fused + L + F 0.08 ms; M1t fused, tables + L + F 0.07 ms;

#### check: n=32 N=64 linear c64 I=5 R=290 T=9 shell<=10 mask=own zero-shell (K = 185, live hypotheses = 2610, live transforms = 290)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.011 | 0.011 | 1.00 | 0.8631 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.014 | 0.014 | 1.00 | 0.02823 | hypothesis sample |  |  |
| K2 samples, owner | 0.056 | 0.056 | 1.00 | 0.1164 | hypothesis sample |  |  |
| shells, owner walk | 0.024 | 0.024 | 1.00 | 26.33 | image sample |  |  |
| K1 whole | 0.037 | 0.037 | 1.00 | 0.07635 | hypothesis sample | 69 | 0.838 |
| K2 whole | 0.079 | 0.079 | 1.00 | 0.1633 | hypothesis sample | 0 | 0.627 |

#### check: n=32 N=64 linear c64 I=5 R=290 T=9 shell<=10 mask=own zero-shell one-pair (K = 185, live hypotheses = 2610, live transforms = 290)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.011 | 0.011 | 1.00 | 0.8631 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.013 | 0.013 | 1.00 | 0.02757 | hypothesis sample |  |  |
| K2 samples, owner | 0.056 | 0.056 | 1.00 | 0.1165 | hypothesis sample |  |  |
| shells, owner walk | 0.028 | 0.028 | 1.00 | 29.89 | image sample |  |  |
| K1 whole | 0.041 | 0.041 | 1.00 | 0.08483 | hypothesis sample | 12 | 0.457 |
| K2 whole | 0.083 | 0.083 | 1.00 | 0.1718 | hypothesis sample | 0 | 0.565 |

#### check: n=32 N=64 box c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.033 | 0.033 | 1.00 | 3.329 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 2.692 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 18.77 | hypothesis |  |  |
| P power | 0.101 | 0.101 | 1.00 | 1.974 | pair sample |  |  |
| P power K/4 | 0.032 | 0.032 | 1.00 | 0.6181 | pair sample | 0 | 0.777 |
| P power K/16 | 0.014 | 0.014 | 1.00 | 0.2791 | pair sample | 0 | 0.742 |
| P power K/64 | 0.019 | 0.019 | 1.00 | 0.3788 | pair sample | 0 | 0.777 |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.3199 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 6.827 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.638 | row sample |  |  |
| M2 cores 32x64 | 0.598 | 0.598 | 1.00 | 38.81 | hypothesis sample | 0 | 0.99 |
| M2 cores 32x64, Q p in scratch | 0.599 | 0.599 | 1.00 | 38.88 | hypothesis sample | 0 | 0.99 |
| M3d FP64 MMA 32x64 | 0.680 | 0.680 | 1.00 | 44.11 | hypothesis sample | 0 | 0.99 |
| M2 cores K/4 parts | 0.151 | 0.151 | 1.00 | 9.769 | hypothesis sample | 0 | 1.05 |
| M2 cores K/4 atomicAdd | 0.151 | 0.151 | 1.00 | 9.832 | hypothesis sample | 0 | 1.05 |
| M2 cores K/16 parts | 0.127 | 0.127 | 1.00 | 8.241 | hypothesis sample | 0 | 1.05 |
| M2 cores K/16 atomicAdd | 0.130 | 0.130 | 1.00 | 8.44 | hypothesis sample | 3 | 1.05 |
| M2 cores K/64 parts | 0.121 | 0.121 | 1.00 | 7.842 | hypothesis sample | 0 | 0.785 |
| M2 cores K/64 atomicAdd | 0.124 | 0.124 | 1.00 | 8.029 | hypothesis sample | 9 | 0.866 |
| M2 cores K/3 parts | 0.191 | 0.191 | 1.00 | 12.42 | hypothesis sample | 0 | 1.05 |
| M2 cores K/3 atomicAdd | 0.193 | 0.193 | 1.00 | 12.55 | hypothesis sample | 0 | 1.05 |
| M1 fused | 0.343 | 0.343 | 1.00 | 22.26 | hypothesis sample | 0 | 4.54 |
| M1t fused, tables | 0.303 | 0.303 | 1.00 | 19.67 | hypothesis sample | 0 | 1.05 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.19 ms (E 17 %); M3d FP64 MMA 0.75 ms (E 4 %); M1 fused + L + F 0.36 ms; M1t fused, tables + L + F 0.32 ms;

#### check: n=32 N=64 box c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.024 | 0.024 | 1.00 | 1.529 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.439 | hypothesis sample |  |  |
| shells, owner walk | 0.025 | 0.025 | 1.00 | 19.36 | image sample |  |  |
| K1 whole | 0.047 | 0.047 | 1.00 | 3.049 | hypothesis sample | 26 | 6.08 |
| K2 whole | 0.045 | 0.045 | 1.00 | 2.924 | hypothesis sample | 0 | 6.08 |

#### check: n=32 N=64 box c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 16.69 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.023 | 0.023 | 1.00 | 1.512 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.396 | hypothesis sample |  |  |
| shells, owner walk | 0.027 | 0.027 | 1.00 | 21.36 | image sample |  |  |
| K1 whole | 0.049 | 0.049 | 1.00 | 3.19 | hypothesis sample | 7 | 10.3 |
| K2 whole | 0.047 | 0.047 | 1.00 | 3.057 | hypothesis sample | 0 | 10.3 |

#### check: n=32 N=64 linear c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.050 | 0.050 | 1.00 | 5.097 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 2.72 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 18.77 | hypothesis |  |  |
| P power | 0.104 | 0.104 | 1.00 | 2.034 | pair sample |  |  |
| P power K/4 | 0.032 | 0.032 | 1.00 | 0.6305 | pair sample | 0 | 1 |
| P power K/16 | 0.014 | 0.014 | 1.00 | 0.2791 | pair sample | 0 | 1 |
| P power K/64 | 0.019 | 0.019 | 1.00 | 0.3788 | pair sample | 0 | 1 |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.2782 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 7.947 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.638 | row sample |  |  |
| M2 cores 32x64 | 0.599 | 0.599 | 1.00 | 38.88 | hypothesis sample | 0 | 1 |
| M2 cores 32x64, Q p in scratch | 0.597 | 0.597 | 1.00 | 38.75 | hypothesis sample | 0 | 1 |
| M3d FP64 MMA 32x64 | 0.680 | 0.680 | 1.00 | 44.11 | hypothesis sample | 0 | 1 |
| M2 cores K/4 parts | 0.149 | 0.149 | 1.00 | 9.691 | hypothesis sample | 0 | 0.831 |
| M2 cores K/4 atomicAdd | 0.151 | 0.151 | 1.00 | 9.832 | hypothesis sample | 1 | 0.831 |
| M2 cores K/16 parts | 0.127 | 0.127 | 1.00 | 8.241 | hypothesis sample | 0 | 0.692 |
| M2 cores K/16 atomicAdd | 0.129 | 0.129 | 1.00 | 8.357 | hypothesis sample | 5 | 0.692 |
| M2 cores K/64 parts | 0.121 | 0.121 | 1.00 | 7.842 | hypothesis sample | 0 | 0.692 |
| M2 cores K/64 atomicAdd | 0.122 | 0.122 | 1.00 | 7.892 | hypothesis sample | 12 | 0.831 |
| M2 cores K/3 parts | 0.190 | 0.190 | 1.00 | 12.36 | hypothesis sample | 0 | 0.692 |
| M2 cores K/3 atomicAdd | 0.191 | 0.191 | 1.00 | 12.43 | hypothesis sample | 0 | 0.692 |
| M1 fused | 0.465 | 0.465 | 1.00 | 30.15 | hypothesis sample | 0 | 11.5 |
| M1t fused, tables | 0.419 | 0.419 | 1.00 | 27.18 | hypothesis sample | 0 | 0.692 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.21 ms (E 24 %); M3d FP64 MMA 0.77 ms (E 7 %); M1 fused + L + F 0.48 ms; M1t fused, tables + L + F 0.43 ms;

#### check: n=32 N=64 linear c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.023 | 0.023 | 1.00 | 1.479 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.456 | hypothesis sample |  |  |
| shells, owner walk | 0.025 | 0.025 | 1.00 | 19.14 | image sample |  |  |
| K1 whole | 0.046 | 0.046 | 1.00 | 2.991 | hypothesis sample | 30 | 4.86 |
| K2 whole | 0.045 | 0.045 | 1.00 | 2.924 | hypothesis sample | 0 | 4.86 |

#### check: n=32 N=64 linear c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.009 | 0.009 | 1.00 | 15.36 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.023 | 0.023 | 1.00 | 1.462 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.396 | hypothesis sample |  |  |
| shells, owner walk | 0.027 | 0.027 | 1.00 | 21.38 | image sample |  |  |
| K1 whole | 0.048 | 0.048 | 1.00 | 3.124 | hypothesis sample | 6 | 8.78 |
| K2 whole | 0.048 | 0.048 | 1.00 | 3.115 | hypothesis sample | 0 | 8.78 |

#### check: n=32 N=64 kb1.5 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.071 | 0.071 | 1.00 | 7.207 | slice sample |  |  |
| Q image side | 0.010 | 0.010 | 1.00 | 2.972 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 18.77 | hypothesis |  |  |
| P power | 0.104 | 0.104 | 1.00 | 2.034 | pair sample |  |  |
| P power K/4 | 0.032 | 0.032 | 1.00 | 0.6143 | pair sample | 0 | 1.32 |
| P power K/16 | 0.014 | 0.014 | 1.00 | 0.2779 | pair sample | 0 | 1.2 |
| P power K/64 | 0.019 | 0.019 | 1.00 | 0.3788 | pair sample | 0 | 1.2 |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.2782 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 6.827 | hypothesis |  |  |
| Q p into scratch | 0.005 | 0.005 | 1.00 | 0.7626 | row sample |  |  |
| M2 cores 32x64 | 0.599 | 0.599 | 1.00 | 38.86 | hypothesis sample | 0 | 1.2 |
| M2 cores 32x64, Q p in scratch | 0.597 | 0.597 | 1.00 | 38.75 | hypothesis sample | 0 | 1.2 |
| M3d FP64 MMA 32x64 | 0.680 | 0.680 | 1.00 | 44.12 | hypothesis sample | 0 | 1.2 |
| M2 cores K/4 parts | 0.150 | 0.150 | 1.00 | 9.703 | hypothesis sample | 0 | 1.2 |
| M2 cores K/4 atomicAdd | 0.152 | 0.152 | 1.00 | 9.836 | hypothesis sample | 2 | 1.2 |
| M2 cores K/16 parts | 0.127 | 0.127 | 1.00 | 8.241 | hypothesis sample | 0 | 1.2 |
| M2 cores K/16 atomicAdd | 0.128 | 0.128 | 1.00 | 8.307 | hypothesis sample | 2 | 1.2 |
| M2 cores K/64 parts | 0.121 | 0.121 | 1.00 | 7.842 | hypothesis sample | 0 | 1.2 |
| M2 cores K/64 atomicAdd | 0.122 | 0.122 | 1.00 | 7.909 | hypothesis sample | 11 | 1.2 |
| M2 cores K/3 parts | 0.190 | 0.190 | 1.00 | 12.36 | hypothesis sample | 0 | 1.2 |
| M2 cores K/3 atomicAdd | 0.193 | 0.193 | 1.00 | 12.54 | hypothesis sample | 0 | 1.2 |
| M1 fused | 0.822 | 0.822 | 1.00 | 53.37 | hypothesis sample | 0 | 5.05 |
| M1t fused, tables | 0.780 | 0.780 | 1.00 | 50.64 | hypothesis sample | 0 | 1.32 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.23 ms (E 31 %); M3d FP64 MMA 0.79 ms (E 9 %); M1 fused + L + F 0.84 ms; M1t fused, tables + L + F 0.80 ms;

#### check: n=32 N=64 kb1.5 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.023 | 0.023 | 1.00 | 1.522 | hypothesis sample |  |  |
| K2 samples, owner | 0.023 | 0.023 | 1.00 | 1.462 | hypothesis sample |  |  |
| shells, owner walk | 0.026 | 0.026 | 1.00 | 19.94 | image sample |  |  |
| K1 whole | 0.047 | 0.047 | 1.00 | 3.057 | hypothesis sample | 39 | 5.86 |
| K2 whole | 0.045 | 0.045 | 1.00 | 2.924 | hypothesis sample | 0 | 5.86 |

#### check: n=32 N=64 kb1.5 c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.009 | 0.009 | 1.00 | 15.36 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.023 | 0.023 | 1.00 | 1.512 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.396 | hypothesis sample |  |  |
| shells, owner walk | 0.028 | 0.028 | 1.00 | 21.53 | image sample |  |  |
| K1 whole | 0.049 | 0.049 | 1.00 | 3.178 | hypothesis sample | 11 | 11.9 |
| K2 whole | 0.048 | 0.048 | 1.00 | 3.119 | hypothesis sample | 0 | 13.1 |

#### check: n=32 N=64 kb2 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.125 | 0.125 | 1.00 | 12.69 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 2.682 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 18.56 | hypothesis |  |  |
| P power | 0.105 | 0.105 | 1.00 | 2.054 | pair sample |  |  |
| P power K/4 | 0.032 | 0.032 | 1.00 | 0.6181 | pair sample | 0 | 1.06 |
| P power K/16 | 0.014 | 0.014 | 1.00 | 0.2791 | pair sample | 0 | 1.01 |
| P power K/64 | 0.019 | 0.019 | 1.00 | 0.3788 | pair sample | 0 | 1.01 |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.2782 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 6.827 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.628 | row sample |  |  |
| M2 cores 32x64 | 0.599 | 0.599 | 1.00 | 38.87 | hypothesis sample | 0 | 1.25 |
| M2 cores 32x64, Q p in scratch | 0.560 | 0.560 | 1.00 | 36.35 | hypothesis sample | 0 | 1.25 |
| M3d FP64 MMA 32x64 | 0.642 | 0.642 | 1.00 | 41.67 | hypothesis sample | 0 | 1.25 |
| M2 cores K/4 parts | 0.150 | 0.150 | 1.00 | 9.703 | hypothesis sample | 0 | 1.33 |
| M2 cores K/4 atomicAdd | 0.151 | 0.151 | 1.00 | 9.769 | hypothesis sample | 3 | 1.33 |
| M2 cores K/16 parts | 0.128 | 0.128 | 1.00 | 8.307 | hypothesis sample | 0 | 1.33 |
| M2 cores K/16 atomicAdd | 0.128 | 0.128 | 1.00 | 8.326 | hypothesis sample | 3 | 1.33 |
| M2 cores K/64 parts | 0.120 | 0.120 | 1.00 | 7.776 | hypothesis sample | 0 | 1.33 |
| M2 cores K/64 atomicAdd | 0.123 | 0.123 | 1.00 | 7.975 | hypothesis sample | 11 | 1.33 |
| M2 cores K/3 parts | 0.191 | 0.191 | 1.00 | 12.4 | hypothesis sample | 0 | 1.33 |
| M2 cores K/3 atomicAdd | 0.193 | 0.193 | 1.00 | 12.49 | hypothesis sample | 1 | 1.33 |
| M1 fused | 1.245 | 1.245 | 1.00 | 80.81 | hypothesis sample | 0 | 3.22 |
| M1t fused, tables | 1.202 | 1.202 | 1.00 | 78.02 | hypothesis sample | 0 | 1.14 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.28 ms (E 44 %); M3d FP64 MMA 0.81 ms (E 16 %); M1 fused + L + F 1.26 ms; M1t fused, tables + L + F 1.22 ms;

#### check: n=32 N=64 kb2 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.01 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.023 | 0.023 | 1.00 | 1.522 | hypothesis sample |  |  |
| K2 samples, owner | 0.023 | 0.023 | 1.00 | 1.462 | hypothesis sample |  |  |
| shells, owner walk | 0.025 | 0.025 | 1.00 | 19.26 | image sample |  |  |
| K1 whole | 0.047 | 0.047 | 1.00 | 3.04 | hypothesis sample | 41 | 6.36 |
| K2 whole | 0.045 | 0.045 | 1.00 | 2.924 | hypothesis sample | 0 | 5.07 |

#### check: n=32 N=64 kb2 c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 17.07 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.023 | 0.023 | 1.00 | 1.462 | hypothesis sample |  |  |
| K2 samples, owner | 0.023 | 0.023 | 1.00 | 1.462 | hypothesis sample |  |  |
| shells, owner walk | 0.028 | 0.028 | 1.00 | 21.53 | image sample |  |  |
| K1 whole | 0.049 | 0.049 | 1.00 | 3.19 | hypothesis sample | 8 | 9.01 |
| K2 whole | 0.047 | 0.047 | 1.00 | 3.065 | hypothesis sample | 0 | 9.01 |

#### check: n=32 N=63 linear c128 I=2 R=140 T=37 (K = 428, live hypotheses = 10360)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.170 | 0.170 | 1.00 | 2.837 | slice sample |  |  |
| Q image side | 0.011 | 0.011 | 1.00 | 0.6748 | row sample |  |  |
| L live lists | 0.015 | 0.015 | 1.00 | 1.47 | hypothesis |  |  |
| P power | 0.186 | 0.186 | 1.00 | 1.555 | pair sample |  |  |
| P power K/4 | 0.051 | 0.051 | 1.00 | 0.4272 | pair sample | 0 | 1.99 |
| P power K/16 | 0.033 | 0.033 | 1.00 | 0.2716 | pair sample | 0 | 1.95 |
| P power K/64 | 0.035 | 0.035 | 1.00 | 0.2905 | pair sample | 0 | 1.95 |
| M0 floor | 0.010 | 0.010 | 1.00 | 0.1648 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.5931 | hypothesis |  |  |
| Q p into scratch | 0.009 | 0.009 | 1.00 | 0.2809 | row sample |  |  |
| M2 cores 32x64 | 0.574 | 0.574 | 1.00 | 0.1296 | hypothesis sample | 0 | 1.95 |
| M2 cores 32x64, Q p in scratch | 0.577 | 0.577 | 1.00 | 0.13 | hypothesis sample | 0 | 1.95 |
| M3d FP64 MMA 32x64 | 0.656 | 0.656 | 1.00 | 0.148 | hypothesis sample | 0 | 1.95 |
| M2 cores K/4 parts | 0.421 | 0.421 | 1.00 | 0.09492 | hypothesis sample | 0 | 1.89 |
| M2 cores K/4 atomicAdd | 0.423 | 0.423 | 1.00 | 0.09535 | hypothesis sample | 0 | 1.89 |
| M2 cores K/16 parts | 0.353 | 0.353 | 1.00 | 0.07967 | hypothesis sample | 0 | 1.75 |
| M2 cores K/16 atomicAdd | 0.357 | 0.357 | 1.00 | 0.08058 | hypothesis sample | 935 | 1.75 |
| M2 cores K/64 parts | 0.343 | 0.343 | 1.00 | 0.07729 | hypothesis sample | 0 | 1.75 |
| M2 cores K/64 atomicAdd | 0.345 | 0.345 | 1.00 | 0.07783 | hypothesis sample | 3218 | 1.75 |
| M2 cores K/3 parts | 0.371 | 0.371 | 1.00 | 0.0836 | hypothesis sample | 0 | 1.89 |
| M2 cores K/3 atomicAdd | 0.372 | 0.372 | 1.00 | 0.08386 | hypothesis sample | 0 | 1.89 |
| M1 fused | 2.181 | 2.181 | 1.00 | 0.4919 | hypothesis sample | 0 | 22.8 |
| M1t fused, tables | 1.626 | 1.626 | 1.00 | 0.3667 | hypothesis sample | 0 | 1.99 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.58 ms (E 29 %); M3d FP64 MMA 0.89 ms (E 19 %); M1 fused + L + F 2.20 ms; M1t fused, tables + L + F 1.65 ms;

#### check: n=32 N=63 linear c128 I=2 R=140 T=37 mask=fine (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 1.375 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.079 | 0.079 | 1.00 | 0.8609 | hypothesis sample |  |  |
| K2 samples, owner | 0.054 | 0.054 | 1.00 | 0.5915 | hypothesis sample |  |  |
| shells, owner walk | 0.025 | 0.025 | 1.00 | 29.76 | image sample |  |  |
| K1 whole | 0.079 | 0.079 | 1.00 | 0.8609 | hypothesis sample | 23 | 20.7 |
| K2 whole | 0.078 | 0.078 | 1.00 | 0.8497 | hypothesis sample | 0 | 20.7 |

#### check: n=32 N=63 linear c128 I=2 R=140 T=37 mask=fine one-pair (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 1.285 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.055 | 0.055 | 1.00 | 0.6037 | hypothesis sample |  |  |
| K2 samples, owner | 0.062 | 0.062 | 1.00 | 0.682 | hypothesis sample |  |  |
| shells, owner walk | 0.026 | 0.026 | 1.00 | 30.92 | image sample |  |  |
| K1 whole | 0.079 | 0.079 | 1.00 | 0.8609 | hypothesis sample | 14 | 17.6 |
| K2 whole | 0.079 | 0.079 | 1.00 | 0.8609 | hypothesis sample | 0 | 18.1 |

#### check: n=33 N=66 linear c128 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.022 | 0.022 | 1.00 | 16.04 | slice sample |  |  |
| Q image side | 0.017 | 0.017 | 1.00 | 0.2539 | row sample |  |  |
| L live lists | 0.024 | 0.024 | 1.00 | 1.123 | hypothesis |  |  |
| P power | 0.090 | 0.090 | 1.00 | 1.437 | pair sample |  |  |
| P power K/4 | 0.025 | 0.025 | 1.00 | 0.3948 | pair sample | 0 | 1.33 |
| P power K/16 | 0.012 | 0.012 | 1.00 | 0.1958 | pair sample | 0 | 1.33 |
| P power K/64 | 0.013 | 0.013 | 1.00 | 0.2127 | pair sample | 0 | 1.55 |
| M0 floor | 0.010 | 0.010 | 1.00 | 0.3182 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.291 | hypothesis |  |  |
| Q p into scratch | 0.052 | 0.052 | 1.00 | 0.3894 | row sample |  |  |
| M2 cores 32x64 | 0.596 | 0.596 | 1.00 | 5.602 | hypothesis sample | 0 | 1.44 |
| M2 cores 32x64, Q p in scratch | 0.597 | 0.597 | 1.00 | 5.611 | hypothesis sample | 0 | 1.44 |
| M3d FP64 MMA 32x64 | 0.682 | 0.682 | 1.00 | 6.41 | hypothesis sample | 0 | 1.44 |
| M2 cores K/4 parts | 0.429 | 0.429 | 1.00 | 4.033 | hypothesis sample | 0 | 1.21 |
| M2 cores K/4 atomicAdd | 0.433 | 0.433 | 1.00 | 4.072 | hypothesis sample | 0 | 1.21 |
| M2 cores K/16 parts | 0.207 | 0.207 | 1.00 | 1.944 | hypothesis sample | 0 | 1.33 |
| M2 cores K/16 atomicAdd | 0.211 | 0.211 | 1.00 | 1.983 | hypothesis sample | 70 | 1.33 |
| M2 cores K/64 parts | 0.195 | 0.195 | 1.00 | 1.831 | hypothesis sample | 0 | 1.33 |
| M2 cores K/64 atomicAdd | 0.197 | 0.197 | 1.00 | 1.848 | hypothesis sample | 114 | 1.33 |
| M2 cores K/3 parts | 0.569 | 0.569 | 1.00 | 5.352 | hypothesis sample | 0 | 1.21 |
| M2 cores K/3 atomicAdd | 0.573 | 0.573 | 1.00 | 5.39 | hypothesis sample | 0 | 1.21 |
| M1 fused | 3.271 | 3.271 | 1.00 | 30.75 | hypothesis sample | 0 | 56.1 |
| M1t fused, tables | 2.139 | 2.139 | 1.00 | 20.11 | hypothesis sample | 0 | 0.725 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.28 ms (E 8 %); M3d FP64 MMA 0.76 ms (E 3 %); M1 fused + L + F 3.30 ms; M1t fused, tables + L + F 2.17 ms;

#### check: n=33 N=66 linear c128 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.022 | 0.022 | 1.00 | 1.024 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.196 | 0.196 | 1.00 | 1.838 | hypothesis sample |  |  |
| K2 samples, owner | 0.090 | 0.090 | 1.00 | 0.847 | hypothesis sample |  |  |
| shells, segments | 0.016 | 0.016 | 1.00 | 18.33 | image sample |  |  |
| K1 whole | 0.205 | 0.205 | 1.00 | 1.924 | hypothesis sample | 0 | 34.8 |
| K2 whole | 0.101 | 0.101 | 1.00 | 0.9529 | hypothesis sample | 0 | 34.8 |
| K3 whole | 1.325 | 1.325 | 1.00 | 12.46 | hypothesis sample | 0 | 35.5 |

#### check: n=33 N=66 linear c128 I=2 R=70 T=150 mask=fine one-pair by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.021 | 0.021 | 1.00 | 1.016 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.196 | 0.196 | 1.00 | 1.838 | hypothesis sample |  |  |
| K2 samples, owner | 0.089 | 0.089 | 1.00 | 0.8389 | hypothesis sample |  |  |
| shells, segments | 0.019 | 0.019 | 1.00 | 21.76 | image sample |  |  |
| K1 whole | 0.210 | 0.210 | 1.00 | 1.973 | hypothesis sample | 0 | 34.8 |
| K2 whole | 0.108 | 0.108 | 1.00 | 1.011 | hypothesis sample | 0 | 34.8 |
| K3 whole | 1.319 | 1.319 | 1.00 | 12.39 | hypothesis sample | 0 | 35.5 |

#### check: n=32 N=64 linear c128 I=5 R=33 T=9 shell<=10 zero-shell by-shell (K = 185, live hypotheses = 1485)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.027 | 0.027 | 1.00 | 4.487 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 3.558 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 6.766 | hypothesis |  |  |
| P power | 0.047 | 0.047 | 1.00 | 1.543 | pair sample |  |  |
| P power K/4 | 0.017 | 0.017 | 1.00 | 0.5703 | pair sample | 0 | 2.01 |
| P power K/16 | 0.010 | 0.010 | 1.00 | 0.3355 | pair sample | 0 | 2.01 |
| P power K/64 | 0.019 | 0.019 | 1.00 | 0.6374 | pair sample | 0 | 2.01 |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.5872 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 2.758 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.492 | row sample |  |  |
| M2 cores 32x64 | 0.254 | 0.254 | 1.00 | 0.9244 | hypothesis sample | 0 | 2.01 |
| M2 cores 32x64, Q p in scratch | 0.252 | 0.252 | 1.00 | 0.9169 | hypothesis sample | 0 | 2.01 |
| M3d FP64 MMA 32x64 | 0.291 | 0.291 | 1.00 | 1.058 | hypothesis sample | 0 | 2.01 |
| M2 cores K/4 parts | 0.069 | 0.069 | 1.00 | 0.2497 | hypothesis sample | 0 | 1.21 |
| M2 cores K/4 atomicAdd | 0.070 | 0.070 | 1.00 | 0.2564 | hypothesis sample | 50 | 1.21 |
| M2 cores K/16 parts | 0.047 | 0.047 | 1.00 | 0.1715 | hypothesis sample | 0 | 1.28 |
| M2 cores K/16 atomicAdd | 0.049 | 0.049 | 1.00 | 0.1789 | hypothesis sample | 327 | 1.35 |
| M2 cores K/64 parts | 0.059 | 0.059 | 1.00 | 0.2162 | hypothesis sample | 0 | 1.35 |
| M2 cores K/64 atomicAdd | 0.060 | 0.060 | 1.00 | 0.2199 | hypothesis sample | 503 | 1.21 |
| M2 cores K/3 parts | 0.089 | 0.089 | 1.00 | 0.3243 | hypothesis sample | 0 | 1.28 |
| M2 cores K/3 atomicAdd | 0.090 | 0.090 | 1.00 | 0.328 | hypothesis sample | 0 | 1.28 |
| M1 fused | 0.248 | 0.248 | 1.00 | 0.9019 | hypothesis sample | 0 | 9.12 |
| M1t fused, tables | 0.211 | 0.211 | 1.00 | 0.7678 | hypothesis sample | 0 | 1.29 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.11 ms (E 25 %); M3d FP64 MMA 0.35 ms (E 8 %); M1 fused + L + F 0.26 ms; M1t fused, tables + L + F 0.23 ms;

#### check: n=32 N=64 linear c128 I=5 R=33 T=9 shell<=10 mask=fine zero-shell by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 6.788 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.015 | 0.015 | 1.00 | 2.432 | hypothesis sample |  |  |
| K2 samples, owner | 0.010 | 0.010 | 1.00 | 1.628 | hypothesis sample |  |  |
| shells, segments | 0.008 | 0.008 | 1.00 | 8.579 | image sample |  |  |
| K1 whole | 0.022 | 0.022 | 1.00 | 3.419 | hypothesis sample | 0 | 4.01 |
| K2 whole | 0.016 | 0.016 | 1.00 | 2.605 | hypothesis sample | 0 | 4.01 |
| K3 whole | 0.067 | 0.067 | 1.00 | 10.59 | hypothesis sample | 0 | 4.01 |

#### check: n=32 N=64 linear c128 I=5 R=33 T=9 shell<=10 mask=fine zero-shell one-pair by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 6.896 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.015 | 0.015 | 1.00 | 2.427 | hypothesis sample |  |  |
| K2 samples, owner | 0.010 | 0.010 | 1.00 | 1.628 | hypothesis sample |  |  |
| shells, segments | 0.024 | 0.024 | 1.00 | 26.36 | image sample |  |  |
| K1 whole | 0.036 | 0.036 | 1.00 | 5.698 | hypothesis sample | 0 | 6.49 |
| K2 whole | 0.033 | 0.033 | 1.00 | 5.21 | hypothesis sample | 0 | 6.49 |
| K3 whole | 0.068 | 0.068 | 1.00 | 10.74 | hypothesis sample | 0 | 7.3 |

#### check: n=32 N=64 kb1.5 c128 I=5 R=33 T=1 shell<=10 own-lists zero-shell (K = 185, live hypotheses = 165)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.058 | 0.058 | 1.00 | 9.529 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 7.38 | row sample |  |  |
| L live lists | 0.008 | 0.008 | 1.00 | 49.65 | hypothesis |  |  |
| P power | 0.048 | 0.048 | 1.00 | 1.566 | pair sample |  |  |
| P power K/4 | 0.017 | 0.017 | 1.00 | 0.5703 | pair sample | 0 | 1.74 |
| P power K/16 | 0.010 | 0.010 | 1.00 | 0.3355 | pair sample | 0 | 1.49 |
| P power K/64 | 0.020 | 0.020 | 1.00 | 0.6709 | pair sample | 0 | 1.49 |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.5826 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 24.82 | hypothesis |  |  |
| Q p into scratch | 0.003 | 0.003 | 1.00 | 3.321 | row sample |  |  |
| M2 cores 32x64 | 0.253 | 0.253 | 1.00 | 8.286 | hypothesis sample | 0 | 1.25 |
| M2 cores 32x64, Q p in scratch | 0.252 | 0.252 | 1.00 | 8.252 | hypothesis sample | 0 | 1.25 |
| M3d FP64 MMA 32x64 | 0.290 | 0.290 | 1.00 | 9.498 | hypothesis sample | 0 | 1.25 |
| M2 cores K/4 parts | 0.128 | 0.128 | 1.00 | 4.193 | hypothesis sample | 0 | 1.06 |
| M2 cores K/4 atomicAdd | 0.129 | 0.129 | 1.00 | 4.227 | hypothesis sample | 1 | 1.06 |
| M2 cores K/16 parts | 0.109 | 0.109 | 1.00 | 3.556 | hypothesis sample | 0 | 1.21 |
| M2 cores K/16 atomicAdd | 0.112 | 0.112 | 1.00 | 3.657 | hypothesis sample | 16 | 1.21 |
| M2 cores K/64 parts | 0.104 | 0.104 | 1.00 | 3.422 | hypothesis sample | 0 | 1.41 |
| M2 cores K/64 atomicAdd | 0.106 | 0.106 | 1.00 | 3.489 | hypothesis sample | 41 | 1.21 |
| M2 cores K/3 parts | 0.089 | 0.089 | 1.00 | 2.913 | hypothesis sample | 0 | 1.21 |
| M2 cores K/3 atomicAdd | 0.090 | 0.090 | 1.00 | 2.946 | hypothesis sample | 0 | 1.21 |
| M1 fused | 0.452 | 0.452 | 1.00 | 14.82 | hypothesis sample | 0 | 3.83 |
| M1t fused, tables | 0.438 | 0.438 | 1.00 | 14.36 | hypothesis sample | 0 | 1.05 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 0.18 ms (E 33 %); M3d FP64 MMA 0.38 ms (E 15 %); M1 fused + L + F 0.46 ms; M1t fused, tables + L + F 0.45 ms;

#### check: n=32 N=64 kb1.5 c128 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.009 | 0.009 | 1.00 | 55.85 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.008 | 0.008 | 1.00 | 11.07 | hypothesis sample |  |  |
| K2 samples, owner | 0.006 | 0.006 | 1.00 | 8.303 | hypothesis sample |  |  |
| shells, owner walk | 0.024 | 0.024 | 1.00 | 25.46 | image sample |  |  |
| K1 whole | 0.030 | 0.030 | 1.00 | 41.12 | hypothesis sample | 2 | 1.69 |
| K2 whole | 0.029 | 0.029 | 1.00 | 38.75 | hypothesis sample | 0 | 1.69 |

#### check: n=32 N=64 kb1.5 c128 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell one-pair (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.009 | 0.009 | 1.00 | 55.85 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.008 | 0.008 | 1.00 | 11.07 | hypothesis sample |  |  |
| K2 samples, owner | 0.006 | 0.006 | 1.00 | 8.259 | hypothesis sample |  |  |
| shells, owner walk | 0.028 | 0.028 | 1.00 | 29.89 | image sample |  |  |
| K1 whole | 0.035 | 0.035 | 1.00 | 47.05 | hypothesis sample | 0 | 2.32 |
| K2 whole | 0.032 | 0.032 | 1.00 | 42.9 | hypothesis sample | 0 | 2.32 |

#### check: n=32 N=64 linear c128 I=5 R=290 T=9 shell<=10 mask=own zero-shell (K = 185, live hypotheses = 2610, live transforms = 290)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.150 | 0.150 | 1.00 | 2.793 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 3.546 | row sample |  |  |
| L live lists | 0.015 | 0.015 | 1.00 | 1.155 | hypothesis |  |  |
| P power | 0.085 | 0.085 | 1.00 | 0.3156 | pair sample |  |  |
| P power K/4 | 0.026 | 0.026 | 1.00 | 0.09543 | pair sample | 0 | 1.3 |
| P power K/16 | 0.026 | 0.026 | 1.00 | 0.09543 | pair sample | 0 | 1.24 |
| P power K/64 | 0.046 | 0.046 | 1.00 | 0.1718 | pair sample | 0 | 1.24 |
| M0 floor | 0.013 | 0.013 | 1.00 | 0.2416 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.4708 | hypothesis |  |  |
| Q p into scratch | 0.005 | 0.005 | 1.00 | 0.5881 | row sample |  |  |
| M2 cores 32x64 | 0.257 | 0.257 | 1.00 | 0.5323 | hypothesis sample | 0 | 1.36 |
| M2 cores 32x64, Q p in scratch | 0.261 | 0.261 | 1.00 | 0.5408 | hypothesis sample | 0 | 1.36 |
| M3d FP64 MMA 32x64 | 0.295 | 0.295 | 1.00 | 0.6108 | hypothesis sample | 0 | 1.36 |
| M2 cores K/4 parts | 0.190 | 0.190 | 1.00 | 0.3945 | hypothesis sample | 0 | 1.36 |
| M2 cores K/4 atomicAdd | 0.194 | 0.194 | 1.00 | 0.4008 | hypothesis sample | 62 | 1.36 |
| M2 cores K/16 parts | 0.101 | 0.101 | 1.00 | 0.21 | hypothesis sample | 0 | 1.36 |
| M2 cores K/16 atomicAdd | 0.106 | 0.106 | 1.00 | 0.2206 | hypothesis sample | 695 | 1.36 |
| M2 cores K/64 parts | 0.111 | 0.111 | 1.00 | 0.229 | hypothesis sample | 0 | 1.36 |
| M2 cores K/64 atomicAdd | 0.113 | 0.113 | 1.00 | 0.2333 | hypothesis sample | 834 | 1.36 |
| M2 cores K/3 parts | 0.168 | 0.168 | 1.00 | 0.3478 | hypothesis sample | 0 | 1.29 |
| M2 cores K/3 atomicAdd | 0.171 | 0.171 | 1.00 | 0.3541 | hypothesis sample | 25 | 1.29 |
| M1 fused | 0.613 | 0.613 | 1.00 | 1.27 | hypothesis sample | 0 | 11 |
| M1t fused, tables | 0.564 | 0.564 | 1.00 | 1.169 | hypothesis sample | 0 | 1.1 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 0.31 ms (E 49 %); M3d FP64 MMA 0.50 ms (E 30 %); M1 fused + L + F 0.63 ms; M1t fused, tables + L + F 0.59 ms;

#### check: n=32 N=64 linear c128 I=5 R=290 T=9 shell<=10 mask=own zero-shell (K = 185, live hypotheses = 2610, live transforms = 290)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 0.9416 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.063 | 0.063 | 1.00 | 0.1312 | hypothesis sample |  |  |
| K2 samples, owner | 0.127 | 0.127 | 1.00 | 0.263 | hypothesis sample |  |  |
| shells, owner walk | 0.024 | 0.024 | 1.00 | 25.46 | image sample |  |  |
| K1 whole | 0.085 | 0.085 | 1.00 | 0.176 | hypothesis sample | 59 | 51.4 |
| K2 whole | 0.151 | 0.151 | 1.00 | 0.3117 | hypothesis sample | 0 | 51.4 |

#### check: n=32 N=64 linear c128 I=5 R=290 T=9 shell<=10 mask=own zero-shell one-pair (K = 185, live hypotheses = 2610, live transforms = 290)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 0.9416 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.063 | 0.063 | 1.00 | 0.1315 | hypothesis sample |  |  |
| K2 samples, owner | 0.128 | 0.128 | 1.00 | 0.2649 | hypothesis sample |  |  |
| shells, owner walk | 0.028 | 0.028 | 1.00 | 30.06 | image sample |  |  |
| K1 whole | 0.090 | 0.090 | 1.00 | 0.1866 | hypothesis sample | 16 | 42.9 |
| K2 whole | 0.154 | 0.154 | 1.00 | 0.3181 | hypothesis sample | 0 | 41.7 |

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
| E exact | 14.973 | 14.684 | 1.06 | 2.225 | slice sample |  |  |
| E coarse | 7.933 | 7.906 | 1.04 | 1.179 | slice sample |  |  |
| Q image side | 0.036 | 0.036 | 1.06 | 0.1363 | row sample |  |  |
| L live lists | 0.036 | 0.035 | 1.06 | 0.1367 | hypothesis |  |  |
| P power | 1.127 | 1.118 | 1.03 | 0.02094 | pair sample |  |  |
| P power K/4 | 1.056 | 1.046 | 1.02 | 0.01961 | pair sample | 0 | 1.46 |
| P power K/16 | 1.558 | 1.550 | 1.01 | 0.02893 | pair sample | 0 | 1.46 |
| P power K/64 | 1.663 | 1.652 | 1.01 | 0.03089 | pair sample | 0 | 1.45 |
| M0 floor | 0.638 | 0.638 | 1.00 | 0.09406 | row sample |  |  |
| F fold | 0.053 | 0.052 | 1.04 | 0.2031 | hypothesis |  |  |
| Q p into scratch | 0.309 | 0.307 | 1.01 | 0.1838 | row sample |  |  |
| M2 cores 8x128 | 25.609 | 24.151 | 1.10 | 0.01486 | hypothesis sample | 0 | 1.43 |
| M3 3xTF32 8x128 | 35.600 | 34.983 | 1.06 | 0.02066 | hypothesis sample | 0 | 18.7 |
| M3 TF32 8x128 | 30.630 | 30.052 | 1.03 | 0.01778 | hypothesis sample | 0 | 315 |
| M2 cores 32x128 | 6.821 | 6.672 | 1.10 | 0.003959 | hypothesis sample | 0 | 1.43 |
| M3 3xTF32 32x128 | 5.843 | 5.541 | 1.10 | 0.003392 | hypothesis sample | 0 | 18.7 |
| M3 TF32 32x128 | 7.686 | 7.059 | 1.12 | 0.004461 | hypothesis sample | 0 | 315 |
| M2 cores 64x128 | 4.702 | 4.645 | 1.02 | 0.002729 | hypothesis sample | 0 | 1.43 |
| M3 3xTF32 64x128 | 4.353 | 4.304 | 1.03 | 0.002527 | hypothesis sample | 0 | 18.7 |
| M3 TF32 64x128 | 2.557 | 2.525 | 1.02 | 0.001484 | hypothesis sample | 0 | 315 |
| M2 cores 128x64 | 3.906 | 3.884 | 1.01 | 0.002267 | hypothesis sample | 0 | 1.43 |
| M2 cores 128x64, Q p in scratch | 4.040 | 4.011 | 1.01 | 0.002345 | hypothesis sample | 0 | 1.43 |
| M3 3xTF32 128x64 | 3.546 | 3.501 | 1.02 | 0.002058 | hypothesis sample | 0 | 18.7 |
| M3 3xTF32 128x64, Q p in scratch | 3.972 | 3.894 | 1.03 | 0.002306 | hypothesis sample | 0 | 18.7 |
| M3 TF32 128x64 | 2.410 | 2.403 | 1.01 | 0.001399 | hypothesis sample | 0 | 315 |
| M3 TF32 128x64, Q p in scratch | 3.554 | 3.495 | 1.03 | 0.002063 | hypothesis sample | 0 | 315 |
| M2 cores 256x64 | 4.542 | 4.517 | 1.03 | 0.002637 | hypothesis sample | 0 | 1.43 |
| M3 3xTF32 256x64 | 4.774 | 4.733 | 1.01 | 0.002771 | hypothesis sample | 0 | 18.7 |
| M3 TF32 256x64 | 3.001 | 2.974 | 1.02 | 0.001742 | hypothesis sample | 0 | 315 |
| M2 cores per 64 then double | 5.778 | 5.755 | 1.01 | 0.003354 | hypothesis sample | 0 | 0.115 |
| M3 3xTF32 per 64 then double | 7.593 | 7.498 | 1.02 | 0.004407 | hypothesis sample | 0 | 0.225 |
| M2 cores per 256 then double | 4.435 | 4.388 | 1.02 | 0.002574 | hypothesis sample | 0 | 0.275 |
| M3 3xTF32 per 256 then double | 4.162 | 4.138 | 1.01 | 0.002416 | hypothesis sample | 0 | 0.838 |
| M2 cores per 1024 then double | 4.142 | 4.098 | 1.02 | 0.002404 | hypothesis sample | 0 | 0.409 |
| M3 3xTF32 per 1024 then double | 3.345 | 3.312 | 1.13 | 0.001942 | hypothesis sample | 0 | 2.74 |
| M2 cores, double products | 101.969 | 101.546 | 1.01 | 0.05919 | hypothesis sample | 0 | 0.0834 |
| M2 cores 8x128 K/4 parts | 27.474 | 26.381 | 1.06 | 0.01595 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 8x128 K/4 parts | 38.014 | 36.946 | 1.06 | 0.02207 | hypothesis sample | 0 | 5.16 |
| M3 TF32 8x128 K/4 parts | 32.634 | 31.875 | 1.04 | 0.01894 | hypothesis sample | 0 | 309 |
| M2 cores 32x128 K/4 parts | 8.832 | 7.863 | 1.35 | 0.005127 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 32x128 K/4 parts | 8.393 | 6.175 | 1.52 | 0.004872 | hypothesis sample | 0 | 5.16 |
| M3 TF32 32x128 K/4 parts | 8.660 | 8.051 | 1.11 | 0.005027 | hypothesis sample | 0 | 309 |
| M2 cores 64x128 K/4 parts | 4.565 | 4.543 | 1.03 | 0.00265 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 64x128 K/4 parts | 4.342 | 4.237 | 1.04 | 0.00252 | hypothesis sample | 0 | 5.16 |
| M3 TF32 64x128 K/4 parts | 2.802 | 2.591 | 1.17 | 0.001626 | hypothesis sample | 0 | 309 |
| M2 cores 128x64 K/4 parts | 4.074 | 4.065 | 1.01 | 0.002365 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 128x64 K/4 parts | 3.657 | 3.614 | 1.02 | 0.002123 | hypothesis sample | 0 | 5.16 |
| M3 TF32 128x64 K/4 parts | 2.326 | 2.295 | 1.02 | 0.00135 | hypothesis sample | 0 | 309 |
| M2 cores 256x64 K/4 parts | 4.651 | 4.621 | 1.02 | 0.0027 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 256x64 K/4 parts | 4.994 | 4.963 | 1.02 | 0.002899 | hypothesis sample | 0 | 5.16 |
| M3 TF32 256x64 K/4 parts | 3.243 | 3.213 | 1.01 | 0.001882 | hypothesis sample | 0 | 309 |
| M2 cores K/4 atomicAdd | 4.006 | 3.990 | 1.01 | 0.002325 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 K/4 atomicAdd | 3.426 | 3.407 | 1.03 | 0.001989 | hypothesis sample | 0 | 5.18 |
| M2 cores 8x128 K/16 parts | 26.785 | 26.211 | 1.05 | 0.01555 | hypothesis sample | 0 | 0.247 |
| M3 3xTF32 8x128 K/16 parts | 35.535 | 34.975 | 1.06 | 0.02063 | hypothesis sample | 0 | 1.17 |
| M3 TF32 8x128 K/16 parts | 29.738 | 29.134 | 1.03 | 0.01726 | hypothesis sample | 0 | 307 |
| M2 cores 32x128 K/16 parts | 10.473 | 9.593 | 1.16 | 0.006079 | hypothesis sample | 0 | 0.247 |
| M3 3xTF32 32x128 K/16 parts | 9.685 | 8.832 | 1.17 | 0.005622 | hypothesis sample | 0 | 1.17 |
| M3 TF32 32x128 K/16 parts | 8.668 | 8.404 | 1.07 | 0.005031 | hypothesis sample | 0 | 307 |
| M2 cores 64x128 K/16 parts | 4.900 | 4.842 | 1.04 | 0.002844 | hypothesis sample | 0 | 0.247 |
| M3 3xTF32 64x128 K/16 parts | 5.255 | 5.204 | 1.02 | 0.00305 | hypothesis sample | 0 | 1.17 |
| M3 TF32 64x128 K/16 parts | 2.823 | 2.778 | 1.03 | 0.001639 | hypothesis sample | 0 | 307 |
| M2 cores 128x64 K/16 parts | 4.364 | 4.341 | 1.01 | 0.002533 | hypothesis sample | 0 | 0.247 |
| M3 3xTF32 128x64 K/16 parts | 4.536 | 4.488 | 1.02 | 0.002633 | hypothesis sample | 0 | 1.17 |
| M3 TF32 128x64 K/16 parts | 2.626 | 2.592 | 1.03 | 0.001524 | hypothesis sample | 0 | 307 |
| M2 cores 256x64 K/16 parts | 4.913 | 4.883 | 1.01 | 0.002852 | hypothesis sample | 0 | 0.247 |
| M3 3xTF32 256x64 K/16 parts | 5.813 | 5.778 | 1.01 | 0.003374 | hypothesis sample | 0 | 1.17 |
| M3 TF32 256x64 K/16 parts | 4.001 | 3.995 | 1.01 | 0.002322 | hypothesis sample | 0 | 307 |
| M2 cores K/16 atomicAdd | 4.355 | 4.328 | 1.01 | 0.002528 | hypothesis sample | 0 | 0.247 |
| M3 3xTF32 K/16 atomicAdd | 4.237 | 4.175 | 1.02 | 0.00246 | hypothesis sample | 0 | 1.16 |
| M2 cores 8x128 K/64 parts | 11.849 | 11.796 | 1.02 | 0.006878 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 8x128 K/64 parts | 13.969 | 13.694 | 1.04 | 0.008109 | hypothesis sample | 0 | 0.321 |
| M3 TF32 8x128 K/64 parts | 10.917 | 10.723 | 1.03 | 0.006337 | hypothesis sample | 0 | 306 |
| M2 cores 32x128 K/64 parts | 5.947 | 5.770 | 1.08 | 0.003452 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 32x128 K/64 parts | 5.503 | 5.462 | 1.02 | 0.003194 | hypothesis sample | 0 | 0.321 |
| M3 TF32 32x128 K/64 parts | 6.189 | 6.022 | 1.04 | 0.003592 | hypothesis sample | 0 | 306 |
| M2 cores 64x128 K/64 parts | 5.727 | 5.699 | 1.01 | 0.003324 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 64x128 K/64 parts | 8.173 | 8.139 | 1.01 | 0.004744 | hypothesis sample | 0 | 0.321 |
| M3 TF32 64x128 K/64 parts | 4.653 | 4.607 | 1.01 | 0.002701 | hypothesis sample | 0 | 306 |
| M2 cores 128x64 K/64 parts | 5.101 | 5.090 | 1.01 | 0.002961 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 128x64 K/64 parts | 7.850 | 7.821 | 1.01 | 0.004556 | hypothesis sample | 0 | 0.321 |
| M3 TF32 128x64 K/64 parts | 4.714 | 4.687 | 1.01 | 0.002737 | hypothesis sample | 0 | 306 |
| M2 cores 256x64 K/64 parts | 5.452 | 5.414 | 1.02 | 0.003164 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 256x64 K/64 parts | 8.921 | 8.836 | 1.02 | 0.005178 | hypothesis sample | 0 | 0.321 |
| M3 TF32 256x64 K/64 parts | 6.872 | 6.849 | 1.01 | 0.003989 | hypothesis sample | 0 | 306 |
| M2 cores K/64 atomicAdd | 5.508 | 5.503 | 1.00 | 0.003197 | hypothesis sample | 0 | 0.175 |
| M3 3xTF32 K/64 atomicAdd | 7.467 | 7.430 | 1.01 | 0.004334 | hypothesis sample | 0 | 0.369 |
| M1 fused | 145.658 | 144.161 | 1.03 | 0.08455 | hypothesis sample | 0 | 164 |
| M1t fused, tables | 158.270 | 157.717 | 1.01 | 0.09187 | hypothesis sample | 0 | 0.48 |
| M1 fused, coarse | 82.405 | 81.428 | 1.02 | 0.04783 | hypothesis sample | 0 | 3.46e+03 |
| T' materialised | 0.309 | 0.308 | 1.01 | 0.1838 | row sample |  |  |
| cuBLAS sgemm | 3.533 | 2.374 | 2.42 | 0.002051 | hypothesis sample |  |  |
| cuBLAS sgemm, TF32 allowed | 0.930 | 0.915 | 1.05 | 0.0005397 | hypothesis sample |  |  |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 20.06 ms (E 75 %); M3 3xTF32 19.70 ms (E 76 %); M3 TF32 18.48 ms (E 81 %); with E coarse and M3 3xTF32 12.66 ms (E 63 %); M1 fused + L + F 145.75 ms; M1t fused, tables + L + F 158.36 ms;

### Sizes

#### size: n=256 N=512 linear c64 I=8 R=1024 T=32 (K = 26026, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 59.140 | 57.805 | 1.04 | 2.219 | slice sample |  |  |
| E coarse | 34.443 | 34.305 | 1.02 | 1.292 | slice sample |  |  |
| Q image side | 0.141 | 0.139 | 1.05 | 0.1357 | row sample |  |  |
| L live lists | 0.039 | 0.037 | 1.19 | 0.1484 | hypothesis |  |  |
| P power | 4.642 | 4.549 | 1.05 | 0.02177 | pair sample |  |  |
| P power K/4 | 4.126 | 4.071 | 1.04 | 0.01935 | pair sample | 0 | 2.11 |
| P power K/16 | 6.204 | 6.134 | 1.01 | 0.0291 | pair sample | 0 | 2.13 |
| P power K/64 | 6.512 | 6.501 | 1.01 | 0.03054 | pair sample | 0 | 2.12 |
| M0 floor | 2.505 | 2.504 | 1.00 | 0.09325 | row sample |  |  |
| F fold | 0.054 | 0.053 | 1.04 | 0.207 | hypothesis |  |  |
| M2 cores 8x128 | 142.246 | 139.554 | 1.03 | 0.02085 | hypothesis sample | 0 | 2.12 |
| M3 3xTF32 8x128 | 162.425 | 160.757 | 1.02 | 0.02381 | hypothesis sample | 0 | 40.5 |
| M3 TF32 8x128 | 140.468 | 138.526 | 1.02 | 0.02059 | hypothesis sample | 0 | 198 |
| M2 cores 32x128 | 26.822 | 25.447 | 1.17 | 0.003931 | hypothesis sample | 0 | 2.12 |
| M3 3xTF32 32x128 | 28.140 | 26.243 | 1.22 | 0.004124 | hypothesis sample | 0 | 40.5 |
| M3 TF32 32x128 | 43.799 | 40.850 | 1.12 | 0.00642 | hypothesis sample | 0 | 198 |
| M2 cores 64x128 | 20.146 | 19.749 | 1.03 | 0.002953 | hypothesis sample | 0 | 2.12 |
| M3 3xTF32 64x128 | 17.851 | 17.658 | 1.02 | 0.002617 | hypothesis sample | 0 | 40.5 |
| M3 TF32 64x128 | 10.427 | 10.394 | 1.02 | 0.001528 | hypothesis sample | 0 | 198 |
| M2 cores 128x64 | 15.969 | 15.867 | 1.01 | 0.002341 | hypothesis sample | 0 | 2.12 |
| M3 3xTF32 128x64 | 14.833 | 14.425 | 1.05 | 0.002174 | hypothesis sample | 0 | 40.5 |
| M3 TF32 128x64 | 9.892 | 9.786 | 1.03 | 0.00145 | hypothesis sample | 0 | 198 |
| M2 cores 256x64 | 18.742 | 18.585 | 1.02 | 0.002747 | hypothesis sample | 0 | 2.12 |
| M3 3xTF32 256x64 | 21.072 | 20.746 | 1.02 | 0.003089 | hypothesis sample | 0 | 40.5 |
| M3 TF32 256x64 | 12.505 | 12.333 | 1.02 | 0.001833 | hypothesis sample | 0 | 198 |
| M2 cores per 64 then double | 22.984 | 22.760 | 1.02 | 0.003369 | hypothesis sample | 0 | 0.0554 |
| M3 3xTF32 per 64 then double | 32.129 | 31.778 | 1.01 | 0.004709 | hypothesis sample | 0 | 0.113 |
| M2 cores per 256 then double | 18.718 | 18.547 | 1.02 | 0.002744 | hypothesis sample | 0 | 0.114 |
| M3 3xTF32 per 256 then double | 17.669 | 16.951 | 1.12 | 0.00259 | hypothesis sample | 0 | 0.414 |
| M2 cores per 1024 then double | 17.987 | 17.405 | 1.08 | 0.002636 | hypothesis sample | 0 | 0.173 |
| M3 3xTF32 per 1024 then double | 15.812 | 13.778 | 1.19 | 0.002318 | hypothesis sample | 0 | 1.54 |
| M2 cores, double products | 371.871 | 370.270 | 1.01 | 0.05451 | hypothesis sample | 0 | 0.0285 |
| M2 cores 8x128 K/4 parts | 171.211 | 156.235 | 1.21 | 0.02509 | hypothesis sample | 0 | 0.664 |
| M3 3xTF32 8x128 K/4 parts | 164.781 | 162.761 | 1.02 | 0.02415 | hypothesis sample | 0 | 11.6 |
| M3 TF32 8x128 K/4 parts | 146.014 | 144.446 | 1.03 | 0.0214 | hypothesis sample | 0 | 181 |
| M2 cores 32x128 K/4 parts | 53.016 | 52.165 | 1.05 | 0.007771 | hypothesis sample | 0 | 0.664 |
| M3 3xTF32 32x128 K/4 parts | 51.123 | 48.249 | 1.10 | 0.007493 | hypothesis sample | 0 | 11.6 |
| M3 TF32 32x128 K/4 parts | 43.587 | 41.064 | 1.07 | 0.006389 | hypothesis sample | 0 | 181 |
| M2 cores 64x128 K/4 parts | 20.036 | 19.133 | 1.07 | 0.002937 | hypothesis sample | 0 | 0.664 |
| M3 3xTF32 64x128 K/4 parts | 17.501 | 17.273 | 1.03 | 0.002565 | hypothesis sample | 0 | 11.6 |
| M3 TF32 64x128 K/4 parts | 12.220 | 11.404 | 1.14 | 0.001791 | hypothesis sample | 0 | 181 |
| M2 cores 128x64 K/4 parts | 17.727 | 16.930 | 1.07 | 0.002598 | hypothesis sample | 0 | 0.664 |
| M3 3xTF32 128x64 K/4 parts | 14.883 | 14.622 | 1.05 | 0.002181 | hypothesis sample | 0 | 11.6 |
| M3 TF32 128x64 K/4 parts | 9.921 | 9.590 | 1.08 | 0.001454 | hypothesis sample | 0 | 181 |
| M2 cores 256x64 K/4 parts | 19.229 | 19.126 | 1.02 | 0.002818 | hypothesis sample | 0 | 0.664 |
| M3 3xTF32 256x64 K/4 parts | 21.378 | 21.113 | 1.03 | 0.003133 | hypothesis sample | 0 | 11.6 |
| M3 TF32 256x64 K/4 parts | 12.974 | 12.825 | 1.02 | 0.001902 | hypothesis sample | 0 | 181 |
| M2 cores K/4 atomicAdd | 16.164 | 15.980 | 1.02 | 0.002369 | hypothesis sample | 0 | 0.664 |
| M3 3xTF32 K/4 atomicAdd | 13.798 | 13.495 | 1.08 | 0.002022 | hypothesis sample | 0 | 11.6 |
| M2 cores 8x128 K/16 parts | 150.606 | 149.495 | 1.01 | 0.02207 | hypothesis sample | 0 | 0.294 |
| M3 3xTF32 8x128 K/16 parts | 166.046 | 164.662 | 1.02 | 0.02434 | hypothesis sample | 0 | 2.47 |
| M3 TF32 8x128 K/16 parts | 147.218 | 146.033 | 1.02 | 0.02158 | hypothesis sample | 0 | 176 |
| M2 cores 32x128 K/16 parts | 54.474 | 52.600 | 1.08 | 0.007984 | hypothesis sample | 0 | 0.294 |
| M3 3xTF32 32x128 K/16 parts | 56.163 | 52.568 | 1.10 | 0.008232 | hypothesis sample | 0 | 2.47 |
| M3 TF32 32x128 K/16 parts | 45.065 | 44.137 | 1.06 | 0.006605 | hypothesis sample | 0 | 176 |
| M2 cores 64x128 K/16 parts | 20.253 | 19.738 | 1.04 | 0.002968 | hypothesis sample | 0 | 0.294 |
| M3 3xTF32 64x128 K/16 parts | 18.589 | 18.477 | 1.01 | 0.002725 | hypothesis sample | 0 | 2.47 |
| M3 TF32 64x128 K/16 parts | 14.488 | 10.895 | 1.54 | 0.002123 | hypothesis sample | 0 | 176 |
| M2 cores 128x64 K/16 parts | 17.641 | 17.346 | 1.08 | 0.002586 | hypothesis sample | 0 | 0.294 |
| M3 3xTF32 128x64 K/16 parts | 15.756 | 15.571 | 1.04 | 0.002309 | hypothesis sample | 0 | 2.47 |
| M3 TF32 128x64 K/16 parts | 9.454 | 9.176 | 1.08 | 0.001386 | hypothesis sample | 0 | 176 |
| M2 cores 256x64 K/16 parts | 19.645 | 19.425 | 1.04 | 0.002879 | hypothesis sample | 0 | 0.294 |
| M3 3xTF32 256x64 K/16 parts | 22.042 | 21.867 | 1.02 | 0.003231 | hypothesis sample | 0 | 2.47 |
| M3 TF32 256x64 K/16 parts | 13.737 | 13.618 | 1.02 | 0.002013 | hypothesis sample | 0 | 176 |
| M2 cores K/16 atomicAdd | 16.290 | 16.252 | 1.02 | 0.002388 | hypothesis sample | 0 | 0.305 |
| M3 3xTF32 K/16 atomicAdd | 15.147 | 14.701 | 1.05 | 0.00222 | hypothesis sample | 0 | 2.47 |
| M2 cores 8x128 K/64 parts | 143.261 | 142.298 | 1.02 | 0.021 | hypothesis sample | 0 | 0.137 |
| M3 3xTF32 8x128 K/64 parts | 158.779 | 157.181 | 1.01 | 0.02327 | hypothesis sample | 0 | 0.587 |
| M3 TF32 8x128 K/64 parts | 134.384 | 132.155 | 1.04 | 0.0197 | hypothesis sample | 0 | 174 |
| M2 cores 32x128 K/64 parts | 46.789 | 44.581 | 1.13 | 0.006858 | hypothesis sample | 0 | 0.137 |
| M3 3xTF32 32x128 K/64 parts | 52.788 | 51.680 | 1.04 | 0.007737 | hypothesis sample | 0 | 0.587 |
| M3 TF32 32x128 K/64 parts | 40.167 | 39.314 | 1.04 | 0.005887 | hypothesis sample | 0 | 174 |
| M2 cores 64x128 K/64 parts | 21.990 | 21.576 | 1.05 | 0.003223 | hypothesis sample | 0 | 0.137 |
| M3 3xTF32 64x128 K/64 parts | 21.751 | 21.609 | 1.01 | 0.003188 | hypothesis sample | 0 | 0.587 |
| M3 TF32 64x128 K/64 parts | 11.606 | 11.507 | 1.02 | 0.001701 | hypothesis sample | 0 | 174 |
| M2 cores 128x64 K/64 parts | 18.624 | 18.221 | 1.04 | 0.00273 | hypothesis sample | 0 | 0.137 |
| M3 3xTF32 128x64 K/64 parts | 19.516 | 19.231 | 1.04 | 0.00286 | hypothesis sample | 0 | 0.587 |
| M3 TF32 128x64 K/64 parts | 10.824 | 10.644 | 1.03 | 0.001586 | hypothesis sample | 0 | 174 |
| M2 cores 256x64 K/64 parts | 20.648 | 20.310 | 1.05 | 0.003026 | hypothesis sample | 0 | 0.137 |
| M3 3xTF32 256x64 K/64 parts | 24.855 | 24.732 | 1.02 | 0.003643 | hypothesis sample | 0 | 0.587 |
| M3 TF32 256x64 K/64 parts | 16.591 | 16.548 | 1.01 | 0.002432 | hypothesis sample | 0 | 174 |
| M2 cores K/64 atomicAdd | 17.473 | 17.418 | 1.01 | 0.002561 | hypothesis sample | 0 | 0.14 |
| M3 3xTF32 K/64 atomicAdd | 18.782 | 18.174 | 1.04 | 0.002753 | hypothesis sample | 0 | 0.587 |
| M1 fused | 633.921 | 632.965 | 1.01 | 0.09292 | hypothesis sample | 0 | 739 |
| M1t fused, tables | 680.693 | 678.980 | 1.01 | 0.09977 | hypothesis sample | 0 | 0.733 |
| M1 fused, coarse | 387.220 | 385.020 | 1.01 | 0.05676 | hypothesis sample | 0 | 1.86e+03 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 79.47 ms (E 74 %); M3 3xTF32 78.33 ms (E 75 %); M3 TF32 72.95 ms (E 81 %); with E coarse and M3 3xTF32 53.64 ms (E 64 %); M1 fused + L + F 634.01 ms; M1t fused, tables + L + F 680.79 ms;

#### size: n=128 N=128 linear c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 2.584 | 2.567 | 1.01 | 0.3839 | slice sample |  |  |
| Q image side | 0.037 | 0.036 | 1.06 | 0.1402 | row sample |  |  |
| L live lists | 0.037 | 0.036 | 1.11 | 0.1406 | hypothesis |  |  |
| P power | 1.145 | 1.129 | 1.04 | 0.02126 | pair sample |  |  |
| P power K/4 | 1.072 | 1.056 | 1.03 | 0.01991 | pair sample | 0 | 1.62 |
| P power K/16 | 1.577 | 1.564 | 1.01 | 0.02929 | pair sample | 0 | 1.62 |
| P power K/64 | 1.666 | 1.661 | 1.01 | 0.03095 | pair sample | 0 | 1.62 |
| M0 floor | 0.637 | 0.637 | 1.00 | 0.09393 | row sample |  |  |
| F fold | 0.053 | 0.052 | 1.04 | 0.2031 | hypothesis |  |  |
| M2 cores 128x64 | 3.883 | 3.853 | 1.01 | 0.002254 | hypothesis sample | 0 | 1.62 |
| M3 3xTF32 128x64 | 3.604 | 3.550 | 1.02 | 0.002092 | hypothesis sample | 0 | 19 |
| M3 TF32 128x64 | 2.427 | 2.413 | 1.01 | 0.001409 | hypothesis sample | 0 | 300 |
| M1 fused | 52.065 | 45.155 | 1.19 | 0.03022 | hypothesis sample | 0 | 98.7 |
| M1t fused, tables | 72.336 | 70.762 | 1.03 | 0.04199 | hypothesis sample | 0 | 0.727 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 7.67 ms (E 34 %); M3 3xTF32 7.39 ms (E 35 %); M3 TF32 6.21 ms (E 42 %); M1 fused + L + F 52.16 ms; M1t fused, tables + L + F 72.43 ms;

#### size: n=129 N=257 linear c64 I=8 R=1024 T=32 (K = 6607, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 14.020 | 13.399 | 1.08 | 2.072 | slice sample |  |  |
| Q image side | 0.037 | 0.036 | 1.03 | 0.1395 | row sample |  |  |
| L live lists | 0.037 | 0.035 | 1.12 | 0.1406 | hypothesis |  |  |
| P power | 1.170 | 1.156 | 1.03 | 0.02162 | pair sample |  |  |
| P power K/4 | 1.036 | 1.012 | 1.04 | 0.01915 | pair sample | 0 | 1.57 |
| P power K/16 | 1.577 | 1.571 | 1.02 | 0.02914 | pair sample | 0 | 1.56 |
| P power K/64 | 1.666 | 1.658 | 1.01 | 0.03079 | pair sample | 0 | 1.58 |
| M0 floor | 0.640 | 0.640 | 1.01 | 0.09389 | row sample |  |  |
| F fold | 0.053 | 0.052 | 1.04 | 0.2031 | hypothesis |  |  |
| M2 cores 128x64 | 3.891 | 3.878 | 1.01 | 0.002247 | hypothesis sample | 0 | 1.56 |
| M3 3xTF32 128x64 | 3.556 | 3.537 | 1.01 | 0.002053 | hypothesis sample | 0 | 18.4 |
| M3 TF32 128x64 | 2.433 | 2.416 | 1.01 | 0.001405 | hypothesis sample | 0 | 319 |
| M1 fused | 144.209 | 142.852 | 1.03 | 0.08326 | hypothesis sample | 0 | 151 |
| M1t fused, tables | 159.282 | 158.428 | 1.01 | 0.09197 | hypothesis sample | 0 | 0.523 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 19.07 ms (E 74 %); M3 3xTF32 18.74 ms (E 75 %); M3 TF32 17.62 ms (E 80 %); M1 fused + L + F 144.30 ms; M1t fused, tables + L + F 159.37 ms;

#### size: n=256 N=512 kb1.5 c64 I=8 R=1024 T=32 (K = 26026, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 182.236 | 180.804 | 1.02 | 6.838 | slice sample |  |  |
| Q image side | 0.138 | 0.137 | 1.03 | 0.1328 | row sample |  |  |
| L live lists | 0.037 | 0.036 | 1.12 | 0.1406 | hypothesis |  |  |
| P power | 4.573 | 4.538 | 1.02 | 0.02145 | pair sample |  |  |
| P power K/4 | 4.114 | 4.069 | 1.02 | 0.0193 | pair sample | 0 | 1.29 |
| P power K/16 | 6.140 | 6.125 | 1.01 | 0.0288 | pair sample | 0 | 1.29 |
| P power K/64 | 6.496 | 6.480 | 1.01 | 0.03047 | pair sample | 0 | 1.28 |
| M0 floor | 2.508 | 2.503 | 1.00 | 0.09337 | row sample |  |  |
| F fold | 0.054 | 0.053 | 1.02 | 0.207 | hypothesis |  |  |
| M2 cores 128x64 | 15.417 | 15.338 | 1.01 | 0.00226 | hypothesis sample | 0 | 1.29 |
| M3 3xTF32 128x64 | 15.027 | 14.581 | 1.06 | 0.002203 | hypothesis sample | 0 | 36.9 |
| M3 TF32 128x64 | 9.971 | 9.808 | 1.05 | 0.001461 | hypothesis sample | 0 | 192 |
| M1 fused | 2108.070 | 2103.737 | 1.01 | 0.309 | hypothesis sample | 0 | 358 |
| M1t fused, tables | 1892.370 | 1866.851 | 1.02 | 0.2774 | hypothesis sample | 0 | 0.94 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 202.00 ms (E 90 %); M3 3xTF32 201.61 ms (E 90 %); M3 TF32 196.55 ms (E 93 %); M1 fused + L + F 2108.16 ms; M1t fused, tables + L + F 1892.46 ms;

#### size: n=256 N=512 kb2 c64 I=8 R=1024 T=32 (K = 26026, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 191.228 | 187.710 | 1.10 | 7.175 | slice sample |  |  |
| Q image side | 0.140 | 0.139 | 1.04 | 0.1348 | row sample |  |  |
| L live lists | 0.038 | 0.038 | 1.19 | 0.1445 | hypothesis |  |  |
| P power | 4.605 | 4.582 | 1.09 | 0.0216 | pair sample |  |  |
| P power K/4 | 4.143 | 4.128 | 1.09 | 0.01943 | pair sample | 0 | 1.29 |
| P power K/16 | 6.172 | 6.132 | 1.01 | 0.02895 | pair sample | 0 | 1.29 |
| P power K/64 | 6.483 | 6.473 | 1.01 | 0.03041 | pair sample | 0 | 1.29 |
| M0 floor | 2.508 | 2.504 | 1.00 | 0.09337 | row sample |  |  |
| F fold | 0.054 | 0.053 | 1.02 | 0.207 | hypothesis |  |  |
| M2 cores 128x64 | 15.453 | 15.303 | 1.03 | 0.002265 | hypothesis sample | 0 | 1.29 |
| M3 3xTF32 128x64 | 15.062 | 14.621 | 1.04 | 0.002208 | hypothesis sample | 0 | 43 |
| M3 TF32 128x64 | 9.957 | 9.790 | 1.05 | 0.001459 | hypothesis sample | 0 | 202 |
| M1 fused | 3902.264 | 3902.094 | 1.00 | 0.572 | hypothesis sample | 0 | 236 |
| M1t fused, tables | 3943.060 | 3937.983 | 1.00 | 0.5779 | hypothesis sample | 0 | 0.978 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 211.06 ms (E 91 %); M3 3xTF32 210.67 ms (E 91 %); M3 TF32 205.56 ms (E 93 %); M1 fused + L + F 3902.36 ms; M1t fused, tables + L + F 3943.15 ms;

### Last shell

#### shell: n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15 (K = 390, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.126 | 0.105 | 1.24 | 0.3154 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.11 | 0.6031 | row sample |  |  |
| L live lists | 0.035 | 0.034 | 1.04 | 0.1328 | hypothesis |  |  |
| P power | 0.069 | 0.068 | 1.03 | 0.02147 | pair sample |  |  |
| P power K/4 | 0.063 | 0.062 | 1.07 | 0.01987 | pair sample | 0 | 1.28 |
| P power K/16 | 0.099 | 0.094 | 1.12 | 0.03109 | pair sample | 0 | 1.28 |
| P power K/64 | 0.171 | 0.168 | 1.05 | 0.05353 | pair sample | 0 | 1.29 |
| M0 floor | 0.044 | 0.043 | 1.05 | 0.1094 | row sample |  |  |
| F fold | 0.053 | 0.052 | 1.10 | 0.2031 | hypothesis |  |  |
| M2 cores 128x64 | 0.260 | 0.259 | 1.07 | 0.002544 | hypothesis sample | 0 | 1.25 |
| M3 3xTF32 128x64 | 0.259 | 0.253 | 1.04 | 0.002534 | hypothesis sample | 0 | 4.34 |
| M3 TF32 128x64 | 0.201 | 0.198 | 1.04 | 0.001963 | hypothesis sample | 0 | 1.14e+03 |
| M1 fused | 1.288 | 1.283 | 1.05 | 0.0126 | hypothesis sample | 0 | 14 |
| M1t fused, tables | 1.666 | 1.633 | 1.04 | 0.0163 | hypothesis sample | 0 | 0.41 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 0.55 ms (E 23 %); M3 3xTF32 0.55 ms (E 23 %); M3 TF32 0.49 ms (E 26 %); M1 fused + L + F 1.38 ms; M1t fused, tables + L + F 1.75 ms;

#### shell: n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32 (K = 1689, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 2.806 | 2.766 | 1.03 | 1.622 | slice sample |  |  |
| Q image side | 0.016 | 0.015 | 1.13 | 0.2425 | row sample |  |  |
| L live lists | 0.037 | 0.036 | 1.11 | 0.1406 | hypothesis |  |  |
| P power | 0.292 | 0.290 | 1.03 | 0.02109 | pair sample |  |  |
| P power K/4 | 0.260 | 0.256 | 1.05 | 0.0188 | pair sample | 0 | 1.31 |
| P power K/16 | 0.391 | 0.386 | 1.02 | 0.02827 | pair sample | 0 | 1.21 |
| P power K/64 | 0.452 | 0.450 | 1.01 | 0.03264 | pair sample | 0 | 1.26 |
| M0 floor | 0.168 | 0.167 | 1.01 | 0.09635 | row sample |  |  |
| F fold | 0.053 | 0.052 | 1.04 | 0.2031 | hypothesis |  |  |
| M2 cores 128x64 | 1.004 | 0.995 | 1.01 | 0.002267 | hypothesis sample | 0 | 1.31 |
| M3 3xTF32 128x64 | 0.936 | 0.924 | 1.02 | 0.002114 | hypothesis sample | 0 | 10.3 |
| M3 TF32 128x64 | 0.655 | 0.651 | 1.02 | 0.00148 | hypothesis sample | 0 | 626 |
| M1 fused | 21.488 | 21.169 | 1.03 | 0.04853 | hypothesis sample | 0 | 43 |
| M1t fused, tables | 25.435 | 24.615 | 1.06 | 0.05745 | hypothesis sample | 0 | 0.456 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 4.18 ms (E 67 %); M3 3xTF32 4.11 ms (E 68 %); M3 TF32 3.83 ms (E 73 %); M1 fused + L + F 21.58 ms; M1t fused, tables + L + F 25.53 ms;

### Images

#### images: n=128 N=256 linear c64 I=1 R=1024 T=32 (K = 6572, live hypotheses = 32768)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 14.368 | 13.280 | 1.12 | 2.135 | slice sample |  |  |
| Q image side | 0.028 | 0.027 | 1.08 | 0.1275 | row sample |  |  |
| L live lists | 0.022 | 0.020 | 1.10 | 0.6562 | hypothesis |  |  |
| P power | 1.132 | 1.125 | 1.03 | 0.1681 | pair sample |  |  |
| P power K/4 | 1.021 | 1.015 | 1.01 | 0.1517 | pair sample | 0 | 1.38 |
| P power K/16 | 1.526 | 1.522 | 1.01 | 0.2267 | pair sample | 0 | 1.38 |
| P power K/64 | 1.601 | 1.589 | 1.01 | 0.2378 | pair sample | 0 | 1.38 |
| M0 floor | 0.633 | 0.632 | 1.00 | 0.09394 | row sample |  |  |
| F fold | 0.012 | 0.012 | 1.17 | 0.376 | hypothesis |  |  |
| M2 cores 32x128 | 2.816 | 2.781 | 1.02 | 0.01308 | hypothesis sample | 0 | 1.38 |
| M3 3xTF32 32x128 | 2.818 | 2.790 | 1.02 | 0.01309 | hypothesis sample | 0 | 18.8 |
| M3 TF32 32x128 | 1.606 | 1.590 | 1.03 | 0.007456 | hypothesis sample | 0 | 340 |
| M2 cores K/4 parts | 1.351 | 1.299 | 1.05 | 0.006272 | hypothesis sample | 0 | 0.55 |
| M3 3xTF32 K/4 parts | 1.469 | 1.378 | 1.11 | 0.006823 | hypothesis sample | 0 | 4.44 |
| M3 TF32 K/4 parts | 1.331 | 1.316 | 1.02 | 0.006182 | hypothesis sample | 0 | 330 |
| M2 cores K/4 atomicAdd | 1.339 | 1.249 | 1.14 | 0.00622 | hypothesis sample | 4010 | 0.55 |
| M3 3xTF32 K/4 atomicAdd | 1.487 | 1.406 | 1.09 | 0.006904 | hypothesis sample | 2175 | 4.44 |
| M2 cores K/16 parts | 1.305 | 1.294 | 1.03 | 0.006058 | hypothesis sample | 0 | 0.293 |
| M3 3xTF32 K/16 parts | 1.474 | 1.460 | 1.04 | 0.006842 | hypothesis sample | 0 | 1.09 |
| M3 TF32 K/16 parts | 1.224 | 1.217 | 1.02 | 0.005682 | hypothesis sample | 0 | 327 |
| M2 cores K/16 atomicAdd | 1.311 | 1.291 | 1.04 | 0.006086 | hypothesis sample | 5637 | 0.276 |
| M3 3xTF32 K/16 atomicAdd | 1.469 | 1.449 | 1.03 | 0.006823 | hypothesis sample | 4859 | 1.09 |
| M2 cores K/64 parts | 1.175 | 1.146 | 1.08 | 0.005454 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 K/64 parts | 1.384 | 1.341 | 1.05 | 0.006429 | hypothesis sample | 0 | 0.298 |
| M3 TF32 K/64 parts | 1.197 | 1.192 | 1.03 | 0.005559 | hypothesis sample | 0 | 326 |
| M2 cores K/64 atomicAdd | 1.206 | 1.197 | 1.03 | 0.005601 | hypothesis sample | 8383 | 0.154 |
| M3 3xTF32 K/64 atomicAdd | 1.385 | 1.377 | 1.04 | 0.006434 | hypothesis sample | 8192 | 0.348 |
| M1 fused | 11.967 | 11.876 | 1.01 | 0.05557 | hypothesis sample | 0 | 179 |
| M1t fused, tables | 14.608 | 14.448 | 1.06 | 0.06784 | hypothesis sample | 0 | 0.624 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 16.62 ms (E 86 %); M3 3xTF32 16.83 ms (E 85 %); M3 TF32 16.65 ms (E 86 %); M1 fused + L + F 12.00 ms; M1t fused, tables + L + F 14.64 ms;

#### images: n=128 N=256 linear c64 I=32 R=1024 T=32 (K = 6572, live hypotheses = 1048576)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 14.791 | 13.810 | 1.10 | 2.198 | slice sample |  |  |
| Q image side | 0.074 | 0.073 | 1.04 | 0.1753 | row sample |  |  |
| L live lists | 0.096 | 0.093 | 1.08 | 0.0918 | hypothesis |  |  |
| P power | 1.282 | 1.274 | 1.04 | 0.005953 | pair sample |  |  |
| P power K/4 | 1.660 | 1.590 | 1.12 | 0.007708 | pair sample | 0 | 1.76 |
| P power K/16 | 4.566 | 4.302 | 1.08 | 0.0212 | pair sample | 0 | 1.8 |
| P power K/64 | 2.901 | 2.807 | 1.07 | 0.01347 | pair sample | 0 | 1.8 |
| M0 floor | 0.653 | 0.651 | 1.00 | 0.09414 | row sample |  |  |
| F fold | 0.195 | 0.194 | 1.01 | 0.1855 | hypothesis |  |  |
| M2 cores 128x64 | 15.880 | 15.564 | 1.04 | 0.002304 | hypothesis sample | 0 | 1.76 |
| M3 3xTF32 128x64 | 14.907 | 14.285 | 1.11 | 0.002163 | hypothesis sample | 0 | 22 |
| M3 TF32 128x64 | 9.403 | 9.081 | 1.08 | 0.001365 | hypothesis sample | 0 | 392 |
| M1 fused | 608.749 | 606.897 | 1.01 | 0.08834 | hypothesis sample | 0 | 183 |
| M1t fused, tables | 670.897 | 667.567 | 1.01 | 0.09736 | hypothesis sample | 0 | 0.571 |

The whole, E + Q + L + P + X + F, with P power: M2 cores 32.32 ms (E 46 %); M3 3xTF32 31.34 ms (E 47 %); M3 TF32 25.84 ms (E 57 %); M1 fused + L + F 609.04 ms; M1t fused, tables + L + F 671.19 ms;

### Transforms

#### transforms: n=128 N=256 linear c64 I=8 R=100 T=32 (K = 6572, live hypotheses = 25600)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 1.164 | 1.103 | 1.13 | 1.772 | slice sample |  |  |
| Q image side | 0.035 | 0.034 | 1.09 | 0.1326 | row sample |  |  |
| L live lists | 0.020 | 0.020 | 1.00 | 0.8 | hypothesis |  |  |
| P power | 0.782 | 0.777 | 1.04 | 0.1488 | pair sample |  |  |
| P power K/4 | 0.226 | 0.223 | 1.03 | 0.04304 | pair sample | 0 | 1.54 |
| P power K/16 | 0.097 | 0.096 | 1.03 | 0.0185 | pair sample | 0 | 1.53 |
| P power K/64 | 0.139 | 0.138 | 1.02 | 0.02649 | pair sample | 0 | 1.53 |
| M0 floor | 0.075 | 0.071 | 1.07 | 0.1053 | row sample |  |  |
| F fold | 0.011 | 0.011 | 1.09 | 0.44 | hypothesis |  |  |
| M2 cores 128x64 | 2.482 | 2.457 | 1.02 | 0.01475 | hypothesis sample | 0 | 1.53 |
| M3 3xTF32 128x64 | 2.467 | 2.442 | 1.02 | 0.01466 | hypothesis sample | 0 | 18.6 |
| M3 TF32 128x64 | 1.764 | 1.754 | 1.01 | 0.01049 | hypothesis sample | 0 | 359 |
| M2 cores K/4 parts | 0.664 | 0.655 | 1.02 | 0.003944 | hypothesis sample | 0 | 0.657 |
| M3 3xTF32 K/4 parts | 0.692 | 0.683 | 1.02 | 0.004114 | hypothesis sample | 0 | 4.44 |
| M3 TF32 K/4 parts | 0.513 | 0.508 | 1.02 | 0.003049 | hypothesis sample | 0 | 346 |
| M2 cores K/4 atomicAdd | 0.669 | 0.665 | 1.02 | 0.003974 | hypothesis sample | 3016 | 0.657 |
| M3 3xTF32 K/4 atomicAdd | 0.691 | 0.688 | 1.02 | 0.004108 | hypothesis sample | 2733 | 4.44 |
| M2 cores K/16 parts | 0.504 | 0.502 | 1.02 | 0.002995 | hypothesis sample | 0 | 0.288 |
| M3 3xTF32 K/16 parts | 0.476 | 0.473 | 1.01 | 0.00283 | hypothesis sample | 0 | 1.12 |
| M3 TF32 K/16 parts | 0.392 | 0.388 | 1.02 | 0.002331 | hypothesis sample | 0 | 343 |
| M2 cores K/16 atomicAdd | 0.492 | 0.486 | 1.02 | 0.002921 | hypothesis sample | 6217 | 0.243 |
| M3 3xTF32 K/16 atomicAdd | 0.464 | 0.457 | 1.02 | 0.002757 | hypothesis sample | 5556 | 1.12 |
| M2 cores K/64 parts | 0.582 | 0.563 | 1.05 | 0.003457 | hypothesis sample | 0 | 0.133 |
| M3 3xTF32 K/64 parts | 0.820 | 0.810 | 1.02 | 0.004875 | hypothesis sample | 0 | 0.317 |
| M3 TF32 K/64 parts | 0.574 | 0.567 | 1.02 | 0.003409 | hypothesis sample | 0 | 342 |
| M2 cores K/64 atomicAdd | 0.556 | 0.547 | 1.04 | 0.003305 | hypothesis sample | 8015 | 0.175 |
| M3 3xTF32 K/64 atomicAdd | 0.691 | 0.684 | 1.03 | 0.004108 | hypothesis sample | 8557 | 0.393 |
| M1 fused | 3.944 | 3.864 | 1.04 | 0.02344 | hypothesis sample | 0 | 160 |
| M1t fused, tables | 4.786 | 4.532 | 1.12 | 0.02845 | hypothesis sample | 0 | 0.533 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 1.83 ms (E 64 %); M3 3xTF32 1.80 ms (E 65 %); M3 TF32 1.72 ms (E 68 %); M1 fused + L + F 3.98 ms; M1t fused, tables + L + F 4.82 ms;

#### transforms: n=128 N=256 linear c64 I=8 R=5000 T=32 (K = 6572, live hypotheses = 1280000)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 75.955 | 75.078 | 1.03 | 2.311 | slice sample |  |  |
| Q image side | 0.037 | 0.036 | 1.06 | 0.1402 | row sample |  |  |
| L live lists | 0.126 | 0.123 | 1.04 | 0.0984 | hypothesis |  |  |
| P power | 5.971 | 5.838 | 1.04 | 0.02271 | pair sample |  |  |
| P power K/4 | 7.785 | 7.685 | 1.02 | 0.02962 | pair sample | 0 | 1.66 |
| P power K/16 | 8.288 | 8.263 | 1.01 | 0.03153 | pair sample | 0 | 1.61 |
| P power K/64 | 8.367 | 8.317 | 1.01 | 0.03183 | pair sample | 0 | 1.66 |
| M0 floor | 3.069 | 3.067 | 1.00 | 0.09324 | row sample |  |  |
| F fold | 0.239 | 0.238 | 1.02 | 0.1864 | hypothesis |  |  |
| M2 cores 128x64 | 28.413 | 27.954 | 1.03 | 0.003378 | hypothesis sample | 0 | 1.66 |
| M3 3xTF32 128x64 | 23.177 | 22.821 | 1.03 | 0.002755 | hypothesis sample | 0 | 17.3 |
| M3 TF32 128x64 | 14.150 | 13.471 | 1.08 | 0.001682 | hypothesis sample | 0 | 339 |
| M1 fused | 755.859 | 754.987 | 1.00 | 0.08985 | hypothesis sample | 0 | 165 |
| M1t fused, tables | 836.334 | 835.865 | 1.00 | 0.09942 | hypothesis sample | 0 | 0.516 |

The whole, E + Q + L + P + X + F, with P power: M2 cores 110.74 ms (E 69 %); M3 3xTF32 105.50 ms (E 72 %); M3 TF32 96.48 ms (E 79 %); M1 fused + L + F 756.22 ms; M1t fused, tables + L + F 836.70 ms;

### Shifts

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=1 (K = 6572, live hypotheses = 8192)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 14.136 | 13.721 | 1.08 | 2.101 | slice sample |  |  |
| Q image side | 0.019 | 0.017 | 1.12 | 0.3289 | row sample |  |  |
| L live lists | 0.020 | 0.020 | 1.16 | 2.5 | hypothesis |  |  |
| P power | 1.148 | 1.138 | 1.03 | 0.02132 | pair sample |  |  |
| P power K/4 | 1.065 | 1.054 | 1.03 | 0.01978 | pair sample | 0 | 1.96 |
| P power K/16 | 1.561 | 1.554 | 1.01 | 0.02899 | pair sample | 0 | 1.95 |
| P power K/64 | 1.671 | 1.667 | 1.00 | 0.03104 | pair sample | 0 | 1.92 |
| M0 floor | 0.637 | 0.636 | 1.00 | 0.09391 | row sample |  |  |
| F fold | 0.007 | 0.007 | 1.14 | 0.875 | hypothesis |  |  |
| M2 cores 8x128 | 1.411 | 1.403 | 1.01 | 0.02621 | hypothesis sample | 0 | 1.95 |
| M3 3xTF32 8x128 | 1.380 | 1.376 | 1.01 | 0.02564 | hypothesis sample | 0 | 22.1 |
| M3 TF32 8x128 | 0.812 | 0.802 | 1.02 | 0.01508 | hypothesis sample | 0 | 365 |
| M2 cores 32x128 | 2.004 | 1.991 | 1.03 | 0.03722 | hypothesis sample | 0 | 1.95 |
| M3 3xTF32 32x128 | 1.951 | 1.935 | 1.02 | 0.03623 | hypothesis sample | 0 | 22.1 |
| M3 TF32 32x128 | 1.482 | 1.464 | 1.07 | 0.02752 | hypothesis sample | 0 | 365 |
| M2 cores 64x128 | 3.504 | 3.499 | 1.01 | 0.06509 | hypothesis sample | 0 | 1.95 |
| M3 3xTF32 64x128 | 3.575 | 3.551 | 1.01 | 0.0664 | hypothesis sample | 0 | 22.1 |
| M3 TF32 64x128 | 2.167 | 2.145 | 1.02 | 0.04025 | hypothesis sample | 0 | 365 |
| M2 cores 128x64 | 3.147 | 3.101 | 1.02 | 0.05845 | hypothesis sample | 0 | 1.95 |
| M3 3xTF32 128x64 | 3.238 | 3.217 | 1.04 | 0.06014 | hypothesis sample | 0 | 22.1 |
| M3 TF32 128x64 | 2.593 | 2.569 | 1.02 | 0.04816 | hypothesis sample | 0 | 365 |
| M2 cores 256x64 | 3.030 | 3.003 | 1.02 | 0.05628 | hypothesis sample | 0 | 1.95 |
| M3 3xTF32 256x64 | 3.226 | 3.178 | 1.04 | 0.05991 | hypothesis sample | 0 | 22.1 |
| M3 TF32 256x64 | 2.605 | 2.572 | 1.02 | 0.04839 | hypothesis sample | 0 | 365 |
| M2 cores 8x128 K/4 parts | 1.249 | 1.233 | 1.02 | 0.0232 | hypothesis sample | 0 | 0.885 |
| M3 3xTF32 8x128 K/4 parts | 1.252 | 1.239 | 1.02 | 0.02326 | hypothesis sample | 0 | 5.55 |
| M3 TF32 8x128 K/4 parts | 0.738 | 0.730 | 1.03 | 0.01371 | hypothesis sample | 0 | 350 |
| M2 cores 32x128 K/4 parts | 1.094 | 1.074 | 1.05 | 0.02031 | hypothesis sample | 0 | 0.885 |
| M3 3xTF32 32x128 K/4 parts | 1.223 | 1.193 | 1.05 | 0.02271 | hypothesis sample | 0 | 5.55 |
| M3 TF32 32x128 K/4 parts | 1.210 | 1.191 | 1.04 | 0.02248 | hypothesis sample | 0 | 350 |
| M2 cores 64x128 K/4 parts | 1.830 | 1.791 | 1.03 | 0.03399 | hypothesis sample | 0 | 0.885 |
| M3 3xTF32 64x128 K/4 parts | 2.024 | 2.022 | 1.01 | 0.0376 | hypothesis sample | 0 | 5.55 |
| M3 TF32 64x128 K/4 parts | 1.313 | 1.280 | 1.05 | 0.02439 | hypothesis sample | 0 | 350 |
| M2 cores 128x64 K/4 parts | 2.111 | 2.100 | 1.02 | 0.03922 | hypothesis sample | 0 | 0.885 |
| M3 3xTF32 128x64 K/4 parts | 2.289 | 2.276 | 1.01 | 0.04251 | hypothesis sample | 0 | 5.55 |
| M3 TF32 128x64 K/4 parts | 1.729 | 1.688 | 1.05 | 0.03211 | hypothesis sample | 0 | 350 |
| M2 cores 256x64 K/4 parts | 3.104 | 3.088 | 1.01 | 0.05765 | hypothesis sample | 0 | 0.885 |
| M3 3xTF32 256x64 K/4 parts | 3.518 | 3.446 | 1.03 | 0.06535 | hypothesis sample | 0 | 5.55 |
| M3 TF32 256x64 K/4 parts | 2.798 | 2.755 | 1.02 | 0.05196 | hypothesis sample | 0 | 350 |
| M2 cores K/4 atomicAdd | 1.251 | 1.242 | 1.02 | 0.02324 | hypothesis sample | 9 | 0.885 |
| M3 3xTF32 K/4 atomicAdd | 1.253 | 1.242 | 1.01 | 0.02328 | hypothesis sample | 39 | 5.56 |
| M2 cores 8x128 K/16 parts | 0.954 | 0.939 | 1.03 | 0.01773 | hypothesis sample | 0 | 0.259 |
| M3 3xTF32 8x128 K/16 parts | 1.055 | 1.048 | 1.02 | 0.01959 | hypothesis sample | 0 | 1.17 |
| M3 TF32 8x128 K/16 parts | 0.930 | 0.918 | 1.04 | 0.01727 | hypothesis sample | 0 | 346 |
| M2 cores 32x128 K/16 parts | 1.211 | 1.202 | 1.02 | 0.0225 | hypothesis sample | 0 | 0.259 |
| M3 3xTF32 32x128 K/16 parts | 1.412 | 1.402 | 1.02 | 0.02623 | hypothesis sample | 0 | 1.17 |
| M3 TF32 32x128 K/16 parts | 1.128 | 1.117 | 1.02 | 0.02096 | hypothesis sample | 0 | 346 |
| M2 cores 64x128 K/16 parts | 1.857 | 1.843 | 1.02 | 0.03448 | hypothesis sample | 0 | 0.259 |
| M3 3xTF32 64x128 K/16 parts | 2.132 | 2.120 | 1.01 | 0.0396 | hypothesis sample | 0 | 1.17 |
| M3 TF32 64x128 K/16 parts | 1.257 | 1.243 | 1.02 | 0.02336 | hypothesis sample | 0 | 346 |
| M2 cores 128x64 K/16 parts | 2.214 | 2.169 | 1.04 | 0.04112 | hypothesis sample | 0 | 0.259 |
| M3 3xTF32 128x64 K/16 parts | 2.727 | 2.596 | 1.06 | 0.05065 | hypothesis sample | 0 | 1.17 |
| M3 TF32 128x64 K/16 parts | 1.846 | 1.806 | 1.05 | 0.03429 | hypothesis sample | 0 | 346 |
| M2 cores 256x64 K/16 parts | 3.391 | 3.358 | 1.02 | 0.06299 | hypothesis sample | 0 | 0.259 |
| M3 3xTF32 256x64 K/16 parts | 4.317 | 4.243 | 1.04 | 0.08019 | hypothesis sample | 0 | 1.17 |
| M3 TF32 256x64 K/16 parts | 3.453 | 3.419 | 1.01 | 0.06414 | hypothesis sample | 0 | 346 |
| M2 cores K/16 atomicAdd | 0.958 | 0.952 | 1.02 | 0.0178 | hypothesis sample | 1575 | 0.259 |
| M3 3xTF32 K/16 atomicAdd | 1.057 | 1.046 | 1.03 | 0.01963 | hypothesis sample | 1719 | 1.2 |
| M2 cores 8x128 K/64 parts | 0.959 | 0.954 | 1.01 | 0.01782 | hypothesis sample | 0 | 0.155 |
| M3 3xTF32 8x128 K/64 parts | 1.040 | 1.035 | 1.02 | 0.01932 | hypothesis sample | 0 | 0.316 |
| M3 TF32 8x128 K/64 parts | 0.905 | 0.893 | 1.03 | 0.01682 | hypothesis sample | 0 | 346 |
| M2 cores 32x128 K/64 parts | 1.056 | 1.043 | 1.03 | 0.01961 | hypothesis sample | 0 | 0.155 |
| M3 3xTF32 32x128 K/64 parts | 1.316 | 1.303 | 1.03 | 0.02444 | hypothesis sample | 0 | 0.316 |
| M3 TF32 32x128 K/64 parts | 1.108 | 1.090 | 1.02 | 0.02058 | hypothesis sample | 0 | 346 |
| M2 cores 64x128 K/64 parts | 1.668 | 1.580 | 1.20 | 0.03098 | hypothesis sample | 0 | 0.155 |
| M3 3xTF32 64x128 K/64 parts | 2.748 | 2.735 | 1.01 | 0.05105 | hypothesis sample | 0 | 0.316 |
| M3 TF32 64x128 K/64 parts | 1.560 | 1.527 | 1.04 | 0.02897 | hypothesis sample | 0 | 346 |
| M2 cores 128x64 K/64 parts | 2.145 | 2.111 | 1.03 | 0.03985 | hypothesis sample | 0 | 0.155 |
| M3 3xTF32 128x64 K/64 parts | 3.959 | 3.934 | 1.01 | 0.07353 | hypothesis sample | 0 | 0.316 |
| M3 TF32 128x64 K/64 parts | 2.533 | 2.485 | 1.03 | 0.04706 | hypothesis sample | 0 | 346 |
| M2 cores 256x64 K/64 parts | 3.853 | 3.841 | 1.01 | 0.07157 | hypothesis sample | 0 | 0.155 |
| M3 3xTF32 256x64 K/64 parts | 6.426 | 6.411 | 1.01 | 0.1194 | hypothesis sample | 0 | 0.316 |
| M3 TF32 256x64 K/64 parts | 5.155 | 5.123 | 1.02 | 0.09575 | hypothesis sample | 0 | 346 |
| M2 cores K/64 atomicAdd | 0.938 | 0.925 | 1.04 | 0.01742 | hypothesis sample | 2885 | 0.168 |
| M3 3xTF32 K/64 atomicAdd | 1.029 | 1.006 | 1.03 | 0.01912 | hypothesis sample | 2805 | 0.366 |
| M1 fused | 149.935 | 147.671 | 1.04 | 2.785 | hypothesis sample | 0 | 47.6 |
| M1t fused, tables | 147.507 | 146.695 | 1.01 | 2.74 | hypothesis sample | 0 | 0.231 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 16.20 ms (E 87 %); M3 3xTF32 16.29 ms (E 87 %); M3 TF32 15.99 ms (E 88 %); M1 fused + L + F 149.96 ms; M1t fused, tables + L + F 147.53 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=9 (K = 6572, live hypotheses = 73728)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 14.552 | 13.805 | 1.09 | 2.162 | slice sample |  |  |
| Q image side | 0.024 | 0.022 | 1.14 | 0.2108 | row sample |  |  |
| L live lists | 0.024 | 0.024 | 1.09 | 0.3194 | hypothesis |  |  |
| P power | 1.153 | 1.133 | 1.03 | 0.02142 | pair sample |  |  |
| P power K/4 | 1.058 | 1.043 | 1.03 | 0.01965 | pair sample | 0 | 1.6 |
| P power K/16 | 1.564 | 1.558 | 1.01 | 0.02904 | pair sample | 0 | 1.62 |
| P power K/64 | 1.670 | 1.666 | 1.00 | 0.03102 | pair sample | 0 | 1.62 |
| M0 floor | 0.638 | 0.636 | 1.01 | 0.09406 | row sample |  |  |
| F fold | 0.020 | 0.019 | 1.11 | 0.2778 | hypothesis |  |  |
| M2 cores 8x128 | 5.208 | 4.849 | 1.25 | 0.01075 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 8x128 | 7.789 | 7.536 | 1.06 | 0.01607 | hypothesis sample | 0 | 20.7 |
| M3 TF32 8x128 | 6.847 | 6.741 | 1.05 | 0.01413 | hypothesis sample | 0 | 307 |
| M2 cores 32x128 | 3.144 | 2.879 | 1.16 | 0.006488 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 32x128 | 2.398 | 2.344 | 1.04 | 0.004949 | hypothesis sample | 0 | 20.7 |
| M3 TF32 32x128 | 1.591 | 1.573 | 1.03 | 0.003284 | hypothesis sample | 0 | 307 |
| M2 cores 64x128 | 3.739 | 3.735 | 1.00 | 0.007716 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 64x128 | 3.782 | 3.773 | 1.00 | 0.007805 | hypothesis sample | 0 | 20.7 |
| M3 TF32 64x128 | 2.397 | 2.377 | 1.01 | 0.004947 | hypothesis sample | 0 | 307 |
| M2 cores 128x64 | 3.780 | 3.754 | 1.01 | 0.0078 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 128x64 | 3.868 | 3.833 | 1.01 | 0.007982 | hypothesis sample | 0 | 20.7 |
| M3 TF32 128x64 | 3.132 | 3.125 | 1.01 | 0.006465 | hypothesis sample | 0 | 307 |
| M2 cores 256x64 | 3.763 | 3.724 | 1.02 | 0.007767 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 256x64 | 3.784 | 3.770 | 1.02 | 0.007809 | hypothesis sample | 0 | 20.7 |
| M3 TF32 256x64 | 3.187 | 3.169 | 1.01 | 0.006577 | hypothesis sample | 0 | 307 |
| M2 cores 8x128 K/4 parts | 6.485 | 6.344 | 1.05 | 0.01338 | hypothesis sample | 0 | 0.668 |
| M3 3xTF32 8x128 K/4 parts | 8.215 | 7.923 | 1.06 | 0.01695 | hypothesis sample | 0 | 4.5 |
| M3 TF32 8x128 K/4 parts | 6.968 | 6.802 | 1.04 | 0.01438 | hypothesis sample | 0 | 298 |
| M2 cores 32x128 K/4 parts | 1.766 | 1.731 | 1.15 | 0.003646 | hypothesis sample | 0 | 0.668 |
| M3 3xTF32 32x128 K/4 parts | 1.873 | 1.796 | 1.18 | 0.003865 | hypothesis sample | 0 | 4.5 |
| M3 TF32 32x128 K/4 parts | 2.529 | 2.315 | 1.18 | 0.00522 | hypothesis sample | 0 | 298 |
| M2 cores 64x128 K/4 parts | 2.441 | 2.251 | 1.09 | 0.005038 | hypothesis sample | 0 | 0.668 |
| M3 3xTF32 64x128 K/4 parts | 2.516 | 2.334 | 1.08 | 0.005192 | hypothesis sample | 0 | 4.5 |
| M3 TF32 64x128 K/4 parts | 1.704 | 1.518 | 1.25 | 0.003517 | hypothesis sample | 0 | 298 |
| M2 cores 128x64 K/4 parts | 2.429 | 2.326 | 1.07 | 0.005013 | hypothesis sample | 0 | 0.668 |
| M3 3xTF32 128x64 K/4 parts | 2.383 | 2.208 | 1.10 | 0.004918 | hypothesis sample | 0 | 4.5 |
| M3 TF32 128x64 K/4 parts | 1.775 | 1.606 | 1.18 | 0.003662 | hypothesis sample | 0 | 298 |
| M2 cores 256x64 K/4 parts | 3.889 | 3.841 | 1.02 | 0.008026 | hypothesis sample | 0 | 0.668 |
| M3 3xTF32 256x64 K/4 parts | 3.992 | 3.973 | 1.01 | 0.008238 | hypothesis sample | 0 | 4.5 |
| M3 TF32 256x64 K/4 parts | 3.358 | 3.340 | 1.01 | 0.00693 | hypothesis sample | 0 | 298 |
| M2 cores K/4 atomicAdd | 2.363 | 2.225 | 1.10 | 0.004878 | hypothesis sample | 0 | 0.674 |
| M3 3xTF32 K/4 atomicAdd | 2.098 | 2.075 | 1.04 | 0.00433 | hypothesis sample | 2902 | 4.52 |
| M2 cores 8x128 K/16 parts | 7.082 | 6.896 | 1.04 | 0.01462 | hypothesis sample | 0 | 0.255 |
| M3 3xTF32 8x128 K/16 parts | 8.533 | 8.260 | 1.06 | 0.01761 | hypothesis sample | 0 | 1.12 |
| M3 TF32 8x128 K/16 parts | 7.216 | 7.106 | 1.05 | 0.01489 | hypothesis sample | 0 | 296 |
| M2 cores 32x128 K/16 parts | 1.847 | 1.762 | 1.07 | 0.003812 | hypothesis sample | 0 | 0.255 |
| M3 3xTF32 32x128 K/16 parts | 2.055 | 1.955 | 1.18 | 0.004241 | hypothesis sample | 0 | 1.12 |
| M3 TF32 32x128 K/16 parts | 2.977 | 2.738 | 1.11 | 0.006143 | hypothesis sample | 0 | 296 |
| M2 cores 64x128 K/16 parts | 2.372 | 2.275 | 1.24 | 0.004895 | hypothesis sample | 0 | 0.255 |
| M3 3xTF32 64x128 K/16 parts | 2.916 | 2.807 | 1.09 | 0.006019 | hypothesis sample | 0 | 1.12 |
| M3 TF32 64x128 K/16 parts | 1.642 | 1.594 | 1.06 | 0.00339 | hypothesis sample | 0 | 296 |
| M2 cores 128x64 K/16 parts | 2.511 | 2.435 | 1.06 | 0.005182 | hypothesis sample | 0 | 0.255 |
| M3 3xTF32 128x64 K/16 parts | 3.066 | 3.008 | 1.03 | 0.006327 | hypothesis sample | 0 | 1.12 |
| M3 TF32 128x64 K/16 parts | 1.773 | 1.735 | 1.03 | 0.003658 | hypothesis sample | 0 | 296 |
| M2 cores 256x64 K/16 parts | 4.158 | 4.133 | 1.01 | 0.008582 | hypothesis sample | 0 | 0.255 |
| M3 3xTF32 256x64 K/16 parts | 4.797 | 4.771 | 1.01 | 0.009901 | hypothesis sample | 0 | 1.12 |
| M3 TF32 256x64 K/16 parts | 4.012 | 3.991 | 1.01 | 0.00828 | hypothesis sample | 0 | 296 |
| M2 cores K/16 atomicAdd | 2.381 | 2.263 | 1.09 | 0.004914 | hypothesis sample | 3661 | 0.255 |
| M3 3xTF32 K/16 atomicAdd | 2.440 | 2.424 | 1.02 | 0.005036 | hypothesis sample | 8582 | 1.17 |
| M2 cores 8x128 K/64 parts | 3.404 | 3.399 | 1.00 | 0.007025 | hypothesis sample | 0 | 0.134 |
| M3 3xTF32 8x128 K/64 parts | 3.517 | 3.414 | 1.05 | 0.007259 | hypothesis sample | 0 | 0.308 |
| M3 TF32 8x128 K/64 parts | 2.796 | 2.707 | 1.05 | 0.005769 | hypothesis sample | 0 | 296 |
| M2 cores 32x128 K/64 parts | 1.971 | 1.925 | 1.04 | 0.004068 | hypothesis sample | 0 | 0.134 |
| M3 3xTF32 32x128 K/64 parts | 1.952 | 1.895 | 1.06 | 0.004028 | hypothesis sample | 0 | 0.308 |
| M3 TF32 32x128 K/64 parts | 2.272 | 2.247 | 1.03 | 0.00469 | hypothesis sample | 0 | 296 |
| M2 cores 64x128 K/64 parts | 2.490 | 2.443 | 1.03 | 0.00514 | hypothesis sample | 0 | 0.134 |
| M3 3xTF32 64x128 K/64 parts | 4.038 | 4.014 | 1.02 | 0.008333 | hypothesis sample | 0 | 0.308 |
| M3 TF32 64x128 K/64 parts | 2.387 | 2.373 | 1.01 | 0.004926 | hypothesis sample | 0 | 296 |
| M2 cores 128x64 K/64 parts | 2.529 | 2.465 | 1.06 | 0.00522 | hypothesis sample | 0 | 0.134 |
| M3 3xTF32 128x64 K/64 parts | 4.457 | 4.446 | 1.01 | 0.009199 | hypothesis sample | 0 | 0.308 |
| M3 TF32 128x64 K/64 parts | 2.653 | 2.629 | 1.02 | 0.005476 | hypothesis sample | 0 | 296 |
| M2 cores 256x64 K/64 parts | 4.237 | 4.222 | 1.01 | 0.008745 | hypothesis sample | 0 | 0.134 |
| M3 3xTF32 256x64 K/64 parts | 7.639 | 7.609 | 1.01 | 0.01577 | hypothesis sample | 0 | 0.308 |
| M3 TF32 256x64 K/64 parts | 6.315 | 6.301 | 1.01 | 0.01303 | hypothesis sample | 0 | 296 |
| M2 cores K/64 atomicAdd | 2.311 | 2.217 | 1.06 | 0.00477 | hypothesis sample | 6345 | 0.166 |
| M3 3xTF32 K/64 atomicAdd | 3.749 | 3.731 | 1.01 | 0.007737 | hypothesis sample | 13414 | 0.334 |
| M1 fused | 148.433 | 147.094 | 1.03 | 0.3063 | hypothesis sample | 0 | 52.6 |
| M1t fused, tables | 147.717 | 146.796 | 1.01 | 0.3049 | hypothesis sample | 0 | 0.242 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 17.44 ms (E 83 %); M3 3xTF32 17.55 ms (E 83 %); M3 TF32 17.27 ms (E 84 %); M1 fused + L + F 148.48 ms; M1t fused, tables + L + F 147.76 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=200 (K = 6572, live hypotheses = 1638400)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 15.143 | 14.435 | 1.08 | 2.25 | slice sample |  |  |
| Q image side | 0.139 | 0.137 | 1.02 | 0.1019 | row sample |  |  |
| L live lists | 0.160 | 0.156 | 1.09 | 0.0975 | hypothesis |  |  |
| P power | 1.130 | 1.120 | 1.03 | 0.02098 | pair sample |  |  |
| P power K/4 | 1.066 | 1.046 | 1.04 | 0.0198 | pair sample | 0 | 1.42 |
| P power K/16 | 1.568 | 1.555 | 1.01 | 0.02912 | pair sample | 0 | 1.43 |
| P power K/64 | 1.673 | 1.668 | 1.01 | 0.03108 | pair sample | 0 | 1.42 |
| M0 floor | 0.638 | 0.636 | 1.00 | 0.09406 | row sample |  |  |
| F fold | 0.298 | 0.295 | 1.02 | 0.1819 | hypothesis |  |  |
| M2 cores 8x128 | 232.753 | 231.475 | 1.01 | 0.02162 | hypothesis sample | 0 | 1.44 |
| M3 3xTF32 8x128 | 259.208 | 258.085 | 1.01 | 0.02407 | hypothesis sample | 0 | 19.2 |
| M3 TF32 8x128 | 244.388 | 236.852 | 1.06 | 0.0227 | hypothesis sample | 0 | 339 |
| M2 cores 32x128 | 92.705 | 88.041 | 1.07 | 0.00861 | hypothesis sample | 0 | 1.44 |
| M3 3xTF32 32x128 | 91.992 | 87.758 | 1.09 | 0.008543 | hypothesis sample | 0 | 19.2 |
| M3 TF32 32x128 | 79.841 | 77.262 | 1.05 | 0.007415 | hypothesis sample | 0 | 339 |
| M2 cores 64x128 | 34.348 | 33.561 | 1.03 | 0.00319 | hypothesis sample | 0 | 1.44 |
| M3 3xTF32 64x128 | 31.378 | 30.833 | 1.02 | 0.002914 | hypothesis sample | 0 | 19.2 |
| M3 TF32 64x128 | 37.510 | 34.490 | 1.16 | 0.003484 | hypothesis sample | 0 | 339 |
| M2 cores 128x64 | 32.167 | 31.847 | 1.03 | 0.002987 | hypothesis sample | 0 | 1.44 |
| M3 3xTF32 128x64 | 28.674 | 28.403 | 1.04 | 0.002663 | hypothesis sample | 0 | 19.2 |
| M3 TF32 128x64 | 20.235 | 19.268 | 1.10 | 0.001879 | hypothesis sample | 0 | 339 |
| M2 cores 256x64 | 36.726 | 35.201 | 1.06 | 0.003411 | hypothesis sample | 0 | 1.44 |
| M3 3xTF32 256x64 | 38.520 | 38.089 | 1.02 | 0.003577 | hypothesis sample | 0 | 19.2 |
| M3 TF32 256x64 | 26.649 | 26.287 | 1.02 | 0.002475 | hypothesis sample | 0 | 339 |
| M1 fused | 195.667 | 187.677 | 1.07 | 0.01817 | hypothesis sample | 0 | 611 |
| M1t fused, tables | 409.198 | 402.620 | 1.05 | 0.038 | hypothesis sample | 0 | 1.72 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 48.97 ms (E 31 %); M3 3xTF32 45.48 ms (E 33 %); M3 TF32 37.04 ms (E 41 %); M1 fused + L + F 196.12 ms; M1t fused, tables + L + F 409.66 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists (K = 6572, live hypotheses = 8192)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 13.914 | 13.703 | 1.09 | 2.068 | slice sample |  |  |
| Q image side | 0.018 | 0.017 | 1.12 | 0.3116 | row sample |  |  |
| L live lists | 0.020 | 0.020 | 1.06 | 2.5 | hypothesis |  |  |
| P power | 1.154 | 1.141 | 1.02 | 0.02144 | pair sample |  |  |
| P power K/4 | 1.064 | 1.044 | 1.03 | 0.01976 | pair sample | 0 | 1.96 |
| P power K/16 | 1.559 | 1.544 | 1.02 | 0.02895 | pair sample | 0 | 1.95 |
| P power K/64 | 1.668 | 1.668 | 1.00 | 0.03098 | pair sample | 0 | 1.92 |
| M0 floor | 0.637 | 0.637 | 1.00 | 0.09391 | row sample |  |  |
| F fold | 0.007 | 0.006 | 1.33 | 0.875 | hypothesis |  |  |
| M2 cores 8x128 | 3.293 | 3.121 | 1.29 | 0.06117 | hypothesis sample | 0 | 1.95 |
| M3 3xTF32 8x128 | 6.153 | 5.827 | 1.12 | 0.1143 | hypothesis sample | 0 | 22.1 |
| M3 TF32 8x128 | 3.559 | 3.035 | 1.45 | 0.06611 | hypothesis sample | 0 | 365 |
| M1 fused | 148.343 | 147.710 | 1.01 | 2.755 | hypothesis sample | 0 | 47.6 |
| M1t fused, tables | 146.184 | 144.548 | 1.02 | 2.715 | hypothesis sample | 0 | 0.231 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 18.32 ms (E 76 %); M3 3xTF32 21.18 ms (E 66 %); M3 TF32 18.58 ms (E 75 %); M1 fused + L + F 148.37 ms; M1t fused, tables + L + F 146.21 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 14.488 | 13.879 | 1.10 | 2.153 | slice sample |  |  |
| Q image side | 0.037 | 0.036 | 1.06 | 0.1402 | row sample |  |  |
| L live lists | 0.037 | 0.036 | 1.03 | 0.1406 | hypothesis |  |  |
| P power | 1.150 | 1.143 | 1.03 | 0.02136 | pair sample |  |  |
| P power K/4 | 1.061 | 1.046 | 1.03 | 0.0197 | pair sample | 0 | 1.46 |
| P power K/16 | 1.562 | 1.560 | 1.01 | 0.02901 | pair sample | 0 | 1.46 |
| P power K/64 | 1.672 | 1.663 | 1.01 | 0.03106 | pair sample | 0 | 1.45 |
| M0 floor | 0.638 | 0.636 | 1.01 | 0.09406 | row sample |  |  |
| F fold | 0.054 | 0.053 | 1.04 | 0.207 | hypothesis |  |  |
| M2 cores 32x128 | 5.300 | 5.179 | 1.09 | 0.003076 | hypothesis sample | 0 | 1.43 |
| M3 3xTF32 32x128 | 5.502 | 5.198 | 1.09 | 0.003194 | hypothesis sample | 0 | 18.7 |
| M3 TF32 32x128 | 7.307 | 6.695 | 1.15 | 0.004241 | hypothesis sample | 0 | 315 |
| M1 fused | 145.431 | 143.448 | 1.05 | 0.08441 | hypothesis sample | 0 | 164 |
| M1t fused, tables | 159.006 | 158.428 | 1.01 | 0.09229 | hypothesis sample | 0 | 0.48 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 20.98 ms (E 69 %); M3 3xTF32 21.18 ms (E 68 %); M3 TF32 22.98 ms (E 63 %); M1 fused + L + F 145.52 ms; M1t fused, tables + L + F 159.10 ms;

### Masks

#### mask: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform (K = 6572, live hypotheses = 13108, live transforms = 1024)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 14.651 | 14.379 | 1.05 | 2.177 | slice sample |  |  |
| Q image side | 0.037 | 0.036 | 1.06 | 0.1402 | row sample |  |  |
| L live lists | 0.040 | 0.038 | 1.11 | 0.1523 | hypothesis |  |  |
| P power | 1.153 | 1.142 | 1.02 | 0.02142 | pair sample |  |  |
| P power K/4 | 1.058 | 1.042 | 1.02 | 0.01965 | pair sample | 0 | 1.86 |
| P power K/16 | 1.565 | 1.553 | 1.02 | 0.02906 | pair sample | 0 | 1.86 |
| P power K/64 | 1.667 | 1.664 | 1.01 | 0.03096 | pair sample | 0 | 1.86 |
| M0 floor | 0.638 | 0.637 | 1.01 | 0.09406 | row sample |  |  |
| F fold | 0.044 | 0.043 | 1.05 | 0.168 | hypothesis |  |  |
| M2 cores 32x128 | 5.116 | 5.018 | 1.17 | 0.05939 | hypothesis sample | 0 | 1.87 |
| M3 3xTF32 32x128 | 4.917 | 4.630 | 1.11 | 0.05708 | hypothesis sample | 0 | 18.5 |
| M3 TF32 32x128 | 6.317 | 5.961 | 1.08 | 0.07333 | hypothesis sample | 0 | 327 |
| M1 fused | 115.770 | 114.036 | 1.03 | 1.344 | hypothesis sample | 0 | 164 |
| M1t fused, tables | 127.651 | 127.170 | 1.01 | 1.482 | hypothesis sample | 0 | 0.519 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 20.95 ms (E 70 %); M3 3xTF32 20.75 ms (E 71 %); M3 TF32 22.15 ms (E 66 %); M1 fused + L + F 115.85 ms; M1t fused, tables + L + F 127.73 ms;

#### mask: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 3.845 | 3.745 | 1.21 | 1.716 | slice sample |  |  |
| Q image side | 0.037 | 0.035 | 1.06 | 0.1402 | row sample |  |  |
| L live lists | 0.038 | 0.037 | 1.06 | 0.1445 | hypothesis |  |  |
| P power | 0.735 | 0.727 | 1.02 | 0.01366 | pair sample |  |  |
| P power K/4 | 0.328 | 0.326 | 1.01 | 0.006086 | pair sample | 0 | 1.64 |
| P power K/16 | 0.358 | 0.352 | 1.06 | 0.006657 | pair sample | 0 | 1.64 |
| P power K/64 | 0.392 | 0.389 | 1.02 | 0.007285 | pair sample | 0 | 1.64 |
| M0 floor | 0.637 | 0.636 | 1.00 | 0.09391 | row sample |  |  |
| F fold | 0.027 | 0.025 | 1.08 | 0.1016 | hypothesis |  |  |
| M2 cores 32x128 | 1.864 | 1.855 | 1.01 | 0.04397 | hypothesis sample | 0 | 1.64 |
| M3 3xTF32 32x128 | 1.411 | 1.397 | 1.56 | 0.03329 | hypothesis sample | 0 | 19.1 |
| M3 TF32 32x128 | 1.423 | 1.406 | 1.03 | 0.03358 | hypothesis sample | 0 | 308 |
| M2 cores K/4 parts | 0.636 | 0.620 | 1.05 | 0.015 | hypothesis sample | 0 | 0.656 |
| M3 3xTF32 K/4 parts | 0.570 | 0.560 | 1.04 | 0.01346 | hypothesis sample | 0 | 5.05 |
| M3 TF32 K/4 parts | 0.484 | 0.414 | 1.25 | 0.01143 | hypothesis sample | 0 | 299 |
| M2 cores K/4 atomicAdd | 0.653 | 0.642 | 1.04 | 0.01541 | hypothesis sample | 631 | 0.632 |
| M3 3xTF32 K/4 atomicAdd | 0.587 | 0.570 | 1.04 | 0.01384 | hypothesis sample | 677 | 5.06 |
| M2 cores K/16 parts | 0.500 | 0.492 | 1.02 | 0.01179 | hypothesis sample | 0 | 0.258 |
| M3 3xTF32 K/16 parts | 0.420 | 0.409 | 1.06 | 0.009906 | hypothesis sample | 0 | 1.19 |
| M3 TF32 K/16 parts | 0.324 | 0.321 | 1.05 | 0.007635 | hypothesis sample | 0 | 297 |
| M2 cores K/16 atomicAdd | 0.508 | 0.499 | 1.03 | 0.01198 | hypothesis sample | 1151 | 0.243 |
| M3 3xTF32 K/16 atomicAdd | 0.428 | 0.424 | 1.02 | 0.0101 | hypothesis sample | 867 | 1.15 |
| M2 cores K/64 parts | 0.528 | 0.524 | 1.02 | 0.01247 | hypothesis sample | 0 | 0.131 |
| M3 3xTF32 K/64 parts | 0.526 | 0.522 | 1.03 | 0.01242 | hypothesis sample | 0 | 0.279 |
| M3 TF32 K/64 parts | 0.410 | 0.409 | 1.02 | 0.009664 | hypothesis sample | 0 | 296 |
| M2 cores K/64 atomicAdd | 0.535 | 0.526 | 1.08 | 0.01261 | hypothesis sample | 1630 | 0.144 |
| M3 3xTF32 K/64 atomicAdd | 0.529 | 0.524 | 1.06 | 0.01249 | hypothesis sample | 1037 | 0.304 |
| M1 fused | 4.933 | 4.724 | 1.21 | 0.1164 | hypothesis sample | 0 | 177 |
| M1t fused, tables | 6.307 | 5.854 | 1.23 | 0.1488 | hypothesis sample | 0 | 0.546 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 4.77 ms (E 81 %); M3 3xTF32 4.69 ms (E 82 %); M3 TF32 4.60 ms (E 84 %); M1 fused + L + F 5.00 ms; M1t fused, tables + L + F 6.37 ms;

### Transforms of each image's own

#### own: n=128 N=256 linear c64 I=8 R=800 T=32 mask=own (K = 6572, live hypotheses = 25600, live transforms = 800)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 10.639 | 9.923 | 1.16 | 2.024 | slice sample |  |  |
| Q image side | 0.036 | 0.035 | 1.06 | 0.1363 | row sample |  |  |
| L live lists | 0.036 | 0.035 | 1.12 | 0.175 | hypothesis |  |  |
| P power | 1.048 | 1.040 | 1.03 | 0.02491 | pair sample |  |  |
| P power K/4 | 0.774 | 0.763 | 1.03 | 0.01841 | pair sample | 0 | 2.45 |
| P power K/16 | 1.215 | 1.211 | 1.02 | 0.0289 | pair sample | 0 | 2.44 |
| P power K/64 | 1.237 | 1.228 | 1.01 | 0.02941 | pair sample | 0 | 2.42 |
| M0 floor | 0.501 | 0.501 | 1.00 | 0.0943 | row sample |  |  |
| F fold | 0.022 | 0.022 | 1.10 | 0.105 | hypothesis |  |  |
| M2 cores 32x128 | 2.745 | 2.168 | 1.28 | 0.01632 | hypothesis sample | 0 | 2.42 |
| M3 3xTF32 32x128 | 1.888 | 1.784 | 1.33 | 0.01122 | hypothesis sample | 0 | 18.2 |
| M3 TF32 32x128 | 1.574 | 1.567 | 1.01 | 0.009355 | hypothesis sample | 0 | 315 |
| M2 cores K/4 parts | 0.770 | 0.745 | 1.09 | 0.004577 | hypothesis sample | 0 | 0.632 |
| M3 3xTF32 K/4 parts | 0.828 | 0.792 | 1.11 | 0.004924 | hypothesis sample | 0 | 4.54 |
| M3 TF32 K/4 parts | 0.913 | 0.870 | 1.15 | 0.005429 | hypothesis sample | 0 | 305 |
| M2 cores K/4 atomicAdd | 0.813 | 0.779 | 1.07 | 0.004833 | hypothesis sample | 2352 | 0.582 |
| M3 3xTF32 K/4 atomicAdd | 0.848 | 0.811 | 1.09 | 0.00504 | hypothesis sample | 1955 | 4.59 |
| M2 cores K/16 parts | 0.737 | 0.696 | 1.09 | 0.004382 | hypothesis sample | 0 | 0.28 |
| M3 3xTF32 K/16 parts | 0.959 | 0.923 | 1.05 | 0.005703 | hypothesis sample | 0 | 1.24 |
| M3 TF32 K/16 parts | 0.828 | 0.812 | 1.03 | 0.004924 | hypothesis sample | 0 | 303 |
| M2 cores K/16 atomicAdd | 0.736 | 0.700 | 1.11 | 0.004376 | hypothesis sample | 4804 | 0.277 |
| M3 3xTF32 K/16 atomicAdd | 0.941 | 0.913 | 1.06 | 0.005593 | hypothesis sample | 4157 | 1.24 |
| M2 cores K/64 parts | 0.767 | 0.759 | 1.05 | 0.004559 | hypothesis sample | 0 | 0.141 |
| M3 3xTF32 K/64 parts | 0.823 | 0.805 | 1.06 | 0.004893 | hypothesis sample | 0 | 0.295 |
| M3 TF32 K/64 parts | 0.800 | 0.791 | 1.02 | 0.004753 | hypothesis sample | 0 | 303 |
| M2 cores K/64 atomicAdd | 0.729 | 0.708 | 1.06 | 0.004334 | hypothesis sample | 6025 | 0.245 |
| M3 3xTF32 K/64 atomicAdd | 0.786 | 0.776 | 1.03 | 0.004674 | hypothesis sample | 4937 | 0.327 |
| M1 fused | 8.539 | 8.278 | 1.06 | 0.05075 | hypothesis sample | 0 | 171 |
| M1t fused, tables | 10.636 | 9.953 | 1.13 | 0.06322 | hypothesis sample | 0 | 0.668 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 12.24 ms (E 87 %); M3 3xTF32 12.33 ms (E 86 %); M3 TF32 12.31 ms (E 86 %); M1 fused + L + F 8.60 ms; M1t fused, tables + L + F 10.69 ms;

#### own: n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own (K = 6572, live hypotheses = 262144, live transforms = 8192)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 119.465 | 117.288 | 1.02 | 2.219 | slice sample |  |  |
| Q image side | 0.037 | 0.036 | 1.09 | 0.1402 | row sample |  |  |
| L live lists | 0.164 | 0.159 | 1.12 | 0.07812 | hypothesis |  |  |
| P power | 12.128 | 12.019 | 1.04 | 0.02816 | pair sample |  |  |
| P power K/4 | 13.016 | 12.863 | 1.04 | 0.03022 | pair sample | 0 | 1.66 |
| P power K/16 | 13.340 | 13.235 | 1.04 | 0.03097 | pair sample | 0 | 1.63 |
| P power K/64 | 13.604 | 13.399 | 1.05 | 0.03159 | pair sample | 0 | 1.68 |
| M0 floor | 5.024 | 5.020 | 1.00 | 0.09322 | row sample |  |  |
| F fold | 0.216 | 0.214 | 1.01 | 0.103 | hypothesis |  |  |
| M2 cores 32x128 | 10.401 | 10.190 | 1.09 | 0.006037 | hypothesis sample | 0 | 1.68 |
| M3 3xTF32 32x128 | 12.464 | 11.940 | 1.11 | 0.007235 | hypothesis sample | 0 | 19.5 |
| M3 TF32 32x128 | 10.245 | 10.077 | 1.07 | 0.005947 | hypothesis sample | 0 | 342 |
| M1 fused | 147.381 | 145.841 | 1.03 | 0.08555 | hypothesis sample | 0 | 167 |
| M1t fused, tables | 160.506 | 160.046 | 1.01 | 0.09317 | hypothesis sample | 0 | 0.589 |

The whole, E + Q + L + P + X + F, with P power: M2 cores 142.41 ms (E 84 %); M3 3xTF32 144.47 ms (E 83 %); M3 TF32 142.26 ms (E 84 %); M1 fused + L + F 147.76 ms; M1t fused, tables + L + F 160.89 ms;

#### own: n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own (K = 6572, live hypotheses = 102400, live transforms = 3200)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 44.731 | 44.054 | 1.06 | 2.127 | slice sample |  |  |
| Q image side | 0.074 | 0.072 | 1.06 | 0.1753 | row sample |  |  |
| L live lists | 0.236 | 0.225 | 1.25 | 0.07188 | hypothesis |  |  |
| P power | 4.347 | 4.284 | 1.09 | 0.006459 | pair sample |  |  |
| P power K/4 | 4.399 | 4.289 | 1.04 | 0.006537 | pair sample | 0 | 1.69 |
| P power K/16 | 4.606 | 4.572 | 1.02 | 0.006844 | pair sample | 0 | 1.69 |
| P power K/64 | 4.506 | 4.458 | 1.02 | 0.006695 | pair sample | 0 | 1.69 |
| M0 floor | 1.982 | 1.980 | 1.00 | 0.09333 | row sample |  |  |
| F fold | 0.303 | 0.302 | 1.01 | 0.0925 | hypothesis |  |  |
| M2 cores 32x128 | 3.151 | 3.119 | 1.04 | 0.004682 | hypothesis sample | 0 | 1.65 |
| M3 3xTF32 32x128 | 3.295 | 3.205 | 1.05 | 0.004897 | hypothesis sample | 0 | 21.4 |
| M3 TF32 32x128 | 3.511 | 3.353 | 1.25 | 0.005218 | hypothesis sample | 0 | 387 |
| M1 fused | 53.207 | 52.106 | 1.03 | 0.07906 | hypothesis sample | 0 | 169 |
| M1t fused, tables | 60.824 | 59.697 | 1.03 | 0.09038 | hypothesis sample | 0 | 0.557 |

The whole, E + Q + L + P + X + F, with P power: M2 cores 52.84 ms (E 85 %); M3 3xTF32 52.99 ms (E 84 %); M3 TF32 53.20 ms (E 84 %); M1 fused + L + F 53.75 ms; M1t fused, tables + L + F 61.36 ms;

### Windows, weights and packing

#### window: n=128 N=256 box c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 4.960 | 4.822 | 1.03 | 0.7371 | slice sample |  |  |
| Q image side | 0.037 | 0.036 | 1.06 | 0.1402 | row sample |  |  |
| L live lists | 0.037 | 0.036 | 1.11 | 0.1406 | hypothesis |  |  |
| P power | 1.156 | 1.141 | 1.03 | 0.02147 | pair sample |  |  |
| P power K/4 | 1.048 | 1.037 | 1.04 | 0.01946 | pair sample | 0 | 1.48 |
| P power K/16 | 1.564 | 1.558 | 1.02 | 0.02904 | pair sample | 0 | 1.48 |
| P power K/64 | 1.676 | 1.667 | 1.01 | 0.03114 | pair sample | 0 | 1.46 |
| M0 floor | 0.638 | 0.636 | 1.01 | 0.09406 | row sample |  |  |
| F fold | 0.054 | 0.053 | 1.04 | 0.207 | hypothesis |  |  |
| M2 cores 128x64 | 3.828 | 3.811 | 1.02 | 0.002222 | hypothesis sample | 0 | 1.46 |
| M3 3xTF32 128x64 | 3.524 | 3.470 | 1.02 | 0.002045 | hypothesis sample | 0 | 17.1 |
| M3 TF32 128x64 | 2.406 | 2.389 | 1.01 | 0.001397 | hypothesis sample | 0 | 303 |
| M1 fused | 38.040 | 35.881 | 1.10 | 0.02208 | hypothesis sample | 0 | 79.9 |
| M1t fused, tables | 58.538 | 57.730 | 1.03 | 0.03398 | hypothesis sample | 0 | 0.763 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 9.96 ms (E 50 %); M3 3xTF32 9.66 ms (E 51 %); M3 TF32 8.54 ms (E 58 %); M1 fused + L + F 38.13 ms; M1t fused, tables + L + F 58.63 ms;

#### window: n=128 N=256 kb1.5 c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 39.984 | 39.172 | 1.03 | 5.941 | slice sample |  |  |
| Q image side | 0.037 | 0.036 | 1.09 | 0.1402 | row sample |  |  |
| L live lists | 0.037 | 0.036 | 1.11 | 0.1412 | hypothesis |  |  |
| P power | 1.164 | 1.151 | 1.03 | 0.02163 | pair sample |  |  |
| P power K/4 | 1.062 | 1.049 | 1.02 | 0.01972 | pair sample | 0 | 1.5 |
| P power K/16 | 1.573 | 1.560 | 1.02 | 0.02921 | pair sample | 0 | 1.56 |
| P power K/64 | 1.673 | 1.671 | 1.01 | 0.03108 | pair sample | 0 | 1.5 |
| M0 floor | 0.637 | 0.636 | 1.01 | 0.09391 | row sample |  |  |
| F fold | 0.053 | 0.053 | 1.02 | 0.2031 | hypothesis |  |  |
| M2 cores 128x64 | 3.827 | 3.813 | 1.01 | 0.002221 | hypothesis sample | 0 | 1.54 |
| M3 3xTF32 128x64 | 3.496 | 3.467 | 1.02 | 0.002029 | hypothesis sample | 0 | 17.7 |
| M3 TF32 128x64 | 2.395 | 2.385 | 1.01 | 0.00139 | hypothesis sample | 0 | 322 |
| M1 fused | 498.382 | 497.412 | 1.00 | 0.2893 | hypothesis sample | 0 | 71.7 |
| M1t fused, tables | 466.389 | 465.440 | 1.01 | 0.2707 | hypothesis sample | 0 | 0.825 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 45.00 ms (E 89 %); M3 3xTF32 44.67 ms (E 90 %); M3 TF32 43.57 ms (E 92 %); M1 fused + L + F 498.47 ms; M1t fused, tables + L + F 466.48 ms;

#### window: n=128 N=256 kb2 c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 36.875 | 36.346 | 1.03 | 5.479 | slice sample |  |  |
| Q image side | 0.039 | 0.036 | 1.11 | 0.148 | row sample |  |  |
| L live lists | 0.039 | 0.038 | 1.24 | 0.1484 | hypothesis |  |  |
| P power | 1.168 | 1.154 | 1.05 | 0.0217 | pair sample |  |  |
| P power K/4 | 1.079 | 1.058 | 1.04 | 0.02005 | pair sample | 0 | 1.38 |
| P power K/16 | 1.578 | 1.573 | 1.02 | 0.02931 | pair sample | 0 | 1.38 |
| P power K/64 | 1.676 | 1.668 | 1.01 | 0.03114 | pair sample | 0 | 1.45 |
| M0 floor | 0.638 | 0.637 | 1.01 | 0.09406 | row sample |  |  |
| F fold | 0.054 | 0.053 | 1.02 | 0.207 | hypothesis |  |  |
| M2 cores 128x64 | 3.836 | 3.828 | 1.02 | 0.002227 | hypothesis sample | 0 | 1.38 |
| M3 3xTF32 128x64 | 3.511 | 3.452 | 1.03 | 0.002038 | hypothesis sample | 0 | 17.1 |
| M3 TF32 128x64 | 2.401 | 2.386 | 1.01 | 0.001394 | hypothesis sample | 0 | 327 |
| M1 fused | 942.245 | 940.032 | 1.01 | 0.5469 | hypothesis sample | 0 | 66.4 |
| M1t fused, tables | 948.400 | 944.783 | 1.01 | 0.5505 | hypothesis sample | 0 | 0.895 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 41.92 ms (E 88 %); M3 3xTF32 41.60 ms (E 89 %); M3 TF32 40.49 ms (E 91 %); M1 fused + L + F 942.34 ms; M1t fused, tables + L + F 948.49 ms;

#### packing: n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 15.987 | 15.747 | 1.05 | 2.376 | slice sample |  |  |
| E coarse | 8.146 | 8.132 | 1.04 | 1.21 | slice sample |  |  |
| Q image side | 0.037 | 0.035 | 1.12 | 0.1402 | row sample |  |  |
| L live lists | 0.037 | 0.036 | 1.06 | 0.1406 | hypothesis |  |  |
| P power | 1.149 | 1.140 | 1.03 | 0.02134 | pair sample |  |  |
| P power K/4 | 1.054 | 1.041 | 1.05 | 0.01957 | pair sample | 0 | 1.95 |
| P power K/16 | 1.568 | 1.561 | 1.01 | 0.02912 | pair sample | 0 | 1.94 |
| P power K/64 | 1.675 | 1.668 | 1.01 | 0.03112 | pair sample | 0 | 1.94 |
| M0 floor | 0.638 | 0.636 | 1.00 | 0.09406 | row sample |  |  |
| F fold | 0.053 | 0.053 | 1.04 | 0.2031 | hypothesis |  |  |
| M2 cores 128x64 | 3.841 | 3.817 | 1.02 | 0.00223 | hypothesis sample | 0 | 1.96 |
| M3 3xTF32 128x64 | 3.525 | 3.485 | 1.02 | 0.002046 | hypothesis sample | 0 | 22.6 |
| M3 TF32 128x64 | 2.406 | 2.397 | 1.01 | 0.001397 | hypothesis sample | 0 | 323 |
| M1 fused | 146.249 | 145.294 | 1.01 | 0.08489 | hypothesis sample | 0 | 148 |
| M1t fused, tables | 158.185 | 157.681 | 1.02 | 0.09182 | hypothesis sample | 0 | 0.794 |
| M1 fused, coarse | 78.429 | 76.913 | 1.04 | 0.04552 | hypothesis sample | 0 | 3.47e+03 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 21.01 ms (E 76 %); M3 3xTF32 20.69 ms (E 77 %); M3 TF32 19.57 ms (E 82 %); with E coarse and M3 3xTF32 12.85 ms (E 63 %); M1 fused + L + F 146.34 ms; M1t fused, tables + L + F 158.28 ms;

### Crossings

#### crossing: n=128 N=256 linear c64 I=1 R=5000 T=1 (K = 6572, live hypotheses = 5000)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 74.246 | 72.584 | 1.04 | 2.259 | slice sample |  |  |
| Q image side | 0.011 | 0.011 | 1.09 | 0.857 | row sample |  |  |
| L live lists | 0.019 | 0.019 | 1.16 | 3.891 | hypothesis |  |  |
| P power | 5.575 | 5.473 | 1.05 | 0.1696 | pair sample |  |  |
| P power K/4 | 7.649 | 7.578 | 1.02 | 0.2328 | pair sample | 0 | 1.74 |
| P power K/16 | 8.127 | 8.103 | 1.01 | 0.2473 | pair sample | 0 | 1.73 |
| P power K/64 | 8.021 | 7.987 | 1.01 | 0.2441 | pair sample | 0 | 1.76 |
| M0 floor | 3.064 | 3.062 | 1.00 | 0.09322 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.17 | 1.261 | hypothesis |  |  |
| M2 cores 8x128 | 5.119 | 5.087 | 1.02 | 0.1558 | hypothesis sample | 0 | 1.76 |
| M3 3xTF32 8x128 | 5.361 | 5.296 | 1.02 | 0.1631 | hypothesis sample | 0 | 19.1 |
| M3 TF32 8x128 | 3.881 | 3.838 | 1.02 | 0.1181 | hypothesis sample | 0 | 388 |
| M1 fused | 87.983 | 87.057 | 1.03 | 2.678 | hypothesis sample | 0 | 56.7 |
| M1t fused, tables | 88.220 | 87.364 | 1.03 | 2.685 | hypothesis sample | 0 | 0.289 |

The whole, E + Q + L + P + X + F, with P power: M2 cores 84.98 ms (E 87 %); M3 3xTF32 85.22 ms (E 87 %); M3 TF32 83.74 ms (E 89 %); M1 fused + L + F 88.01 ms; M1t fused, tables + L + F 88.25 ms;

#### crossing: n=128 N=256 linear c64 I=32 R=100 T=200 (K = 6572, live hypotheses = 640000)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 1.376 | 1.340 | 1.04 | 2.094 | slice sample |  |  |
| Q image side | 0.176 | 0.175 | 1.01 | 0.1155 | row sample |  |  |
| L live lists | 0.057 | 0.050 | 1.16 | 0.0896 | hypothesis |  |  |
| P power | 0.786 | 0.782 | 1.03 | 0.0374 | pair sample |  |  |
| P power K/4 | 0.228 | 0.225 | 1.02 | 0.01086 | pair sample | 0 | 1.52 |
| P power K/16 | 0.122 | 0.119 | 1.03 | 0.005794 | pair sample | 0 | 1.5 |
| P power K/64 | 0.166 | 0.163 | 1.05 | 0.007888 | pair sample | 0 | 1.54 |
| M0 floor | 0.087 | 0.086 | 1.05 | 0.1003 | row sample |  |  |
| F fold | 0.120 | 0.119 | 1.03 | 0.1872 | hypothesis |  |  |
| M2 cores 128x64 | 14.209 | 14.114 | 1.02 | 0.003378 | hypothesis sample | 0 | 1.5 |
| M3 3xTF32 128x64 | 11.790 | 11.593 | 1.05 | 0.002803 | hypothesis sample | 0 | 19.9 |
| M3 TF32 128x64 | 7.992 | 7.656 | 1.17 | 0.0019 | hypothesis sample | 0 | 319 |
| M1 fused | 57.882 | 52.086 | 1.21 | 0.01376 | hypothesis sample | 0 | 836 |
| M1t fused, tables | 156.757 | 152.701 | 1.16 | 0.03727 | hypothesis sample | 0 | 2.03 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 16.06 ms (E 9 %); M3 3xTF32 13.64 ms (E 10 %); M3 TF32 9.84 ms (E 14 %); M1 fused + L + F 58.06 ms; M1t fused, tables + L + F 156.93 ms;

#### split: n=256 N=512 linear c64 I=1 R=128 T=9 (K = 26026, live hypotheses = 1152)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 5.857 | 5.741 | 1.09 | 1.758 | slice sample |  |  |
| Q image side | 0.034 | 0.034 | 1.03 | 0.1298 | row sample |  |  |
| L live lists | 0.012 | 0.011 | 1.18 | 10.67 | hypothesis |  |  |
| P power | 3.275 | 3.223 | 1.03 | 0.983 | pair sample |  |  |
| P power K/4 | 0.925 | 0.912 | 1.03 | 0.2776 | pair sample | 0 | 1.54 |
| P power K/16 | 0.434 | 0.431 | 1.02 | 0.1303 | pair sample | 0 | 1.54 |
| P power K/64 | 0.715 | 0.713 | 1.01 | 0.2146 | pair sample | 0 | 1.54 |
| M0 floor | 0.317 | 0.316 | 1.01 | 0.09455 | row sample |  |  |
| F fold | 0.006 | 0.005 | 1.40 | 5.333 | hypothesis |  |  |
| M2 cores 32x128 | 5.922 | 5.865 | 1.02 | 0.1975 | hypothesis sample | 0 | 1.54 |
| M3 3xTF32 32x128 | 5.665 | 5.609 | 1.03 | 0.1889 | hypothesis sample | 0 | 34.4 |
| M3 TF32 32x128 | 4.367 | 4.345 | 1.03 | 0.1457 | hypothesis sample | 0 | 200 |
| M2 cores K/4 parts | 1.492 | 1.476 | 1.05 | 0.04976 | hypothesis sample | 0 | 0.549 |
| M3 3xTF32 K/4 parts | 1.535 | 1.478 | 1.06 | 0.0512 | hypothesis sample | 0 | 8.48 |
| M3 TF32 K/4 parts | 1.256 | 1.233 | 1.03 | 0.04191 | hypothesis sample | 0 | 175 |
| M2 cores K/4 atomicAdd | 1.553 | 1.542 | 1.02 | 0.05181 | hypothesis sample | 82 | 0.549 |
| M3 3xTF32 K/4 atomicAdd | 1.528 | 1.517 | 1.03 | 0.05096 | hypothesis sample | 126 | 8.49 |
| M2 cores K/16 parts | 0.867 | 0.827 | 1.09 | 0.02893 | hypothesis sample | 0 | 0.212 |
| M3 3xTF32 K/16 parts | 0.863 | 0.825 | 1.05 | 0.02879 | hypothesis sample | 0 | 2.22 |
| M3 TF32 K/16 parts | 0.646 | 0.635 | 1.05 | 0.02155 | hypothesis sample | 0 | 169 |
| M2 cores K/16 atomicAdd | 0.880 | 0.865 | 1.05 | 0.02934 | hypothesis sample | 295 | 0.212 |
| M3 3xTF32 K/16 atomicAdd | 0.860 | 0.846 | 1.07 | 0.02869 | hypothesis sample | 299 | 2.22 |
| M2 cores K/64 parts | 0.741 | 0.732 | 1.03 | 0.02473 | hypothesis sample | 0 | 0.107 |
| M3 3xTF32 K/64 parts | 0.773 | 0.760 | 1.06 | 0.02579 | hypothesis sample | 0 | 0.499 |
| M3 TF32 K/64 parts | 0.589 | 0.582 | 1.02 | 0.01964 | hypothesis sample | 0 | 168 |
| M2 cores K/64 atomicAdd | 0.745 | 0.715 | 1.05 | 0.02486 | hypothesis sample | 494 | 0.111 |
| M3 3xTF32 K/64 atomicAdd | 0.770 | 0.760 | 1.04 | 0.02568 | hypothesis sample | 507 | 0.522 |
| M1 fused | 9.793 | 9.492 | 1.05 | 0.3266 | hypothesis sample | 0 | 146 |
| M1t fused, tables | 9.277 | 9.255 | 1.02 | 0.3094 | hypothesis sample | 0 | 0.204 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 7.09 ms (E 83 %); M3 3xTF32 7.12 ms (E 82 %); M3 TF32 6.93 ms (E 84 %); M1 fused + L + F 9.81 ms; M1t fused, tables + L + F 9.30 ms;

### complex128

#### type: n=128 N=256 linear c128 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 23.576 | 23.366 | 1.03 | 3.503 | slice sample |  |  |
| Q image side | 0.115 | 0.099 | 1.45 | 0.4363 | row sample |  |  |
| L live lists | 0.050 | 0.048 | 1.06 | 0.1914 | hypothesis |  |  |
| P power | 4.133 | 3.914 | 1.11 | 0.07677 | pair sample |  |  |
| P power K/4 | 2.953 | 2.914 | 1.03 | 0.05485 | pair sample | 0 | 2.02 |
| P power K/16 | 3.668 | 3.644 | 1.01 | 0.06813 | pair sample | 0 | 1.97 |
| P power K/64 | 3.724 | 3.717 | 1.01 | 0.06918 | pair sample | 0 | 1.97 |
| M0 floor | 1.383 | 1.320 | 1.07 | 0.204 | row sample |  |  |
| F fold | 0.073 | 0.072 | 1.03 | 0.2773 | hypothesis |  |  |
| M2 cores 32x64 | 83.325 | 83.135 | 1.01 | 0.04837 | hypothesis sample | 0 | 2.02 |
| M3d FP64 MMA 32x64 | 89.487 | 88.993 | 1.02 | 0.05194 | hypothesis sample | 0 | 2.02 |
| M1 fused | 562.637 | 560.448 | 1.02 | 0.3266 | hypothesis sample | 0 | 144 |
| M1t fused, tables | 491.636 | 485.076 | 1.02 | 0.2854 | hypothesis sample | 0 | 1.57 |

The whole, E + Q + L + P + X + F, with P power K/4: M2 cores 110.09 ms (E 21 %); M3d FP64 MMA 116.25 ms (E 20 %); M1 fused + L + F 562.76 ms; M1t fused, tables + L + F 491.76 ms;

#### type: n=256 N=512 linear c128 I=8 R=256 T=32 (K = 26026, live hypotheses = 65536)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 23.402 | 22.922 | 1.05 | 3.512 | slice sample |  |  |
| Q image side | 0.410 | 0.375 | 1.33 | 0.3935 | row sample |  |  |
| L live lists | 0.024 | 0.023 | 1.27 | 0.3594 | hypothesis |  |  |
| P power | 15.800 | 14.906 | 1.12 | 0.2964 | pair sample |  |  |
| P power K/4 | 3.808 | 3.740 | 1.08 | 0.07145 | pair sample | 0 | 3.15 |
| P power K/16 | 2.893 | 2.809 | 1.04 | 0.05427 | pair sample | 0 | 3.15 |
| P power K/64 | 3.645 | 3.621 | 1.01 | 0.06839 | pair sample | 0 | 3.15 |
| M0 floor | 1.376 | 1.330 | 1.08 | 0.2003 | row sample |  |  |
| F fold | 0.020 | 0.018 | 1.11 | 0.3125 | hypothesis |  |  |
| M2 cores 32x64 | 81.921 | 81.715 | 1.01 | 0.04803 | hypothesis sample | 0 | 3.15 |
| M3d FP64 MMA 32x64 | 86.021 | 84.665 | 1.02 | 0.05043 | hypothesis sample | 0 | 3.15 |
| M1 fused | 532.045 | 530.520 | 1.01 | 0.3119 | hypothesis sample | 0 | 644 |
| M1t fused, tables | 465.578 | 461.600 | 1.02 | 0.273 | hypothesis sample | 0 | 1.96 |

The whole, E + Q + L + P + X + F, with P power K/16: M2 cores 108.67 ms (E 22 %); M3d FP64 MMA 112.77 ms (E 21 %); M1 fused + L + F 532.09 ms; M1t fused, tables + L + F 465.62 ms;

### The correlation

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.043 | 0.036 | 1.23 | 0.1641 | hypothesis |  |  |
| K1 samples, atomicAdd | 1.203 | 1.152 | 1.09 | 0.02839 | hypothesis sample |  |  |
| K2 samples, owner | 2.117 | 2.095 | 1.02 | 0.04994 | hypothesis sample |  |  |
| shells, segments | 0.069 | 0.068 | 1.05 | 1.305 | image sample |  |  |
| K1 whole | 1.188 | 1.160 | 1.06 | 0.02803 | hypothesis sample | 503 |  |
| K2 whole | 2.177 | 2.166 | 1.01 | 0.05137 | hypothesis sample | 0 |  |
| K3 whole | 14.402 | 14.011 | 1.05 | 0.3398 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.042 | 0.035 | 1.41 | 0.1602 | hypothesis |  |  |
| K1 samples, atomicAdd | 1.206 | 1.124 | 1.20 | 0.02846 | hypothesis sample |  |  |
| K2 samples, owner | 2.117 | 2.102 | 1.01 | 0.04994 | hypothesis sample |  |  |
| shells, segments | 0.478 | 0.472 | 1.02 | 9.096 | image sample |  |  |
| K1 whole | 1.443 | 1.408 | 1.05 | 0.03404 | hypothesis sample | 54 |  |
| K2 whole | 2.579 | 2.560 | 1.02 | 0.06086 | hypothesis sample | 0 |  |
| K3 whole | 14.202 | 13.859 | 1.05 | 0.3351 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=128 T=32 by-shell (K = 6572, live hypotheses = 32768)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.029 | 0.023 | 1.32 | 0.875 | hypothesis |  |  |
| K1 samples, atomicAdd | 4.390 | 3.530 | 1.51 | 0.02038 | hypothesis sample |  |  |
| K2 samples, owner | 7.244 | 6.790 | 1.15 | 0.03364 | hypothesis sample |  |  |
| shells, segments | 0.072 | 0.070 | 1.04 | 1.363 | image sample |  |  |
| K1 whole | 3.767 | 3.684 | 1.12 | 0.01749 | hypothesis sample | 506 |  |
| K2 whole | 7.114 | 6.804 | 1.08 | 0.03303 | hypothesis sample | 0 |  |
| K3 whole | 42.441 | 38.356 | 1.16 | 0.1971 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.036 | 0.035 | 1.50 | 0.1367 | hypothesis |  |  |
| K1 samples, atomicAdd | 1.120 | 1.085 | 1.27 | 0.02643 | hypothesis sample |  |  |
| K2 samples, owner | 2.104 | 2.090 | 1.03 | 0.04965 | hypothesis sample |  |  |
| shells, owner walk | 0.084 | 0.082 | 1.09 | 1.597 | image sample |  |  |
| K1 whole | 1.214 | 1.178 | 1.04 | 0.02865 | hypothesis sample | 503 |  |
| K2 whole | 2.190 | 2.178 | 1.01 | 0.05168 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.036 | 0.036 | 1.34 | 0.1367 | hypothesis |  |  |
| K1 samples, atomicAdd | 1.130 | 1.108 | 1.19 | 0.02667 | hypothesis sample |  |  |
| K2 samples, owner | 2.108 | 2.097 | 1.01 | 0.04975 | hypothesis sample |  |  |
| shells, owner walk | 0.126 | 0.125 | 1.07 | 2.396 | image sample |  |  |
| K1 whole | 1.255 | 1.218 | 1.10 | 0.02962 | hypothesis sample | 50 |  |
| K2 whole | 2.232 | 2.209 | 1.02 | 0.05267 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=128 T=32 (K = 6572, live hypotheses = 32768)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.022 | 0.020 | 1.25 | 0.6562 | hypothesis |  |  |
| K1 samples, atomicAdd | 3.701 | 3.581 | 1.15 | 0.01718 | hypothesis sample |  |  |
| K2 samples, owner | 6.994 | 6.467 | 1.14 | 0.03248 | hypothesis sample |  |  |
| shells, owner walk | 0.093 | 0.086 | 1.10 | 1.772 | image sample |  |  |
| K1 whole | 3.775 | 3.601 | 1.09 | 0.01753 | hypothesis sample | 516 |  |
| K2 whole | 7.095 | 6.753 | 1.09 | 0.03295 | hypothesis sample | 0 |  |

## nvidia-smi before the sweep

```

==============NVSMI LOG==============

Timestamp                                 : Wed Dec 16 15:04:15 2026
Driver Version                            : 535.309.01
CUDA Version                              : 12.2

Attached GPUs                             : 1
GPU 00000000:03:00.0
    Temperature
        GPU Current Temp                  : 62 C
        GPU T.Limit Temp                  : N/A
        GPU Shutdown Temp                 : 100 C
        GPU Slowdown Temp                 : 97 C
        GPU Max Operating Temp            : 105 C
        GPU Target Temperature            : 85 C
        Memory Current Temp               : N/A
        Memory Max Operating Temp         : N/A
    GPU Power Readings
        Power Draw                        : 18.43 W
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

Timestamp                                 : Wed Dec 16 15:13:20 2026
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
        GPU Current Temp                  : 67 C
        GPU T.Limit Temp                  : N/A
        GPU Shutdown Temp                 : 100 C
        GPU Slowdown Temp                 : 97 C
        GPU Max Operating Temp            : 105 C
        GPU Target Temperature            : 85 C
        Memory Current Temp               : N/A
        Memory Max Operating Temp         : N/A
    Clocks
        Graphics                          : 1387 MHz
        SM                                : 1387 MHz
        Memory                            : 6000 MHz
        Video                             : 1230 MHz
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
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","E exact",14.9729,14.6842,15.6119,6.72973e+06,slice sample,2.22489,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","E coarse",7.93293,7.9063,8.24832,6.72973e+06,slice sample,1.17879,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","Q image side",0.03584,0.03584,0.037888,262880,row sample,0.136336,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","L live lists",0.03584,0.034816,0.036864,262144,hypothesis,0.136719,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","P power",1.12742,1.11821,1.15405,5.38378e+07,pair sample,0.0209411,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","P power K/4",1.05574,1.0455,1.06992,5.38378e+07,pair sample,0.0196097,0,1.45743
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","P power K/16",1.5575,1.55034,1.57286,5.38378e+07,pair sample,0.0289296,0,1.45743
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","P power K/64",1.66298,1.65171,1.67117,5.38378e+07,pair sample,0.0308886,0,1.44555
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M0 floor",0.637952,0.637952,0.64,6.7823e+06,row sample,0.0940613,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","F fold",0.053248,0.052416,0.054272,262144,hypothesis,0.203125,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","Q p into scratch",0.309248,0.3072,0.30928,1.68243e+06,row sample,0.18381,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 8x128",25.6092,24.151,26.5595,1.72281e+09,hypothesis sample,0.0148648,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128",35.6004,34.9829,37.1098,1.72281e+09,hypothesis sample,0.0206641,0,18.7334
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 8x128",30.6299,30.0522,30.9985,1.72281e+09,hypothesis sample,0.017779,0,315.353
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 32x128",6.82086,6.67238,7.31341,1.72281e+09,hypothesis sample,0.00395915,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128",5.84294,5.54086,6.0713,1.72281e+09,hypothesis sample,0.00339152,0,18.7334
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 32x128",7.68614,7.05946,7.9319,1.72281e+09,hypothesis sample,0.0044614,0,315.353
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 64x128",4.70221,4.64486,4.75034,1.72281e+09,hypothesis sample,0.00272938,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128",4.35302,4.30387,4.41555,1.72281e+09,hypothesis sample,0.0025267,0,18.7334
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 64x128",2.55693,2.52518,2.57638,1.72281e+09,hypothesis sample,0.00148416,0,315.353
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 128x64",3.9056,3.88403,3.93011,1.72281e+09,hypothesis sample,0.00226699,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 128x64, Q p in scratch",4.03968,4.01101,4.06938,1.72281e+09,hypothesis sample,0.00234482,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",3.54611,3.50106,3.584,1.72281e+09,hypothesis sample,0.00205833,0,18.7334
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64, Q p in scratch",3.9721,3.89427,4.02944,1.72281e+09,hypothesis sample,0.00230559,0,18.7334
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",2.4105,2.40333,2.42803,1.72281e+09,hypothesis sample,0.00139917,0,315.353
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 128x64, Q p in scratch",3.5543,3.49491,3.584,1.72281e+09,hypothesis sample,0.00206308,0,315.353
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 256x64",4.54246,4.51686,4.64998,1.72281e+09,hypothesis sample,0.00263666,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64",4.77389,4.73293,4.78618,1.72281e+09,hypothesis sample,0.00277099,0,18.7334
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 256x64",3.00054,2.9737,3.02592,1.72281e+09,hypothesis sample,0.00174166,0,315.353
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores per 64 then double",5.77843,5.75488,5.8153,1.72281e+09,hypothesis sample,0.00335407,0,0.115499
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 64 then double",7.59296,7.49773,7.66054,1.72281e+09,hypothesis sample,0.00440731,0,0.225105
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores per 256 then double",4.43494,4.38784,4.46976,1.72281e+09,hypothesis sample,0.00257425,0,0.274764
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 256 then double",4.16154,4.13798,4.19635,1.72281e+09,hypothesis sample,0.00241555,0,0.837698
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores per 1024 then double",4.14208,4.09805,4.17197,1.72281e+09,hypothesis sample,0.00240426,0,0.409313
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 1024 then double",3.34541,3.31162,3.74067,1.72281e+09,hypothesis sample,0.00194183,0,2.73636
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores, double products",101.969,101.546,102.363,1.72281e+09,hypothesis sample,0.0591875,0,0.0833663
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 8x128 K/4 parts",27.4739,26.3813,28.0637,1.72281e+09,hypothesis sample,0.0159472,0,0.628924
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128 K/4 parts",38.014,36.9459,39.3001,1.72281e+09,hypothesis sample,0.0220651,0,5.16332
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 8x128 K/4 parts",32.6339,31.8751,33.1561,1.72281e+09,hypothesis sample,0.0189422,0,309.116
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 32x128 K/4 parts",8.832,7.8633,10.5953,1.72281e+09,hypothesis sample,0.00512651,0,0.628924
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128 K/4 parts",8.3927,6.17472,9.37062,1.72281e+09,hypothesis sample,0.00487152,0,5.16332
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 32x128 K/4 parts",8.65997,8.05069,8.93338,1.72281e+09,hypothesis sample,0.00502665,0,309.116
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 64x128 K/4 parts",4.56499,4.54349,4.66227,1.72281e+09,hypothesis sample,0.00264974,0,0.628924
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128 K/4 parts",4.34176,4.23731,4.39091,1.72281e+09,hypothesis sample,0.00252016,0,5.16332
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 64x128 K/4 parts",2.80166,2.59072,3.03206,1.72281e+09,hypothesis sample,0.00162622,0,309.116
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 128x64 K/4 parts",4.0745,4.06534,4.10829,1.72281e+09,hypothesis sample,0.00236503,0,0.628924
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64 K/4 parts",3.6567,3.6137,3.68026,1.72281e+09,hypothesis sample,0.00212252,0,5.16332
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 128x64 K/4 parts",2.3255,2.29478,2.3511,1.72281e+09,hypothesis sample,0.00134983,0,309.116
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 256x64 K/4 parts",4.65101,4.62131,4.69299,1.72281e+09,hypothesis sample,0.00269966,0,0.628924
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64 K/4 parts",4.99405,4.96333,5.03808,1.72281e+09,hypothesis sample,0.00289878,0,5.16332
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 256x64 K/4 parts",3.24301,3.21331,3.25222,1.72281e+09,hypothesis sample,0.00188239,0,309.116
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",4.00589,3.9895,4.0151,1.72281e+09,hypothesis sample,0.00232521,0,0.628924
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",3.4263,3.40707,3.50413,1.72281e+09,hypothesis sample,0.00198879,0,5.178
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 8x128 K/16 parts",26.7848,26.2113,27.4422,1.72281e+09,hypothesis sample,0.0155471,0,0.246934
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128 K/16 parts",35.5348,34.9747,37.0708,1.72281e+09,hypothesis sample,0.0206261,0,1.1666
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 8x128 K/16 parts",29.738,29.1338,29.9868,1.72281e+09,hypothesis sample,0.0172613,0,306.579
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 32x128 K/16 parts",10.4735,9.59283,11.1002,1.72281e+09,hypothesis sample,0.00607929,0,0.246934
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128 K/16 parts",9.68499,8.832,10.3537,1.72281e+09,hypothesis sample,0.00562162,0,1.1666
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 32x128 K/16 parts",8.66816,8.40397,9.03168,1.72281e+09,hypothesis sample,0.00503141,0,306.579
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 64x128 K/16 parts",4.89984,4.8425,5.0432,1.72281e+09,hypothesis sample,0.0028441,0,0.246934
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128 K/16 parts",5.25517,5.20397,5.28998,1.72281e+09,hypothesis sample,0.00305035,0,1.1666
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 64x128 K/16 parts",2.82317,2.77811,2.86618,1.72281e+09,hypothesis sample,0.0016387,0,306.579
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 128x64 K/16 parts",4.36429,4.34074,4.39194,1.72281e+09,hypothesis sample,0.00253324,0,0.246934
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64 K/16 parts",4.53632,4.48819,4.55782,1.72281e+09,hypothesis sample,0.00263309,0,1.1666
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 128x64 K/16 parts",2.62554,2.59174,2.66547,1.72281e+09,hypothesis sample,0.00152398,0,306.579
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 256x64 K/16 parts",4.91315,4.88346,4.94899,1.72281e+09,hypothesis sample,0.00285182,0,0.246934
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64 K/16 parts",5.81325,5.77843,5.82963,1.72281e+09,hypothesis sample,0.00337428,0,1.1666
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 256x64 K/16 parts",4.00077,3.99462,4.02739,1.72281e+09,hypothesis sample,0.00232223,0,306.579
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",4.35507,4.32845,4.37862,1.72281e+09,hypothesis sample,0.00252789,0,0.246934
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",4.23731,4.17485,4.2537,1.72281e+09,hypothesis sample,0.00245953,0,1.16368
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 8x128 K/64 parts",11.8487,11.7965,11.9859,1.72281e+09,hypothesis sample,0.00687754,0,0.143488
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128 K/64 parts",13.9694,13.694,14.2295,1.72281e+09,hypothesis sample,0.0081085,0,0.321033
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 8x128 K/64 parts",10.9169,10.7233,11.0428,1.72281e+09,hypothesis sample,0.00633666,0,305.969
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 32x128 K/64 parts",5.94739,5.77024,6.22285,1.72281e+09,hypothesis sample,0.00345215,0,0.143488
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128 K/64 parts",5.50298,5.46202,5.55827,1.72281e+09,hypothesis sample,0.00319419,0,0.321033
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 32x128 K/64 parts",6.18906,6.02214,6.27405,1.72281e+09,hypothesis sample,0.00359242,0,305.969
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 64x128 K/64 parts",5.72723,5.69856,5.78048,1.72281e+09,hypothesis sample,0.00332435,0,0.143488
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128 K/64 parts",8.17254,8.13875,8.19814,1.72281e+09,hypothesis sample,0.00474373,0,0.321033
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 64x128 K/64 parts",4.65306,4.60698,4.67558,1.72281e+09,hypothesis sample,0.00270085,0,305.969
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 128x64 K/64 parts",5.10054,5.0903,5.13536,1.72281e+09,hypothesis sample,0.0029606,0,0.143488
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64 K/64 parts",7.84998,7.82131,7.8807,1.72281e+09,hypothesis sample,0.0045565,0,0.321033
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 128x64 K/64 parts",4.7145,4.68685,4.75648,1.72281e+09,hypothesis sample,0.00273651,0,305.969
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 256x64 K/64 parts",5.45178,5.41389,5.54394,1.72281e+09,hypothesis sample,0.00316447,0,0.143488
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64 K/64 parts",8.92109,8.8361,9.00813,1.72281e+09,hypothesis sample,0.00517822,0,0.321033
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 256x64 K/64 parts",6.87206,6.84851,6.88538,1.72281e+09,hypothesis sample,0.00398887,0,305.969
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",5.5081,5.50298,5.52448,1.72281e+09,hypothesis sample,0.00319716,0,0.174923
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",7.46701,7.43014,7.49773,1.72281e+09,hypothesis sample,0.0043342,0,0.36887
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M1 fused",145.658,144.161,147.766,1.72281e+09,hypothesis sample,0.0845467,0,163.991
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M1t fused, tables",158.27,157.717,159.298,1.72281e+09,hypothesis sample,0.0918676,0,0.480401
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M1 fused, coarse",82.4054,81.4285,83.2502,1.72281e+09,hypothesis sample,0.0478319,0,3461.46
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","T' materialised",0.309248,0.308224,0.311296,1.68243e+06,row sample,0.18381,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","cuBLAS sgemm",3.5328,2.37363,5.74566,1.72281e+09,hypothesis sample,0.0020506,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","cuBLAS sgemm, TF32 allowed",0.929792,0.915456,0.957632,1.72281e+09,hypothesis sample,0.000539695,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","E exact",59.1401,57.8048,60.0361,2.66506e+07,slice sample,2.21909,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","E coarse",34.4433,34.305,35.0167,2.66506e+07,slice sample,1.2924,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","Q image side",0.141312,0.139264,0.146432,1.04104e+06,row sample,0.135741,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","L live lists",0.038912,0.036864,0.044032,262144,hypothesis,0.148437,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","P power",4.64179,4.54861,4.77696,2.13205e+08,pair sample,0.0217715,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","P power K/4",4.1257,4.07126,4.24864,2.13205e+08,pair sample,0.0193508,0,2.11221
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","P power K/16",6.20442,6.13376,6.21773,2.13205e+08,pair sample,0.0291007,0,2.12849
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","P power K/64",6.51162,6.50138,6.54848,2.13205e+08,pair sample,0.0305416,0,2.12307
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M0 floor",2.5047,2.50368,2.50598,2.68588e+07,row sample,0.0932544,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","F fold",0.054272,0.053248,0.055296,262144,hypothesis,0.207031,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 8x128",142.246,139.554,144.295,6.82256e+09,hypothesis sample,0.0208493,0,2.11764
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128",162.425,160.757,164.233,6.82256e+09,hypothesis sample,0.023807,0,40.5328
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 8x128",140.468,138.526,141.88,6.82256e+09,hypothesis sample,0.0205888,0,198.122
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 32x128",26.8216,25.4474,29.7103,6.82256e+09,hypothesis sample,0.00393132,0,2.11764
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128",28.1395,26.2431,31.9908,6.82256e+09,hypothesis sample,0.00412448,0,40.5328
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 32x128",43.7985,40.8504,45.7421,6.82256e+09,hypothesis sample,0.00641966,0,198.122
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 64x128",20.1462,19.7489,20.2752,6.82256e+09,hypothesis sample,0.00295288,0,2.11764
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128",17.8514,17.6579,17.9896,6.82256e+09,hypothesis sample,0.00261652,0,40.5328
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 64x128",10.4274,10.3936,10.5636,6.82256e+09,hypothesis sample,0.00152837,0,198.122
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 128x64",15.9693,15.8669,16.0614,6.82256e+09,hypothesis sample,0.00234066,0,2.11764
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",14.8326,14.4251,15.1798,6.82256e+09,hypothesis sample,0.00217406,0,40.5328
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",9.89184,9.78557,10.07,6.82256e+09,hypothesis sample,0.00144987,0,198.122
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 256x64",18.7423,18.5846,18.8879,6.82256e+09,hypothesis sample,0.0027471,0,2.11764
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64",21.0719,20.7462,21.2572,6.82256e+09,hypothesis sample,0.00308856,0,40.5328
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 256x64",12.5051,12.3331,12.6054,6.82256e+09,hypothesis sample,0.0018329,0,198.122
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores per 64 then double",22.9837,22.7604,23.2489,6.82256e+09,hypothesis sample,0.00336878,0,0.0553717
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 64 then double",32.129,31.7778,32.2243,6.82256e+09,hypothesis sample,0.00470923,0,0.112741
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores per 256 then double",18.7177,18.5467,18.8293,6.82256e+09,hypothesis sample,0.0027435,0,0.113654
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 256 then double",17.6691,16.9513,18.9901,6.82256e+09,hypothesis sample,0.00258981,0,0.413877
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores per 1024 then double",17.9866,17.4049,18.7587,6.82256e+09,hypothesis sample,0.00263634,0,0.17303
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 1024 then double",15.8116,13.7779,16.3912,6.82256e+09,hypothesis sample,0.00231754,0,1.54047
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores, double products",371.871,370.27,373.024,6.82256e+09,hypothesis sample,0.054506,0,0.0284546
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 8x128 K/4 parts",171.211,156.235,189.092,6.82256e+09,hypothesis sample,0.0250948,0,0.66416
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128 K/4 parts",164.781,162.761,165.506,6.82256e+09,hypothesis sample,0.0241524,0,11.6242
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 8x128 K/4 parts",146.014,144.446,149.389,6.82256e+09,hypothesis sample,0.0214017,0,180.712
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 32x128 K/4 parts",53.0156,52.1646,54.8977,6.82256e+09,hypothesis sample,0.00777062,0,0.66416
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128 K/4 parts",51.1232,48.2489,52.9705,6.82256e+09,hypothesis sample,0.00749326,0,11.6242
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 32x128 K/4 parts",43.5866,41.0644,44.0627,6.82256e+09,hypothesis sample,0.00638859,0,180.712
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 64x128 K/4 parts",20.0356,19.1334,20.479,6.82256e+09,hypothesis sample,0.00293667,0,0.66416
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128 K/4 parts",17.5012,17.2728,17.7531,6.82256e+09,hypothesis sample,0.00256519,0,11.6242
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 64x128 K/4 parts",12.2204,11.4043,13.0212,6.82256e+09,hypothesis sample,0.00179118,0,180.712
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 128x64 K/4 parts",17.7275,16.9298,18.1873,6.82256e+09,hypothesis sample,0.00259836,0,0.66416
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64 K/4 parts",14.8828,14.6217,15.2873,6.82256e+09,hypothesis sample,0.00218141,0,11.6242
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 128x64 K/4 parts",9.92051,9.58976,10.3854,6.82256e+09,hypothesis sample,0.00145407,0,180.712
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 256x64 K/4 parts",19.2287,19.1263,19.5369,6.82256e+09,hypothesis sample,0.0028184,0,0.66416
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64 K/4 parts",21.378,21.1128,21.759,6.82256e+09,hypothesis sample,0.00313344,0,11.6242
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 256x64 K/4 parts",12.9741,12.8246,13.1154,6.82256e+09,hypothesis sample,0.00190164,0,180.712
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",16.1638,15.9795,16.2673,6.82256e+09,hypothesis sample,0.00236918,0,0.66416
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",13.7984,13.4953,14.5285,6.82256e+09,hypothesis sample,0.00202247,0,11.6283
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 8x128 K/16 parts",150.606,149.495,151.083,6.82256e+09,hypothesis sample,0.0220747,0,0.294088
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128 K/16 parts",166.046,164.662,167.366,6.82256e+09,hypothesis sample,0.0243377,0,2.4676
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 8x128 K/16 parts",147.218,146.033,148.465,6.82256e+09,hypothesis sample,0.0215782,0,175.944
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 32x128 K/16 parts",54.4737,52.5998,56.6088,6.82256e+09,hypothesis sample,0.00798435,0,0.294088
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128 K/16 parts",56.1633,52.5681,57.8785,6.82256e+09,hypothesis sample,0.008232,0,2.4676
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 32x128 K/16 parts",45.0652,44.1375,46.7446,6.82256e+09,hypothesis sample,0.00660532,0,175.944
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 64x128 K/16 parts",20.2527,19.7376,20.61,6.82256e+09,hypothesis sample,0.00296849,0,0.294088
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128 K/16 parts",18.5887,18.4771,18.7505,6.82256e+09,hypothesis sample,0.00272459,0,2.4676
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 64x128 K/16 parts",14.4876,10.8954,16.7404,6.82256e+09,hypothesis sample,0.00212348,0,175.944
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 128x64 K/16 parts",17.6415,17.3455,18.7904,6.82256e+09,hypothesis sample,0.00258576,0,0.294088
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64 K/16 parts",15.7563,15.5709,16.2365,6.82256e+09,hypothesis sample,0.00230944,0,2.4676
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 128x64 K/16 parts",9.45357,9.17606,9.88877,6.82256e+09,hypothesis sample,0.00138563,0,175.944
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 256x64 K/16 parts",19.6454,19.4253,20.1503,6.82256e+09,hypothesis sample,0.00287948,0,0.294088
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64 K/16 parts",22.0416,21.8667,22.2689,6.82256e+09,hypothesis sample,0.00323069,0,2.4676
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 256x64 K/16 parts",13.737,13.6182,13.8506,6.82256e+09,hypothesis sample,0.00201346,0,175.944
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",16.2898,16.2521,16.6492,6.82256e+09,hypothesis sample,0.00238764,0,0.304988
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",15.147,14.7005,15.404,6.82256e+09,hypothesis sample,0.00222014,0,2.4676
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 8x128 K/64 parts",143.261,142.298,145.244,6.82256e+09,hypothesis sample,0.0209981,0,0.137289
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128 K/64 parts",158.779,157.181,159.122,6.82256e+09,hypothesis sample,0.0232727,0,0.587443
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 8x128 K/64 parts",134.384,132.155,136.97,6.82256e+09,hypothesis sample,0.019697,0,174.413
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 32x128 K/64 parts",46.7886,44.5809,50.5815,6.82256e+09,hypothesis sample,0.00685793,0,0.137289
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128 K/64 parts",52.7882,51.6803,53.716,6.82256e+09,hypothesis sample,0.0077373,0,0.587443
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 32x128 K/64 parts",40.1674,39.3144,41.0429,6.82256e+09,hypothesis sample,0.00588744,0,174.413
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 64x128 K/64 parts",21.9904,21.5757,22.6007,6.82256e+09,hypothesis sample,0.00322319,0,0.137289
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128 K/64 parts",21.7508,21.6095,21.8952,6.82256e+09,hypothesis sample,0.00318807,0,0.587443
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 64x128 K/64 parts",11.606,11.5067,11.735,6.82256e+09,hypothesis sample,0.00170112,0,174.413
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 128x64 K/64 parts",18.6237,18.2211,18.9338,6.82256e+09,hypothesis sample,0.00272973,0,0.137289
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64 K/64 parts",19.5155,19.2307,20.0448,6.82256e+09,hypothesis sample,0.00286044,0,0.587443
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 128x64 K/64 parts",10.8237,10.6445,10.9384,6.82256e+09,hypothesis sample,0.00158645,0,174.413
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 256x64 K/64 parts",20.6479,20.31,21.2756,6.82256e+09,hypothesis sample,0.00302642,0,0.137289
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64 K/64 parts",24.8545,24.7316,25.1771,6.82256e+09,hypothesis sample,0.00364299,0,0.587443
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 256x64 K/64 parts",16.5908,16.5478,16.6564,6.82256e+09,hypothesis sample,0.00243176,0,174.413
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",17.4725,17.4182,17.5862,6.82256e+09,hypothesis sample,0.00256099,0,0.139866
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",18.7822,18.174,18.9655,6.82256e+09,hypothesis sample,0.00275296,0,0.587443
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M1 fused",633.921,632.965,636.917,6.82256e+09,hypothesis sample,0.0929154,0,738.8
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M1t fused, tables",680.693,678.98,683.482,6.82256e+09,hypothesis sample,0.0997709,0,0.733126
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M1 fused, coarse",387.22,385.02,390.276,6.82256e+09,hypothesis sample,0.0567559,0,1863.14
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","E exact",2.58355,2.56717,2.60198,6.72973e+06,slice sample,0.383901,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","Q image side",0.036864,0.03584,0.037888,262880,row sample,0.140231,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","L live lists",0.036864,0.03584,0.039936,262144,hypothesis,0.140625,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","P power",1.14483,1.12947,1.1776,5.38378e+07,pair sample,0.0212645,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","P power K/4",1.07213,1.05574,1.09261,5.38378e+07,pair sample,0.019914,0,1.6235
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","P power K/16",1.57696,1.56365,1.58515,5.38378e+07,pair sample,0.0292909,0,1.6235
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","P power K/64",1.6663,1.66093,1.67629,5.38378e+07,pair sample,0.0309504,0,1.6235
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M0 floor",0.637056,0.636928,0.637952,6.7823e+06,row sample,0.0939291,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","F fold",0.053248,0.052224,0.054272,262144,hypothesis,0.203125,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores 128x64",3.88301,3.85251,3.90451,1.72281e+09,hypothesis sample,0.00225388,0,1.6235
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",3.60448,3.55021,3.63213,1.72281e+09,hypothesis sample,0.00209221,0,19.0482
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",2.42688,2.41277,2.43917,1.72281e+09,hypothesis sample,0.00140867,0,300.113
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M1 fused",52.0653,45.1553,53.9566,1.72281e+09,hypothesis sample,0.0302211,0,98.7073
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M1t fused, tables",72.3364,70.7625,72.747,1.72281e+09,hypothesis sample,0.0419874,0,0.727052
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","E exact",14.0196,13.399,14.423,6.76557e+06,slice sample,2.0722,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","Q image side",0.036864,0.03584,0.036896,264280,row sample,0.139488,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","L live lists",0.036864,0.034816,0.038912,262144,hypothesis,0.140625,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","P power",1.17043,1.15626,1.18784,5.41245e+07,pair sample,0.0216248,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","P power K/4",1.03629,1.01171,1.05062,5.41245e+07,pair sample,0.0191464,0,1.57042
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","P power K/16",1.57696,1.57082,1.59642,5.41245e+07,pair sample,0.0291358,0,1.55863
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","P power K/64",1.6663,1.65786,1.68141,5.41245e+07,pair sample,0.0307865,0,1.58221
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M0 floor",0.640192,0.64,0.643872,6.81842e+06,row sample,0.0938915,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","F fold",0.053248,0.052224,0.054272,262144,hypothesis,0.203125,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores 128x64",3.8912,3.87789,3.91782,1.73199e+09,hypothesis sample,0.00224667,0,1.55863
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",3.55635,3.5369,3.58221,1.73199e+09,hypothesis sample,0.00205334,0,18.4016
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",2.43302,2.41562,2.44941,1.73199e+09,hypothesis sample,0.00140476,0,319.019
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M1 fused",144.209,142.852,146.72,1.73199e+09,hypothesis sample,0.0832622,0,151.32
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M1t fused, tables",159.282,158.428,160.74,1.73199e+09,hypothesis sample,0.0919651,0,0.522579
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","E exact",182.236,180.804,185.062,2.66506e+07,slice sample,6.83797,-1,-1
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","Q image side",0.13824,0.137216,0.141312,1.04104e+06,row sample,0.13279,-1,-1
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","L live lists",0.036864,0.03584,0.04,262144,hypothesis,0.140625,-1,-1
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","P power",4.57318,4.53757,4.61619,2.13205e+08,pair sample,0.0214497,-1,-1
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","P power K/4",4.11443,4.06938,4.15744,2.13205e+08,pair sample,0.019298,0,1.29045
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","P power K/16",6.1399,6.12454,6.18701,2.13205e+08,pair sample,0.0287981,0,1.29045
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","P power K/64",6.49626,6.47987,6.52083,2.13205e+08,pair sample,0.0304695,0,1.28058
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M0 floor",2.50778,2.50266,2.50982,2.68588e+07,row sample,0.0933688,-1,-1
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","F fold",0.054272,0.053248,0.054272,262144,hypothesis,0.207031,-1,-1
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M2 cores 128x64",15.4173,15.3385,15.4931,6.82256e+09,hypothesis sample,0.00225976,0,1.29045
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 128x64",15.0272,14.5807,15.4962,6.82256e+09,hypothesis sample,0.00220258,0,36.8995
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M3 TF32 128x64",9.97069,9.80787,10.3229,6.82256e+09,hypothesis sample,0.00146143,0,191.834
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M1 fused",2108.07,2103.74,2121.08,6.82256e+09,hypothesis sample,0.308985,0,358.414
size,"n=256 N=512 kb1.5 c64 I=8 R=1024 T=32","M1t fused, tables",1892.37,1866.85,1903.79,6.82256e+09,hypothesis sample,0.27737,0,0.939996
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","E exact",191.228,187.71,205.887,2.66506e+07,slice sample,7.17536,-1,-1
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","Q image side",0.140288,0.139264,0.144384,1.04104e+06,row sample,0.134758,-1,-1
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","L live lists",0.037888,0.037888,0.045056,262144,hypothesis,0.144531,-1,-1
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","P power",4.60493,4.5815,5.00429,2.13205e+08,pair sample,0.0215986,-1,-1
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","P power K/4",4.14336,4.12774,4.48307,2.13205e+08,pair sample,0.0194337,0,1.29151
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","P power K/16",6.17165,6.13171,6.19008,2.13205e+08,pair sample,0.028947,0,1.29151
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","P power K/64",6.48294,6.4727,6.54234,2.13205e+08,pair sample,0.0304071,0,1.29151
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M0 floor",2.50778,2.50368,2.50982,2.68588e+07,row sample,0.0933688,-1,-1
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","F fold",0.054272,0.053248,0.054272,262144,hypothesis,0.207031,-1,-1
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M2 cores 128x64",15.4532,15.3027,15.6908,6.82256e+09,hypothesis sample,0.00226501,0,1.29151
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 128x64",15.062,14.6207,15.2422,6.82256e+09,hypothesis sample,0.00220768,0,43.0096
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M3 TF32 128x64",9.95651,9.79046,10.3014,6.82256e+09,hypothesis sample,0.00145935,0,202.081
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M1 fused",3902.26,3902.09,3905.2,6.82256e+09,hypothesis sample,0.571965,0,235.55
size,"n=256 N=512 kb2 c64 I=8 R=1024 T=32","M1t fused, tables",3943.06,3937.98,3947.64,6.82256e+09,hypothesis sample,0.577944,0,0.97827
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","E exact",0.125952,0.105472,0.131072,399360,slice sample,0.315385,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","Q image side",0.009408,0.009216,0.01024,15600,row sample,0.603077,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","L live lists",0.034816,0.033792,0.034976,262144,hypothesis,0.132813,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","P power",0.068608,0.067584,0.069632,3.19488e+06,pair sample,0.0214744,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","P power K/4",0.063488,0.062464,0.06656,3.19488e+06,pair sample,0.0198718,0,1.28449
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","P power K/16",0.099328,0.094208,0.105472,3.19488e+06,pair sample,0.0310897,0,1.28449
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","P power K/64",0.171008,0.167936,0.176128,3.19488e+06,pair sample,0.0535256,0,1.28896
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M0 floor",0.044032,0.043008,0.045088,402480,row sample,0.109402,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","F fold",0.053248,0.052224,0.057344,262144,hypothesis,0.203125,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores 128x64",0.260096,0.259072,0.277504,1.02236e+08,hypothesis sample,0.00254407,0,1.25129
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 128x64",0.259072,0.252928,0.264192,1.02236e+08,hypothesis sample,0.00253405,0,4.33614
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 TF32 128x64",0.200704,0.197632,0.2048,1.02236e+08,hypothesis sample,0.00196314,0,1143.73
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M1 fused",1.28819,1.28307,1.34349,1.02236e+08,hypothesis sample,0.0126002,0,13.9888
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M1t fused, tables",1.66605,1.63328,1.69677,1.02236e+08,hypothesis sample,0.0162961,0,0.410402
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","E exact",2.80576,2.76582,2.8375,1.72954e+06,slice sample,1.62226,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","Q image side",0.016384,0.01536,0.017408,67560,row sample,0.24251,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","L live lists",0.036864,0.03584,0.039936,262144,hypothesis,0.140625,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","P power",0.29184,0.289792,0.299008,1.38363e+07,pair sample,0.0210924,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","P power K/4",0.260096,0.256,0.268288,1.38363e+07,pair sample,0.0187981,0,1.31002
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","P power K/16",0.391168,0.386048,0.395264,1.38363e+07,pair sample,0.0282712,0,1.20693
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","P power K/64",0.451584,0.449536,0.452608,1.38363e+07,pair sample,0.0326377,0,1.25834
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M0 floor",0.167936,0.166912,0.16912,1.74305e+06,row sample,0.0963462,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","F fold",0.053248,0.052224,0.054336,262144,hypothesis,0.203125,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores 128x64",1.00371,0.995328,1.00762,4.42761e+08,hypothesis sample,0.00226694,0,1.31002
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 128x64",0.935936,0.923648,0.946176,4.42761e+08,hypothesis sample,0.00211386,0,10.3391
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 TF32 128x64",0.65536,0.651264,0.666624,4.42761e+08,hypothesis sample,0.00148017,0,626.088
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M1 fused",21.4876,21.1692,21.7969,4.42761e+08,hypothesis sample,0.0485309,0,43.008
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M1t fused, tables",25.4351,24.6149,26.1478,4.42761e+08,hypothesis sample,0.0574466,0,0.455593
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","E exact",14.3677,13.2803,14.8972,6.72973e+06,slice sample,2.13497,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","Q image side",0.027648,0.026624,0.028672,216876,row sample,0.127483,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","L live lists",0.021504,0.02048,0.022528,32768,hypothesis,0.65625,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","P power",1.13152,1.12538,1.16122,6.72973e+06,pair sample,0.168138,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","P power K/4",1.02093,1.01504,1.02506,6.72973e+06,pair sample,0.151704,0,1.37877
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","P power K/16",1.52576,1.52166,1.53907,6.72973e+06,pair sample,0.226719,0,1.37877
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","P power K/64",1.60051,1.58925,1.6087,6.72973e+06,pair sample,0.237827,0,1.37877
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M0 floor",0.632832,0.631808,0.63488,6.7363e+06,row sample,0.0939436,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","F fold",0.01232,0.012288,0.014336,32768,hypothesis,0.375977,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores 32x128",2.816,2.78122,2.84877,2.15351e+08,hypothesis sample,0.0130763,0,1.37877
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 32x128",2.81805,2.7904,2.83648,2.15351e+08,hypothesis sample,0.0130858,0,18.8171
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 TF32 32x128",1.60563,1.59027,1.64454,2.15351e+08,hypothesis sample,0.00745587,0,339.78
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/4 parts",1.35066,1.29946,1.36294,2.15351e+08,hypothesis sample,0.00627187,0,0.549595
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/4 parts",1.46944,1.3783,1.52883,2.15351e+08,hypothesis sample,0.00682346,0,4.44033
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 TF32 K/4 parts",1.3312,1.31584,1.34349,2.15351e+08,hypothesis sample,0.00618153,0,329.509
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/4 atomicAdd",1.33939,1.24928,1.42029,2.15351e+08,hypothesis sample,0.00621957,4010,0.549595
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",1.48685,1.40595,1.52576,2.15351e+08,hypothesis sample,0.00690429,2175,4.44033
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/16 parts",1.30458,1.29434,1.3271,2.15351e+08,hypothesis sample,0.0060579,0,0.293276
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/16 parts",1.47354,1.46022,1.51654,2.15351e+08,hypothesis sample,0.00684248,0,1.09379
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 TF32 K/16 parts",1.22368,1.21651,1.23514,2.15351e+08,hypothesis sample,0.00568225,0,326.542
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/16 atomicAdd",1.31072,1.29126,1.34554,2.15351e+08,hypothesis sample,0.00608643,5637,0.27634
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",1.46944,1.44896,1.48685,2.15351e+08,hypothesis sample,0.00682346,4859,1.09379
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/64 parts",1.17453,1.14586,1.23699,2.15351e+08,hypothesis sample,0.00545401,0,0.14336
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/64 parts",1.38445,1.34144,1.40301,2.15351e+08,hypothesis sample,0.00642879,0,0.297984
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 TF32 K/64 parts",1.19706,1.19194,1.22266,2.15351e+08,hypothesis sample,0.00555862,0,325.849
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/64 atomicAdd",1.20627,1.19706,1.22982,2.15351e+08,hypothesis sample,0.00560142,8383,0.15389
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",1.38547,1.37728,1.43155,2.15351e+08,hypothesis sample,0.00643354,8192,0.348306
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M1 fused",11.9675,11.8764,12.0535,2.15351e+08,hypothesis sample,0.0555719,0,179.13
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M1t fused, tables",14.6084,14.4476,15.2986,2.15351e+08,hypothesis sample,0.0678351,0,0.624368
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","E exact",14.7907,13.8097,15.2248,6.72973e+06,slice sample,2.19781,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","Q image side",0.073728,0.072704,0.075776,420608,row sample,0.175289,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","L live lists",0.096256,0.093184,0.100352,1.04858e+06,hypothesis,0.0917969,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","P power",1.28205,1.27386,1.31994,2.15351e+08,pair sample,0.00595329,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","P power K/4",1.6599,1.59027,1.77971,2.15351e+08,pair sample,0.00770789,0,1.75546
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","P power K/16",4.56602,4.30182,4.64592,2.15351e+08,pair sample,0.0212026,0,1.80037
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","P power K/64",2.90099,2.80678,3.00646,2.15351e+08,pair sample,0.013471,0,1.80037
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M0 floor",0.653312,0.651264,0.653568,6.94003e+06,row sample,0.0941367,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","F fold",0.19456,0.193536,0.19456,1.04858e+06,hypothesis,0.185547,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores 128x64",15.8802,15.5638,16.2365,6.89124e+09,hypothesis sample,0.0023044,0,1.75546
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 128x64",14.9074,14.2848,15.8792,6.89124e+09,hypothesis sample,0.00216324,0,21.9708
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 TF32 128x64",9.40339,9.08083,9.8519,6.89124e+09,hypothesis sample,0.00136454,0,391.907
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M1 fused",608.749,606.897,610.654,6.89124e+09,hypothesis sample,0.0883366,0,182.733
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M1t fused, tables",670.897,667.567,674.476,6.89124e+09,hypothesis sample,0.097355,0,0.570808
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","E exact",1.16429,1.10285,1.24416,657200,slice sample,1.77159,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","Q image side",0.034848,0.033792,0.036864,262880,row sample,0.132562,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","L live lists",0.02048,0.02048,0.02048,25600,hypothesis,0.8,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","P power",0.782336,0.777216,0.807936,5.2576e+06,pair sample,0.148801,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","P power K/4",0.226304,0.223232,0.2304,5.2576e+06,pair sample,0.0430432,0,1.54267
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","P power K/16",0.09728,0.096256,0.099328,5.2576e+06,pair sample,0.0185027,0,1.53099
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","P power K/64",0.139264,0.13824,0.141312,5.2576e+06,pair sample,0.0264881,0,1.53099
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M0 floor",0.074752,0.070656,0.075776,709776,row sample,0.105318,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","F fold",0.011264,0.011264,0.012288,25600,hypothesis,0.44,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores 128x64",2.48218,2.45658,2.5129,1.68243e+08,hypothesis sample,0.0147535,0,1.53099
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 128x64",2.46682,2.44224,2.49651,1.68243e+08,hypothesis sample,0.0146622,0,18.5731
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 TF32 128x64",1.76435,1.75411,1.77034,1.68243e+08,hypothesis sample,0.0104869,0,359.416
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/4 parts",0.663552,0.65536,0.666624,1.68243e+08,hypothesis sample,0.003944,0,0.656745
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/4 parts",0.692224,0.683008,0.698368,1.68243e+08,hypothesis sample,0.00411442,0,4.44219
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 TF32 K/4 parts",0.513024,0.507904,0.516096,1.68243e+08,hypothesis sample,0.0030493,0,346.181
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/4 atomicAdd",0.668672,0.664576,0.67584,1.68243e+08,hypothesis sample,0.00397444,3016,0.656745
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/4 atomicAdd",0.6912,0.688128,0.699392,1.68243e+08,hypothesis sample,0.00410834,2733,4.44219
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/16 parts",0.503808,0.50176,0.512,1.68243e+08,hypothesis sample,0.00299452,0,0.288444
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/16 parts",0.47616,0.473184,0.480256,1.68243e+08,hypothesis sample,0.00283019,0,1.12386
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 TF32 K/16 parts",0.392192,0.388096,0.396288,1.68243e+08,hypothesis sample,0.0023311,0,342.942
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/16 atomicAdd",0.49152,0.4864,0.495616,1.68243e+08,hypothesis sample,0.00292149,6217,0.242673
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/16 atomicAdd",0.463872,0.456704,0.467968,1.68243e+08,hypothesis sample,0.00275715,5556,1.12386
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/64 parts",0.581632,0.5632,0.5888,1.68243e+08,hypothesis sample,0.00345709,0,0.132823
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/64 parts",0.820224,0.809984,0.828416,1.68243e+08,hypothesis sample,0.00487523,0,0.316624
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 TF32 K/64 parts",0.573536,0.567296,0.577536,1.68243e+08,hypothesis sample,0.00340897,0,342.109
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/64 atomicAdd",0.556032,0.546816,0.566272,1.68243e+08,hypothesis sample,0.00330493,8015,0.174829
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/64 atomicAdd",0.6912,0.684032,0.705536,1.68243e+08,hypothesis sample,0.00410834,8557,0.392811
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M1 fused",3.94445,3.86381,4.02534,1.68243e+08,hypothesis sample,0.0234449,0,159.626
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M1t fused, tables",4.78618,4.53222,5.08621,1.68243e+08,hypothesis sample,0.028448,0,0.532715
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","E exact",75.9552,75.0776,77.442,3.286e+07,slice sample,2.31148,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","Q image side",0.036864,0.03584,0.037888,262880,row sample,0.140231,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","L live lists",0.125952,0.12288,0.128,1.28e+06,hypothesis,0.0984,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","P power",5.97094,5.83782,6.06208,2.6288e+08,pair sample,0.0227136,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","P power K/4",7.78547,7.68512,7.86637,2.6288e+08,pair sample,0.0296161,0,1.66013
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","P power K/16",8.28826,8.26266,8.31181,2.6288e+08,pair sample,0.0315287,0,1.61213
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","P power K/64",8.3671,8.31693,8.43264,2.6288e+08,pair sample,0.0318286,0,1.66013
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M0 floor",3.06893,3.06688,3.0761,3.29126e+07,row sample,0.0932448,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","F fold",0.238592,0.237568,0.241664,1.28e+06,hypothesis,0.1864,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores 128x64",28.4129,27.9542,28.8645,8.41216e+09,hypothesis sample,0.0033776,0,1.66013
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 128x64",23.1772,22.8209,23.3974,8.41216e+09,hypothesis sample,0.0027552,0,17.3069
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 TF32 128x64",14.1496,13.4707,14.5736,8.41216e+09,hypothesis sample,0.00168205,0,338.86
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M1 fused",755.859,754.987,756.762,8.41216e+09,hypothesis sample,0.0898532,0,165.153
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M1t fused, tables",836.334,835.865,838.302,8.41216e+09,hypothesis sample,0.0994196,0,0.515678
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","E exact",14.1363,13.7206,14.8644,6.72973e+06,slice sample,2.10058,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","Q image side",0.019456,0.017408,0.019456,59148,row sample,0.328938,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","L live lists",0.02048,0.020256,0.023552,8192,hypothesis,2.5,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","P power",1.1479,1.13766,1.16749,5.38378e+07,pair sample,0.0213215,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","P power K/4",1.06496,1.0537,1.08237,5.38378e+07,pair sample,0.0197809,0,1.95884
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","P power K/16",1.56058,1.55443,1.57491,5.38378e+07,pair sample,0.0289866,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","P power K/64",1.67117,1.66707,1.67322,5.38378e+07,pair sample,0.0310408,0,1.9205
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M0 floor",0.636928,0.635904,0.638976,6.7823e+06,row sample,0.0939103,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","F fold",0.007168,0.007168,0.008192,8192,hypothesis,0.875,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 8x128",1.41123,1.40288,1.42131,5.38378e+07,hypothesis sample,0.0262126,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 8x128",1.38035,1.37626,1.38547,5.38378e+07,hypothesis sample,0.0256391,0,22.0888
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 8x128",0.812032,0.801792,0.817152,5.38378e+07,hypothesis sample,0.0150829,0,365.486
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 32x128",2.00406,1.99066,2.04698,5.38378e+07,hypothesis sample,0.0372241,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 32x128",1.95072,1.93536,1.98246,5.38378e+07,hypothesis sample,0.0362333,0,22.0888
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 32x128",1.48173,1.46432,1.56467,5.38378e+07,hypothesis sample,0.0275221,0,365.486
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 64x128",3.50413,3.49901,3.53997,5.38378e+07,hypothesis sample,0.0650867,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 64x128",3.57478,3.55123,3.59219,5.38378e+07,hypothesis sample,0.0663991,0,22.0888
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 64x128",2.16678,2.14528,2.18112,5.38378e+07,hypothesis sample,0.0402465,0,365.486
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 128x64",3.14675,3.10067,3.17747,5.38378e+07,hypothesis sample,0.0584487,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 128x64",3.23789,3.21741,3.33312,5.38378e+07,hypothesis sample,0.0601415,0,22.0888
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 128x64",2.59277,2.56922,2.61632,5.38378e+07,hypothesis sample,0.0481589,0,365.486
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 256x64",3.03002,3.00339,3.04947,5.38378e+07,hypothesis sample,0.0562804,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 256x64",3.2256,3.1785,3.29523,5.38378e+07,hypothesis sample,0.0599133,0,22.0888
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 256x64",2.60506,2.57229,2.62554,5.38378e+07,hypothesis sample,0.0483871,0,365.486
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 8x128 K/4 parts",1.24928,1.2329,1.25542,5.38378e+07,hypothesis sample,0.0232045,0,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 8x128 K/4 parts",1.25235,1.23904,1.26054,5.38378e+07,hypothesis sample,0.0232616,0,5.54901
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 8x128 K/4 parts",0.738304,0.730112,0.750592,5.38378e+07,hypothesis sample,0.0137135,0,350.223
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 32x128 K/4 parts",1.09363,1.07418,1.12333,5.38378e+07,hypothesis sample,0.0203135,0,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 32x128 K/4 parts",1.22275,1.19296,1.25542,5.38378e+07,hypothesis sample,0.0227118,0,5.54901
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 32x128 K/4 parts",1.21037,1.19091,1.23392,5.38378e+07,hypothesis sample,0.0224817,0,350.223
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 64x128 K/4 parts",1.82989,1.79098,1.84934,5.38378e+07,hypothesis sample,0.0339889,0,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 64x128 K/4 parts",2.02445,2.0224,2.03469,5.38378e+07,hypothesis sample,0.0376027,0,5.54901
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 64x128 K/4 parts",1.31296,1.28,1.34144,5.38378e+07,hypothesis sample,0.0243873,0,350.223
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 128x64 K/4 parts",2.11149,2.10022,2.13197,5.38378e+07,hypothesis sample,0.0392194,0,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 128x64 K/4 parts",2.28864,2.27635,2.30298,5.38378e+07,hypothesis sample,0.0425099,0,5.54901
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 128x64 K/4 parts",1.72851,1.68755,1.7664,5.38378e+07,hypothesis sample,0.0321059,0,350.223
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 256x64 K/4 parts",3.10374,3.08838,3.1273,5.38378e+07,hypothesis sample,0.0576499,0,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 256x64 K/4 parts",3.51846,3.44576,3.54509,5.38378e+07,hypothesis sample,0.065353,0,5.54901
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 256x64 K/4 parts",2.79757,2.75456,2.82214,5.38378e+07,hypothesis sample,0.0519629,0,350.223
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/4 atomicAdd",1.25133,1.24211,1.26157,5.38378e+07,hypothesis sample,0.0232425,9,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/4 atomicAdd",1.25338,1.24211,1.2585,5.38378e+07,hypothesis sample,0.0232806,39,5.56153
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 8x128 K/16 parts",0.9544,0.939008,0.965632,5.38378e+07,hypothesis sample,0.0177273,0,0.25915
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 8x128 K/16 parts",1.05491,1.04755,1.06496,5.38378e+07,hypothesis sample,0.0195943,0,1.16677
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 8x128 K/16 parts",0.929792,0.917504,0.954368,5.38378e+07,hypothesis sample,0.0172702,0,346.4
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 32x128 K/16 parts",1.21139,1.20218,1.23085,5.38378e+07,hypothesis sample,0.0225008,0,0.25915
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 32x128 K/16 parts",1.4121,1.40186,1.43258,5.38378e+07,hypothesis sample,0.0262287,0,1.16677
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 32x128 K/16 parts",1.12845,1.11738,1.13459,5.38378e+07,hypothesis sample,0.0209601,0,346.4
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 64x128 K/16 parts",1.85651,1.8432,1.88109,5.38378e+07,hypothesis sample,0.0344834,0,0.25915
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 64x128 K/16 parts",2.13197,2.11968,2.14426,5.38378e+07,hypothesis sample,0.0395998,0,1.16677
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 64x128 K/16 parts",1.25747,1.24314,1.26771,5.38378e+07,hypothesis sample,0.0233567,0,346.4
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 128x64 K/16 parts",2.21405,2.16883,2.26509,5.38378e+07,hypothesis sample,0.0411244,0,0.25915
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 128x64 K/16 parts",2.72691,2.59584,2.74842,5.38378e+07,hypothesis sample,0.0506505,0,1.16677
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 128x64 K/16 parts",1.84627,1.80634,1.90464,5.38378e+07,hypothesis sample,0.0342932,0,346.4
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 256x64 K/16 parts",3.39149,3.3577,3.42426,5.38378e+07,hypothesis sample,0.0629945,0,0.25915
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 256x64 K/16 parts",4.31718,4.24346,4.41549,5.38378e+07,hypothesis sample,0.0801887,0,1.16677
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 256x64 K/16 parts",3.45293,3.41914,3.46419,5.38378e+07,hypothesis sample,0.0641357,0,346.4
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/16 atomicAdd",0.958464,0.95232,0.975872,5.38378e+07,hypothesis sample,0.0178028,1575,0.25915
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/16 atomicAdd",1.05677,1.04576,1.0752,5.38378e+07,hypothesis sample,0.0196287,1719,1.20434
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 8x128 K/64 parts",0.959488,0.954368,0.96256,5.38378e+07,hypothesis sample,0.0178218,0,0.155355
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 8x128 K/64 parts",1.04038,1.03526,1.06086,5.38378e+07,hypothesis sample,0.0193244,0,0.316018
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 8x128 K/64 parts",0.905408,0.892928,0.915456,5.38378e+07,hypothesis sample,0.0168173,0,345.564
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 32x128 K/64 parts",1.05574,1.04346,1.0793,5.38378e+07,hypothesis sample,0.0196097,0,0.155355
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 32x128 K/64 parts",1.31584,1.30253,1.34451,5.38378e+07,hypothesis sample,0.0244408,0,0.316018
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 32x128 K/64 parts",1.10797,1.08954,1.11206,5.38378e+07,hypothesis sample,0.0205797,0,345.564
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 64x128 K/64 parts",1.6681,1.58003,1.89133,5.38378e+07,hypothesis sample,0.0309837,0,0.155355
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 64x128 K/64 parts",2.74842,2.7351,2.76173,5.38378e+07,hypothesis sample,0.0510499,0,0.316018
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 64x128 K/64 parts",1.55965,1.52678,1.58925,5.38378e+07,hypothesis sample,0.0289694,0,345.564
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 128x64 K/64 parts",2.14528,2.11149,2.17395,5.38378e+07,hypothesis sample,0.0398471,0,0.155355
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 128x64 K/64 parts",3.95878,3.93443,3.97005,5.38378e+07,hypothesis sample,0.0735317,0,0.316018
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 128x64 K/64 parts",2.53338,2.48525,2.56307,5.38378e+07,hypothesis sample,0.0470557,0,345.564
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 256x64 K/64 parts",3.85331,3.84102,3.87174,5.38378e+07,hypothesis sample,0.0715726,0,0.155355
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 256x64 K/64 parts",6.4256,6.41126,6.47987,5.38378e+07,hypothesis sample,0.119351,0,0.316018
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 256x64 K/64 parts",5.15482,5.12307,5.24083,5.38378e+07,hypothesis sample,0.0957471,0,345.564
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/64 atomicAdd",0.937984,0.924672,0.958464,5.38378e+07,hypothesis sample,0.0174224,2885,0.168259
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/64 atomicAdd",1.02912,1.00557,1.04038,5.38378e+07,hypothesis sample,0.0191152,2805,0.365911
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M1 fused",149.935,147.671,153.282,5.38378e+07,hypothesis sample,2.78494,0,47.6103
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M1t fused, tables",147.507,146.695,148.065,5.38378e+07,hypothesis sample,2.73984,0,0.231414
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","E exact",14.5521,13.8045,15.0528,6.72973e+06,slice sample,2.16236,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","Q image side",0.023552,0.021504,0.024576,111724,row sample,0.210805,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","L live lists",0.023552,0.023552,0.0256,73728,hypothesis,0.319444,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","P power",1.15302,1.13254,1.16634,5.38378e+07,pair sample,0.0214166,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","P power K/4",1.05779,1.04346,1.0711,5.38378e+07,pair sample,0.0196477,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","P power K/16",1.56365,1.5575,1.57286,5.38378e+07,pair sample,0.0290437,0,1.616
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","P power K/64",1.67018,1.66605,1.67424,5.38378e+07,pair sample,0.0310224,0,1.616
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M0 floor",0.637952,0.635904,0.64,6.7823e+06,row sample,0.0940613,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","F fold",0.02048,0.019456,0.021504,73728,hypothesis,0.277778,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 8x128",5.20806,4.84864,6.0713,4.8454e+08,hypothesis sample,0.0107485,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 8x128",7.7887,7.53562,8.01907,4.8454e+08,hypothesis sample,0.0160744,0,20.6552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 8x128",6.84749,6.74099,7.0697,4.8454e+08,hypothesis sample,0.0141319,0,307.251
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 32x128",3.14368,2.87949,3.34029,4.8454e+08,hypothesis sample,0.00648796,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 32x128",2.39821,2.34394,2.44326,4.8454e+08,hypothesis sample,0.00494945,0,20.6552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 32x128",1.5913,1.57286,1.61382,4.8454e+08,hypothesis sample,0.00328413,0,307.251
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 64x128",3.73862,3.73453,3.74893,4.8454e+08,hypothesis sample,0.00771581,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 64x128",3.78163,3.77344,3.78982,4.8454e+08,hypothesis sample,0.00780457,0,20.6552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 64x128",2.39718,2.3767,2.40333,4.8454e+08,hypothesis sample,0.00494734,0,307.251
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 128x64",3.77958,3.75398,3.79392,4.8454e+08,hypothesis sample,0.00780035,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 128x64",3.86765,3.83283,3.8871,4.8454e+08,hypothesis sample,0.0079821,0,20.6552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 128x64",3.13242,3.12525,3.16621,4.8454e+08,hypothesis sample,0.00646472,0,307.251
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 256x64",3.7632,3.72429,3.79187,4.8454e+08,hypothesis sample,0.00776653,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 256x64",3.78368,3.77037,3.83386,4.8454e+08,hypothesis sample,0.0078088,0,20.6552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 256x64",3.18669,3.16928,3.21331,4.8454e+08,hypothesis sample,0.00657672,0,307.251
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 8x128 K/4 parts",6.48509,6.34368,6.66419,4.8454e+08,hypothesis sample,0.013384,0,0.667861
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 8x128 K/4 parts",8.21453,7.92269,8.38554,4.8454e+08,hypothesis sample,0.0169532,0,4.50351
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 8x128 K/4 parts",6.96832,6.80243,7.04102,4.8454e+08,hypothesis sample,0.0143813,0,298.349
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 32x128 K/4 parts",1.7664,1.73056,1.98656,4.8454e+08,hypothesis sample,0.00364552,0,0.667861
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 32x128 K/4 parts",1.8729,1.7961,2.12189,4.8454e+08,hypothesis sample,0.0038653,0,4.50351
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 32x128 K/4 parts",2.52928,2.31526,2.72282,4.8454e+08,hypothesis sample,0.00521996,0,298.349
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 64x128 K/4 parts",2.44122,2.25075,2.46067,4.8454e+08,hypothesis sample,0.00503821,0,0.667861
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 64x128 K/4 parts",2.51597,2.3337,2.53142,4.8454e+08,hypothesis sample,0.00519248,0,4.50351
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 64x128 K/4 parts",1.70394,1.51757,1.90362,4.8454e+08,hypothesis sample,0.0035166,0,298.349
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 128x64 K/4 parts",2.42893,2.3255,2.48934,4.8454e+08,hypothesis sample,0.00501285,0,0.667861
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 128x64 K/4 parts",2.38285,2.20774,2.43712,4.8454e+08,hypothesis sample,0.00491775,0,4.50351
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 128x64 K/4 parts",1.77459,1.60563,1.89235,4.8454e+08,hypothesis sample,0.00366242,0,298.349
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 256x64 K/4 parts",3.88915,3.84102,3.9127,4.8454e+08,hypothesis sample,0.00802648,0,0.667861
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 256x64 K/4 parts",3.99155,3.97312,4.02125,4.8454e+08,hypothesis sample,0.00823781,0,4.50351
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 256x64 K/4 parts",3.3577,3.34029,3.38637,4.8454e+08,hypothesis sample,0.00692965,0,298.349
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/4 atomicAdd",2.36339,2.22515,2.45555,4.8454e+08,hypothesis sample,0.0048776,0,0.674237
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/4 atomicAdd",2.09818,2.07462,2.15245,4.8454e+08,hypothesis sample,0.00433024,2902,4.52278
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 8x128 K/16 parts",7.08198,6.89574,7.19872,4.8454e+08,hypothesis sample,0.0146159,0,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 8x128 K/16 parts",8.53299,8.25974,8.79514,4.8454e+08,hypothesis sample,0.0176105,0,1.11801
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 8x128 K/16 parts",7.21613,7.10554,7.46291,4.8454e+08,hypothesis sample,0.0148927,0,296.012
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 32x128 K/16 parts",1.8473,1.7623,1.87904,4.8454e+08,hypothesis sample,0.00381247,0,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 32x128 K/16 parts",2.05517,1.95482,2.31629,4.8454e+08,hypothesis sample,0.00424148,0,1.11801
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 32x128 K/16 parts",2.97677,2.73818,3.04845,4.8454e+08,hypothesis sample,0.00614349,0,296.012
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 64x128 K/16 parts",2.37158,2.27533,2.81498,4.8454e+08,hypothesis sample,0.0048945,0,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 64x128 K/16 parts",2.91635,2.80678,3.04538,4.8454e+08,hypothesis sample,0.0060188,0,1.11801
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 64x128 K/16 parts",1.6425,1.59437,1.69267,4.8454e+08,hypothesis sample,0.0033898,0,296.012
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 128x64 K/16 parts",2.51085,2.43507,2.58461,4.8454e+08,hypothesis sample,0.00518192,0,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 128x64 K/16 parts",3.06586,3.00752,3.08838,4.8454e+08,hypothesis sample,0.00632735,0,1.11801
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 128x64 K/16 parts",1.77254,1.73466,1.78995,4.8454e+08,hypothesis sample,0.0036582,0,296.012
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 256x64 K/16 parts",4.15846,4.13286,4.18816,4.8454e+08,hypothesis sample,0.00858229,0,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 256x64 K/16 parts",4.79744,4.77082,4.83226,4.8454e+08,hypothesis sample,0.00990101,0,1.11801
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 256x64 K/16 parts",4.01203,3.99053,4.04378,4.8454e+08,hypothesis sample,0.00828008,0,296.012
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/16 atomicAdd",2.3808,2.26304,2.46477,4.8454e+08,hypothesis sample,0.00491352,3661,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/16 atomicAdd",2.44019,2.42381,2.4617,4.8454e+08,hypothesis sample,0.0050361,8582,1.16772
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 8x128 K/64 parts",3.40378,3.39866,3.40582,4.8454e+08,hypothesis sample,0.00702475,0,0.133747
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 8x128 K/64 parts",3.51744,3.41402,3.58502,4.8454e+08,hypothesis sample,0.00725933,0,0.307999
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 8x128 K/64 parts",2.79552,2.70746,2.84365,4.8454e+08,hypothesis sample,0.00576943,0,295.514
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 32x128 K/64 parts",1.9712,1.92512,1.99885,4.8454e+08,hypothesis sample,0.00406818,0,0.133747
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 32x128 K/64 parts",1.95174,1.89542,2.01216,4.8454e+08,hypothesis sample,0.00402803,0,0.307999
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 32x128 K/64 parts",2.27226,2.24688,2.31117,4.8454e+08,hypothesis sample,0.00468951,0,295.514
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 64x128 K/64 parts",2.49037,2.44326,2.51085,4.8454e+08,hypothesis sample,0.00513965,0,0.133747
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 64x128 K/64 parts",4.03763,4.01408,4.11034,4.8454e+08,hypothesis sample,0.00833291,0,0.307999
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 64x128 K/64 parts",2.38694,2.37261,2.40026,4.8454e+08,hypothesis sample,0.0049262,0,295.514
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 128x64 K/64 parts",2.52928,2.46477,2.60506,4.8454e+08,hypothesis sample,0.00521996,0,0.133747
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 128x64 K/64 parts",4.45747,4.44621,4.49434,4.8454e+08,hypothesis sample,0.00919938,0,0.307999
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 128x64 K/64 parts",2.65318,2.62861,2.67981,4.8454e+08,hypothesis sample,0.00547567,0,295.514
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 256x64 K/64 parts",4.23731,4.22195,4.25062,4.8454e+08,hypothesis sample,0.00874501,0,0.133747
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 256x64 K/64 parts",7.63904,7.60934,7.67693,4.8454e+08,hypothesis sample,0.0157655,0,0.307999
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 256x64 K/64 parts",6.31501,6.30067,6.37747,4.8454e+08,hypothesis sample,0.013033,0,295.514
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/64 atomicAdd",2.31117,2.21696,2.3552,4.8454e+08,hypothesis sample,0.00476981,6345,0.165639
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/64 atomicAdd",3.74886,3.73146,3.78266,4.8454e+08,hypothesis sample,0.00773695,13414,0.334309
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M1 fused",148.433,147.094,151.039,4.8454e+08,hypothesis sample,0.306337,0,52.5961
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M1t fused, tables",147.717,146.796,148.502,4.8454e+08,hypothesis sample,0.30486,0,0.241641
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","E exact",15.1429,14.4353,15.5986,6.72973e+06,slice sample,2.25015,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","Q image side",0.139264,0.137216,0.140288,1.36698e+06,row sample,0.101877,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","L live lists",0.159744,0.155648,0.16896,1.6384e+06,hypothesis,0.0975,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","P power",1.12957,1.12026,1.15405,5.38378e+07,pair sample,0.0209809,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","P power K/4",1.06598,1.0455,1.08339,5.38378e+07,pair sample,0.0197999,0,1.42294
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","P power K/16",1.568,1.55546,1.57798,5.38378e+07,pair sample,0.0291245,0,1.42902
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","P power K/64",1.67322,1.6681,1.68346,5.38378e+07,pair sample,0.0310788,0,1.42294
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M0 floor",0.637952,0.635904,0.638976,6.7823e+06,row sample,0.0940613,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","F fold",0.297984,0.294912,0.300128,1.6384e+06,hypothesis,0.181875,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 8x128",232.753,231.475,234.682,1.07676e+10,hypothesis sample,0.0216161,0,1.44119
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 8x128",259.208,258.085,260.679,1.07676e+10,hypothesis sample,0.0240731,0,19.2347
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 8x128",244.388,236.852,250.353,1.07676e+10,hypothesis sample,0.0226967,0,338.918
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 32x128",92.7048,88.0415,94.5203,1.07676e+10,hypothesis sample,0.00860963,0,1.44119
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 32x128",91.9923,87.7578,95.3016,1.07676e+10,hypothesis sample,0.00854346,0,19.2347
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 32x128",79.8414,77.2618,81.1131,1.07676e+10,hypothesis sample,0.00741499,0,338.918
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 64x128",34.348,33.5606,34.6552,1.07676e+10,hypothesis sample,0.00318995,0,1.44119
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 64x128",31.3784,30.8326,31.4819,1.07676e+10,hypothesis sample,0.00291416,0,19.2347
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 64x128",37.5101,34.4904,39.9616,1.07676e+10,hypothesis sample,0.00348362,0,338.918
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 128x64",32.1669,31.8474,32.7864,1.07676e+10,hypothesis sample,0.00298739,0,1.44119
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 128x64",28.674,28.4027,29.4922,1.07676e+10,hypothesis sample,0.002663,0,19.2347
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 128x64",20.2353,19.2676,21.2111,1.07676e+10,hypothesis sample,0.00187928,0,338.918
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 256x64",36.726,35.201,37.1978,1.07676e+10,hypothesis sample,0.00341079,0,1.44119
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 256x64",38.5198,38.0887,38.8413,1.07676e+10,hypothesis sample,0.00357739,0,19.2347
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 256x64",26.6486,26.2871,26.8646,1.07676e+10,hypothesis sample,0.00247489,0,338.918
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M1 fused",195.667,187.677,201.097,1.07676e+10,hypothesis sample,0.0181719,0,610.568
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M1t fused, tables",409.198,402.62,421.263,1.07676e+10,hypothesis sample,0.0380028,0,1.72238
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","E exact",13.9141,13.7032,14.9309,6.72973e+06,slice sample,2.06756,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","Q image side",0.018432,0.017408,0.019456,59148,row sample,0.311625,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","L live lists",0.02048,0.02048,0.021664,8192,hypothesis,2.5,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","P power",1.15405,1.14074,1.16224,5.38378e+07,pair sample,0.0214356,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","P power K/4",1.06394,1.04448,1.0793,5.38378e+07,pair sample,0.0197619,0,1.95884
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","P power K/16",1.55853,1.54442,1.57184,5.38378e+07,pair sample,0.0289486,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","P power K/64",1.6681,1.6681,1.67424,5.38378e+07,pair sample,0.0309837,0,1.9205
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M0 floor",0.636928,0.636928,0.64,6.7823e+06,row sample,0.0939103,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","F fold",0.007168,0.006144,0.008192,8192,hypothesis,0.875,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores 8x128",3.29318,3.12115,4.01536,5.38378e+07,hypothesis sample,0.0611686,0,1.94606
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 8x128",6.15322,5.82656,6.53824,5.38378e+07,hypothesis sample,0.114292,0,22.0888
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 TF32 8x128",3.55942,3.03514,4.41267,5.38378e+07,hypothesis sample,0.0661138,0,365.486
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M1 fused",148.343,147.71,149.112,5.38378e+07,hypothesis sample,2.75536,0,47.6103
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M1t fused, tables",146.184,144.548,147.28,5.38378e+07,hypothesis sample,2.71527,0,0.231414
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","E exact",14.4876,13.8793,15.2986,6.72973e+06,slice sample,2.15277,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","Q image side",0.036864,0.03584,0.037888,262880,row sample,0.140231,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","L live lists",0.036864,0.03584,0.036864,262144,hypothesis,0.140625,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","P power",1.14995,1.14278,1.18272,5.38378e+07,pair sample,0.0213596,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","P power K/4",1.06086,1.0455,1.0752,5.38378e+07,pair sample,0.0197048,0,1.45743
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","P power K/16",1.5616,1.55955,1.57901,5.38378e+07,pair sample,0.0290056,0,1.45743
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","P power K/64",1.67219,1.66298,1.67936,5.38378e+07,pair sample,0.0310598,0,1.44555
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M0 floor",0.637952,0.635968,0.64,6.7823e+06,row sample,0.0940613,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","F fold",0.054272,0.053248,0.055296,262144,hypothesis,0.207031,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores 32x128",5.30022,5.17939,5.66374,1.72281e+09,hypothesis sample,0.0030765,0,1.43367
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 32x128",5.50195,5.19782,5.66989,1.72281e+09,hypothesis sample,0.00319359,0,18.7334
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 TF32 32x128",7.30726,6.69491,7.70765,1.72281e+09,hypothesis sample,0.00424148,0,315.353
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M1 fused",145.431,143.448,150.269,1.72281e+09,hypothesis sample,0.0844147,0,163.991
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M1t fused, tables",159.006,158.428,160.252,1.72281e+09,hypothesis sample,0.0922944,0,0.480401
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","E exact",14.6514,14.379,15.1398,6.72973e+06,slice sample,2.17712,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","Q image side",0.036864,0.03584,0.037888,262880,row sample,0.140231,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","L live lists",0.039936,0.037888,0.041984,262144,hypothesis,0.152344,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","P power",1.15302,1.14176,1.16429,5.38378e+07,pair sample,0.0214166,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","P power K/4",1.05779,1.04243,1.06803,5.38378e+07,pair sample,0.0196477,0,1.85563
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","P power K/16",1.56467,1.55341,1.58106,5.38378e+07,pair sample,0.0290627,0,1.85859
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","P power K/64",1.66707,1.664,1.67331,5.38378e+07,pair sample,0.0309647,0,1.85563
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M0 floor",0.637952,0.636928,0.641024,6.7823e+06,row sample,0.0940613,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","F fold",0.044032,0.043008,0.045056,262144,hypothesis,0.167969,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores 32x128",5.1159,5.0176,5.85216,8.61458e+07,hypothesis sample,0.0593866,0,1.86599
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 32x128",4.91744,4.6295,5.13638,8.61458e+07,hypothesis sample,0.0570828,0,18.4577
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 TF32 32x128",6.31706,5.9607,6.4553,8.61458e+07,hypothesis sample,0.0733298,0,327.265
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M1 fused",115.77,114.036,117.157,8.61458e+07,hypothesis sample,1.34389,0,163.979
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M1t fused, tables",127.651,127.17,128.615,8.61458e+07,hypothesis sample,1.4818,0,0.519186
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","E exact",3.84512,3.74477,4.51482,2.24105e+06,slice sample,1.71577,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","Q image side",0.036864,0.034816,0.036864,262880,row sample,0.140231,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","L live lists",0.037888,0.036864,0.038912,262144,hypothesis,0.144531,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","P power",0.735232,0.72704,0.744448,5.38378e+07,pair sample,0.0136564,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","P power K/4",0.32768,0.325632,0.329728,5.38378e+07,pair sample,0.00608643,0,1.64484
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","P power K/16",0.3584,0.352256,0.37376,5.38378e+07,pair sample,0.00665703,0,1.64484
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","P power K/64",0.392192,0.38912,0.395264,5.38378e+07,pair sample,0.00728469,0,1.64484
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M0 floor",0.636928,0.635904,0.638976,6.7823e+06,row sample,0.0939103,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","F fold",0.026624,0.024576,0.026656,262144,hypothesis,0.101562,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores 32x128",1.86368,1.85549,1.87904,4.23828e+07,hypothesis sample,0.0439725,0,1.64484
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 32x128",1.41107,1.39674,2.17395,4.23828e+07,hypothesis sample,0.0332935,0,19.0859
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 TF32 32x128",1.42336,1.40589,1.44486,4.23828e+07,hypothesis sample,0.0335834,0,308.229
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/4 parts",0.635904,0.61952,0.653312,4.23828e+07,hypothesis sample,0.0150038,0,0.656383
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/4 parts",0.570368,0.560128,0.58064,4.23828e+07,hypothesis sample,0.0134575,0,5.04526
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 TF32 K/4 parts",0.484352,0.413696,0.519168,4.23828e+07,hypothesis sample,0.011428,0,299.033
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/4 atomicAdd",0.653312,0.642048,0.666624,4.23828e+07,hypothesis sample,0.0154145,631,0.63192
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/4 atomicAdd",0.586752,0.570368,0.590848,4.23828e+07,hypothesis sample,0.0138441,677,5.05556
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/16 parts",0.499712,0.49152,0.50176,4.23828e+07,hypothesis sample,0.0117904,0,0.257666
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/16 parts",0.41984,0.408576,0.433152,4.23828e+07,hypothesis sample,0.0099059,0,1.19395
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 TF32 K/16 parts",0.323584,0.320512,0.335872,4.23828e+07,hypothesis sample,0.00763479,0,296.832
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/16 atomicAdd",0.507904,0.498688,0.515072,4.23828e+07,hypothesis sample,0.0119837,1151,0.243327
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/16 atomicAdd",0.428032,0.423936,0.4344,4.23828e+07,hypothesis sample,0.0100992,867,1.14661
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/64 parts",0.528384,0.524288,0.534528,4.23828e+07,hypothesis sample,0.0124669,0,0.131068
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/64 parts",0.526336,0.52224,0.539648,4.23828e+07,hypothesis sample,0.0124186,0,0.278857
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 TF32 K/64 parts",0.4096,0.408512,0.417792,4.23828e+07,hypothesis sample,0.00966429,0,296.026
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/64 atomicAdd",0.534528,0.526464,0.567296,4.23828e+07,hypothesis sample,0.0126119,1630,0.14425
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/64 atomicAdd",0.529408,0.524416,0.55808,4.23828e+07,hypothesis sample,0.0124911,1037,0.304023
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M1 fused",4.93261,4.72371,5.72621,4.23828e+07,hypothesis sample,0.116382,0,177.474
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M1t fused, tables",6.30682,5.85421,7.17824,4.23828e+07,hypothesis sample,0.148806,0,0.545551
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","E exact",10.6394,9.92256,11.4616,5.2576e+06,slice sample,2.02362,-1,-1
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","Q image side",0.03584,0.034816,0.036864,262880,row sample,0.136336,-1,-1
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","L live lists",0.03584,0.034816,0.038912,204800,hypothesis,0.175,-1,-1
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","P power",1.04755,1.04038,1.0752,4.20608e+07,pair sample,0.0249057,-1,-1
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","P power K/4",0.774144,0.76288,0.782336,4.20608e+07,pair sample,0.0184054,0,2.44806
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","P power K/16",1.21549,1.21139,1.23187,4.20608e+07,pair sample,0.0288984,0,2.44197
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","P power K/64",1.23699,1.22778,1.24518,4.20608e+07,pair sample,0.0294096,0,2.42371
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M0 floor",0.500736,0.500736,0.50176,5.31018e+06,row sample,0.0942974,-1,-1
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","F fold",0.021504,0.021504,0.023552,204800,hypothesis,0.105,-1,-1
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M2 cores 32x128",2.74534,2.16781,2.77299,1.68243e+08,hypothesis sample,0.0163177,0,2.42371
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 3xTF32 32x128",1.88826,1.78381,2.36749,1.68243e+08,hypothesis sample,0.0112234,0,18.233
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 TF32 32x128",1.57389,1.56672,1.58208,1.68243e+08,hypothesis sample,0.00935484,0,315.468
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M2 cores K/4 parts",0.770048,0.745376,0.816128,1.68243e+08,hypothesis sample,0.00457699,0,0.631992
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 3xTF32 K/4 parts",0.828416,0.791552,0.87552,1.68243e+08,hypothesis sample,0.00492392,0,4.53826
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 TF32 K/4 parts",0.913408,0.8704,1.00352,1.68243e+08,hypothesis sample,0.00542909,0,305.064
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M2 cores K/4 atomicAdd",0.813056,0.779264,0.833536,1.68243e+08,hypothesis sample,0.00483262,2352,0.581774
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 3xTF32 K/4 atomicAdd",0.847872,0.811232,0.883712,1.68243e+08,hypothesis sample,0.00503956,1955,4.58708
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M2 cores K/16 parts",0.73728,0.69632,0.760832,1.68243e+08,hypothesis sample,0.00438223,0,0.279888
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 3xTF32 K/16 parts",0.959488,0.922624,0.9728,1.68243e+08,hypothesis sample,0.00570298,0,1.24252
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 TF32 K/16 parts",0.828416,0.812032,0.83968,1.68243e+08,hypothesis sample,0.00492392,0,303.195
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M2 cores K/16 atomicAdd",0.736256,0.700416,0.775168,1.68243e+08,hypothesis sample,0.00437614,4804,0.276589
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 3xTF32 K/16 atomicAdd",0.941056,0.913408,0.971776,1.68243e+08,hypothesis sample,0.00559343,4157,1.24252
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M2 cores K/64 parts",0.766976,0.758784,0.796672,1.68243e+08,hypothesis sample,0.00455873,0,0.141064
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 3xTF32 K/64 parts",0.823296,0.804864,0.850944,1.68243e+08,hypothesis sample,0.00489349,0,0.294791
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 TF32 K/64 parts",0.799744,0.790528,0.809984,1.68243e+08,hypothesis sample,0.0047535,0,302.669
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M2 cores K/64 atomicAdd",0.729088,0.707584,0.748544,1.68243e+08,hypothesis sample,0.00433354,6025,0.244564
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M3 3xTF32 K/64 atomicAdd",0.786432,0.776192,0.79872,1.68243e+08,hypothesis sample,0.00467438,4937,0.326922
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M1 fused",8.53914,8.27802,8.79616,1.68243e+08,hypothesis sample,0.0507547,0,171.273
own,"n=128 N=256 linear c64 I=8 R=800 T=32 mask=own","M1t fused, tables",10.6363,9.95328,11.2404,1.68243e+08,hypothesis sample,0.0632197,0,0.668103
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","E exact",119.465,117.288,120.118,5.38378e+07,slice sample,2.21898,-1,-1
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","Q image side",0.036864,0.03584,0.038912,262880,row sample,0.140231,-1,-1
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","L live lists",0.16384,0.15872,0.177152,2.09715e+06,hypothesis,0.078125,-1,-1
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","P power",12.1283,12.0187,12.457,4.30703e+08,pair sample,0.0281592,-1,-1
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","P power K/4",13.0161,12.8635,13.4144,4.30703e+08,pair sample,0.0302205,0,1.66183
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","P power K/16",13.3396,13.2352,13.7472,4.30703e+08,pair sample,0.0309718,0,1.62921
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","P power K/64",13.6038,13.399,14.0718,4.30703e+08,pair sample,0.0315852,0,1.6758
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M0 floor",5.02374,5.01965,5.02682,5.38904e+07,row sample,0.0932215,-1,-1
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","F fold",0.216064,0.214016,0.217088,2.09715e+06,hypothesis,0.103027,-1,-1
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M2 cores 32x128",10.4008,10.1898,11.138,1.72281e+09,hypothesis sample,0.00603709,0,1.6758
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M3 3xTF32 32x128",12.4641,11.9398,13.3059,1.72281e+09,hypothesis sample,0.00723476,0,19.5392
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M3 TF32 32x128",10.2451,10.0772,10.7346,1.72281e+09,hypothesis sample,0.00594675,0,341.74
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M1 fused",147.381,145.841,150.145,1.72281e+09,hypothesis sample,0.085547,0,167.293
own,"n=128 N=256 linear c64 I=8 R=8192 T=32 mask=own","M1t fused, tables",160.506,160.046,161.005,1.72281e+09,hypothesis sample,0.0931651,0,0.589442
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","E exact",44.7314,44.0535,46.5879,2.10304e+07,slice sample,2.12699,-1,-1
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","Q image side",0.073728,0.07168,0.075776,420608,row sample,0.175289,-1,-1
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","L live lists",0.23552,0.22528,0.2816,3.2768e+06,hypothesis,0.071875,-1,-1
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","P power",4.34688,4.28442,4.66534,6.72973e+08,pair sample,0.00645922,-1,-1
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","P power K/4",4.3991,4.28851,4.4585,6.72973e+08,pair sample,0.00653682,0,1.69203
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","P power K/16",4.60595,4.57216,4.64896,6.72973e+08,pair sample,0.00684419,0,1.69203
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","P power K/64",4.5056,4.4585,4.53939,6.72973e+08,pair sample,0.00669507,0,1.69203
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M0 floor",1.98246,1.98045,1.98349,2.12407e+07,row sample,0.0933333,-1,-1
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","F fold",0.303104,0.30208,0.305152,3.2768e+06,hypothesis,0.0925,-1,-1
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M2 cores 32x128",3.15085,3.1191,3.23072,6.72973e+08,hypothesis sample,0.00468198,0,1.6467
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M3 3xTF32 32x128",3.29523,3.20512,3.38125,6.72973e+08,hypothesis sample,0.00489653,0,21.4371
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M3 TF32 32x128",3.5113,3.35264,4.19942,6.72973e+08,hypothesis sample,0.00521759,0,387.436
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M1 fused",53.207,52.1062,53.7416,6.72973e+08,hypothesis sample,0.0790627,0,169.373
own,"n=128 N=256 linear c64 I=32 R=3200 T=32 mask=own","M1t fused, tables",60.8236,59.6972,61.4246,6.72973e+08,hypothesis sample,0.0903804,0,0.556653
window,"n=128 N=256 box c64 I=8 R=1024 T=32","E exact",4.96026,4.82202,4.97869,6.72973e+06,slice sample,0.737066,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","Q image side",0.036864,0.03584,0.037888,262880,row sample,0.140231,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","L live lists",0.036864,0.03584,0.039936,262144,hypothesis,0.140625,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","P power",1.1561,1.14074,1.17248,5.38378e+07,pair sample,0.0214737,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","P power K/4",1.04755,1.03731,1.08339,5.38378e+07,pair sample,0.0194575,0,1.47944
window,"n=128 N=256 box c64 I=8 R=1024 T=32","P power K/16",1.56365,1.5575,1.58413,5.38378e+07,pair sample,0.0290437,0,1.47944
window,"n=128 N=256 box c64 I=8 R=1024 T=32","P power K/64",1.67629,1.66707,1.68038,5.38378e+07,pair sample,0.0311359,0,1.45549
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M0 floor",0.637952,0.635904,0.64,6.7823e+06,row sample,0.0940613,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","F fold",0.054272,0.053248,0.055296,262144,hypothesis,0.207031,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores 128x64",3.82771,3.81133,3.89632,1.72281e+09,hypothesis sample,0.00222178,0,1.45549
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 128x64",3.52358,3.47034,3.53587,1.72281e+09,hypothesis sample,0.00204525,0,17.148
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 TF32 128x64",2.4064,2.38899,2.42074,1.72281e+09,hypothesis sample,0.00139679,0,302.841
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M1 fused",38.0396,35.881,39.4557,1.72281e+09,hypothesis sample,0.0220799,0,79.8839
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M1t fused, tables",58.538,57.73,59.392,1.72281e+09,hypothesis sample,0.0339782,0,0.763434
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","E exact",39.9841,39.1721,40.2831,6.72973e+06,slice sample,5.94142,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","Q image side",0.036864,0.03584,0.038912,262880,row sample,0.140231,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","L live lists",0.037024,0.03584,0.039936,262144,hypothesis,0.141235,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","P power",1.16429,1.15098,1.19091,5.38378e+07,pair sample,0.0216258,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","P power K/4",1.06189,1.04858,1.07315,5.38378e+07,pair sample,0.0197238,0,1.49515
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","P power K/16",1.57286,1.55955,1.58618,5.38378e+07,pair sample,0.0292149,0,1.56406
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","P power K/64",1.67322,1.67117,1.68038,5.38378e+07,pair sample,0.0310788,0,1.49515
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M0 floor",0.636928,0.635904,0.641024,6.7823e+06,row sample,0.0939103,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","F fold",0.053248,0.053248,0.054272,262144,hypothesis,0.203125,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores 128x64",3.82669,3.81338,3.85024,1.72281e+09,hypothesis sample,0.00222119,0,1.54109
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 128x64",3.49594,3.46726,3.53792,1.72281e+09,hypothesis sample,0.00202921,0,17.7161
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 TF32 128x64",2.39514,2.3849,2.39923,1.72281e+09,hypothesis sample,0.00139025,0,322.029
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M1 fused",498.382,497.412,499.644,1.72281e+09,hypothesis sample,0.289284,0,71.7367
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M1t fused, tables",466.389,465.44,467.832,1.72281e+09,hypothesis sample,0.270714,0,0.825147
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","E exact",36.8753,36.3459,37.6095,6.72973e+06,slice sample,5.47946,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","Q image side",0.038912,0.03584,0.039936,262880,row sample,0.148022,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","L live lists",0.038912,0.037888,0.047104,262144,hypothesis,0.148437,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","P power",1.16838,1.15405,1.21344,5.38378e+07,pair sample,0.0217019,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","P power K/4",1.0793,1.05779,1.1049,5.38378e+07,pair sample,0.0200472,0,1.37759
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","P power K/16",1.57798,1.57286,1.61075,5.38378e+07,pair sample,0.02931,0,1.37759
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","P power K/64",1.67629,1.6681,1.68448,5.38378e+07,pair sample,0.0311359,0,1.45292
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M0 floor",0.637952,0.636928,0.641024,6.7823e+06,row sample,0.0940613,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","F fold",0.054272,0.053248,0.054272,262144,hypothesis,0.207031,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores 128x64",3.8359,3.82771,3.91885,1.72281e+09,hypothesis sample,0.00222654,0,1.37759
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 128x64",3.5113,3.4519,3.54406,1.72281e+09,hypothesis sample,0.00203812,0,17.1143
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 TF32 128x64",2.40128,2.38592,2.41366,1.72281e+09,hypothesis sample,0.00139382,0,326.536
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M1 fused",942.245,940.032,945.25,1.72281e+09,hypothesis sample,0.546923,0,66.4425
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M1t fused, tables",948.4,944.783,949.767,1.72281e+09,hypothesis sample,0.550496,0,0.895003
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","E exact",15.9867,15.7471,16.5652,6.72973e+06,slice sample,2.37553,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","E coarse",8.14592,8.13158,8.46746,6.72973e+06,slice sample,1.21044,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","Q image side",0.036864,0.034816,0.038912,262880,row sample,0.140231,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","L live lists",0.036864,0.03584,0.037888,262144,hypothesis,0.140625,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","P power",1.14893,1.13971,1.17862,5.38378e+07,pair sample,0.0213405,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","P power K/4",1.0537,1.04141,1.09261,5.38378e+07,pair sample,0.0195717,0,1.94859
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","P power K/16",1.56774,1.56058,1.57696,5.38378e+07,pair sample,0.0291198,0,1.93978
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","P power K/64",1.67517,1.6681,1.68038,5.38378e+07,pair sample,0.0311151,0,1.94272
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M0 floor",0.637952,0.635904,0.637984,6.7823e+06,row sample,0.0940613,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","F fold",0.053248,0.053248,0.055296,262144,hypothesis,0.203125,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores 128x64",3.84102,3.81747,3.87584,1.72281e+09,hypothesis sample,0.00222951,0,1.96034
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 128x64",3.52461,3.48467,3.55328,1.72281e+09,hypothesis sample,0.00204585,0,22.6166
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 TF32 128x64",2.4064,2.39718,2.41766,1.72281e+09,hypothesis sample,0.00139679,0,323.398
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M1 fused",146.249,145.294,147.291,1.72281e+09,hypothesis sample,0.0848896,0,147.675
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M1t fused, tables",158.185,157.681,160.403,1.72281e+09,hypothesis sample,0.0918183,0,0.79437
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M1 fused, coarse",78.4292,76.9126,79.8024,1.72281e+09,hypothesis sample,0.045524,0,3473.52
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","E exact",74.2461,72.584,75.4637,3.286e+07,slice sample,2.25947,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","Q image side",0.011264,0.011264,0.012288,13144,row sample,0.856969,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","L live lists",0.019456,0.019456,0.022528,5000,hypothesis,3.8912,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","P power",5.57466,5.47328,5.73251,3.286e+07,pair sample,0.169649,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","P power K/4",7.64928,7.5776,7.7097,3.286e+07,pair sample,0.232784,0,1.7394
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","P power K/16",8.12749,8.10291,8.16848,3.286e+07,pair sample,0.247337,0,1.73322
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","P power K/64",8.02099,7.9872,8.0896,3.286e+07,pair sample,0.244096,0,1.76106
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M0 floor",3.06381,3.06176,3.06502,3.28666e+07,row sample,0.0932196,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","F fold",0.006304,0.006144,0.007168,5000,hypothesis,1.2608,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores 8x128",5.11898,5.08736,5.18989,3.286e+07,hypothesis sample,0.155781,0,1.75797
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 8x128",5.36064,5.29613,5.39056,3.286e+07,hypothesis sample,0.163136,0,19.1158
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 TF32 8x128",3.88096,3.83795,3.92294,3.286e+07,hypothesis sample,0.118106,0,388.339
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M1 fused",87.9831,87.0574,89.3409,3.286e+07,hypothesis sample,2.67751,0,56.6775
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M1t fused, tables",88.2197,87.3636,89.6829,3.286e+07,hypothesis sample,2.68471,0,0.288936
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","E exact",1.37626,1.34042,1.38854,657200,slice sample,2.09412,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","Q image side",0.17616,0.175104,0.177152,1.5247e+06,row sample,0.115537,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","L live lists",0.057344,0.050176,0.058368,640000,hypothesis,0.0896,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","P power",0.786432,0.782336,0.806912,2.10304e+07,pair sample,0.037395,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","P power K/4",0.228352,0.22528,0.2304,2.10304e+07,pair sample,0.0108582,0,1.51731
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","P power K/16",0.121856,0.118784,0.12288,2.10304e+07,pair sample,0.00579428,0,1.50452
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","P power K/64",0.165888,0.162816,0.171008,2.10304e+07,pair sample,0.00788801,0,1.54107
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M0 floor",0.08704,0.086016,0.090112,867504,row sample,0.100334,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","F fold",0.119808,0.118784,0.121856,640000,hypothesis,0.1872,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores 128x64",14.209,14.1138,14.3309,4.20608e+09,hypothesis sample,0.00337821,0,1.50452
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 128x64",11.7903,11.5927,12.118,4.20608e+09,hypothesis sample,0.00280316,0,19.9137
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 TF32 128x64",7.99232,7.65645,8.97946,4.20608e+09,hypothesis sample,0.00190018,0,319.102
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M1 fused",57.8816,52.0858,63.018,4.20608e+09,hypothesis sample,0.0137614,0,836.284
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M1t fused, tables",156.757,152.701,177.398,4.20608e+09,hypothesis sample,0.0372691,0,2.03071
split,"n=256 N=512 linear c64 I=1 R=128 T=9","E exact",5.85728,5.74054,6.2505,3.33133e+06,slice sample,1.75824,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","Q image side",0.033792,0.033792,0.034816,260260,row sample,0.129839,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","L live lists",0.012288,0.011264,0.013312,1152,hypothesis,10.6667,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","P power",3.27475,3.22253,3.33414,3.33133e+06,pair sample,0.983017,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","P power K/4",0.924832,0.912384,0.937024,3.33133e+06,pair sample,0.277617,0,1.53693
split,"n=256 N=512 linear c64 I=1 R=128 T=9","P power K/16",0.434176,0.431104,0.44032,3.33133e+06,pair sample,0.130331,0,1.53693
split,"n=256 N=512 linear c64 I=1 R=128 T=9","P power K/64",0.714752,0.712704,0.722944,3.33133e+06,pair sample,0.214555,0,1.53693
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M0 floor",0.31744,0.316416,0.320512,3.35735e+06,row sample,0.0945507,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","F fold",0.006144,0.00512,0.007168,1152,hypothesis,5.33333,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores 32x128",5.92179,5.86467,5.99552,2.9982e+07,hypothesis sample,0.197512,0,1.53693
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 32x128",5.66477,5.60947,5.80323,2.9982e+07,hypothesis sample,0.188939,0,34.3624
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 TF32 32x128",4.36736,4.34483,4.49536,2.9982e+07,hypothesis sample,0.145666,0,199.542
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/4 parts",1.49197,1.47558,1.54522,2.9982e+07,hypothesis sample,0.0497622,0,0.549308
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/4 parts",1.53498,1.47763,1.5657,2.9982e+07,hypothesis sample,0.0511967,0,8.48463
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 TF32 K/4 parts",1.25645,1.2329,1.27386,2.9982e+07,hypothesis sample,0.0419068,0,174.909
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/4 atomicAdd",1.55341,1.54214,1.57389,2.9982e+07,hypothesis sample,0.0518114,82,0.549308
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/4 atomicAdd",1.52781,1.51654,1.5657,2.9982e+07,hypothesis sample,0.0509576,126,8.48534
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/16 parts",0.867328,0.827392,0.902144,2.9982e+07,hypothesis sample,0.0289283,0,0.212028
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/16 parts",0.863232,0.825344,0.8704,2.9982e+07,hypothesis sample,0.0287917,0,2.22047
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 TF32 K/16 parts",0.646144,0.63488,0.668672,2.9982e+07,hypothesis sample,0.0215511,0,169.343
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/16 atomicAdd",0.879616,0.86528,0.905216,2.9982e+07,hypothesis sample,0.0293382,295,0.212028
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/16 atomicAdd",0.86016,0.845824,0.903168,2.9982e+07,hypothesis sample,0.0286893,299,2.22473
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/64 parts",0.741376,0.73216,0.751616,2.9982e+07,hypothesis sample,0.0247274,0,0.106529
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/64 parts",0.77312,0.759808,0.80896,2.9982e+07,hypothesis sample,0.0257862,0,0.499062
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 TF32 K/64 parts",0.5888,0.581632,0.590848,2.9982e+07,hypothesis sample,0.0196385,0,167.619
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/64 atomicAdd",0.745472,0.714752,0.75264,2.9982e+07,hypothesis sample,0.024864,494,0.110972
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/64 atomicAdd",0.770048,0.759808,0.790528,2.9982e+07,hypothesis sample,0.0256837,507,0.521782
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M1 fused",9.79264,9.49248,9.92563,2.9982e+07,hypothesis sample,0.326618,0,146.1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M1t fused, tables",9.27744,9.25491,9.42797,2.9982e+07,hypothesis sample,0.309434,0,0.20392
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","E exact",23.5756,23.3656,24.0947,6.72973e+06,slice sample,3.5032,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","Q image side",0.114688,0.099328,0.144384,262880,row sample,0.436275,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","L live lists",0.050176,0.048128,0.0512,262144,hypothesis,0.191406,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","P power",4.13286,3.91373,4.33766,5.38378e+07,pair sample,0.0767651,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","P power K/4",2.95322,2.9143,2.98906,5.38378e+07,pair sample,0.0548539,0,2.01841
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","P power K/16",3.66797,3.64442,3.6905,5.38378e+07,pair sample,0.0681299,0,1.97147
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","P power K/64",3.72429,3.71712,3.74886,5.38378e+07,pair sample,0.069176,0,1.97147
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M0 floor",1.38342,1.31994,1.40595,6.7823e+06,row sample,0.203976,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","F fold",0.072704,0.07168,0.073728,262144,hypothesis,0.277344,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores 32x64",83.3249,83.1355,83.6772,1.72281e+09,hypothesis sample,0.0483657,0,2.01841
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M3d FP64 MMA 32x64",89.4874,88.9928,90.5892,1.72281e+09,hypothesis sample,0.0519427,0,2.01841
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M1 fused",562.637,560.448,569.296,1.72281e+09,hypothesis sample,0.326581,0,144.462
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M1t fused, tables",491.636,485.076,493.254,1.72281e+09,hypothesis sample,0.285368,0,1.56514
type,"n=256 N=512 linear c128 I=8 R=256 T=32","E exact",23.4025,22.9222,24.0241,6.66266e+06,slice sample,3.51249,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","Q image side",0.4096,0.374784,0.498688,1.04104e+06,row sample,0.393453,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","L live lists",0.023552,0.022528,0.028672,65536,hypothesis,0.359375,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","P power",15.8003,14.9064,16.6615,5.33012e+07,pair sample,0.296434,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","P power K/4",3.80826,3.73965,4.03968,5.33012e+07,pair sample,0.0714478,0,3.15446
type,"n=256 N=512 linear c128 I=8 R=256 T=32","P power K/16",2.8928,2.80883,2.92045,5.33012e+07,pair sample,0.0542727,0,3.15446
type,"n=256 N=512 linear c128 I=8 R=256 T=32","P power K/64",3.64544,3.62086,3.65773,5.33012e+07,pair sample,0.0683931,0,3.15446
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M0 floor",1.37626,1.33018,1.4336,6.87086e+06,row sample,0.200303,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","F fold",0.02048,0.018432,0.02048,65536,hypothesis,0.3125,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores 32x64",81.921,81.7152,82.345,1.70564e+09,hypothesis sample,0.0480295,0,3.15446
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M3d FP64 MMA 32x64",86.0211,84.6653,86.4727,1.70564e+09,hypothesis sample,0.0504333,0,3.15446
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M1 fused",532.045,530.52,535.921,1.70564e+09,hypothesis sample,0.311933,0,643.66
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M1t fused, tables",465.578,461.6,470.047,1.70564e+09,hypothesis sample,0.272964,0,1.96027
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","L live lists",0.043008,0.03584,0.044032,262144,hypothesis,0.164062,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K1 samples, atomicAdd",1.2032,1.152,1.25645,4.23828e+07,hypothesis sample,0.0283889,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K2 samples, owner",2.11661,2.0951,2.13402,4.23828e+07,hypothesis sample,0.0499402,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","shells, segments",0.068608,0.067584,0.070656,52576,image sample,1.30493,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K1 whole",1.18784,1.16019,1.22966,4.23828e+07,hypothesis sample,0.0280264,503,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K2 whole",2.17702,2.16582,2.19034,4.23828e+07,hypothesis sample,0.0513657,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K3 whole",14.4015,14.0114,14.6545,4.23828e+07,hypothesis sample,0.339796,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","L live lists",0.041984,0.034816,0.049152,262144,hypothesis,0.160156,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K1 samples, atomicAdd",1.20627,1.12435,1.34963,4.23828e+07,hypothesis sample,0.0284613,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K2 samples, owner",2.11661,2.10227,2.1289,4.23828e+07,hypothesis sample,0.0499402,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","shells, segments",0.478208,0.472064,0.483328,52576,image sample,9.09556,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K1 whole",1.44282,1.408,1.47866,4.23828e+07,hypothesis sample,0.0340425,54,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K2 whole",2.57946,2.56003,2.61632,4.23828e+07,hypothesis sample,0.0608609,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K3 whole",14.2019,13.8588,14.5869,4.23828e+07,hypothesis sample,0.335085,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","L live lists",0.028672,0.022528,0.029696,32768,hypothesis,0.875,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K1 samples, atomicAdd",4.38989,3.52973,5.31456,2.15351e+08,hypothesis sample,0.0203848,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K2 samples, owner",7.24378,6.79014,7.80595,2.15351e+08,hypothesis sample,0.033637,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","shells, segments",0.07168,0.069632,0.072704,52576,image sample,1.36336,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K1 whole",3.7673,3.68435,4.11443,2.15351e+08,hypothesis sample,0.0174937,506,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K2 whole",7.11392,6.80448,7.32058,2.15351e+08,hypothesis sample,0.033034,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K3 whole",42.4407,38.356,44.6362,2.15351e+08,hypothesis sample,0.197077,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","L live lists",0.03584,0.034816,0.052288,262144,hypothesis,0.136719,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K1 samples, atomicAdd",1.12026,1.08544,1.3783,4.23828e+07,hypothesis sample,0.0264318,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K2 samples, owner",2.10432,2.08998,2.14426,4.23828e+07,hypothesis sample,0.0496503,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","shells, owner walk",0.083968,0.08192,0.089088,52576,image sample,1.59708,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K1 whole",1.21446,1.1776,1.22778,4.23828e+07,hypothesis sample,0.0286546,503,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K2 whole",2.19034,2.17805,2.20774,4.23828e+07,hypothesis sample,0.0516798,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","L live lists",0.03584,0.03584,0.048128,262144,hypothesis,0.136719,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K1 samples, atomicAdd",1.1305,1.10797,1.31606,4.23828e+07,hypothesis sample,0.0266734,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K2 samples, owner",2.10842,2.09715,2.11866,4.23828e+07,hypothesis sample,0.0497469,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","shells, owner walk",0.125952,0.124928,0.13312,52576,image sample,2.39562,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K1 whole",1.25542,1.21754,1.33427,4.23828e+07,hypothesis sample,0.0296211,50,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K2 whole",2.23232,2.20877,2.24464,4.23828e+07,hypothesis sample,0.0526704,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","L live lists",0.021504,0.02048,0.0256,32768,hypothesis,0.65625,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K1 samples, atomicAdd",3.70074,3.58093,4.12467,2.15351e+08,hypothesis sample,0.0171846,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K2 samples, owner",6.99392,6.46656,7.36666,2.15351e+08,hypothesis sample,0.0324768,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","shells, owner walk",0.093184,0.086016,0.094208,52576,image sample,1.77237,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K1 whole",3.77549,3.60141,3.93318,2.15351e+08,hypothesis sample,0.0175318,516,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K2 whole",7.0953,6.75328,7.36051,2.15351e+08,hypothesis sample,0.0329475,0,-1
```
