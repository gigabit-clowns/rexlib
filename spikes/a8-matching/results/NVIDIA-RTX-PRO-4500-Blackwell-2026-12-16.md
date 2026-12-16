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
- Commit: 0c003442
- Host: Linux 7.0.0-38-generic x86_64
- The sweep took: 168 s

## Tensor-core units

- tf32: built, and a small product is right
- f64: built, and a small product is right

## Check

<details><summary>check: passed</summary>


#### check: n=32 N=64 box c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.008 | 0.008 | 1.00 | 0.7737 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 2.766 | row sample |  |  |
| L live lists | 0.019 | 0.019 | 1.00 | 31.52 | hypothesis |  |  |
| P power | 0.023 | 0.023 | 1.00 | 0.4561 | pair sample |  |  |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.2382 | row sample |  |  |
| F fold | 0.007 | 0.007 | 1.00 | 10.99 | hypothesis |  |  |
| Q p into scratch | 0.005 | 0.005 | 1.00 | 0.7477 | row sample |  |  |
| M2 cores 8x128 | 0.026 | 0.026 | 1.00 | 1.676 | hypothesis sample | 0 | 0.629 |
| M2 cores 8x128, Q p in scratch | 0.023 | 0.023 | 1.00 | 1.499 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 8x128 | 0.025 | 0.025 | 1.00 | 1.597 | hypothesis sample | 0 | 2 |
| M3 3xTF32 8x128, Q p in scratch | 0.022 | 0.022 | 1.00 | 1.416 | hypothesis sample | 0 | 2 |
| M3 TF32 8x128 | 0.018 | 0.018 | 1.00 | 1.186 | hypothesis sample | 0 | 860 |
| M3 TF32 8x128, Q p in scratch | 0.016 | 0.016 | 1.00 | 1.034 | hypothesis sample | 0 | 860 |
| M2 cores 32x128 | 0.039 | 0.039 | 1.00 | 2.532 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 32x128 | 0.041 | 0.041 | 1.00 | 2.629 | hypothesis sample | 0 | 2 |
| M3 TF32 32x128 | 0.035 | 0.035 | 1.00 | 2.276 | hypothesis sample | 0 | 860 |
| M2 cores 64x128 | 0.067 | 0.067 | 1.00 | 4.357 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 64x128 | 0.068 | 0.068 | 1.00 | 4.399 | hypothesis sample | 0 | 2 |
| M3 TF32 64x128 | 0.047 | 0.047 | 1.00 | 3.028 | hypothesis sample | 0 | 860 |
| M2 cores 128x64 | 0.086 | 0.086 | 1.00 | 5.597 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 128x64 | 0.073 | 0.073 | 1.00 | 4.756 | hypothesis sample | 0 | 2 |
| M3 TF32 128x64 | 0.055 | 0.055 | 1.00 | 3.599 | hypothesis sample | 0 | 860 |
| M2 cores 256x64 | 0.087 | 0.087 | 1.00 | 5.62 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 256x64 | 0.086 | 0.086 | 1.00 | 5.607 | hypothesis sample | 0 | 2 |
| M3 TF32 256x64 | 0.055 | 0.055 | 1.00 | 3.583 | hypothesis sample | 0 | 860 |
| M2 cores K/4 parts | 0.010 | 0.010 | 1.00 | 0.6438 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 K/4 parts | 0.011 | 0.011 | 1.00 | 0.702 | hypothesis sample | 0 | 0.701 |
| M2 cores K/4 atomicAdd | 0.014 | 0.014 | 1.00 | 0.8847 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 K/4 atomicAdd | 0.013 | 0.013 | 1.00 | 0.8598 | hypothesis sample | 0 | 0.701 |
| M2 cores K/16 parts | 0.008 | 0.008 | 1.00 | 0.4881 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 K/16 parts | 0.008 | 0.008 | 1.00 | 0.4922 | hypothesis sample | 0 | 0.51 |
| M2 cores K/16 atomicAdd | 0.009 | 0.009 | 1.00 | 0.594 | hypothesis sample | 5 | 0.522 |
| M3 3xTF32 K/16 atomicAdd | 0.009 | 0.009 | 1.00 | 0.6023 | hypothesis sample | 2 | 0.51 |
| M2 cores K/64 parts | 0.006 | 0.006 | 1.00 | 0.378 | hypothesis sample | 0 | 0.522 |
| M3 3xTF32 K/64 parts | 0.008 | 0.008 | 1.00 | 0.5005 | hypothesis sample | 0 | 0.395 |
| M2 cores K/64 atomicAdd | 0.009 | 0.009 | 1.00 | 0.6106 | hypothesis sample | 6 | 0.522 |
| M3 3xTF32 K/64 atomicAdd | 0.008 | 0.008 | 1.00 | 0.5462 | hypothesis sample | 5 | 0.522 |
| M2 cores K/3 parts | 0.013 | 0.013 | 1.00 | 0.8224 | hypothesis sample | 0 | 0.522 |
| M2 cores K/3 atomicAdd | 0.013 | 0.013 | 1.00 | 0.8744 | hypothesis sample | 2 | 0.394 |
| M2 cores per 32 then double | 0.031 | 0.031 | 1.00 | 2.019 | hypothesis sample | 0 | 0.522 |
| M2 cores, double products | 0.321 | 0.321 | 1.00 | 20.81 | hypothesis sample | 0 | 0.395 |
| M3 3xTF32 K/3 parts | 0.014 | 0.014 | 1.00 | 0.8847 | hypothesis sample | 0 | 0.878 |
| M3 3xTF32 per 32 then double | 0.031 | 0.031 | 1.00 | 2.012 | hypothesis sample | 0 | 0.511 |
| M1 fused | 0.074 | 0.074 | 1.00 | 4.808 | hypothesis sample | 0 | 6.6 |
| M1t fused, tables | 0.070 | 0.070 | 1.00 | 4.536 | hypothesis sample | 0 | 0.265 |

The whole, E + Q + L + P + X + F: M2 cores 0.07 ms (E 11 %); M3 3xTF32 0.07 ms (E 10 %); M3 TF32 0.08 ms (E 9 %); M1 fused + L + F 0.10 ms; M1t fused, tables + L + F 0.10 ms;

#### check: n=32 N=64 box c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.016 | 0.016 | 1.00 | 26.77 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.011 | 0.011 | 1.00 | 0.7227 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.893 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.25 | image sample |  |  |
| K1 whole | 0.029 | 0.029 | 1.00 | 1.884 | hypothesis sample | 42 | 0.608 |
| K2 whole | 0.030 | 0.030 | 1.00 | 1.952 | hypothesis sample | 0 | 0.608 |

#### check: n=32 N=64 box c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.015 | 0.015 | 1.00 | 24.32 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.012 | 0.012 | 1.00 | 0.7477 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.8847 | hypothesis sample |  |  |
| shells, owner walk | 0.022 | 0.022 | 1.00 | 17.05 | image sample |  |  |
| K1 whole | 0.031 | 0.031 | 1.00 | 2.021 | hypothesis sample | 12 | 0.586 |
| K2 whole | 0.030 | 0.030 | 1.00 | 1.965 | hypothesis sample | 0 | 0.411 |

#### check: n=32 N=64 linear c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.006 | 0.006 | 1.00 | 0.6079 | slice sample |  |  |
| E coarse | 0.006 | 0.006 | 1.00 | 0.6079 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.075 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 23.25 | hypothesis |  |  |
| P power | 0.023 | 0.023 | 1.00 | 0.4449 | pair sample |  |  |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.2608 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 8.32 | hypothesis |  |  |
| Q p into scratch | 0.005 | 0.005 | 1.00 | 0.7178 | row sample |  |  |
| M2 cores 8x128 | 0.024 | 0.024 | 1.00 | 1.547 | hypothesis sample | 0 | 0.451 |
| M2 cores 8x128, Q p in scratch | 0.025 | 0.025 | 1.00 | 1.607 | hypothesis sample | 0 | 0.534 |
| M3 3xTF32 8x128 | 0.023 | 0.023 | 1.00 | 1.51 | hypothesis sample | 0 | 2.58 |
| M3 3xTF32 8x128, Q p in scratch | 0.023 | 0.023 | 1.00 | 1.483 | hypothesis sample | 0 | 2.58 |
| M3 TF32 8x128 | 0.017 | 0.017 | 1.00 | 1.124 | hypothesis sample | 0 | 632 |
| M3 TF32 8x128, Q p in scratch | 0.019 | 0.019 | 1.00 | 1.217 | hypothesis sample | 0 | 632 |
| M2 cores 32x128 | 0.037 | 0.037 | 1.00 | 2.413 | hypothesis sample | 0 | 0.451 |
| M3 3xTF32 32x128 | 0.041 | 0.041 | 1.00 | 2.681 | hypothesis sample | 0 | 2.58 |
| M3 TF32 32x128 | 0.035 | 0.035 | 1.00 | 2.249 | hypothesis sample | 0 | 632 |
| M2 cores 64x128 | 0.068 | 0.068 | 1.00 | 4.407 | hypothesis sample | 0 | 0.451 |
| M3 3xTF32 64x128 | 0.069 | 0.069 | 1.00 | 4.465 | hypothesis sample | 0 | 2.58 |
| M3 TF32 64x128 | 0.047 | 0.047 | 1.00 | 3.078 | hypothesis sample | 0 | 632 |
| M2 cores 128x64 | 0.084 | 0.084 | 1.00 | 5.472 | hypothesis sample | 0 | 0.451 |
| M3 3xTF32 128x64 | 0.074 | 0.074 | 1.00 | 4.81 | hypothesis sample | 0 | 2.58 |
| M3 TF32 128x64 | 0.053 | 0.053 | 1.00 | 3.466 | hypothesis sample | 0 | 632 |
| M2 cores 256x64 | 0.088 | 0.088 | 1.00 | 5.705 | hypothesis sample | 0 | 0.451 |
| M3 3xTF32 256x64 | 0.086 | 0.086 | 1.00 | 5.605 | hypothesis sample | 0 | 2.58 |
| M3 TF32 256x64 | 0.056 | 0.056 | 1.00 | 3.605 | hypothesis sample | 0 | 632 |
| M2 cores K/4 parts | 0.010 | 0.010 | 1.00 | 0.6729 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 K/4 parts | 0.010 | 0.010 | 1.00 | 0.6542 | hypothesis sample | 0 | 0.668 |
| M2 cores K/4 atomicAdd | 0.012 | 0.012 | 1.00 | 0.756 | hypothesis sample | 1 | 0.382 |
| M3 3xTF32 K/4 atomicAdd | 0.013 | 0.013 | 1.00 | 0.8536 | hypothesis sample | 2 | 0.668 |
| M2 cores K/16 parts | 0.008 | 0.008 | 1.00 | 0.5504 | hypothesis sample | 0 | 0.382 |
| M3 3xTF32 K/16 parts | 0.008 | 0.008 | 1.00 | 0.4964 | hypothesis sample | 0 | 0.285 |
| M2 cores K/16 atomicAdd | 0.008 | 0.008 | 1.00 | 0.54 | hypothesis sample | 3 | 0.382 |
| M3 3xTF32 K/16 atomicAdd | 0.009 | 0.009 | 1.00 | 0.6064 | hypothesis sample | 6 | 0.285 |
| M2 cores K/64 parts | 0.006 | 0.006 | 1.00 | 0.4154 | hypothesis sample | 0 | 0.321 |
| M3 3xTF32 K/64 parts | 0.008 | 0.008 | 1.00 | 0.4922 | hypothesis sample | 0 | 0.275 |
| M2 cores K/64 atomicAdd | 0.007 | 0.007 | 1.00 | 0.4756 | hypothesis sample | 13 | 0.409 |
| M3 3xTF32 K/64 atomicAdd | 0.009 | 0.009 | 1.00 | 0.5836 | hypothesis sample | 11 | 0.285 |
| M2 cores K/3 parts | 0.012 | 0.012 | 1.00 | 0.758 | hypothesis sample | 0 | 0.376 |
| M2 cores K/3 atomicAdd | 0.013 | 0.013 | 1.00 | 0.866 | hypothesis sample | 1 | 0.376 |
| M2 cores per 32 then double | 0.029 | 0.029 | 1.00 | 1.888 | hypothesis sample | 0 | 0.321 |
| M2 cores, double products | 0.321 | 0.321 | 1.00 | 20.81 | hypothesis sample | 0 | 0.275 |
| M3 3xTF32 K/3 parts | 0.011 | 0.011 | 1.00 | 0.7435 | hypothesis sample | 0 | 0.923 |
| M3 3xTF32 per 32 then double | 0.032 | 0.032 | 1.00 | 2.087 | hypothesis sample | 0 | 0.275 |
| M1 fused | 0.088 | 0.088 | 1.00 | 5.707 | hypothesis sample | 0 | 9.62 |
| M1t fused, tables | 0.084 | 0.084 | 1.00 | 5.429 | hypothesis sample | 0 | 0.189 |
| M1 fused, coarse | 0.089 | 0.089 | 1.00 | 5.794 | hypothesis sample | 0 | 6.39e+03 |

The whole, E + Q + L + P + X + F: M2 cores 0.06 ms (E 10 %); M3 3xTF32 0.06 ms (E 10 %); M3 TF32 0.07 ms (E 8 %); with E coarse and M3 3xTF32 0.06 ms (E 10 %); M1 fused + L + F 0.11 ms; M1t fused, tables + L + F 0.10 ms;

#### check: n=32 N=64 linear c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 22.08 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.011 | 0.011 | 1.00 | 0.7456 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.8889 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.35 | image sample |  |  |
| K1 whole | 0.031 | 0.031 | 1.00 | 2.023 | hypothesis sample | 43 | 0.547 |
| K2 whole | 0.030 | 0.030 | 1.00 | 1.95 | hypothesis sample | 0 | 0.511 |

#### check: n=32 N=64 linear c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.015 | 0.015 | 1.00 | 25.17 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.011 | 0.011 | 1.00 | 0.7103 | hypothesis sample |  |  |
| K2 samples, owner | 0.015 | 0.015 | 1.00 | 0.9574 | hypothesis sample |  |  |
| shells, owner walk | 0.022 | 0.022 | 1.00 | 16.85 | image sample |  |  |
| K1 whole | 0.031 | 0.031 | 1.00 | 2.021 | hypothesis sample | 14 | 0.469 |
| K2 whole | 0.031 | 0.031 | 1.00 | 1.988 | hypothesis sample | 0 | 0.565 |

#### check: n=32 N=64 kb1.5 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.009 | 0.009 | 1.00 | 0.9134 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 2.411 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 23.95 | hypothesis |  |  |
| P power | 0.022 | 0.022 | 1.00 | 0.4361 | pair sample |  |  |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.3251 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 9.973 | hypothesis |  |  |
| Q p into scratch | 0.006 | 0.006 | 1.00 | 0.9919 | row sample |  |  |
| M2 cores 8x128 | 0.024 | 0.024 | 1.00 | 1.585 | hypothesis sample | 0 | 0.72 |
| M2 cores 8x128, Q p in scratch | 0.024 | 0.024 | 1.00 | 1.585 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 8x128 | 0.023 | 0.023 | 1.00 | 1.483 | hypothesis sample | 0 | 2.36 |
| M3 3xTF32 8x128, Q p in scratch | 0.024 | 0.024 | 1.00 | 1.549 | hypothesis sample | 0 | 2.36 |
| M3 TF32 8x128 | 0.017 | 0.017 | 1.00 | 1.076 | hypothesis sample | 0 | 583 |
| M3 TF32 8x128, Q p in scratch | 0.019 | 0.019 | 1.00 | 1.217 | hypothesis sample | 0 | 583 |
| M2 cores 32x128 | 0.038 | 0.038 | 1.00 | 2.48 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 32x128 | 0.041 | 0.041 | 1.00 | 2.65 | hypothesis sample | 0 | 2.36 |
| M3 TF32 32x128 | 0.035 | 0.035 | 1.00 | 2.251 | hypothesis sample | 0 | 583 |
| M2 cores 64x128 | 0.069 | 0.069 | 1.00 | 4.496 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 64x128 | 0.070 | 0.070 | 1.00 | 4.534 | hypothesis sample | 0 | 2.36 |
| M3 TF32 64x128 | 0.049 | 0.049 | 1.00 | 3.18 | hypothesis sample | 0 | 583 |
| M2 cores 128x64 | 0.085 | 0.085 | 1.00 | 5.537 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 128x64 | 0.074 | 0.074 | 1.00 | 4.802 | hypothesis sample | 0 | 2.36 |
| M3 TF32 128x64 | 0.055 | 0.055 | 1.00 | 3.58 | hypothesis sample | 0 | 583 |
| M2 cores 256x64 | 0.088 | 0.088 | 1.00 | 5.709 | hypothesis sample | 0 | 0.72 |
| M3 3xTF32 256x64 | 0.087 | 0.087 | 1.00 | 5.668 | hypothesis sample | 0 | 2.36 |
| M3 TF32 256x64 | 0.055 | 0.055 | 1.00 | 3.58 | hypothesis sample | 0 | 583 |
| M2 cores K/4 parts | 0.011 | 0.011 | 1.00 | 0.6874 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 K/4 parts | 0.011 | 0.011 | 1.00 | 0.6874 | hypothesis sample | 0 | 0.72 |
| M2 cores K/4 atomicAdd | 0.013 | 0.013 | 1.00 | 0.8204 | hypothesis sample | 0 | 0.581 |
| M3 3xTF32 K/4 atomicAdd | 0.014 | 0.014 | 1.00 | 0.8806 | hypothesis sample | 0 | 0.72 |
| M2 cores K/16 parts | 0.007 | 0.007 | 1.00 | 0.4548 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 K/16 parts | 0.007 | 0.007 | 1.00 | 0.4341 | hypothesis sample | 0 | 0.465 |
| M2 cores K/16 atomicAdd | 0.007 | 0.007 | 1.00 | 0.4798 | hypothesis sample | 6 | 0.549 |
| M3 3xTF32 K/16 atomicAdd | 0.008 | 0.008 | 1.00 | 0.54 | hypothesis sample | 1 | 0.503 |
| M2 cores K/64 parts | 0.006 | 0.006 | 1.00 | 0.4112 | hypothesis sample | 0 | 0.465 |
| M3 3xTF32 K/64 parts | 0.008 | 0.008 | 1.00 | 0.4901 | hypothesis sample | 0 | 0.465 |
| M2 cores K/64 atomicAdd | 0.007 | 0.007 | 1.00 | 0.4714 | hypothesis sample | 11 | 0.545 |
| M3 3xTF32 K/64 atomicAdd | 0.009 | 0.009 | 1.00 | 0.6064 | hypothesis sample | 10 | 0.486 |
| M2 cores K/3 parts | 0.012 | 0.012 | 1.00 | 0.81 | hypothesis sample | 0 | 0.465 |
| M2 cores K/3 atomicAdd | 0.012 | 0.012 | 1.00 | 0.81 | hypothesis sample | 0 | 0.465 |
| M2 cores per 32 then double | 0.032 | 0.032 | 1.00 | 2.071 | hypothesis sample | 0 | 0.465 |
| M2 cores, double products | 0.319 | 0.319 | 1.00 | 20.73 | hypothesis sample | 0 | 0.428 |
| M3 3xTF32 K/3 parts | 0.013 | 0.013 | 1.00 | 0.8162 | hypothesis sample | 0 | 0.955 |
| M3 3xTF32 per 32 then double | 0.031 | 0.031 | 1.00 | 2.019 | hypothesis sample | 0 | 0.503 |
| M1 fused | 0.131 | 0.131 | 1.00 | 8.525 | hypothesis sample | 0 | 6.02 |
| M1t fused, tables | 0.169 | 0.169 | 1.00 | 10.99 | hypothesis sample | 0 | 0.464 |

The whole, E + Q + L + P + X + F: M2 cores 0.07 ms (E 14 %); M3 3xTF32 0.07 ms (E 13 %); M3 TF32 0.08 ms (E 12 %); M1 fused + L + F 0.15 ms; M1t fused, tables + L + F 0.19 ms;

#### check: n=32 N=64 kb1.5 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 24.16 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.011 | 0.011 | 1.00 | 0.7227 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.891 | hypothesis sample |  |  |
| shells, owner walk | 0.022 | 0.022 | 1.00 | 17.05 | image sample |  |  |
| K1 whole | 0.031 | 0.031 | 1.00 | 2.019 | hypothesis sample | 45 | 0.905 |
| K2 whole | 0.031 | 0.031 | 1.00 | 2.017 | hypothesis sample | 0 | 0.615 |

#### check: n=32 N=64 kb1.5 c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.015 | 0.015 | 1.00 | 24.27 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.011 | 0.011 | 1.00 | 0.6895 | hypothesis sample |  |  |
| K2 samples, owner | 0.012 | 0.012 | 1.00 | 0.7788 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.35 | image sample |  |  |
| K1 whole | 0.031 | 0.031 | 1.00 | 2.023 | hypothesis sample | 12 | 0.392 |
| K2 whole | 0.032 | 0.032 | 1.00 | 2.056 | hypothesis sample | 0 | 0.392 |

#### check: n=32 N=64 kb2 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.009 | 0.009 | 1.00 | 0.9037 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 2.486 | row sample |  |  |
| L live lists | 0.015 | 0.015 | 1.00 | 24.53 | hypothesis |  |  |
| P power | 0.023 | 0.023 | 1.00 | 0.4467 | pair sample |  |  |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.2243 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 7.84 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.5782 | row sample |  |  |
| M2 cores 8x128 | 0.024 | 0.024 | 1.00 | 1.57 | hypothesis sample | 0 | 0.589 |
| M2 cores 8x128, Q p in scratch | 0.023 | 0.023 | 1.00 | 1.518 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 8x128 | 0.025 | 0.025 | 1.00 | 1.614 | hypothesis sample | 0 | 2.37 |
| M3 3xTF32 8x128, Q p in scratch | 0.022 | 0.022 | 1.00 | 1.412 | hypothesis sample | 0 | 2.37 |
| M3 TF32 8x128 | 0.018 | 0.018 | 1.00 | 1.188 | hypothesis sample | 0 | 670 |
| M3 TF32 8x128, Q p in scratch | 0.018 | 0.018 | 1.00 | 1.146 | hypothesis sample | 0 | 670 |
| M2 cores 32x128 | 0.037 | 0.037 | 1.00 | 2.405 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 32x128 | 0.040 | 0.040 | 1.00 | 2.613 | hypothesis sample | 0 | 2.37 |
| M3 TF32 32x128 | 0.035 | 0.035 | 1.00 | 2.28 | hypothesis sample | 0 | 670 |
| M2 cores 64x128 | 0.067 | 0.067 | 1.00 | 4.322 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 64x128 | 0.070 | 0.070 | 1.00 | 4.511 | hypothesis sample | 0 | 2.37 |
| M3 TF32 64x128 | 0.047 | 0.047 | 1.00 | 3.049 | hypothesis sample | 0 | 670 |
| M2 cores 128x64 | 0.086 | 0.086 | 1.00 | 5.605 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 128x64 | 0.073 | 0.073 | 1.00 | 4.741 | hypothesis sample | 0 | 2.37 |
| M3 TF32 128x64 | 0.055 | 0.055 | 1.00 | 3.601 | hypothesis sample | 0 | 670 |
| M2 cores 256x64 | 0.085 | 0.085 | 1.00 | 5.543 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 256x64 | 0.087 | 0.087 | 1.00 | 5.674 | hypothesis sample | 0 | 2.37 |
| M3 TF32 256x64 | 0.054 | 0.054 | 1.00 | 3.535 | hypothesis sample | 0 | 670 |
| M2 cores K/4 parts | 0.012 | 0.012 | 1.00 | 0.758 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 K/4 parts | 0.009 | 0.009 | 1.00 | 0.6147 | hypothesis sample | 0 | 0.836 |
| M2 cores K/4 atomicAdd | 0.013 | 0.013 | 1.00 | 0.8598 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 K/4 atomicAdd | 0.011 | 0.011 | 1.00 | 0.7352 | hypothesis sample | 0 | 0.836 |
| M2 cores K/16 parts | 0.008 | 0.008 | 1.00 | 0.4901 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 K/16 parts | 0.006 | 0.006 | 1.00 | 0.4216 | hypothesis sample | 0 | 0.589 |
| M2 cores K/16 atomicAdd | 0.009 | 0.009 | 1.00 | 0.5836 | hypothesis sample | 2 | 0.589 |
| M3 3xTF32 K/16 atomicAdd | 0.009 | 0.009 | 1.00 | 0.6085 | hypothesis sample | 5 | 0.589 |
| M2 cores K/64 parts | 0.008 | 0.008 | 1.00 | 0.4964 | hypothesis sample | 0 | 0.778 |
| M3 3xTF32 K/64 parts | 0.008 | 0.008 | 1.00 | 0.4922 | hypothesis sample | 0 | 0.778 |
| M2 cores K/64 atomicAdd | 0.009 | 0.009 | 1.00 | 0.6002 | hypothesis sample | 3 | 0.778 |
| M3 3xTF32 K/64 atomicAdd | 0.008 | 0.008 | 1.00 | 0.5441 | hypothesis sample | 11 | 0.589 |
| M2 cores K/3 parts | 0.012 | 0.012 | 1.00 | 0.7892 | hypothesis sample | 0 | 0.589 |
| M2 cores K/3 atomicAdd | 0.013 | 0.013 | 1.00 | 0.8681 | hypothesis sample | 0 | 0.589 |
| M2 cores per 32 then double | 0.029 | 0.029 | 1.00 | 1.886 | hypothesis sample | 0 | 0.589 |
| M2 cores, double products | 0.320 | 0.320 | 1.00 | 20.76 | hypothesis sample | 0 | 0.589 |
| M3 3xTF32 K/3 parts | 0.012 | 0.012 | 1.00 | 0.7871 | hypothesis sample | 0 | 1.03 |
| M3 3xTF32 per 32 then double | 0.032 | 0.032 | 1.00 | 2.075 | hypothesis sample | 0 | 0.589 |
| M1 fused | 0.151 | 0.151 | 1.00 | 9.79 | hypothesis sample | 0 | 3.93 |
| M1t fused, tables | 0.148 | 0.148 | 1.00 | 9.593 | hypothesis sample | 0 | 0.358 |

The whole, E + Q + L + P + X + F: M2 cores 0.07 ms (E 13 %); M3 3xTF32 0.07 ms (E 13 %); M3 TF32 0.08 ms (E 11 %); M1 fused + L + F 0.17 ms; M1t fused, tables + L + F 0.17 ms;

#### check: n=32 N=64 kb2 c64 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.015 | 0.015 | 1.00 | 24.32 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.010 | 0.010 | 1.00 | 0.6812 | hypothesis sample |  |  |
| K2 samples, owner | 0.013 | 0.013 | 1.00 | 0.8287 | hypothesis sample |  |  |
| shells, owner walk | 0.022 | 0.022 | 1.00 | 17.07 | image sample |  |  |
| K1 whole | 0.029 | 0.029 | 1.00 | 1.886 | hypothesis sample | 32 | 0.996 |
| K2 whole | 0.030 | 0.030 | 1.00 | 1.942 | hypothesis sample | 0 | 0.863 |

#### check: n=32 N=64 kb2 c64 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.019 | 0.019 | 1.00 | 32.27 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.014 | 0.014 | 1.00 | 0.8806 | hypothesis sample |  |  |
| K2 samples, owner | 0.014 | 0.014 | 1.00 | 0.8847 | hypothesis sample |  |  |
| shells, owner walk | 0.023 | 0.023 | 1.00 | 17.82 | image sample |  |  |
| K1 whole | 0.031 | 0.031 | 1.00 | 2.015 | hypothesis sample | 14 | 0.689 |
| K2 whole | 0.032 | 0.032 | 1.00 | 2.098 | hypothesis sample | 0 | 0.689 |

#### check: n=32 N=63 linear c64 I=2 R=140 T=37 (K = 428, live hypotheses = 10360)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.009 | 0.009 | 1.00 | 0.1495 | slice sample |  |  |
| E coarse | 0.008 | 0.008 | 1.00 | 0.134 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.485 | row sample |  |  |
| L live lists | 0.012 | 0.012 | 1.00 | 1.158 | hypothesis |  |  |
| P power | 0.026 | 0.026 | 1.00 | 0.2187 | pair sample |  |  |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.06424 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 0.4015 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.1334 | row sample |  |  |
| M2 cores 8x128 | 0.028 | 0.028 | 1.00 | 0.006329 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 8x128 | 0.027 | 0.027 | 1.00 | 0.006077 | hypothesis sample | 0 | 3.74 |
| M3 TF32 8x128 | 0.028 | 0.028 | 1.00 | 0.006315 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 32x128 | 0.049 | 0.049 | 1.00 | 0.01105 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 32x128 | 0.051 | 0.051 | 1.00 | 0.01145 | hypothesis sample | 0 | 3.74 |
| M3 TF32 32x128 | 0.048 | 0.048 | 1.00 | 0.0109 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 64x128 | 0.081 | 0.081 | 1.00 | 0.01836 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 64x128 | 0.084 | 0.084 | 1.00 | 0.01901 | hypothesis sample | 0 | 3.74 |
| M3 TF32 64x128 | 0.063 | 0.063 | 1.00 | 0.01421 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 128x64 | 0.095 | 0.095 | 1.00 | 0.02133 | hypothesis sample | 0 | 1.73 |
| M2 cores 128x64, Q p in scratch | 0.096 | 0.096 | 1.00 | 0.0216 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 128x64 | 0.082 | 0.082 | 1.00 | 0.01853 | hypothesis sample | 0 | 3.74 |
| M3 3xTF32 128x64, Q p in scratch | 0.084 | 0.084 | 1.00 | 0.01884 | hypothesis sample | 0 | 3.74 |
| M3 TF32 128x64 | 0.065 | 0.065 | 1.00 | 0.01463 | hypothesis sample | 0 | 1.3e+03 |
| M3 TF32 128x64, Q p in scratch | 0.065 | 0.065 | 1.00 | 0.01468 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores 256x64 | 0.093 | 0.093 | 1.00 | 0.02086 | hypothesis sample | 0 | 1.73 |
| M3 3xTF32 256x64 | 0.088 | 0.088 | 1.00 | 0.01976 | hypothesis sample | 0 | 3.74 |
| M3 TF32 256x64 | 0.066 | 0.066 | 1.00 | 0.01485 | hypothesis sample | 0 | 1.3e+03 |
| M2 cores K/4 parts | 0.032 | 0.032 | 1.00 | 0.007289 | hypothesis sample | 0 | 0.617 |
| M3 3xTF32 K/4 parts | 0.034 | 0.034 | 1.00 | 0.007686 | hypothesis sample | 0 | 1.02 |
| M2 cores K/4 atomicAdd | 0.037 | 0.037 | 1.00 | 0.008292 | hypothesis sample | 78 | 0.617 |
| M3 3xTF32 K/4 atomicAdd | 0.037 | 0.037 | 1.00 | 0.008393 | hypothesis sample | 72 | 1.02 |
| M2 cores K/16 parts | 0.019 | 0.019 | 1.00 | 0.004229 | hypothesis sample | 0 | 0.507 |
| M3 3xTF32 K/16 parts | 0.021 | 0.021 | 1.00 | 0.004698 | hypothesis sample | 0 | 0.645 |
| M2 cores K/16 atomicAdd | 0.021 | 0.021 | 1.00 | 0.004698 | hypothesis sample | 2772 | 0.507 |
| M3 3xTF32 K/16 atomicAdd | 0.024 | 0.024 | 1.00 | 0.005391 | hypothesis sample | 2239 | 0.765 |
| M2 cores K/64 parts | 0.021 | 0.021 | 1.00 | 0.004698 | hypothesis sample | 0 | 0.545 |
| M3 3xTF32 K/64 parts | 0.031 | 0.031 | 1.00 | 0.006892 | hypothesis sample | 0 | 0.497 |
| M2 cores K/64 atomicAdd | 0.023 | 0.023 | 1.00 | 0.00516 | hypothesis sample | 3437 | 0.529 |
| M3 3xTF32 K/64 atomicAdd | 0.033 | 0.033 | 1.00 | 0.007448 | hypothesis sample | 2754 | 0.617 |
| M2 cores K/3 parts | 0.040 | 0.040 | 1.00 | 0.009079 | hypothesis sample | 0 | 0.731 |
| M2 cores K/3 atomicAdd | 0.041 | 0.041 | 1.00 | 0.009317 | hypothesis sample | 0 | 0.731 |
| M2 cores per 32 then double | 0.150 | 0.150 | 1.00 | 0.03378 | hypothesis sample | 0 | 0.534 |
| M2 cores, double products | 1.727 | 1.727 | 1.00 | 0.3894 | hypothesis sample | 0 | 0.415 |
| M3 3xTF32 K/3 parts | 0.041 | 0.041 | 1.00 | 0.009201 | hypothesis sample | 0 | 1.3 |
| M3 3xTF32 per 32 then double | 0.206 | 0.206 | 1.00 | 0.04648 | hypothesis sample | 0 | 0.532 |
| M1 fused | 0.111 | 0.111 | 1.00 | 0.02501 | hypothesis sample | 0 | 22 |
| M1t fused, tables | 0.102 | 0.102 | 1.00 | 0.02291 | hypothesis sample | 0 | 0.654 |
| M1 fused, coarse | 0.109 | 0.109 | 1.00 | 0.02455 | hypothesis sample | 0 | 1.08e+04 |

The whole, E + Q + L + P + X + F: M2 cores 0.08 ms (E 11 %); M3 3xTF32 0.08 ms (E 11 %); M3 TF32 0.09 ms (E 10 %); with E coarse and M3 3xTF32 0.08 ms (E 10 %); M1 fused + L + F 0.13 ms; M1t fused, tables + L + F 0.12 ms;

#### check: n=32 N=63 linear c64 I=2 R=140 T=37 mask=fine (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 1.368 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.014 | 0.014 | 1.00 | 0.1548 | hypothesis sample |  |  |
| K2 samples, owner | 0.020 | 0.020 | 1.00 | 0.2166 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 24.34 | image sample |  |  |
| K1 whole | 0.031 | 0.031 | 1.00 | 0.3368 | hypothesis sample | 6 | 0.742 |
| K2 whole | 0.036 | 0.036 | 1.00 | 0.3906 | hypothesis sample | 0 | 0.67 |

#### check: n=32 N=63 linear c64 I=2 R=140 T=37 mask=fine one-pair (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 1.316 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.013 | 0.013 | 1.00 | 0.1415 | hypothesis sample |  |  |
| K2 samples, owner | 0.020 | 0.020 | 1.00 | 0.217 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 23.29 | image sample |  |  |
| K1 whole | 0.032 | 0.032 | 1.00 | 0.3448 | hypothesis sample | 6 | 0.711 |
| K2 whole | 0.037 | 0.037 | 1.00 | 0.4046 | hypothesis sample | 0 | 0.395 |

#### check: n=33 N=66 linear c64 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.005 | 0.005 | 1.00 | 4.057 | slice sample |  |  |
| E coarse | 0.005 | 0.005 | 1.00 | 4.009 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 0.0989 | row sample |  |  |
| L live lists | 0.013 | 0.013 | 1.00 | 0.64 | hypothesis |  |  |
| P power | 0.020 | 0.020 | 1.00 | 0.3165 | pair sample |  |  |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.1173 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 0.2453 | hypothesis |  |  |
| Q p into scratch | 0.005 | 0.005 | 1.00 | 0.04081 | row sample |  |  |
| M2 cores 8x128 | 0.024 | 0.024 | 1.00 | 0.2256 | hypothesis sample | 0 | 1.12 |
| M3 3xTF32 8x128 | 0.024 | 0.024 | 1.00 | 0.225 | hypothesis sample | 0 | 3.35 |
| M3 TF32 8x128 | 0.018 | 0.018 | 1.00 | 0.1666 | hypothesis sample | 0 | 763 |
| M2 cores 32x128 | 0.038 | 0.038 | 1.00 | 0.36 | hypothesis sample | 0 | 1.12 |
| M3 3xTF32 32x128 | 0.041 | 0.041 | 1.00 | 0.3823 | hypothesis sample | 0 | 3.35 |
| M3 TF32 32x128 | 0.036 | 0.036 | 1.00 | 0.3354 | hypothesis sample | 0 | 763 |
| M2 cores 64x128 | 0.072 | 0.072 | 1.00 | 0.6726 | hypothesis sample | 0 | 1.12 |
| M3 3xTF32 64x128 | 0.072 | 0.072 | 1.00 | 0.6759 | hypothesis sample | 0 | 3.35 |
| M3 TF32 64x128 | 0.050 | 0.050 | 1.00 | 0.4704 | hypothesis sample | 0 | 763 |
| M2 cores 128x64 | 0.096 | 0.096 | 1.00 | 0.8982 | hypothesis sample | 0 | 1.12 |
| M2 cores 128x64, Q p in scratch | 0.093 | 0.093 | 1.00 | 0.8786 | hypothesis sample | 0 | 1.18 |
| M3 3xTF32 128x64 | 0.081 | 0.081 | 1.00 | 0.7631 | hypothesis sample | 0 | 3.35 |
| M3 3xTF32 128x64, Q p in scratch | 0.081 | 0.081 | 1.00 | 0.7625 | hypothesis sample | 0 | 3.35 |
| M3 TF32 128x64 | 0.061 | 0.061 | 1.00 | 0.5703 | hypothesis sample | 0 | 763 |
| M3 TF32 128x64, Q p in scratch | 0.061 | 0.061 | 1.00 | 0.5703 | hypothesis sample | 0 | 763 |
| M2 cores 256x64 | 0.104 | 0.104 | 1.00 | 0.9746 | hypothesis sample | 0 | 1.12 |
| M3 3xTF32 256x64 | 0.114 | 0.114 | 1.00 | 1.071 | hypothesis sample | 0 | 3.35 |
| M3 TF32 256x64 | 0.068 | 0.068 | 1.00 | 0.6437 | hypothesis sample | 0 | 763 |
| M2 cores K/4 parts | 0.031 | 0.031 | 1.00 | 0.2918 | hypothesis sample | 0 | 0.603 |
| M3 3xTF32 K/4 parts | 0.032 | 0.032 | 1.00 | 0.3014 | hypothesis sample | 0 | 0.71 |
| M2 cores K/4 atomicAdd | 0.035 | 0.035 | 1.00 | 0.3306 | hypothesis sample | 0 | 0.662 |
| M3 3xTF32 K/4 atomicAdd | 0.033 | 0.033 | 1.00 | 0.3068 | hypothesis sample | 24 | 0.733 |
| M2 cores K/16 parts | 0.017 | 0.017 | 1.00 | 0.1621 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 K/16 parts | 0.022 | 0.022 | 1.00 | 0.2063 | hypothesis sample | 0 | 0.397 |
| M2 cores K/16 atomicAdd | 0.021 | 0.021 | 1.00 | 0.1964 | hypothesis sample | 42 | 0.436 |
| M3 3xTF32 K/16 atomicAdd | 0.025 | 0.025 | 1.00 | 0.2346 | hypothesis sample | 51 | 0.453 |
| M2 cores K/64 parts | 0.014 | 0.014 | 1.00 | 0.1287 | hypothesis sample | 0 | 0.436 |
| M3 3xTF32 K/64 parts | 0.020 | 0.020 | 1.00 | 0.1859 | hypothesis sample | 0 | 0.424 |
| M2 cores K/64 atomicAdd | 0.016 | 0.016 | 1.00 | 0.1522 | hypothesis sample | 118 | 0.436 |
| M3 3xTF32 K/64 atomicAdd | 0.022 | 0.022 | 1.00 | 0.2066 | hypothesis sample | 106 | 0.436 |
| M2 cores K/3 parts | 0.040 | 0.040 | 1.00 | 0.3787 | hypothesis sample | 0 | 0.595 |
| M2 cores K/3 atomicAdd | 0.044 | 0.044 | 1.00 | 0.4172 | hypothesis sample | 0 | 0.595 |
| M2 cores per 32 then double | 0.153 | 0.153 | 1.00 | 1.438 | hypothesis sample | 0 | 0.465 |
| M2 cores, double products | 1.775 | 1.775 | 1.00 | 16.68 | hypothesis sample | 0 | 0.377 |
| M3 3xTF32 K/3 parts | 0.039 | 0.039 | 1.00 | 0.3646 | hypothesis sample | 0 | 0.952 |
| M3 3xTF32 per 32 then double | 0.212 | 0.212 | 1.00 | 1.997 | hypothesis sample | 0 | 0.397 |
| M1 fused | 0.116 | 0.116 | 1.00 | 1.092 | hypothesis sample | 0 | 43.7 |
| M1t fused, tables | 0.112 | 0.112 | 1.00 | 1.053 | hypothesis sample | 0 | 1.45 |
| M1 fused, coarse | 0.116 | 0.116 | 1.00 | 1.091 | hypothesis sample | 0 | 8.44e+03 |

The whole, E + Q + L + P + X + F: M2 cores 0.06 ms (E 8 %); M3 3xTF32 0.07 ms (E 8 %); M3 TF32 0.07 ms (E 8 %); with E coarse and M3 3xTF32 0.07 ms (E 8 %); M1 fused + L + F 0.13 ms; M1t fused, tables + L + F 0.13 ms;

#### check: n=33 N=66 linear c64 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 0.672 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.027 | 0.027 | 1.00 | 0.256 | hypothesis sample |  |  |
| K2 samples, owner | 0.029 | 0.029 | 1.00 | 0.2713 | hypothesis sample |  |  |
| shells, segments | 0.010 | 0.010 | 1.00 | 10.7 | image sample |  |  |
| K1 whole | 0.035 | 0.035 | 1.00 | 0.3291 | hypothesis sample | 0 | 1.47 |
| K2 whole | 0.035 | 0.035 | 1.00 | 0.3309 | hypothesis sample | 0 | 1.3 |
| K3 whole | 0.578 | 0.578 | 1.00 | 5.431 | hypothesis sample | 0 | 1.3 |

#### check: n=33 N=66 linear c64 I=2 R=70 T=150 mask=fine one-pair by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 0.6507 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.026 | 0.026 | 1.00 | 0.2491 | hypothesis sample |  |  |
| K2 samples, owner | 0.029 | 0.029 | 1.00 | 0.2719 | hypothesis sample |  |  |
| shells, segments | 0.014 | 0.014 | 1.00 | 15.25 | image sample |  |  |
| K1 whole | 0.041 | 0.041 | 1.00 | 0.3862 | hypothesis sample | 0 | 1.41 |
| K2 whole | 0.039 | 0.039 | 1.00 | 0.3691 | hypothesis sample | 0 | 1.11 |
| K3 whole | 0.578 | 0.578 | 1.00 | 5.433 | hypothesis sample | 0 | 1.11 |

#### check: n=32 N=64 linear c64 I=5 R=33 T=9 shell<=10 zero-shell by-shell (K = 185, live hypotheses = 1485)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.006 | 0.006 | 1.00 | 1.038 | slice sample |  |  |
| E coarse | 0.005 | 0.005 | 1.00 | 0.8701 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.632 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 6.917 | hypothesis |  |  |
| P power | 0.012 | 0.012 | 1.00 | 0.4005 | pair sample |  |  |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.5371 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 3.232 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.5035 | row sample |  |  |
| M2 cores 8x128 | 0.016 | 0.016 | 1.00 | 0.05801 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 8x128 | 0.015 | 0.015 | 1.00 | 0.05358 | hypothesis sample | 0 | 2.18 |
| M3 TF32 8x128 | 0.015 | 0.015 | 1.00 | 0.05288 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 32x128 | 0.022 | 0.022 | 1.00 | 0.07921 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 32x128 | 0.025 | 0.025 | 1.00 | 0.09062 | hypothesis sample | 0 | 2.18 |
| M3 TF32 32x128 | 0.022 | 0.022 | 1.00 | 0.07979 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 64x128 | 0.038 | 0.038 | 1.00 | 0.139 | hypothesis sample | 0 | 1.59 |
| M2 cores 64x128, Q p in scratch | 0.038 | 0.038 | 1.00 | 0.1388 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 64x128 | 0.042 | 0.042 | 1.00 | 0.1538 | hypothesis sample | 0 | 2.18 |
| M3 3xTF32 64x128, Q p in scratch | 0.040 | 0.040 | 1.00 | 0.1464 | hypothesis sample | 0 | 2.18 |
| M3 TF32 64x128 | 0.033 | 0.033 | 1.00 | 0.1203 | hypothesis sample | 0 | 1.37e+03 |
| M3 TF32 64x128, Q p in scratch | 0.032 | 0.032 | 1.00 | 0.115 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 128x64 | 0.046 | 0.046 | 1.00 | 0.1688 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 128x64 | 0.044 | 0.044 | 1.00 | 0.1611 | hypothesis sample | 0 | 2.18 |
| M3 TF32 128x64 | 0.036 | 0.036 | 1.00 | 0.1317 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores 256x64 | 0.045 | 0.045 | 1.00 | 0.1634 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 256x64 | 0.048 | 0.048 | 1.00 | 0.1761 | hypothesis sample | 0 | 2.18 |
| M3 TF32 256x64 | 0.035 | 0.035 | 1.00 | 0.1261 | hypothesis sample | 0 | 1.37e+03 |
| M2 cores K/4 parts | 0.018 | 0.018 | 1.00 | 0.06465 | hypothesis sample | 0 | 0.838 |
| M3 3xTF32 K/4 parts | 0.023 | 0.023 | 1.00 | 0.08328 | hypothesis sample | 0 | 0.793 |
| M2 cores K/4 atomicAdd | 0.024 | 0.024 | 1.00 | 0.08701 | hypothesis sample | 68 | 0.838 |
| M3 3xTF32 K/4 atomicAdd | 0.025 | 0.025 | 1.00 | 0.09062 | hypothesis sample | 191 | 0.73 |
| M2 cores K/16 parts | 0.014 | 0.014 | 1.00 | 0.04962 | hypothesis sample | 0 | 0.628 |
| M3 3xTF32 K/16 parts | 0.020 | 0.020 | 1.00 | 0.07222 | hypothesis sample | 0 | 0.662 |
| M2 cores K/16 atomicAdd | 0.017 | 0.017 | 1.00 | 0.06104 | hypothesis sample | 374 | 0.628 |
| M3 3xTF32 K/16 atomicAdd | 0.020 | 0.020 | 1.00 | 0.07396 | hypothesis sample | 361 | 0.662 |
| M2 cores K/64 parts | 0.011 | 0.011 | 1.00 | 0.04112 | hypothesis sample | 0 | 0.628 |
| M3 3xTF32 K/64 parts | 0.016 | 0.016 | 1.00 | 0.05906 | hypothesis sample | 0 | 0.662 |
| M2 cores K/64 atomicAdd | 0.015 | 0.015 | 1.00 | 0.05311 | hypothesis sample | 380 | 0.698 |
| M3 3xTF32 K/64 atomicAdd | 0.019 | 0.019 | 1.00 | 0.06826 | hypothesis sample | 321 | 0.662 |
| M2 cores K/3 parts | 0.021 | 0.021 | 1.00 | 0.0756 | hypothesis sample | 0 | 0.939 |
| M2 cores K/3 atomicAdd | 0.024 | 0.024 | 1.00 | 0.08899 | hypothesis sample | 74 | 0.939 |
| M2 cores per 32 then double | 0.074 | 0.074 | 1.00 | 0.2694 | hypothesis sample | 0 | 0.742 |
| M2 cores, double products | 0.776 | 0.776 | 1.00 | 2.826 | hypothesis sample | 0 | 0.575 |
| M3 3xTF32 K/3 parts | 0.024 | 0.024 | 1.00 | 0.08887 | hypothesis sample | 0 | 0.912 |
| M3 3xTF32 per 32 then double | 0.105 | 0.105 | 1.00 | 0.381 | hypothesis sample | 0 | 0.773 |
| M1 fused | 0.052 | 0.052 | 1.00 | 0.1879 | hypothesis sample | 0 | 8.98 |
| M1t fused, tables | 0.048 | 0.048 | 1.00 | 0.1747 | hypothesis sample | 0 | 0.418 |
| M1 fused, coarse | 0.053 | 0.053 | 1.00 | 0.1916 | hypothesis sample | 0 | 1.51e+04 |

The whole, E + Q + L + P + X + F: M2 cores 0.05 ms (E 12 %); M3 3xTF32 0.06 ms (E 11 %); M3 TF32 0.05 ms (E 12 %); with E coarse and M3 3xTF32 0.05 ms (E 10 %); M1 fused + L + F 0.07 ms; M1t fused, tables + L + F 0.06 ms;

#### check: n=32 N=64 linear c64 I=5 R=33 T=9 shell<=10 mask=fine zero-shell by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 8.382 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.008 | 0.008 | 1.00 | 1.277 | hypothesis sample |  |  |
| K2 samples, owner | 0.008 | 0.008 | 1.00 | 1.221 | hypothesis sample |  |  |
| shells, segments | 0.008 | 0.008 | 1.00 | 8.199 | image sample |  |  |
| K1 whole | 0.015 | 0.015 | 1.00 | 2.32 | hypothesis sample | 1 | 0.831 |
| K2 whole | 0.011 | 0.011 | 1.00 | 1.704 | hypothesis sample | 0 | 0.831 |
| K3 whole | 0.038 | 0.038 | 1.00 | 6.11 | hypothesis sample | 0 | 0.831 |

#### check: n=32 N=64 linear c64 I=5 R=33 T=9 shell<=10 mask=fine zero-shell one-pair by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 9.158 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.008 | 0.008 | 1.00 | 1.297 | hypothesis sample |  |  |
| K2 samples, owner | 0.007 | 0.007 | 1.00 | 1.165 | hypothesis sample |  |  |
| shells, segments | 0.019 | 0.019 | 1.00 | 20.51 | image sample |  |  |
| K1 whole | 0.033 | 0.033 | 1.00 | 5.215 | hypothesis sample | 0 | 0.354 |
| K2 whole | 0.021 | 0.021 | 1.00 | 3.327 | hypothesis sample | 0 | 0.354 |
| K3 whole | 0.039 | 0.039 | 1.00 | 6.252 | hypothesis sample | 0 | 0.354 |

#### check: n=32 N=64 kb1.5 c64 I=5 R=33 T=1 shell<=10 own-lists zero-shell (K = 185, live hypotheses = 165)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.007 | 0.007 | 1.00 | 1.2 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 6.112 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 68.27 | hypothesis |  |  |
| P power | 0.012 | 0.012 | 1.00 | 0.3826 | pair sample |  |  |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.5735 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 30.25 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 4.636 | row sample |  |  |
| M2 cores 8x128 | 0.014 | 0.014 | 1.00 | 0.4581 | hypothesis sample | 0 | 1.19 |
| M2 cores 8x128, Q p in scratch | 0.014 | 0.014 | 1.00 | 0.4487 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 8x128 | 0.014 | 0.014 | 1.00 | 0.4518 | hypothesis sample | 0 | 2.08 |
| M3 3xTF32 8x128, Q p in scratch | 0.014 | 0.014 | 1.00 | 0.4508 | hypothesis sample | 0 | 2.08 |
| M3 TF32 8x128 | 0.013 | 0.013 | 1.00 | 0.4172 | hypothesis sample | 0 | 1.05e+03 |
| M3 TF32 8x128, Q p in scratch | 0.014 | 0.014 | 1.00 | 0.4529 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 32x128 | 0.022 | 0.022 | 1.00 | 0.7202 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 32x128 | 0.024 | 0.024 | 1.00 | 0.7862 | hypothesis sample | 0 | 2.08 |
| M3 TF32 32x128 | 0.021 | 0.021 | 1.00 | 0.6825 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 64x128 | 0.036 | 0.036 | 1.00 | 1.188 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 64x128 | 0.040 | 0.040 | 1.00 | 1.32 | hypothesis sample | 0 | 2.08 |
| M3 TF32 64x128 | 0.030 | 0.030 | 1.00 | 0.9865 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 128x64 | 0.044 | 0.044 | 1.00 | 1.456 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 128x64 | 0.042 | 0.042 | 1.00 | 1.388 | hypothesis sample | 0 | 2.08 |
| M3 TF32 128x64 | 0.034 | 0.034 | 1.00 | 1.121 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores 256x64 | 0.044 | 0.044 | 1.00 | 1.456 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 256x64 | 0.048 | 0.048 | 1.00 | 1.588 | hypothesis sample | 0 | 2.08 |
| M3 TF32 256x64 | 0.034 | 0.034 | 1.00 | 1.121 | hypothesis sample | 0 | 1.05e+03 |
| M2 cores K/4 parts | 0.007 | 0.007 | 1.00 | 0.2453 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 K/4 parts | 0.008 | 0.008 | 1.00 | 0.2505 | hypothesis sample | 0 | 1.19 |
| M2 cores K/4 atomicAdd | 0.009 | 0.009 | 1.00 | 0.3082 | hypothesis sample | 3 | 1.19 |
| M3 3xTF32 K/4 atomicAdd | 0.009 | 0.009 | 1.00 | 0.3061 | hypothesis sample | 0 | 1.19 |
| M2 cores K/16 parts | 0.006 | 0.006 | 1.00 | 0.1803 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 K/16 parts | 0.008 | 0.008 | 1.00 | 0.2516 | hypothesis sample | 0 | 0.93 |
| M2 cores K/16 atomicAdd | 0.009 | 0.009 | 1.00 | 0.2946 | hypothesis sample | 14 | 0.969 |
| M3 3xTF32 K/16 atomicAdd | 0.008 | 0.008 | 1.00 | 0.2778 | hypothesis sample | 16 | 0.93 |
| M2 cores K/64 parts | 0.007 | 0.007 | 1.00 | 0.2149 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 K/64 parts | 0.008 | 0.008 | 1.00 | 0.2495 | hypothesis sample | 0 | 0.93 |
| M2 cores K/64 atomicAdd | 0.009 | 0.009 | 1.00 | 0.2988 | hypothesis sample | 17 | 0.969 |
| M3 3xTF32 K/64 atomicAdd | 0.009 | 0.009 | 1.00 | 0.3103 | hypothesis sample | 28 | 0.93 |
| M2 cores K/3 parts | 0.009 | 0.009 | 1.00 | 0.281 | hypothesis sample | 0 | 0.969 |
| M2 cores K/3 atomicAdd | 0.010 | 0.010 | 1.00 | 0.3418 | hypothesis sample | 3 | 0.969 |
| M2 cores per 32 then double | 0.017 | 0.017 | 1.00 | 0.5514 | hypothesis sample | 0 | 1.19 |
| M2 cores, double products | 0.145 | 0.145 | 1.00 | 4.745 | hypothesis sample | 0 | 0.969 |
| M3 3xTF32 K/3 parts | 0.009 | 0.009 | 1.00 | 0.3072 | hypothesis sample | 0 | 1.19 |
| M3 3xTF32 per 32 then double | 0.018 | 0.018 | 1.00 | 0.5839 | hypothesis sample | 0 | 0.969 |
| M1 fused | 0.158 | 0.158 | 1.00 | 5.181 | hypothesis sample | 0 | 4 |
| M1t fused, tables | 0.179 | 0.179 | 1.00 | 5.851 | hypothesis sample | 0 | 0.698 |

The whole, E + Q + L + P + X + F: M2 cores 0.05 ms (E 15 %); M3 3xTF32 0.05 ms (E 15 %); M3 TF32 0.05 ms (E 13 %); M1 fused + L + F 0.17 ms; M1t fused, tables + L + F 0.19 ms;

#### check: n=32 N=64 kb1.5 c64 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 82.23 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.009 | 0.009 | 1.00 | 12.19 | hypothesis sample |  |  |
| K2 samples, owner | 0.005 | 0.005 | 1.00 | 7.351 | hypothesis sample |  |  |
| shells, owner walk | 0.019 | 0.019 | 1.00 | 20.34 | image sample |  |  |
| K1 whole | 0.026 | 0.026 | 1.00 | 34.85 | hypothesis sample | 6 | 1.02 |
| K2 whole | 0.023 | 0.023 | 1.00 | 30.92 | hypothesis sample | 0 | 1.02 |

#### check: n=32 N=64 kb1.5 c64 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell one-pair (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 82.81 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.008 | 0.008 | 1.00 | 11.16 | hypothesis sample |  |  |
| K2 samples, owner | 0.006 | 0.006 | 1.00 | 7.438 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 22.66 | image sample |  |  |
| K1 whole | 0.026 | 0.026 | 1.00 | 34.9 | hypothesis sample | 3 | 0.549 |
| K2 whole | 0.024 | 0.024 | 1.00 | 32.22 | hypothesis sample | 0 | 0.549 |

#### check: n=32 N=64 box c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.011 | 0.011 | 1.00 | 1.073 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 2.766 | row sample |  |  |
| L live lists | 0.016 | 0.016 | 1.00 | 26.19 | hypothesis |  |  |
| P power | 0.121 | 0.121 | 1.00 | 2.36 | pair sample |  |  |
| M0 floor | 0.007 | 0.007 | 1.00 | 0.3547 | row sample |  |  |
| F fold | 0.007 | 0.007 | 1.00 | 11.04 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.6829 | row sample |  |  |
| M2 cores 32x64 | 0.368 | 0.368 | 1.00 | 23.88 | hypothesis sample | 0 | 0.906 |
| M2 cores 32x64, Q p in scratch | 0.366 | 0.366 | 1.00 | 23.74 | hypothesis sample | 0 | 0.99 |
| M3d FP64 MMA 32x64 | 0.395 | 0.395 | 1.00 | 25.66 | hypothesis sample | 0 | 0.906 |
| M2 cores K/4 parts | 0.100 | 0.100 | 1.00 | 6.459 | hypothesis sample | 0 | 1.05 |
| M2 cores K/4 atomicAdd | 0.103 | 0.103 | 1.00 | 6.671 | hypothesis sample | 0 | 1.05 |
| M2 cores K/16 parts | 0.033 | 0.033 | 1.00 | 2.129 | hypothesis sample | 0 | 1.05 |
| M2 cores K/16 atomicAdd | 0.037 | 0.037 | 1.00 | 2.415 | hypothesis sample | 2 | 1.05 |
| M2 cores K/64 parts | 0.026 | 0.026 | 1.00 | 1.682 | hypothesis sample | 0 | 0.785 |
| M2 cores K/64 atomicAdd | 0.029 | 0.029 | 1.00 | 1.884 | hypothesis sample | 12 | 0.866 |
| M2 cores K/3 parts | 0.126 | 0.126 | 1.00 | 8.201 | hypothesis sample | 0 | 0.99 |
| M2 cores K/3 atomicAdd | 0.129 | 0.129 | 1.00 | 8.393 | hypothesis sample | 0 | 0.99 |
| M1 fused | 0.259 | 0.259 | 1.00 | 16.81 | hypothesis sample | 0 | 4.54 |
| M1t fused, tables | 0.227 | 0.227 | 1.00 | 14.71 | hypothesis sample | 0 | 1.05 |

The whole, E + Q + L + P + X + F: M2 cores 0.19 ms (E 6 %); M3d FP64 MMA 0.56 ms (E 2 %); M1 fused + L + F 0.28 ms; M1t fused, tables + L + F 0.25 ms;

#### check: n=32 N=64 box c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 22.67 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.014 | 0.014 | 1.00 | 0.9221 | hypothesis sample |  |  |
| K2 samples, owner | 0.021 | 0.021 | 1.00 | 1.354 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.22 | image sample |  |  |
| K1 whole | 0.032 | 0.032 | 1.00 | 2.064 | hypothesis sample | 41 | 6.08 |
| K2 whole | 0.039 | 0.039 | 1.00 | 2.517 | hypothesis sample | 0 | 6.08 |

#### check: n=32 N=64 box c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 22.13 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.014 | 0.014 | 1.00 | 0.92 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.452 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.25 | image sample |  |  |
| K1 whole | 0.039 | 0.039 | 1.00 | 2.54 | hypothesis sample | 16 | 10.3 |
| K2 whole | 0.038 | 0.038 | 1.00 | 2.496 | hypothesis sample | 0 | 10.3 |

#### check: n=32 N=64 linear c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.012 | 0.012 | 1.00 | 1.232 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 2.019 | row sample |  |  |
| L live lists | 0.013 | 0.013 | 1.00 | 22.24 | hypothesis |  |  |
| P power | 0.120 | 0.120 | 1.00 | 2.343 | pair sample |  |  |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.3008 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 8.907 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.6131 | row sample |  |  |
| M2 cores 32x64 | 0.367 | 0.367 | 1.00 | 23.84 | hypothesis sample | 0 | 1 |
| M2 cores 32x64, Q p in scratch | 0.366 | 0.366 | 1.00 | 23.75 | hypothesis sample | 0 | 1 |
| M3d FP64 MMA 32x64 | 0.393 | 0.393 | 1.00 | 25.52 | hypothesis sample | 0 | 1 |
| M2 cores K/4 parts | 0.099 | 0.099 | 1.00 | 6.438 | hypothesis sample | 0 | 0.831 |
| M2 cores K/4 atomicAdd | 0.102 | 0.102 | 1.00 | 6.64 | hypothesis sample | 2 | 0.831 |
| M2 cores K/16 parts | 0.032 | 0.032 | 1.00 | 2.083 | hypothesis sample | 0 | 0.692 |
| M2 cores K/16 atomicAdd | 0.036 | 0.036 | 1.00 | 2.349 | hypothesis sample | 5 | 0.831 |
| M2 cores K/64 parts | 0.027 | 0.027 | 1.00 | 1.755 | hypothesis sample | 0 | 0.692 |
| M2 cores K/64 atomicAdd | 0.029 | 0.029 | 1.00 | 1.892 | hypothesis sample | 20 | 0.692 |
| M2 cores K/3 parts | 0.126 | 0.126 | 1.00 | 8.204 | hypothesis sample | 0 | 0.692 |
| M2 cores K/3 atomicAdd | 0.129 | 0.129 | 1.00 | 8.401 | hypothesis sample | 0 | 0.692 |
| M1 fused | 0.330 | 0.330 | 1.00 | 21.39 | hypothesis sample | 0 | 11.5 |
| M1t fused, tables | 0.290 | 0.290 | 1.00 | 18.83 | hypothesis sample | 0 | 0.692 |

The whole, E + Q + L + P + X + F: M2 cores 0.19 ms (E 7 %); M3d FP64 MMA 0.55 ms (E 2 %); M1 fused + L + F 0.35 ms; M1t fused, tables + L + F 0.31 ms;

#### check: n=32 N=64 linear c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 22.77 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.014 | 0.014 | 1.00 | 0.92 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.425 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.27 | image sample |  |  |
| K1 whole | 0.032 | 0.032 | 1.00 | 2.087 | hypothesis sample | 38 | 4.86 |
| K2 whole | 0.037 | 0.037 | 1.00 | 2.417 | hypothesis sample | 0 | 4.86 |

#### check: n=32 N=64 linear c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 22.56 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.014 | 0.014 | 1.00 | 0.9221 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.427 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.25 | image sample |  |  |
| K1 whole | 0.032 | 0.032 | 1.00 | 2.091 | hypothesis sample | 16 | 8.78 |
| K2 whole | 0.039 | 0.039 | 1.00 | 2.552 | hypothesis sample | 0 | 8.78 |

#### check: n=32 N=64 kb1.5 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.020 | 0.020 | 1.00 | 2.035 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 2.355 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 22.88 | hypothesis |  |  |
| P power | 0.122 | 0.122 | 1.00 | 2.379 | pair sample |  |  |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.3043 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.00 | 12.8 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.6131 | row sample |  |  |
| M2 cores 32x64 | 0.368 | 0.368 | 1.00 | 23.87 | hypothesis sample | 0 | 1.2 |
| M2 cores 32x64, Q p in scratch | 0.368 | 0.368 | 1.00 | 23.88 | hypothesis sample | 0 | 1.2 |
| M3d FP64 MMA 32x64 | 0.393 | 0.393 | 1.00 | 25.54 | hypothesis sample | 0 | 1.2 |
| M2 cores K/4 parts | 0.101 | 0.101 | 1.00 | 6.525 | hypothesis sample | 0 | 1.2 |
| M2 cores K/4 atomicAdd | 0.105 | 0.105 | 1.00 | 6.806 | hypothesis sample | 1 | 1.2 |
| M2 cores K/16 parts | 0.032 | 0.032 | 1.00 | 2.085 | hypothesis sample | 0 | 1.2 |
| M2 cores K/16 atomicAdd | 0.037 | 0.037 | 1.00 | 2.417 | hypothesis sample | 3 | 1.2 |
| M2 cores K/64 parts | 0.025 | 0.025 | 1.00 | 1.62 | hypothesis sample | 0 | 1.2 |
| M2 cores K/64 atomicAdd | 0.029 | 0.029 | 1.00 | 1.886 | hypothesis sample | 12 | 1.2 |
| M2 cores K/3 parts | 0.127 | 0.127 | 1.00 | 8.262 | hypothesis sample | 0 | 1.2 |
| M2 cores K/3 atomicAdd | 0.129 | 0.129 | 1.00 | 8.403 | hypothesis sample | 0 | 1.2 |
| M1 fused | 0.604 | 0.604 | 1.00 | 39.17 | hypothesis sample | 0 | 5.05 |
| M1t fused, tables | 0.553 | 0.553 | 1.00 | 35.88 | hypothesis sample | 0 | 1.32 |

The whole, E + Q + L + P + X + F: M2 cores 0.20 ms (E 10 %); M3d FP64 MMA 0.57 ms (E 4 %); M1 fused + L + F 0.62 ms; M1t fused, tables + L + F 0.57 ms;

#### check: n=32 N=64 kb1.5 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 22.08 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.014 | 0.014 | 1.00 | 0.9408 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.416 | hypothesis sample |  |  |
| shells, owner walk | 0.019 | 0.019 | 1.00 | 14.63 | image sample |  |  |
| K1 whole | 0.032 | 0.032 | 1.00 | 2.054 | hypothesis sample | 34 | 6.45 |
| K2 whole | 0.037 | 0.037 | 1.00 | 2.43 | hypothesis sample | 0 | 5.86 |

#### check: n=32 N=64 kb1.5 c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 22.61 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.015 | 0.015 | 1.00 | 0.9886 | hypothesis sample |  |  |
| K2 samples, owner | 0.022 | 0.022 | 1.00 | 1.408 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.32 | image sample |  |  |
| K1 whole | 0.033 | 0.033 | 1.00 | 2.118 | hypothesis sample | 9 | 13.1 |
| K2 whole | 0.039 | 0.039 | 1.00 | 2.563 | hypothesis sample | 0 | 13.1 |

#### check: n=32 N=64 kb2 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.031 | 0.031 | 1.00 | 3.101 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 2.458 | row sample |  |  |
| L live lists | 0.015 | 0.015 | 1.00 | 24.8 | hypothesis |  |  |
| P power | 0.123 | 0.123 | 1.00 | 2.396 | pair sample |  |  |
| M0 floor | 0.005 | 0.005 | 1.00 | 0.2956 | row sample |  |  |
| F fold | 0.007 | 0.007 | 1.00 | 11.04 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.628 | row sample |  |  |
| M2 cores 32x64 | 0.369 | 0.369 | 1.00 | 23.92 | hypothesis sample | 0 | 1.32 |
| M2 cores 32x64, Q p in scratch | 0.367 | 0.367 | 1.00 | 23.81 | hypothesis sample | 0 | 1.25 |
| M3d FP64 MMA 32x64 | 0.393 | 0.393 | 1.00 | 25.52 | hypothesis sample | 0 | 1.32 |
| M2 cores K/4 parts | 0.101 | 0.101 | 1.00 | 6.532 | hypothesis sample | 0 | 1.33 |
| M2 cores K/4 atomicAdd | 0.103 | 0.103 | 1.00 | 6.704 | hypothesis sample | 2 | 1.33 |
| M2 cores K/16 parts | 0.033 | 0.033 | 1.00 | 2.143 | hypothesis sample | 0 | 1.33 |
| M2 cores K/16 atomicAdd | 0.035 | 0.035 | 1.00 | 2.249 | hypothesis sample | 4 | 1.33 |
| M2 cores K/64 parts | 0.027 | 0.027 | 1.00 | 1.726 | hypothesis sample | 0 | 1.33 |
| M2 cores K/64 atomicAdd | 0.029 | 0.029 | 1.00 | 1.888 | hypothesis sample | 14 | 1.33 |
| M2 cores K/3 parts | 0.126 | 0.126 | 1.00 | 8.197 | hypothesis sample | 0 | 1.33 |
| M2 cores K/3 atomicAdd | 0.129 | 0.129 | 1.00 | 8.403 | hypothesis sample | 0 | 1.33 |
| M1 fused | 0.919 | 0.919 | 1.00 | 59.64 | hypothesis sample | 0 | 3.53 |
| M1t fused, tables | 0.886 | 0.886 | 1.00 | 57.48 | hypothesis sample | 0 | 1.14 |

The whole, E + Q + L + P + X + F: M2 cores 0.21 ms (E 15 %); M3d FP64 MMA 0.58 ms (E 5 %); M1 fused + L + F 0.94 ms; M1t fused, tables + L + F 0.91 ms;

#### check: n=32 N=64 kb2 c128 I=3 R=40 T=5 mask=uniform own-lists (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 20.05 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.014 | 0.014 | 1.00 | 0.92 | hypothesis sample |  |  |
| K2 samples, owner | 0.021 | 0.021 | 1.00 | 1.356 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 15.48 | image sample |  |  |
| K1 whole | 0.032 | 0.032 | 1.00 | 2.087 | hypothesis sample | 37 | 6.36 |
| K2 whole | 0.037 | 0.037 | 1.00 | 2.405 | hypothesis sample | 0 | 5.07 |

#### check: n=32 N=64 kb2 c128 I=3 R=40 T=5 mask=uniform own-lists one-pair (K = 428, live hypotheses = 36, live transforms = 23)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 22.67 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.021 | 0.021 | 1.00 | 1.387 | hypothesis sample |  |  |
| K2 samples, owner | 0.020 | 0.020 | 1.00 | 1.321 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 16.25 | image sample |  |  |
| K1 whole | 0.033 | 0.033 | 1.00 | 2.116 | hypothesis sample | 13 | 9.01 |
| K2 whole | 0.038 | 0.038 | 1.00 | 2.457 | hypothesis sample | 0 | 9.01 |

#### check: n=32 N=63 linear c128 I=2 R=140 T=37 (K = 428, live hypotheses = 10360)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.030 | 0.030 | 1.00 | 0.4935 | slice sample |  |  |
| Q image side | 0.007 | 0.007 | 1.00 | 0.4026 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 1.1 | hypothesis |  |  |
| P power | 0.121 | 0.121 | 1.00 | 1.011 | pair sample |  |  |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.06845 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.5622 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 0.1313 | row sample |  |  |
| M2 cores 32x64 | 0.374 | 0.374 | 1.00 | 0.08426 | hypothesis sample | 0 | 1.95 |
| M2 cores 32x64, Q p in scratch | 0.372 | 0.372 | 1.00 | 0.08388 | hypothesis sample | 0 | 1.95 |
| M3d FP64 MMA 32x64 | 0.397 | 0.397 | 1.00 | 0.08946 | hypothesis sample | 0 | 1.95 |
| M2 cores K/4 parts | 0.104 | 0.104 | 1.00 | 0.02342 | hypothesis sample | 0 | 1.89 |
| M2 cores K/4 atomicAdd | 0.106 | 0.106 | 1.00 | 0.02398 | hypothesis sample | 187 | 1.89 |
| M2 cores K/16 parts | 0.057 | 0.057 | 1.00 | 0.0129 | hypothesis sample | 0 | 1.75 |
| M2 cores K/16 atomicAdd | 0.062 | 0.062 | 1.00 | 0.01391 | hypothesis sample | 1553 | 1.75 |
| M2 cores K/64 parts | 0.054 | 0.054 | 1.00 | 0.0122 | hypothesis sample | 0 | 1.75 |
| M2 cores K/64 atomicAdd | 0.057 | 0.057 | 1.00 | 0.0129 | hypothesis sample | 4143 | 1.88 |
| M2 cores K/3 parts | 0.130 | 0.130 | 1.00 | 0.02937 | hypothesis sample | 0 | 1.89 |
| M2 cores K/3 atomicAdd | 0.134 | 0.134 | 1.00 | 0.03012 | hypothesis sample | 10 | 1.89 |
| M1 fused | 0.749 | 0.749 | 1.00 | 0.1689 | hypothesis sample | 0 | 23.9 |
| M1t fused, tables | 0.558 | 0.558 | 1.00 | 0.1258 | hypothesis sample | 0 | 1.99 |

The whole, E + Q + L + P + X + F: M2 cores 0.23 ms (E 13 %); M3d FP64 MMA 0.57 ms (E 5 %); M1 fused + L + F 0.77 ms; M1t fused, tables + L + F 0.58 ms;

#### check: n=32 N=63 linear c128 I=2 R=140 T=37 mask=fine (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 1.319 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.024 | 0.024 | 1.00 | 0.2666 | hypothesis sample |  |  |
| K2 samples, owner | 0.044 | 0.044 | 1.00 | 0.4849 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 24.37 | image sample |  |  |
| K1 whole | 0.042 | 0.042 | 1.00 | 0.4629 | hypothesis sample | 25 | 20.7 |
| K2 whole | 0.062 | 0.062 | 1.00 | 0.6757 | hypothesis sample | 0 | 20.7 |

#### check: n=32 N=63 linear c128 I=2 R=140 T=37 mask=fine one-pair (K = 428, live hypotheses = 214, live transforms = 11)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 1.161 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.025 | 0.025 | 1.00 | 0.2732 | hypothesis sample |  |  |
| K2 samples, owner | 0.044 | 0.044 | 1.00 | 0.4849 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 23.21 | image sample |  |  |
| K1 whole | 0.043 | 0.043 | 1.00 | 0.4643 | hypothesis sample | 8 | 17.6 |
| K2 whole | 0.062 | 0.062 | 1.00 | 0.675 | hypothesis sample | 0 | 18.1 |

#### check: n=33 N=66 linear c128 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.010 | 0.010 | 1.00 | 7.517 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.1182 | row sample |  |  |
| L live lists | 0.016 | 0.016 | 1.00 | 0.7482 | hypothesis |  |  |
| P power | 0.125 | 0.125 | 1.00 | 2.002 | pair sample |  |  |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.1253 | row sample |  |  |
| F fold | 0.005 | 0.005 | 1.00 | 0.2149 | hypothesis |  |  |
| Q p into scratch | 0.007 | 0.007 | 1.00 | 0.05274 | row sample |  |  |
| M2 cores 32x64 | 0.384 | 0.384 | 1.00 | 3.613 | hypothesis sample | 0 | 1.44 |
| M2 cores 32x64, Q p in scratch | 0.382 | 0.382 | 1.00 | 3.594 | hypothesis sample | 0 | 1.44 |
| M3d FP64 MMA 32x64 | 0.410 | 0.410 | 1.00 | 3.858 | hypothesis sample | 0 | 1.44 |
| M2 cores K/4 parts | 0.102 | 0.102 | 1.00 | 0.9556 | hypothesis sample | 0 | 1.21 |
| M2 cores K/4 atomicAdd | 0.105 | 0.105 | 1.00 | 0.9848 | hypothesis sample | 12 | 1.21 |
| M2 cores K/16 parts | 0.106 | 0.106 | 1.00 | 0.9953 | hypothesis sample | 0 | 1.33 |
| M2 cores K/16 atomicAdd | 0.109 | 0.109 | 1.00 | 1.024 | hypothesis sample | 18 | 1.33 |
| M2 cores K/64 parts | 0.039 | 0.039 | 1.00 | 0.3646 | hypothesis sample | 0 | 1.22 |
| M2 cores K/64 atomicAdd | 0.041 | 0.041 | 1.00 | 0.388 | hypothesis sample | 126 | 1.33 |
| M2 cores K/3 parts | 0.135 | 0.135 | 1.00 | 1.265 | hypothesis sample | 0 | 1.21 |
| M2 cores K/3 atomicAdd | 0.138 | 0.138 | 1.00 | 1.293 | hypothesis sample | 0 | 1.21 |
| M1 fused | 2.203 | 2.203 | 1.00 | 20.71 | hypothesis sample | 0 | 52.2 |
| M1t fused, tables | 1.456 | 1.456 | 1.00 | 13.68 | hypothesis sample | 0 | 0.725 |

The whole, E + Q + L + P + X + F: M2 cores 0.20 ms (E 5 %); M3d FP64 MMA 0.57 ms (E 2 %); M1 fused + L + F 2.22 ms; M1t fused, tables + L + F 1.48 ms;

#### check: n=33 N=66 linear c128 I=2 R=70 T=150 mask=fine by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.016 | 0.016 | 1.00 | 0.7589 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.066 | 0.066 | 1.00 | 0.6244 | hypothesis sample |  |  |
| K2 samples, owner | 0.074 | 0.074 | 1.00 | 0.6963 | hypothesis sample |  |  |
| shells, segments | 0.008 | 0.008 | 1.00 | 8.555 | image sample |  |  |
| K1 whole | 0.073 | 0.073 | 1.00 | 0.6873 | hypothesis sample | 0 | 34.8 |
| K2 whole | 0.078 | 0.078 | 1.00 | 0.73 | hypothesis sample | 0 | 34.8 |
| K3 whole | 1.299 | 1.299 | 1.00 | 12.21 | hypothesis sample | 0 | 35.5 |

#### check: n=33 N=66 linear c128 I=2 R=70 T=150 mask=fine one-pair by-shell (K = 447, live hypotheses = 238, live transforms = 3)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 0.675 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.066 | 0.066 | 1.00 | 0.6247 | hypothesis sample |  |  |
| K2 samples, owner | 0.073 | 0.073 | 1.00 | 0.6861 | hypothesis sample |  |  |
| shells, segments | 0.014 | 0.014 | 1.00 | 15.39 | image sample |  |  |
| K1 whole | 0.077 | 0.077 | 1.00 | 0.7264 | hypothesis sample | 0 | 34.8 |
| K2 whole | 0.082 | 0.082 | 1.00 | 0.7739 | hypothesis sample | 0 | 34.8 |
| K3 whole | 1.299 | 1.299 | 1.00 | 12.21 | hypothesis sample | 0 | 35.5 |

#### check: n=32 N=64 linear c128 I=5 R=33 T=9 shell<=10 zero-shell by-shell (K = 185, live hypotheses = 1485)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.010 | 0.010 | 1.00 | 1.572 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 3.286 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 7.197 | hypothesis |  |  |
| P power | 0.057 | 0.057 | 1.00 | 1.861 | pair sample |  |  |
| M0 floor | 0.006 | 0.006 | 1.00 | 0.7875 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 3.749 | hypothesis |  |  |
| Q p into scratch | 0.003 | 0.003 | 1.00 | 0.4113 | row sample |  |  |
| M2 cores 32x64 | 0.169 | 0.169 | 1.00 | 0.6163 | hypothesis sample | 0 | 2.01 |
| M2 cores 32x64, Q p in scratch | 0.168 | 0.168 | 1.00 | 0.6129 | hypothesis sample | 0 | 2.01 |
| M3d FP64 MMA 32x64 | 0.182 | 0.182 | 1.00 | 0.661 | hypothesis sample | 0 | 2.01 |
| M2 cores K/4 parts | 0.048 | 0.048 | 1.00 | 0.1762 | hypothesis sample | 0 | 1.29 |
| M2 cores K/4 atomicAdd | 0.051 | 0.051 | 1.00 | 0.1874 | hypothesis sample | 82 | 1.21 |
| M2 cores K/16 parts | 0.020 | 0.020 | 1.00 | 0.07257 | hypothesis sample | 0 | 1.21 |
| M2 cores K/16 atomicAdd | 0.024 | 0.024 | 1.00 | 0.08713 | hypothesis sample | 329 | 1.35 |
| M2 cores K/64 parts | 0.020 | 0.020 | 1.00 | 0.07245 | hypothesis sample | 0 | 1.35 |
| M2 cores K/64 atomicAdd | 0.023 | 0.023 | 1.00 | 0.08317 | hypothesis sample | 354 | 1.54 |
| M2 cores K/3 parts | 0.061 | 0.061 | 1.00 | 0.2211 | hypothesis sample | 0 | 1.28 |
| M2 cores K/3 atomicAdd | 0.064 | 0.064 | 1.00 | 0.2326 | hypothesis sample | 34 | 1.29 |
| M1 fused | 0.171 | 0.171 | 1.00 | 0.622 | hypothesis sample | 0 | 9.76 |
| M1t fused, tables | 0.148 | 0.148 | 1.00 | 0.5379 | hypothesis sample | 0 | 1.29 |

The whole, E + Q + L + P + X + F: M2 cores 0.11 ms (E 9 %); M3d FP64 MMA 0.27 ms (E 4 %); M1 fused + L + F 0.19 ms; M1t fused, tables + L + F 0.16 ms;

#### check: n=32 N=64 linear c128 I=5 R=33 T=9 shell<=10 mask=fine zero-shell by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.013 | 0.013 | 1.00 | 8.857 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.013 | 0.013 | 1.00 | 1.989 | hypothesis sample |  |  |
| K2 samples, owner | 0.010 | 0.010 | 1.00 | 1.536 | hypothesis sample |  |  |
| shells, segments | 0.008 | 0.008 | 1.00 | 8.303 | image sample |  |  |
| K1 whole | 0.017 | 0.017 | 1.00 | 2.676 | hypothesis sample | 0 | 4.01 |
| K2 whole | 0.015 | 0.015 | 1.00 | 2.35 | hypothesis sample | 0 | 4.01 |
| K3 whole | 0.072 | 0.072 | 1.00 | 11.47 | hypothesis sample | 0 | 4.01 |

#### check: n=32 N=64 linear c128 I=5 R=33 T=9 shell<=10 mask=fine zero-shell one-pair by-shell (K = 185, live hypotheses = 34, live transforms = 7)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 8.253 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.013 | 0.013 | 1.00 | 1.994 | hypothesis sample |  |  |
| K2 samples, owner | 0.010 | 0.010 | 1.00 | 1.531 | hypothesis sample |  |  |
| shells, segments | 0.018 | 0.018 | 1.00 | 19.34 | image sample |  |  |
| K1 whole | 0.026 | 0.026 | 1.00 | 4.146 | hypothesis sample | 0 | 6.49 |
| K2 whole | 0.025 | 0.025 | 1.00 | 3.958 | hypothesis sample | 0 | 6.49 |
| K3 whole | 0.074 | 0.074 | 1.00 | 11.8 | hypothesis sample | 0 | 7.3 |

#### check: n=32 N=64 kb1.5 c128 I=5 R=33 T=1 shell<=10 own-lists zero-shell (K = 185, live hypotheses = 165)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.016 | 0.016 | 1.00 | 2.657 | slice sample |  |  |
| Q image side | 0.009 | 0.009 | 1.00 | 7.697 | row sample |  |  |
| L live lists | 0.011 | 0.011 | 1.00 | 64.39 | hypothesis |  |  |
| P power | 0.056 | 0.056 | 1.00 | 1.849 | pair sample |  |  |
| M0 floor | 0.004 | 0.004 | 1.00 | 0.5599 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 21.33 | hypothesis |  |  |
| Q p into scratch | 0.004 | 0.004 | 1.00 | 4.048 | row sample |  |  |
| M2 cores 32x64 | 0.168 | 0.168 | 1.00 | 5.512 | hypothesis sample | 0 | 1.49 |
| M2 cores 32x64, Q p in scratch | 0.167 | 0.167 | 1.00 | 5.485 | hypothesis sample | 0 | 1.25 |
| M3d FP64 MMA 32x64 | 0.179 | 0.179 | 1.00 | 5.871 | hypothesis sample | 0 | 1.49 |
| M2 cores K/4 parts | 0.046 | 0.046 | 1.00 | 1.519 | hypothesis sample | 0 | 1.06 |
| M2 cores K/4 atomicAdd | 0.050 | 0.050 | 1.00 | 1.631 | hypothesis sample | 17 | 1.06 |
| M2 cores K/16 parts | 0.020 | 0.020 | 1.00 | 0.6447 | hypothesis sample | 0 | 1.21 |
| M2 cores K/16 atomicAdd | 0.021 | 0.021 | 1.00 | 0.6971 | hypothesis sample | 20 | 1.21 |
| M2 cores K/64 parts | 0.032 | 0.032 | 1.00 | 1.051 | hypothesis sample | 0 | 1.21 |
| M2 cores K/64 atomicAdd | 0.035 | 0.035 | 1.00 | 1.147 | hypothesis sample | 40 | 1.21 |
| M2 cores K/3 parts | 0.061 | 0.061 | 1.00 | 1.991 | hypothesis sample | 0 | 1.21 |
| M2 cores K/3 atomicAdd | 0.062 | 0.062 | 1.00 | 2.018 | hypothesis sample | 2 | 1.21 |
| M1 fused | 0.343 | 0.343 | 1.00 | 11.24 | hypothesis sample | 0 | 3.83 |
| M1t fused, tables | 0.329 | 0.329 | 1.00 | 10.78 | hypothesis sample | 0 | 1.05 |

The whole, E + Q + L + P + X + F: M2 cores 0.12 ms (E 14 %); M3d FP64 MMA 0.27 ms (E 6 %); M1 fused + L + F 0.36 ms; M1t fused, tables + L + F 0.34 ms;

#### check: n=32 N=64 kb1.5 c128 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 82.81 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.011 | 0.011 | 1.00 | 15.01 | hypothesis sample |  |  |
| K2 samples, owner | 0.007 | 0.007 | 1.00 | 10.12 | hypothesis sample |  |  |
| shells, owner walk | 0.021 | 0.021 | 1.00 | 22.56 | image sample |  |  |
| K1 whole | 0.027 | 0.027 | 1.00 | 36.45 | hypothesis sample | 4 | 1.69 |
| K2 whole | 0.023 | 0.023 | 1.00 | 30.88 | hypothesis sample | 0 | 1.69 |

#### check: n=32 N=64 kb1.5 c128 I=5 R=33 T=1 shell<=10 mask=fine own-lists zero-shell one-pair (K = 185, live hypotheses = 4, live transforms = 4)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.012 | 0.012 | 1.00 | 73.5 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.011 | 0.011 | 1.00 | 14.36 | hypothesis sample |  |  |
| K2 samples, owner | 0.008 | 0.008 | 1.00 | 10.25 | hypothesis sample |  |  |
| shells, owner walk | 0.020 | 0.020 | 1.00 | 21.59 | image sample |  |  |
| K1 whole | 0.028 | 0.028 | 1.00 | 37.84 | hypothesis sample | 2 | 2.32 |
| K2 whole | 0.023 | 0.023 | 1.00 | 30.88 | hypothesis sample | 0 | 2.32 |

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
| E exact | 0.289 | 0.287 | 1.01 | 0.04291 | slice sample |  |  |
| E coarse | 0.217 | 0.215 | 1.02 | 0.03226 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.637 | 0.635 | 1.01 | 0.01183 | pair sample |  |  |
| M0 floor | 0.029 | 0.027 | 2.46 | 0.004227 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.25 | 0.03125 | hypothesis |  |  |
| Q p into scratch | 0.016 | 0.016 | 1.00 | 0.009719 | row sample |  |  |
| M2 cores 8x128 | 1.164 | 1.156 | 1.02 | 0.0006758 | hypothesis sample | 0 | 1.41 |
| M3 3xTF32 8x128 | 1.002 | 0.996 | 1.01 | 0.0005819 | hypothesis sample | 0 | 13.7 |
| M3 TF32 8x128 | 1.072 | 1.064 | 1.01 | 0.0006223 | hypothesis sample | 0 | 312 |
| M2 cores 32x128 | 0.604 | 0.600 | 1.01 | 0.0003507 | hypothesis sample | 0 | 1.41 |
| M3 3xTF32 32x128 | 0.623 | 0.621 | 1.01 | 0.0003614 | hypothesis sample | 0 | 13.7 |
| M3 TF32 32x128 | 0.608 | 0.606 | 1.01 | 0.0003531 | hypothesis sample | 0 | 312 |
| M2 cores 64x128 | 1.056 | 1.054 | 1.00 | 0.0006128 | hypothesis sample | 0 | 1.41 |
| M3 3xTF32 64x128 | 1.078 | 1.074 | 1.01 | 0.0006259 | hypothesis sample | 0 | 13.7 |
| M3 TF32 64x128 | 0.756 | 0.752 | 1.01 | 0.0004387 | hypothesis sample | 0 | 312 |
| M2 cores 128x64 | 1.345 | 1.340 | 1.02 | 0.0007804 | hypothesis sample | 0 | 1.41 |
| M2 cores 128x64, Q p in scratch | 1.738 | 1.732 | 1.01 | 0.001009 | hypothesis sample | 0 | 1.43 |
| M3 3xTF32 128x64 | 1.388 | 1.373 | 1.01 | 0.0008054 | hypothesis sample | 0 | 13.7 |
| M3 3xTF32 128x64, Q p in scratch | 1.439 | 1.431 | 1.01 | 0.0008351 | hypothesis sample | 0 | 13.7 |
| M3 TF32 128x64 | 1.097 | 1.092 | 1.01 | 0.0006366 | hypothesis sample | 0 | 312 |
| M3 TF32 128x64, Q p in scratch | 1.154 | 1.152 | 1.01 | 0.0006699 | hypothesis sample | 0 | 312 |
| M2 cores 256x64 | 1.828 | 1.809 | 1.01 | 0.001061 | hypothesis sample | 0 | 1.41 |
| M3 3xTF32 256x64 | 1.560 | 1.539 | 1.03 | 0.0009052 | hypothesis sample | 0 | 13.7 |
| M3 TF32 256x64 | 0.922 | 0.911 | 1.10 | 0.0005349 | hypothesis sample | 0 | 312 |
| M2 cores per 64 then double | 1.926 | 1.906 | 1.02 | 0.001118 | hypothesis sample | 0 | 0.124 |
| M3 3xTF32 per 64 then double | 2.266 | 2.260 | 1.00 | 0.001315 | hypothesis sample | 0 | 0.168 |
| M2 cores per 256 then double | 1.682 | 1.676 | 1.00 | 0.0009766 | hypothesis sample | 0 | 0.263 |
| M3 3xTF32 per 256 then double | 1.666 | 1.650 | 1.01 | 0.0009671 | hypothesis sample | 0 | 0.529 |
| M2 cores per 1024 then double | 1.611 | 1.605 | 1.01 | 0.000935 | hypothesis sample | 0 | 0.409 |
| M3 3xTF32 per 1024 then double | 1.521 | 1.510 | 1.01 | 0.0008827 | hypothesis sample | 0 | 2.03 |
| M2 cores, double products | 26.512 | 26.338 | 1.01 | 0.01539 | hypothesis sample | 0 | 0.0763 |
| M2 cores K/4 parts | 0.467 | 0.465 | 1.01 | 0.000271 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 K/4 parts | 0.334 | 0.330 | 1.10 | 0.0001938 | hypothesis sample | 0 | 3.45 |
| M2 cores K/4 atomicAdd | 0.463 | 0.461 | 1.01 | 0.0002687 | hypothesis sample | 5331 | 0.629 |
| M3 3xTF32 K/4 atomicAdd | 0.332 | 0.326 | 1.04 | 0.0001926 | hypothesis sample | 5261 | 3.46 |
| M2 cores K/16 parts | 0.500 | 0.489 | 1.03 | 0.0002901 | hypothesis sample | 0 | 0.247 |
| M3 3xTF32 K/16 parts | 0.432 | 0.430 | 1.01 | 0.0002508 | hypothesis sample | 0 | 0.817 |
| M2 cores K/16 atomicAdd | 0.518 | 0.498 | 1.07 | 0.0003008 | hypothesis sample | 37644 | 0.247 |
| M3 3xTF32 K/16 atomicAdd | 0.350 | 0.346 | 1.04 | 0.0002033 | hypothesis sample | 35876 | 0.86 |
| M2 cores K/64 parts | 0.545 | 0.539 | 1.01 | 0.0003162 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 K/64 parts | 0.520 | 0.518 | 1.01 | 0.0003019 | hypothesis sample | 0 | 0.213 |
| M2 cores K/64 atomicAdd | 0.539 | 0.535 | 1.01 | 0.0003126 | hypothesis sample | 54999 | 0.169 |
| M3 3xTF32 K/64 atomicAdd | 0.434 | 0.430 | 1.01 | 0.000252 | hypothesis sample | 36324 | 0.252 |
| M1 fused | 3.850 | 3.828 | 1.01 | 0.002235 | hypothesis sample | 0 | 164 |
| M1t fused, tables | 4.442 | 4.403 | 1.02 | 0.002578 | hypothesis sample | 0 | 0.48 |
| M1 fused, coarse | 2.868 | 2.846 | 1.01 | 0.001665 | hypothesis sample | 0 | 3.46e+03 |
| T' materialised | 0.016 | 0.016 | 1.13 | 0.009719 | row sample |  |  |
| cuBLAS sgemm | 0.322 | 0.317 | 1.03 | 0.0001866 | hypothesis sample |  |  |
| cuBLAS sgemm, TF32 allowed | 0.082 | 0.082 | 1.15 | 4.757e-05 | hypothesis sample |  |  |

The whole, E + Q + L + P + X + F: M2 cores 1.42 ms (E 20 %); M3 3xTF32 1.29 ms (E 22 %); M3 TF32 1.56 ms (E 18 %); with E coarse and M3 3xTF32 1.22 ms (E 18 %); M1 fused + L + F 3.87 ms; M1t fused, tables + L + F 4.46 ms;

### Sizes

#### size: n=256 N=512 linear c64 I=8 R=1024 T=32 (K = 26026, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 4.387 | 4.354 | 1.01 | 0.1646 | slice sample |  |  |
| Q image side | 0.014 | 0.014 | 1.15 | 0.01374 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 2.493 | 2.475 | 1.01 | 0.0117 | pair sample |  |  |
| M0 floor | 0.266 | 0.266 | 1.06 | 0.009913 | row sample |  |  |
| F fold | 0.010 | 0.008 | 1.25 | 0.03906 | hypothesis |  |  |
| M2 cores 8x128 | 4.778 | 4.755 | 1.01 | 0.0007003 | hypothesis sample | 0 | 2.13 |
| M3 3xTF32 8x128 | 4.188 | 4.164 | 1.01 | 0.0006139 | hypothesis sample | 0 | 29.6 |
| M3 TF32 8x128 | 5.024 | 4.995 | 1.01 | 0.0007363 | hypothesis sample | 0 | 191 |
| M2 cores 32x128 | 3.085 | 3.084 | 1.00 | 0.0004522 | hypothesis sample | 0 | 2.13 |
| M3 3xTF32 32x128 | 3.217 | 3.210 | 1.01 | 0.0004716 | hypothesis sample | 0 | 29.6 |
| M3 TF32 32x128 | 3.840 | 3.832 | 1.01 | 0.0005628 | hypothesis sample | 0 | 191 |
| M2 cores 64x128 | 5.602 | 5.590 | 1.01 | 0.0008211 | hypothesis sample | 0 | 2.13 |
| M3 3xTF32 64x128 | 5.430 | 5.424 | 1.01 | 0.0007959 | hypothesis sample | 0 | 29.6 |
| M3 TF32 64x128 | 4.143 | 4.135 | 1.01 | 0.0006073 | hypothesis sample | 0 | 191 |
| M2 cores 128x64 | 7.058 | 7.056 | 1.01 | 0.001035 | hypothesis sample | 0 | 2.13 |
| M3 3xTF32 128x64 | 5.625 | 5.621 | 1.01 | 0.0008244 | hypothesis sample | 0 | 29.6 |
| M3 TF32 128x64 | 4.530 | 4.528 | 1.01 | 0.000664 | hypothesis sample | 0 | 191 |
| M2 cores 256x64 | 7.412 | 7.393 | 1.01 | 0.001086 | hypothesis sample | 0 | 2.13 |
| M3 3xTF32 256x64 | 7.705 | 7.686 | 1.00 | 0.001129 | hypothesis sample | 0 | 29.6 |
| M3 TF32 256x64 | 5.122 | 5.114 | 1.01 | 0.0007508 | hypothesis sample | 0 | 191 |
| M2 cores per 64 then double | 8.010 | 7.983 | 1.00 | 0.001174 | hypothesis sample | 0 | 0.0554 |
| M3 3xTF32 per 64 then double | 8.978 | 8.952 | 1.01 | 0.001316 | hypothesis sample | 0 | 0.097 |
| M2 cores per 256 then double | 6.860 | 6.845 | 1.01 | 0.001005 | hypothesis sample | 0 | 0.114 |
| M3 3xTF32 per 256 then double | 6.678 | 6.659 | 1.00 | 0.0009787 | hypothesis sample | 0 | 0.303 |
| M2 cores per 1024 then double | 6.569 | 6.567 | 1.00 | 0.0009628 | hypothesis sample | 0 | 0.173 |
| M3 3xTF32 per 1024 then double | 6.104 | 6.086 | 1.01 | 0.0008947 | hypothesis sample | 0 | 1.15 |
| M2 cores, double products | 103.895 | 103.874 | 1.00 | 0.01523 | hypothesis sample | 0 | 0.0275 |
| M2 cores K/4 parts | 1.936 | 1.932 | 1.01 | 0.0002838 | hypothesis sample | 0 | 0.664 |
| M3 3xTF32 K/4 parts | 1.588 | 1.582 | 1.01 | 0.0002328 | hypothesis sample | 0 | 8.48 |
| M2 cores K/4 atomicAdd | 1.951 | 1.924 | 1.02 | 0.0002859 | hypothesis sample | 118 | 0.664 |
| M3 3xTF32 K/4 atomicAdd | 1.580 | 1.574 | 1.01 | 0.0002316 | hypothesis sample | 7328 | 8.47 |
| M2 cores K/16 parts | 2.102 | 2.045 | 1.05 | 0.0003081 | hypothesis sample | 0 | 0.294 |
| M3 3xTF32 K/16 parts | 1.668 | 1.658 | 1.01 | 0.0002445 | hypothesis sample | 0 | 1.83 |
| M2 cores K/16 atomicAdd | 2.110 | 2.074 | 1.05 | 0.0003093 | hypothesis sample | 44507 | 0.294 |
| M3 3xTF32 K/16 atomicAdd | 1.629 | 1.601 | 1.03 | 0.0002388 | hypothesis sample | 38929 | 1.83 |
| M2 cores K/64 parts | 1.768 | 1.764 | 1.02 | 0.0002592 | hypothesis sample | 0 | 0.139 |
| M3 3xTF32 K/64 parts | 1.447 | 1.431 | 1.01 | 0.0002121 | hypothesis sample | 0 | 0.416 |
| M2 cores K/64 atomicAdd | 1.766 | 1.742 | 1.03 | 0.0002589 | hypothesis sample | 55034 | 0.139 |
| M3 3xTF32 K/64 atomicAdd | 1.398 | 1.388 | 1.01 | 0.0002049 | hypothesis sample | 15371 | 0.437 |
| M1 fused | 32.643 | 31.641 | 1.04 | 0.004785 | hypothesis sample | 0 | 739 |
| M1t fused, tables | 35.982 | 35.284 | 1.04 | 0.005274 | hypothesis sample | 0 | 0.733 |

The whole, E + Q + L + P + X + F: M2 cores 8.69 ms (E 50 %); M3 3xTF32 8.37 ms (E 52 %); M3 TF32 10.76 ms (E 41 %); M1 fused + L + F 32.67 ms; M1t fused, tables + L + F 36.01 ms;

#### size: n=128 N=128 linear c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.147 | 0.145 | 1.01 | 0.02191 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.539 | 0.477 | 1.21 | 0.01 | pair sample |  |  |
| M0 floor | 0.027 | 0.027 | 1.08 | 0.003926 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.00 | 0.03125 | hypothesis |  |  |
| M2 cores 128x64 | 1.390 | 1.351 | 1.22 | 0.0008066 | hypothesis sample | 0 | 1.62 |
| M3 3xTF32 128x64 | 1.025 | 1.015 | 1.25 | 0.000595 | hypothesis sample | 0 | 13.9 |
| M3 TF32 128x64 | 0.745 | 0.737 | 1.01 | 0.0004327 | hypothesis sample | 0 | 295 |
| M2 cores K/4 parts | 0.471 | 0.465 | 1.02 | 0.0002734 | hypothesis sample | 0 | 0.615 |
| M3 3xTF32 K/4 parts | 0.336 | 0.326 | 1.04 | 0.000195 | hypothesis sample | 0 | 3.16 |
| M2 cores K/4 atomicAdd | 0.467 | 0.463 | 1.01 | 0.000271 | hypothesis sample | 6023 | 0.641 |
| M3 3xTF32 K/4 atomicAdd | 0.330 | 0.328 | 1.03 | 0.0001914 | hypothesis sample | 4371 | 3.16 |
| M2 cores K/16 parts | 0.502 | 0.496 | 1.02 | 0.0002912 | hypothesis sample | 0 | 0.251 |
| M3 3xTF32 K/16 parts | 0.440 | 0.436 | 1.01 | 0.0002556 | hypothesis sample | 0 | 0.833 |
| M2 cores K/16 atomicAdd | 0.506 | 0.502 | 1.06 | 0.0002936 | hypothesis sample | 22710 | 0.251 |
| M3 3xTF32 K/16 atomicAdd | 0.350 | 0.350 | 1.02 | 0.0002033 | hypothesis sample | 24361 | 0.814 |
| M2 cores K/64 parts | 0.547 | 0.543 | 1.01 | 0.0003174 | hypothesis sample | 0 | 0.147 |
| M3 3xTF32 K/64 parts | 0.522 | 0.522 | 1.00 | 0.0003031 | hypothesis sample | 0 | 0.242 |
| M2 cores K/64 atomicAdd | 0.541 | 0.539 | 1.01 | 0.0003138 | hypothesis sample | 40343 | 0.21 |
| M3 3xTF32 K/64 atomicAdd | 0.436 | 0.434 | 1.00 | 0.0002532 | hypothesis sample | 25499 | 0.24 |
| M1 fused | 2.661 | 2.653 | 1.02 | 0.001545 | hypothesis sample | 0 | 98.7 |
| M1t fused, tables | 3.133 | 3.123 | 1.01 | 0.001819 | hypothesis sample | 0 | 0.727 |

The whole, E + Q + L + P + X + F: M2 cores 1.19 ms (E 12 %); M3 3xTF32 1.05 ms (E 14 %); M3 TF32 1.46 ms (E 10 %); M1 fused + L + F 2.68 ms; M1t fused, tables + L + F 3.16 ms;

#### size: n=129 N=257 linear c64 I=8 R=1024 T=32 (K = 6607, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.289 | 0.287 | 1.01 | 0.04268 | slice sample |  |  |
| Q image side | 0.008 | 0.006 | 1.33 | 0.031 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.647 | 0.633 | 1.04 | 0.01196 | pair sample |  |  |
| M0 floor | 0.027 | 0.027 | 2.46 | 0.003905 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.25 | 0.03125 | hypothesis |  |  |
| M2 cores 128x64 | 1.658 | 1.592 | 1.05 | 0.0009572 | hypothesis sample | 0 | 2.07 |
| M3 3xTF32 128x64 | 1.031 | 1.020 | 1.36 | 0.0005954 | hypothesis sample | 0 | 13.8 |
| M3 TF32 128x64 | 0.748 | 0.741 | 1.06 | 0.0004316 | hypothesis sample | 0 | 315 |
| M2 cores K/4 parts | 0.473 | 0.467 | 1.02 | 0.0002731 | hypothesis sample | 0 | 0.987 |
| M3 3xTF32 K/4 parts | 0.330 | 0.328 | 1.02 | 0.0001904 | hypothesis sample | 0 | 3.07 |
| M2 cores K/4 atomicAdd | 0.469 | 0.465 | 1.02 | 0.0002708 | hypothesis sample | 6028 | 0.987 |
| M3 3xTF32 K/4 atomicAdd | 0.332 | 0.324 | 1.04 | 0.0001916 | hypothesis sample | 5168 | 3.07 |
| M2 cores K/16 parts | 0.489 | 0.471 | 1.05 | 0.0002826 | hypothesis sample | 0 | 0.263 |
| M3 3xTF32 K/16 parts | 0.432 | 0.428 | 1.02 | 0.0002495 | hypothesis sample | 0 | 0.888 |
| M2 cores K/16 atomicAdd | 0.492 | 0.487 | 1.08 | 0.0002838 | hypothesis sample | 35563 | 0.281 |
| M3 3xTF32 K/16 atomicAdd | 0.348 | 0.346 | 1.01 | 0.000201 | hypothesis sample | 25375 | 0.841 |
| M2 cores K/64 parts | 0.545 | 0.541 | 1.01 | 0.0003145 | hypothesis sample | 0 | 0.14 |
| M3 3xTF32 K/64 parts | 0.522 | 0.518 | 1.01 | 0.0003015 | hypothesis sample | 0 | 0.249 |
| M2 cores K/64 atomicAdd | 0.539 | 0.532 | 1.02 | 0.000311 | hypothesis sample | 54594 | 0.153 |
| M3 3xTF32 K/64 atomicAdd | 0.432 | 0.430 | 1.02 | 0.0002495 | hypothesis sample | 36167 | 0.257 |
| M1 fused | 3.891 | 3.875 | 1.01 | 0.002247 | hypothesis sample | 0 | 151 |
| M1t fused, tables | 4.465 | 4.448 | 1.01 | 0.002578 | hypothesis sample | 0 | 0.596 |

The whole, E + Q + L + P + X + F: M2 cores 1.44 ms (E 20 %); M3 3xTF32 1.30 ms (E 22 %); M3 TF32 1.71 ms (E 17 %); M1 fused + L + F 3.91 ms; M1t fused, tables + L + F 4.49 ms;

### Last shell

#### shell: n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15 (K = 390, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.020 | 0.018 | 1.11 | 0.05128 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.00 | 0.3938 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.025 | 0.025 | 1.00 | 0.007692 | pair sample |  |  |
| M0 floor | 0.006 | 0.004 | 1.50 | 0.01527 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.00 | 0.03125 | hypothesis |  |  |
| M2 cores 128x64 | 0.100 | 0.100 | 1.02 | 0.0009816 | hypothesis sample | 0 | 1.25 |
| M3 3xTF32 128x64 | 0.088 | 0.088 | 1.00 | 0.0008614 | hypothesis sample | 0 | 3.22 |
| M3 TF32 128x64 | 0.078 | 0.078 | 1.00 | 0.0007612 | hypothesis sample | 0 | 1.14e+03 |
| M2 cores K/4 parts | 0.045 | 0.045 | 1.05 | 0.0004407 | hypothesis sample | 0 | 0.602 |
| M3 3xTF32 K/4 parts | 0.041 | 0.041 | 1.10 | 0.0004006 | hypothesis sample | 0 | 0.972 |
| M2 cores K/4 atomicAdd | 0.043 | 0.043 | 1.24 | 0.0004207 | hypothesis sample | 4993 | 0.602 |
| M3 3xTF32 K/4 atomicAdd | 0.041 | 0.039 | 1.11 | 0.0004006 | hypothesis sample | 973 | 0.972 |
| M2 cores K/16 parts | 0.070 | 0.066 | 1.06 | 0.0006808 | hypothesis sample | 0 | 0.487 |
| M3 3xTF32 K/16 parts | 0.078 | 0.076 | 1.05 | 0.0007612 | hypothesis sample | 0 | 0.563 |
| M2 cores K/16 atomicAdd | 0.063 | 0.063 | 1.00 | 0.000621 | hypothesis sample | 30413 | 0.487 |
| M3 3xTF32 K/16 atomicAdd | 0.074 | 0.072 | 1.03 | 0.0007212 | hypothesis sample | 20807 | 0.583 |
| M2 cores K/64 parts | 0.152 | 0.150 | 1.01 | 0.001482 | hypothesis sample | 0 | 0.492 |
| M3 3xTF32 K/64 parts | 0.221 | 0.221 | 1.02 | 0.002163 | hypothesis sample | 0 | 0.53 |
| M2 cores K/64 atomicAdd | 0.133 | 0.133 | 1.02 | 0.001302 | hypothesis sample | 9584 | 0.455 |
| M3 3xTF32 K/64 atomicAdd | 0.186 | 0.186 | 1.00 | 0.001823 | hypothesis sample | 8274 | 0.568 |
| M1 fused | 0.236 | 0.233 | 1.03 | 0.002304 | hypothesis sample | 0 | 15.6 |
| M1t fused, tables | 0.283 | 0.281 | 1.02 | 0.002764 | hypothesis sample | 0 | 0.41 |

The whole, E + Q + L + P + X + F: M2 cores 0.12 ms (E 17 %); M3 3xTF32 0.11 ms (E 18 %); M3 TF32 0.15 ms (E 14 %); M1 fused + L + F 0.26 ms; M1t fused, tables + L + F 0.31 ms;

#### shell: n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32 (K = 1689, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.072 | 0.072 | 1.00 | 0.04144 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.01 | 0.09094 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.088 | 0.086 | 1.02 | 0.006365 | pair sample |  |  |
| M0 floor | 0.010 | 0.010 | 1.00 | 0.005875 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.00 | 0.03125 | hypothesis |  |  |
| M2 cores 128x64 | 0.358 | 0.356 | 1.01 | 0.0008095 | hypothesis sample | 0 | 1.31 |
| M3 3xTF32 128x64 | 0.283 | 0.283 | 1.00 | 0.0006383 | hypothesis sample | 0 | 7.37 |
| M3 TF32 128x64 | 0.217 | 0.215 | 1.01 | 0.0004903 | hypothesis sample | 0 | 624 |
| M2 cores K/4 parts | 0.137 | 0.137 | 1.00 | 0.0003099 | hypothesis sample | 0 | 0.558 |
| M3 3xTF32 K/4 parts | 0.100 | 0.098 | 1.04 | 0.0002267 | hypothesis sample | 0 | 1.67 |
| M2 cores K/4 atomicAdd | 0.135 | 0.133 | 1.02 | 0.0003053 | hypothesis sample | 1499 | 0.558 |
| M3 3xTF32 K/4 atomicAdd | 0.100 | 0.098 | 1.04 | 0.0002267 | hypothesis sample | 3461 | 1.65 |
| M2 cores K/16 parts | 0.156 | 0.150 | 1.07 | 0.0003515 | hypothesis sample | 0 | 0.259 |
| M3 3xTF32 K/16 parts | 0.131 | 0.131 | 1.02 | 0.000296 | hypothesis sample | 0 | 0.497 |
| M2 cores K/16 atomicAdd | 0.154 | 0.154 | 1.00 | 0.0003469 | hypothesis sample | 30447 | 0.341 |
| M3 3xTF32 K/16 atomicAdd | 0.127 | 0.127 | 1.02 | 0.0002868 | hypothesis sample | 14294 | 0.484 |
| M2 cores K/64 parts | 0.231 | 0.229 | 1.02 | 0.0005227 | hypothesis sample | 0 | 0.183 |
| M3 3xTF32 K/64 parts | 0.285 | 0.283 | 1.01 | 0.0006429 | hypothesis sample | 0 | 0.217 |
| M2 cores K/64 atomicAdd | 0.217 | 0.217 | 1.01 | 0.0004903 | hypothesis sample | 63311 | 0.336 |
| M3 3xTF32 K/64 atomicAdd | 0.238 | 0.238 | 1.00 | 0.0005366 | hypothesis sample | 56436 | 0.268 |
| M1 fused | 0.996 | 0.990 | 1.01 | 0.00225 | hypothesis sample | 0 | 43 |
| M1t fused, tables | 1.185 | 1.177 | 1.01 | 0.002676 | hypothesis sample | 0 | 0.456 |

The whole, E + Q + L + P + X + F: M2 cores 0.33 ms (E 22 %); M3 3xTF32 0.29 ms (E 25 %); M3 TF32 0.41 ms (E 18 %); M1 fused + L + F 1.02 ms; M1t fused, tables + L + F 1.21 ms;

### Images

#### images: n=128 N=256 linear c64 I=1 R=1024 T=32 (K = 6572, live hypotheses = 32768)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.287 | 0.287 | 1.01 | 0.0426 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.33 | 0.02833 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.20 | 0.3125 | hypothesis |  |  |
| P power | 0.641 | 0.612 | 1.07 | 0.09525 | pair sample |  |  |
| M0 floor | 0.027 | 0.027 | 2.39 | 0.003948 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.51 | 0.125 | hypothesis |  |  |
| M2 cores 32x128 | 0.721 | 0.598 | 1.32 | 0.003348 | hypothesis sample | 0 | 1.38 |
| M3 3xTF32 32x128 | 0.621 | 0.618 | 1.16 | 0.002882 | hypothesis sample | 0 | 13.8 |
| M3 TF32 32x128 | 0.606 | 0.606 | 1.01 | 0.002815 | hypothesis sample | 0 | 336 |
| M2 cores K/4 parts | 0.158 | 0.156 | 1.01 | 0.0007323 | hypothesis sample | 0 | 0.597 |
| M3 3xTF32 K/4 parts | 0.166 | 0.164 | 1.01 | 0.0007703 | hypothesis sample | 0 | 3.54 |
| M2 cores K/4 atomicAdd | 0.158 | 0.158 | 1.17 | 0.0007323 | hypothesis sample | 915 | 0.597 |
| M3 3xTF32 K/4 atomicAdd | 0.166 | 0.164 | 1.01 | 0.0007703 | hypothesis sample | 465 | 3.54 |
| M2 cores K/16 parts | 0.074 | 0.074 | 1.03 | 0.0003425 | hypothesis sample | 0 | 0.293 |
| M3 3xTF32 K/16 parts | 0.074 | 0.072 | 1.03 | 0.0003425 | hypothesis sample | 0 | 0.759 |
| M2 cores K/16 atomicAdd | 0.074 | 0.074 | 1.03 | 0.0003425 | hypothesis sample | 7277 | 0.293 |
| M3 3xTF32 K/16 atomicAdd | 0.074 | 0.072 | 1.03 | 0.0003424 | hypothesis sample | 6700 | 0.759 |
| M2 cores K/64 parts | 0.082 | 0.076 | 1.14 | 0.0003806 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 K/64 parts | 0.094 | 0.092 | 1.11 | 0.0004376 | hypothesis sample | 0 | 0.217 |
| M2 cores K/64 atomicAdd | 0.086 | 0.080 | 1.13 | 0.0003996 | hypothesis sample | 13270 | 0.144 |
| M3 3xTF32 K/64 atomicAdd | 0.082 | 0.078 | 1.08 | 0.0003806 | hypothesis sample | 12686 | 0.24 |
| M1 fused | 1.603 | 1.596 | 1.01 | 0.007442 | hypothesis sample | 0 | 179 |
| M1t fused, tables | 1.592 | 1.588 | 1.01 | 0.007394 | hypothesis sample | 0 | 0.624 |

The whole, E + Q + L + P + X + F: M2 cores 1.02 ms (E 28 %); M3 3xTF32 1.02 ms (E 28 %); M3 TF32 1.55 ms (E 18 %); M1 fused + L + F 1.62 ms; M1t fused, tables + L + F 1.61 ms;

#### images: n=128 N=256 linear c64 I=32 R=1024 T=32 (K = 6572, live hypotheses = 1048576)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.289 | 0.289 | 1.01 | 0.04291 | slice sample |  |  |
| Q image side | 0.010 | 0.010 | 1.00 | 0.02435 | row sample |  |  |
| L live lists | 0.020 | 0.020 | 1.00 | 0.01953 | hypothesis |  |  |
| P power | 0.625 | 0.625 | 1.01 | 0.002901 | pair sample |  |  |
| M0 floor | 0.029 | 0.029 | 2.36 | 0.004131 | row sample |  |  |
| F fold | 0.023 | 0.020 | 1.10 | 0.02148 | hypothesis |  |  |
| M2 cores 128x64 | 1.881 | 1.861 | 1.01 | 0.000273 | hypothesis sample | 0 | 1.76 |
| M3 3xTF32 128x64 | 1.252 | 1.248 | 1.13 | 0.0001817 | hypothesis sample | 0 | 16.2 |
| M3 TF32 128x64 | 0.988 | 0.986 | 1.01 | 0.0001434 | hypothesis sample | 0 | 387 |
| M2 cores K/4 parts | 1.883 | 1.881 | 1.01 | 0.0002733 | hypothesis sample | 0 | 0.798 |
| M3 3xTF32 K/4 parts | 1.390 | 1.388 | 1.00 | 0.0002016 | hypothesis sample | 0 | 4.28 |
| M2 cores K/4 atomicAdd | 1.969 | 1.961 | 1.01 | 0.0002857 | hypothesis sample | 9338 | 0.786 |
| M3 3xTF32 K/4 atomicAdd | 1.222 | 1.220 | 1.03 | 0.0001773 | hypothesis sample | 0 | 4.26 |
| M2 cores K/16 parts | 1.699 | 1.697 | 1.00 | 0.0002465 | hypothesis sample | 0 | 0.266 |
| M3 3xTF32 K/16 parts | 1.369 | 1.359 | 1.01 | 0.0001987 | hypothesis sample | 0 | 0.775 |
| M2 cores K/16 atomicAdd | 1.713 | 1.705 | 1.01 | 0.0002486 | hypothesis sample | 19593 | 0.266 |
| M3 3xTF32 K/16 atomicAdd | 1.197 | 1.193 | 1.01 | 0.0001737 | hypothesis sample | 0 | 0.802 |
| M2 cores K/64 parts | 2.033 | 2.031 | 1.00 | 0.000295 | hypothesis sample | 0 | 0.139 |
| M3 3xTF32 K/64 parts | 1.879 | 1.879 | 1.00 | 0.0002727 | hypothesis sample | 0 | 0.276 |
| M2 cores K/64 atomicAdd | 1.959 | 1.957 | 1.00 | 0.0002843 | hypothesis sample | 6063 | 0.163 |
| M3 3xTF32 K/64 atomicAdd | 1.666 | 1.656 | 1.02 | 0.0002418 | hypothesis sample | 0 | 0.276 |
| M1 fused | 13.585 | 13.493 | 1.01 | 0.001971 | hypothesis sample | 0 | 183 |
| M1t fused, tables | 15.353 | 15.275 | 1.01 | 0.002228 | hypothesis sample | 0 | 0.571 |

The whole, E + Q + L + P + X + F: M2 cores 2.67 ms (E 11 %); M3 3xTF32 2.22 ms (E 13 %); M3 TF32 1.95 ms (E 15 %); M1 fused + L + F 13.63 ms; M1t fused, tables + L + F 15.40 ms;

### Transforms

#### transforms: n=128 N=256 linear c64 I=8 R=100 T=32 (K = 6572, live hypotheses = 25600)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.031 | 0.031 | 1.00 | 0.04674 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.01 | 0.02337 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 0.4 | hypothesis |  |  |
| P power | 0.305 | 0.303 | 1.37 | 0.05804 | pair sample |  |  |
| M0 floor | 0.006 | 0.006 | 1.34 | 0.008656 | row sample |  |  |
| F fold | 0.004 | 0.004 | 2.25 | 0.16 | hypothesis |  |  |
| M2 cores 128x64 | 1.342 | 1.340 | 1.09 | 0.007979 | hypothesis sample | 0 | 1.49 |
| M3 3xTF32 128x64 | 1.027 | 1.017 | 1.01 | 0.006105 | hypothesis sample | 0 | 13.4 |
| M3 TF32 128x64 | 0.745 | 0.745 | 1.00 | 0.004431 | hypothesis sample | 0 | 355 |
| M2 cores K/4 parts | 0.346 | 0.344 | 1.01 | 0.002057 | hypothesis sample | 0 | 0.634 |
| M3 3xTF32 K/4 parts | 0.270 | 0.268 | 1.01 | 0.001607 | hypothesis sample | 0 | 3.46 |
| M2 cores K/4 atomicAdd | 0.348 | 0.344 | 1.01 | 0.002069 | hypothesis sample | 11 | 0.634 |
| M3 3xTF32 K/4 atomicAdd | 0.272 | 0.268 | 1.02 | 0.001619 | hypothesis sample | 23 | 3.46 |
| M2 cores K/16 parts | 0.098 | 0.096 | 1.02 | 0.0005843 | hypothesis sample | 0 | 0.243 |
| M3 3xTF32 K/16 parts | 0.082 | 0.080 | 1.03 | 0.0004869 | hypothesis sample | 0 | 0.863 |
| M2 cores K/16 atomicAdd | 0.098 | 0.096 | 1.02 | 0.0005843 | hypothesis sample | 2298 | 0.243 |
| M3 3xTF32 K/16 atomicAdd | 0.080 | 0.080 | 1.00 | 0.0004747 | hypothesis sample | 2330 | 0.821 |
| M2 cores K/64 parts | 0.080 | 0.078 | 1.03 | 0.0004747 | hypothesis sample | 0 | 0.135 |
| M3 3xTF32 K/64 parts | 0.072 | 0.069 | 1.03 | 0.000426 | hypothesis sample | 0 | 0.241 |
| M2 cores K/64 atomicAdd | 0.078 | 0.078 | 1.03 | 0.0004626 | hypothesis sample | 10191 | 0.166 |
| M3 3xTF32 K/64 atomicAdd | 0.070 | 0.068 | 1.06 | 0.0004139 | hypothesis sample | 10001 | 0.26 |
| M1 fused | 1.539 | 1.539 | 1.03 | 0.009148 | hypothesis sample | 0 | 160 |
| M1t fused, tables | 1.441 | 1.439 | 1.00 | 0.008564 | hypothesis sample | 0 | 0.533 |

The whole, E + Q + L + P + X + F: M2 cores 0.44 ms (E 7 %); M3 3xTF32 0.43 ms (E 7 %); M3 TF32 1.10 ms (E 3 %); M1 fused + L + F 1.55 ms; M1t fused, tables + L + F 1.46 ms;

#### transforms: n=128 N=256 linear c64 I=8 R=5000 T=32 (K = 6572, live hypotheses = 1280000)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 1.465 | 1.453 | 1.02 | 0.04459 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.023 | 0.020 | 1.10 | 0.0176 | hypothesis |  |  |
| P power | 1.056 | 1.041 | 1.04 | 0.004016 | pair sample |  |  |
| M0 floor | 0.334 | 0.332 | 1.02 | 0.01014 | row sample |  |  |
| F fold | 0.029 | 0.025 | 1.33 | 0.0224 | hypothesis |  |  |
| M2 cores 128x64 | 2.010 | 1.994 | 1.01 | 0.000239 | hypothesis sample | 0 | 1.66 |
| M3 3xTF32 128x64 | 1.760 | 1.756 | 1.01 | 0.0002093 | hypothesis sample | 0 | 12.8 |
| M3 TF32 128x64 | 1.455 | 1.441 | 1.02 | 0.000173 | hypothesis sample | 0 | 335 |
| M2 cores K/4 parts | 2.231 | 2.196 | 1.05 | 0.0002652 | hypothesis sample | 0 | 0.561 |
| M3 3xTF32 K/4 parts | 1.799 | 1.783 | 1.01 | 0.0002139 | hypothesis sample | 0 | 3.05 |
| M2 cores K/4 atomicAdd | 2.282 | 2.242 | 1.02 | 0.0002713 | hypothesis sample | 1646 | 0.561 |
| M3 3xTF32 K/4 atomicAdd | 1.789 | 1.785 | 1.00 | 0.0002127 | hypothesis sample | 2272 | 3.05 |
| M2 cores K/16 parts | 2.139 | 2.133 | 1.01 | 0.0002543 | hypothesis sample | 0 | 0.231 |
| M3 3xTF32 K/16 parts | 1.711 | 1.709 | 1.00 | 0.0002034 | hypothesis sample | 0 | 0.89 |
| M2 cores K/16 atomicAdd | 2.151 | 2.145 | 1.00 | 0.0002558 | hypothesis sample | 0 | 0.231 |
| M3 3xTF32 K/16 atomicAdd | 1.670 | 1.656 | 1.01 | 0.0001985 | hypothesis sample | 0 | 0.937 |
| M2 cores K/64 parts | 2.547 | 2.528 | 1.01 | 0.0003027 | hypothesis sample | 0 | 0.139 |
| M3 3xTF32 K/64 parts | 2.338 | 2.326 | 1.01 | 0.0002779 | hypothesis sample | 0 | 0.277 |
| M2 cores K/64 atomicAdd | 2.471 | 2.469 | 1.00 | 0.0002937 | hypothesis sample | 0 | 0.145 |
| M3 3xTF32 K/64 atomicAdd | 2.205 | 2.205 | 1.00 | 0.0002621 | hypothesis sample | 0 | 0.341 |
| M1 fused | 16.679 | 16.648 | 1.01 | 0.001983 | hypothesis sample | 0 | 165 |
| M1t fused, tables | 18.867 | 18.742 | 1.01 | 0.002243 | hypothesis sample | 0 | 0.516 |

The whole, E + Q + L + P + X + F: M2 cores 4.59 ms (E 32 %); M3 3xTF32 4.29 ms (E 34 %); M3 TF32 4.04 ms (E 36 %); M1 fused + L + F 16.73 ms; M1t fused, tables + L + F 18.92 ms;

### Shifts

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=1 (K = 6572, live hypotheses = 8192)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.289 | 0.289 | 1.00 | 0.04291 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.01 | 0.1039 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 1.25 | hypothesis |  |  |
| P power | 0.641 | 0.618 | 1.04 | 0.01191 | pair sample |  |  |
| M0 floor | 0.029 | 0.027 | 2.46 | 0.004227 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 0.5 | hypothesis |  |  |
| M2 cores 8x128 | 0.328 | 0.328 | 1.16 | 0.006086 | hypothesis sample | 0 | 1.97 |
| M3 3xTF32 8x128 | 0.295 | 0.295 | 1.01 | 0.005478 | hypothesis sample | 0 | 15.8 |
| M3 TF32 8x128 | 0.319 | 0.313 | 1.02 | 0.005934 | hypothesis sample | 0 | 361 |
| M2 cores 32x128 | 0.616 | 0.612 | 1.01 | 0.01145 | hypothesis sample | 0 | 1.97 |
| M3 3xTF32 32x128 | 0.623 | 0.618 | 1.01 | 0.01156 | hypothesis sample | 0 | 15.8 |
| M3 TF32 32x128 | 0.588 | 0.582 | 1.01 | 0.01092 | hypothesis sample | 0 | 361 |
| M2 cores 64x128 | 1.002 | 0.994 | 1.01 | 0.01862 | hypothesis sample | 0 | 1.97 |
| M3 3xTF32 64x128 | 1.048 | 1.039 | 1.01 | 0.01946 | hypothesis sample | 0 | 15.8 |
| M3 TF32 64x128 | 0.731 | 0.729 | 1.01 | 0.01358 | hypothesis sample | 0 | 361 |
| M2 cores 128x64 | 1.220 | 1.220 | 1.00 | 0.02265 | hypothesis sample | 0 | 1.97 |
| M3 3xTF32 128x64 | 0.992 | 0.982 | 1.01 | 0.01843 | hypothesis sample | 0 | 15.8 |
| M3 TF32 128x64 | 0.717 | 0.709 | 1.01 | 0.01331 | hypothesis sample | 0 | 361 |
| M2 cores 256x64 | 1.224 | 1.211 | 1.01 | 0.02273 | hypothesis sample | 0 | 1.97 |
| M3 3xTF32 256x64 | 1.125 | 1.125 | 1.00 | 0.0209 | hypothesis sample | 0 | 15.8 |
| M3 TF32 256x64 | 0.733 | 0.727 | 1.01 | 0.01362 | hypothesis sample | 0 | 361 |
| M2 cores K/4 parts | 0.086 | 0.086 | 1.02 | 0.001598 | hypothesis sample | 0 | 0.885 |
| M3 3xTF32 K/4 parts | 0.080 | 0.078 | 1.03 | 0.001484 | hypothesis sample | 0 | 3.85 |
| M2 cores K/4 atomicAdd | 0.088 | 0.088 | 1.00 | 0.001636 | hypothesis sample | 527 | 0.885 |
| M3 3xTF32 K/4 atomicAdd | 0.080 | 0.080 | 1.00 | 0.001484 | hypothesis sample | 541 | 3.84 |
| M2 cores K/16 parts | 0.043 | 0.043 | 1.00 | 0.0007988 | hypothesis sample | 0 | 0.232 |
| M3 3xTF32 K/16 parts | 0.037 | 0.035 | 1.06 | 0.0006847 | hypothesis sample | 0 | 0.879 |
| M2 cores K/16 atomicAdd | 0.043 | 0.043 | 1.24 | 0.0007988 | hypothesis sample | 2114 | 0.239 |
| M3 3xTF32 K/16 atomicAdd | 0.037 | 0.037 | 1.00 | 0.0006847 | hypothesis sample | 1858 | 0.867 |
| M2 cores K/64 parts | 0.043 | 0.043 | 1.05 | 0.0007988 | hypothesis sample | 0 | 0.155 |
| M3 3xTF32 K/64 parts | 0.041 | 0.039 | 1.11 | 0.0007608 | hypothesis sample | 0 | 0.26 |
| M2 cores K/64 atomicAdd | 0.045 | 0.043 | 1.10 | 0.0008369 | hypothesis sample | 3419 | 0.163 |
| M3 3xTF32 K/64 atomicAdd | 0.041 | 0.041 | 1.10 | 0.0007608 | hypothesis sample | 3345 | 0.26 |
| M1 fused | 3.725 | 3.711 | 1.01 | 0.06919 | hypothesis sample | 0 | 47.6 |
| M1t fused, tables | 3.551 | 3.531 | 1.01 | 0.06596 | hypothesis sample | 0 | 0.231 |

The whole, E + Q + L + P + X + F: M2 cores 0.99 ms (E 29 %); M3 3xTF32 0.99 ms (E 29 %); M3 TF32 1.27 ms (E 23 %); M1 fused + L + F 3.74 ms; M1t fused, tables + L + F 3.57 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=9 (K = 6572, live hypotheses = 73728)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.289 | 0.287 | 1.05 | 0.04291 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.00 | 0.05499 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 0.1389 | hypothesis |  |  |
| P power | 0.641 | 0.612 | 1.05 | 0.01191 | pair sample |  |  |
| M0 floor | 0.029 | 0.027 | 2.46 | 0.004227 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.08333 | hypothesis |  |  |
| M2 cores 8x128 | 0.336 | 0.336 | 1.16 | 0.0006932 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 8x128 | 0.305 | 0.305 | 1.02 | 0.0006298 | hypothesis sample | 0 | 14.7 |
| M3 TF32 8x128 | 0.328 | 0.324 | 1.01 | 0.0006763 | hypothesis sample | 0 | 304 |
| M2 cores 32x128 | 0.606 | 0.604 | 1.01 | 0.001251 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 32x128 | 0.618 | 0.616 | 1.01 | 0.001276 | hypothesis sample | 0 | 14.7 |
| M3 TF32 32x128 | 0.604 | 0.602 | 1.01 | 0.001247 | hypothesis sample | 0 | 304 |
| M2 cores 64x128 | 1.048 | 1.048 | 1.00 | 0.002162 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 64x128 | 1.062 | 1.062 | 1.00 | 0.002192 | hypothesis sample | 0 | 14.7 |
| M3 TF32 64x128 | 0.735 | 0.733 | 1.01 | 0.001517 | hypothesis sample | 0 | 304 |
| M2 cores 128x64 | 1.291 | 1.289 | 1.00 | 0.002665 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 128x64 | 1.015 | 1.007 | 1.01 | 0.002094 | hypothesis sample | 0 | 14.7 |
| M3 TF32 128x64 | 0.733 | 0.725 | 1.02 | 0.001513 | hypothesis sample | 0 | 304 |
| M2 cores 256x64 | 1.252 | 1.240 | 1.01 | 0.002585 | hypothesis sample | 0 | 1.6 |
| M3 3xTF32 256x64 | 1.134 | 1.121 | 1.01 | 0.002339 | hypothesis sample | 0 | 14.7 |
| M3 TF32 256x64 | 0.756 | 0.752 | 1.01 | 0.00156 | hypothesis sample | 0 | 304 |
| M2 cores K/4 parts | 0.332 | 0.328 | 1.01 | 0.0006847 | hypothesis sample | 0 | 0.636 |
| M3 3xTF32 K/4 parts | 0.266 | 0.264 | 1.01 | 0.0005495 | hypothesis sample | 0 | 3.38 |
| M2 cores K/4 atomicAdd | 0.332 | 0.332 | 1.04 | 0.0006847 | hypothesis sample | 1677 | 0.649 |
| M3 3xTF32 K/4 atomicAdd | 0.270 | 0.270 | 1.01 | 0.0005579 | hypothesis sample | 2580 | 3.39 |
| M2 cores K/16 parts | 0.242 | 0.240 | 1.02 | 0.0004987 | hypothesis sample | 0 | 0.255 |
| M3 3xTF32 K/16 parts | 0.201 | 0.201 | 1.02 | 0.0004142 | hypothesis sample | 0 | 0.869 |
| M2 cores K/16 atomicAdd | 0.242 | 0.240 | 1.01 | 0.0004987 | hypothesis sample | 14644 | 0.23 |
| M3 3xTF32 K/16 atomicAdd | 0.201 | 0.201 | 1.01 | 0.0004142 | hypothesis sample | 12061 | 0.869 |
| M2 cores K/64 parts | 0.258 | 0.256 | 1.01 | 0.0005326 | hypothesis sample | 0 | 0.134 |
| M3 3xTF32 K/64 parts | 0.281 | 0.279 | 1.02 | 0.0005791 | hypothesis sample | 0 | 0.259 |
| M2 cores K/64 atomicAdd | 0.274 | 0.272 | 1.02 | 0.0005664 | hypothesis sample | 24297 | 0.216 |
| M3 3xTF32 K/64 atomicAdd | 0.225 | 0.223 | 1.01 | 0.0004649 | hypothesis sample | 18375 | 0.273 |
| M1 fused | 3.699 | 3.654 | 1.02 | 0.007633 | hypothesis sample | 0 | 52.6 |
| M1t fused, tables | 3.629 | 3.619 | 1.01 | 0.00749 | hypothesis sample | 0 | 0.242 |

The whole, E + Q + L + P + X + F: M2 cores 1.19 ms (E 24 %); M3 3xTF32 1.15 ms (E 25 %); M3 TF32 1.28 ms (E 23 %); M1 fused + L + F 3.72 ms; M1t fused, tables + L + F 3.65 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=200 (K = 6572, live hypotheses = 1638400)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.291 | 0.289 | 1.01 | 0.04321 | slice sample |  |  |
| Q image side | 0.016 | 0.014 | 1.14 | 0.01196 | row sample |  |  |
| L live lists | 0.027 | 0.025 | 1.08 | 0.01625 | hypothesis |  |  |
| P power | 0.655 | 0.637 | 1.04 | 0.01217 | pair sample |  |  |
| M0 floor | 0.029 | 0.027 | 2.62 | 0.004227 | row sample |  |  |
| F fold | 0.033 | 0.031 | 1.27 | 0.02 | hypothesis |  |  |
| M2 cores 8x128 | 6.006 | 5.955 | 1.01 | 0.0005578 | hypothesis sample | 0 | 1.47 |
| M3 3xTF32 8x128 | 5.346 | 5.338 | 1.01 | 0.0004965 | hypothesis sample | 0 | 14.2 |
| M3 TF32 8x128 | 5.273 | 5.264 | 1.00 | 0.0004897 | hypothesis sample | 0 | 337 |
| M2 cores 32x128 | 2.577 | 2.557 | 1.01 | 0.0002394 | hypothesis sample | 0 | 1.47 |
| M3 3xTF32 32x128 | 2.955 | 2.947 | 1.01 | 0.0002745 | hypothesis sample | 0 | 14.2 |
| M3 TF32 32x128 | 2.182 | 2.180 | 1.00 | 0.0002027 | hypothesis sample | 0 | 337 |
| M2 cores 64x128 | 3.512 | 3.490 | 1.01 | 0.0003262 | hypothesis sample | 0 | 1.47 |
| M3 3xTF32 64x128 | 2.869 | 2.853 | 1.01 | 0.0002665 | hypothesis sample | 0 | 14.2 |
| M3 TF32 64x128 | 1.463 | 1.459 | 1.01 | 0.0001359 | hypothesis sample | 0 | 337 |
| M2 cores 128x64 | 4.491 | 4.483 | 1.00 | 0.0004171 | hypothesis sample | 0 | 1.47 |
| M3 3xTF32 128x64 | 3.160 | 3.049 | 1.05 | 0.0002935 | hypothesis sample | 0 | 14.2 |
| M3 TF32 128x64 | 1.680 | 1.648 | 1.03 | 0.0001561 | hypothesis sample | 0 | 337 |
| M2 cores 256x64 | 3.854 | 3.822 | 1.01 | 0.000358 | hypothesis sample | 0 | 1.47 |
| M3 3xTF32 256x64 | 3.762 | 3.740 | 1.01 | 0.0003494 | hypothesis sample | 0 | 14.2 |
| M3 TF32 256x64 | 2.461 | 2.444 | 1.01 | 0.0002285 | hypothesis sample | 0 | 337 |
| M1 fused | 9.690 | 9.600 | 1.01 | 0.0008999 | hypothesis sample | 0 | 598 |
| M1t fused, tables | 14.896 | 14.876 | 1.01 | 0.001383 | hypothesis sample | 0 | 1.72 |

The whole, E + Q + L + P + X + F: M2 cores 3.60 ms (E 8 %); M3 3xTF32 3.89 ms (E 7 %); M3 TF32 2.49 ms (E 12 %); M1 fused + L + F 9.75 ms; M1t fused, tables + L + F 14.96 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists (K = 6572, live hypotheses = 8192)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.289 | 0.289 | 1.01 | 0.04291 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.01 | 0.1039 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 1.25 | hypothesis |  |  |
| P power | 0.641 | 0.618 | 1.04 | 0.01191 | pair sample |  |  |
| M0 floor | 0.029 | 0.027 | 2.39 | 0.004227 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 0.5 | hypothesis |  |  |
| M2 cores 8x128 | 0.328 | 0.326 | 1.14 | 0.006086 | hypothesis sample | 0 | 1.97 |
| M3 3xTF32 8x128 | 0.297 | 0.293 | 1.01 | 0.005516 | hypothesis sample | 0 | 15.8 |
| M3 TF32 8x128 | 0.317 | 0.317 | 1.01 | 0.005896 | hypothesis sample | 0 | 361 |
| M2 cores K/4 parts | 0.285 | 0.285 | 1.00 | 0.005288 | hypothesis sample | 0 | 0.885 |
| M3 3xTF32 K/4 parts | 0.248 | 0.246 | 1.02 | 0.004603 | hypothesis sample | 0 | 3.85 |
| M2 cores K/4 atomicAdd | 0.287 | 0.287 | 1.00 | 0.005326 | hypothesis sample | 88 | 0.885 |
| M3 3xTF32 K/4 atomicAdd | 0.250 | 0.248 | 1.02 | 0.004641 | hypothesis sample | 321 | 3.84 |
| M2 cores K/16 parts | 0.240 | 0.240 | 1.01 | 0.004451 | hypothesis sample | 0 | 0.232 |
| M3 3xTF32 K/16 parts | 0.221 | 0.219 | 1.02 | 0.004108 | hypothesis sample | 0 | 0.879 |
| M2 cores K/16 atomicAdd | 0.242 | 0.240 | 1.03 | 0.004489 | hypothesis sample | 697 | 0.232 |
| M3 3xTF32 K/16 atomicAdd | 0.221 | 0.221 | 1.01 | 0.004109 | hypothesis sample | 1010 | 0.892 |
| M2 cores K/64 parts | 0.242 | 0.240 | 1.01 | 0.004489 | hypothesis sample | 0 | 0.155 |
| M3 3xTF32 K/64 parts | 0.223 | 0.221 | 1.02 | 0.004147 | hypothesis sample | 0 | 0.26 |
| M2 cores K/64 atomicAdd | 0.242 | 0.240 | 1.01 | 0.004489 | hypothesis sample | 2027 | 0.168 |
| M3 3xTF32 K/64 atomicAdd | 0.223 | 0.223 | 1.01 | 0.004147 | hypothesis sample | 2352 | 0.26 |
| M1 fused | 3.734 | 3.723 | 1.01 | 0.06935 | hypothesis sample | 0 | 47.6 |
| M1t fused, tables | 3.551 | 3.545 | 1.01 | 0.06596 | hypothesis sample | 0 | 0.231 |

The whole, E + Q + L + P + X + F: M2 cores 1.19 ms (E 24 %); M3 3xTF32 1.17 ms (E 25 %); M3 TF32 1.27 ms (E 23 %); M1 fused + L + F 3.75 ms; M1t fused, tables + L + F 3.57 ms;

#### shifts: n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.289 | 0.287 | 1.01 | 0.04291 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.643 | 0.623 | 1.04 | 0.01194 | pair sample |  |  |
| M0 floor | 0.029 | 0.027 | 2.38 | 0.004227 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.25 | 0.03125 | hypothesis |  |  |
| M2 cores 32x128 | 0.668 | 0.621 | 1.27 | 0.0003875 | hypothesis sample | 0 | 1.41 |
| M3 3xTF32 32x128 | 0.629 | 0.623 | 1.02 | 0.0003649 | hypothesis sample | 0 | 13.7 |
| M3 TF32 32x128 | 0.618 | 0.616 | 1.00 | 0.000359 | hypothesis sample | 0 | 312 |
| M2 cores K/4 parts | 0.516 | 0.514 | 1.01 | 0.0002996 | hypothesis sample | 0 | 0.629 |
| M3 3xTF32 K/4 parts | 0.674 | 0.616 | 1.11 | 0.0003911 | hypothesis sample | 0 | 3.45 |
| M2 cores K/4 atomicAdd | 0.518 | 0.516 | 1.17 | 0.0003008 | hypothesis sample | 10361 | 0.629 |
| M3 3xTF32 K/4 atomicAdd | 0.627 | 0.612 | 1.11 | 0.0003638 | hypothesis sample | 9385 | 3.46 |
| M2 cores K/16 parts | 0.463 | 0.459 | 1.04 | 0.0002687 | hypothesis sample | 0 | 0.247 |
| M3 3xTF32 K/16 parts | 0.537 | 0.522 | 1.04 | 0.0003115 | hypothesis sample | 0 | 0.817 |
| M2 cores K/16 atomicAdd | 0.467 | 0.467 | 1.00 | 0.000271 | hypothesis sample | 28034 | 0.247 |
| M3 3xTF32 K/16 atomicAdd | 0.498 | 0.496 | 1.01 | 0.0002889 | hypothesis sample | 18641 | 0.86 |
| M2 cores K/64 parts | 0.522 | 0.522 | 1.01 | 0.0003032 | hypothesis sample | 0 | 0.143 |
| M3 3xTF32 K/64 parts | 0.569 | 0.569 | 1.00 | 0.0003305 | hypothesis sample | 0 | 0.213 |
| M2 cores K/64 atomicAdd | 0.516 | 0.514 | 1.01 | 0.0002996 | hypothesis sample | 41456 | 0.161 |
| M3 3xTF32 K/64 atomicAdd | 0.508 | 0.506 | 1.00 | 0.0002948 | hypothesis sample | 14103 | 0.252 |
| M1 fused | 3.920 | 3.895 | 1.01 | 0.002275 | hypothesis sample | 0 | 164 |
| M1t fused, tables | 4.516 | 4.491 | 1.01 | 0.002621 | hypothesis sample | 0 | 0.48 |

The whole, E + Q + L + P + X + F: M2 cores 1.43 ms (E 20 %); M3 3xTF32 1.50 ms (E 19 %); M3 TF32 1.58 ms (E 18 %); M1 fused + L + F 3.94 ms; M1t fused, tables + L + F 4.54 ms;

### Masks

#### mask: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform (K = 6572, live hypotheses = 13108, live transforms = 1024)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.291 | 0.291 | 1.00 | 0.04321 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.015 | 0.014 | 1.14 | 0.05859 | hypothesis |  |  |
| P power | 0.641 | 0.621 | 1.04 | 0.01191 | pair sample |  |  |
| M0 floor | 0.029 | 0.027 | 2.38 | 0.004227 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.00 | 0.03125 | hypothesis |  |  |
| M2 cores 32x128 | 0.608 | 0.604 | 1.16 | 0.007061 | hypothesis sample | 0 | 1.87 |
| M3 3xTF32 32x128 | 0.627 | 0.625 | 1.02 | 0.007275 | hypothesis sample | 0 | 14.1 |
| M3 TF32 32x128 | 0.621 | 0.618 | 1.01 | 0.007203 | hypothesis sample | 0 | 322 |
| M2 cores K/4 parts | 0.367 | 0.365 | 1.02 | 0.004255 | hypothesis sample | 0 | 0.53 |
| M3 3xTF32 K/4 parts | 0.387 | 0.385 | 1.01 | 0.004493 | hypothesis sample | 0 | 3.14 |
| M2 cores K/4 atomicAdd | 0.367 | 0.367 | 1.01 | 0.004256 | hypothesis sample | 518 | 0.53 |
| M3 3xTF32 K/4 atomicAdd | 0.385 | 0.385 | 1.01 | 0.004469 | hypothesis sample | 490 | 3.14 |
| M2 cores K/16 parts | 0.381 | 0.375 | 1.03 | 0.004422 | hypothesis sample | 0 | 0.281 |
| M3 3xTF32 K/16 parts | 0.416 | 0.412 | 1.01 | 0.004826 | hypothesis sample | 0 | 0.929 |
| M2 cores K/16 atomicAdd | 0.387 | 0.385 | 1.02 | 0.004494 | hypothesis sample | 2045 | 0.281 |
| M3 3xTF32 K/16 atomicAdd | 0.387 | 0.387 | 1.02 | 0.004494 | hypothesis sample | 1613 | 0.978 |
| M2 cores K/64 parts | 0.449 | 0.446 | 1.00 | 0.005207 | hypothesis sample | 0 | 0.159 |
| M3 3xTF32 K/64 parts | 0.490 | 0.487 | 1.01 | 0.005682 | hypothesis sample | 0 | 0.227 |
| M2 cores K/64 atomicAdd | 0.444 | 0.442 | 1.00 | 0.005159 | hypothesis sample | 2908 | 0.171 |
| M3 3xTF32 K/64 atomicAdd | 0.426 | 0.424 | 1.00 | 0.004945 | hypothesis sample | 1527 | 0.278 |
| M1 fused | 3.637 | 3.629 | 1.01 | 0.04222 | hypothesis sample | 0 | 164 |
| M1t fused, tables | 4.260 | 4.237 | 1.01 | 0.04945 | hypothesis sample | 0 | 0.519 |

The whole, E + Q + L + P + X + F: M2 cores 1.33 ms (E 22 %); M3 3xTF32 1.35 ms (E 22 %); M3 TF32 1.58 ms (E 18 %); M1 fused + L + F 3.66 ms; M1t fused, tables + L + F 4.28 ms;

#### mask: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.100 | 0.098 | 1.02 | 0.04478 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.518 | 0.514 | 1.01 | 0.009624 | pair sample |  |  |
| M0 floor | 0.051 | 0.051 | 1.32 | 0.007549 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.02344 | hypothesis |  |  |
| M2 cores 32x128 | 0.541 | 0.522 | 1.31 | 0.01276 | hypothesis sample | 0 | 1.69 |
| M3 3xTF32 32x128 | 0.520 | 0.518 | 1.01 | 0.01227 | hypothesis sample | 0 | 13.9 |
| M3 TF32 32x128 | 0.461 | 0.459 | 1.01 | 0.01087 | hypothesis sample | 0 | 304 |
| M2 cores K/4 parts | 0.176 | 0.137 | 1.45 | 0.004156 | hypothesis sample | 0 | 0.672 |
| M3 3xTF32 K/4 parts | 0.139 | 0.139 | 1.01 | 0.003286 | hypothesis sample | 0 | 3.38 |
| M2 cores K/4 atomicAdd | 0.139 | 0.139 | 1.46 | 0.003286 | hypothesis sample | 247 | 0.672 |
| M3 3xTF32 K/4 atomicAdd | 0.141 | 0.141 | 1.00 | 0.003334 | hypothesis sample | 187 | 3.41 |
| M2 cores K/16 parts | 0.074 | 0.072 | 1.03 | 0.00174 | hypothesis sample | 0 | 0.258 |
| M3 3xTF32 K/16 parts | 0.072 | 0.072 | 1.03 | 0.001691 | hypothesis sample | 0 | 0.793 |
| M2 cores K/16 atomicAdd | 0.074 | 0.074 | 1.03 | 0.00174 | hypothesis sample | 1789 | 0.258 |
| M3 3xTF32 K/16 atomicAdd | 0.074 | 0.072 | 1.06 | 0.00174 | hypothesis sample | 1927 | 0.815 |
| M2 cores K/64 parts | 0.061 | 0.057 | 1.07 | 0.00145 | hypothesis sample | 0 | 0.157 |
| M3 3xTF32 K/64 parts | 0.061 | 0.059 | 1.03 | 0.00145 | hypothesis sample | 0 | 0.213 |
| M2 cores K/64 atomicAdd | 0.059 | 0.057 | 1.07 | 0.001401 | hypothesis sample | 2584 | 0.14 |
| M3 3xTF32 K/64 atomicAdd | 0.061 | 0.059 | 1.07 | 0.00145 | hypothesis sample | 2456 | 0.264 |
| M1 fused | 1.662 | 1.625 | 1.02 | 0.03921 | hypothesis sample | 0 | 165 |
| M1t fused, tables | 1.435 | 1.431 | 1.00 | 0.03385 | hypothesis sample | 0 | 0.546 |

The whole, E + Q + L + P + X + F: M2 cores 0.71 ms (E 14 %); M3 3xTF32 0.71 ms (E 14 %); M3 TF32 1.11 ms (E 9 %); M1 fused + L + F 1.68 ms; M1t fused, tables + L + F 1.46 ms;

### Windows, weights and packing

#### window: n=128 N=256 box c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.135 | 0.133 | 1.02 | 0.02009 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.639 | 0.623 | 1.03 | 0.01187 | pair sample |  |  |
| M0 floor | 0.029 | 0.027 | 2.46 | 0.004227 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.25 | 0.03125 | hypothesis |  |  |
| M2 cores 128x64 | 1.396 | 1.357 | 1.23 | 0.0008101 | hypothesis sample | 0 | 1.46 |
| M3 3xTF32 128x64 | 1.035 | 1.021 | 1.20 | 0.0006009 | hypothesis sample | 0 | 12.5 |
| M3 TF32 128x64 | 0.753 | 0.741 | 1.02 | 0.0004369 | hypothesis sample | 0 | 300 |
| M2 cores K/4 parts | 0.477 | 0.471 | 1.02 | 0.000277 | hypothesis sample | 0 | 0.829 |
| M3 3xTF32 K/4 parts | 0.336 | 0.332 | 1.09 | 0.000195 | hypothesis sample | 0 | 3.35 |
| M2 cores K/4 atomicAdd | 0.473 | 0.473 | 1.00 | 0.0002746 | hypothesis sample | 3885 | 0.734 |
| M3 3xTF32 K/4 atomicAdd | 0.332 | 0.330 | 1.01 | 0.0001926 | hypothesis sample | 2945 | 3.34 |
| M2 cores K/16 parts | 0.504 | 0.496 | 1.03 | 0.0002924 | hypothesis sample | 0 | 0.241 |
| M3 3xTF32 K/16 parts | 0.440 | 0.438 | 1.01 | 0.0002556 | hypothesis sample | 0 | 0.705 |
| M2 cores K/16 atomicAdd | 0.539 | 0.508 | 1.07 | 0.0003126 | hypothesis sample | 23166 | 0.263 |
| M3 3xTF32 K/16 atomicAdd | 0.352 | 0.352 | 1.02 | 0.0002045 | hypothesis sample | 22737 | 0.772 |
| M2 cores K/64 parts | 0.553 | 0.549 | 1.01 | 0.0003209 | hypothesis sample | 0 | 0.162 |
| M3 3xTF32 K/64 parts | 0.528 | 0.526 | 1.01 | 0.0003067 | hypothesis sample | 0 | 0.22 |
| M2 cores K/64 atomicAdd | 0.547 | 0.545 | 1.01 | 0.0003174 | hypothesis sample | 35939 | 0.22 |
| M3 3xTF32 K/64 atomicAdd | 0.440 | 0.440 | 1.00 | 0.0002556 | hypothesis sample | 24370 | 0.242 |
| M1 fused | 2.188 | 2.154 | 1.03 | 0.00127 | hypothesis sample | 0 | 79.9 |
| M1t fused, tables | 2.461 | 2.450 | 1.01 | 0.001428 | hypothesis sample | 0 | 0.763 |

The whole, E + Q + L + P + X + F: M2 cores 1.28 ms (E 11 %); M3 3xTF32 1.14 ms (E 12 %); M3 TF32 1.56 ms (E 9 %); M1 fused + L + F 2.21 ms; M1t fused, tables + L + F 2.48 ms;

#### window: n=128 N=256 kb1.5 c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.821 | 0.815 | 1.01 | 0.122 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.643 | 0.621 | 1.04 | 0.01194 | pair sample |  |  |
| M0 floor | 0.027 | 0.027 | 2.46 | 0.003926 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.25 | 0.03125 | hypothesis |  |  |
| M2 cores 128x64 | 1.512 | 1.459 | 1.14 | 0.0008779 | hypothesis sample | 0 | 1.59 |
| M3 3xTF32 128x64 | 1.035 | 1.035 | 1.19 | 0.0006009 | hypothesis sample | 0 | 13.3 |
| M3 TF32 128x64 | 0.753 | 0.753 | 1.00 | 0.0004369 | hypothesis sample | 0 | 319 |
| M2 cores K/4 parts | 0.477 | 0.477 | 1.00 | 0.000277 | hypothesis sample | 0 | 0.636 |
| M3 3xTF32 K/4 parts | 0.336 | 0.332 | 1.07 | 0.000195 | hypothesis sample | 0 | 3.28 |
| M2 cores K/4 atomicAdd | 0.473 | 0.473 | 1.00 | 0.0002746 | hypothesis sample | 4092 | 0.636 |
| M3 3xTF32 K/4 atomicAdd | 0.332 | 0.328 | 1.02 | 0.0001926 | hypothesis sample | 4572 | 3.28 |
| M2 cores K/16 parts | 0.506 | 0.500 | 1.02 | 0.0002936 | hypothesis sample | 0 | 0.3 |
| M3 3xTF32 K/16 parts | 0.444 | 0.440 | 1.02 | 0.000258 | hypothesis sample | 0 | 0.801 |
| M2 cores K/16 atomicAdd | 0.541 | 0.504 | 1.09 | 0.0003138 | hypothesis sample | 20749 | 0.3 |
| M3 3xTF32 K/16 atomicAdd | 0.352 | 0.352 | 1.03 | 0.0002045 | hypothesis sample | 22065 | 0.823 |
| M2 cores K/64 parts | 0.551 | 0.549 | 1.01 | 0.0003198 | hypothesis sample | 0 | 0.167 |
| M3 3xTF32 K/64 parts | 0.528 | 0.528 | 1.01 | 0.0003067 | hypothesis sample | 0 | 0.271 |
| M2 cores K/64 atomicAdd | 0.547 | 0.545 | 1.01 | 0.0003174 | hypothesis sample | 34064 | 0.171 |
| M3 3xTF32 K/64 atomicAdd | 0.440 | 0.440 | 1.00 | 0.0002556 | hypothesis sample | 22177 | 0.271 |
| M1 fused | 19.878 | 19.681 | 1.02 | 0.01154 | hypothesis sample | 0 | 71.7 |
| M1t fused, tables | 28.026 | 27.862 | 1.01 | 0.01627 | hypothesis sample | 0 | 0.825 |

The whole, E + Q + L + P + X + F: M2 cores 1.97 ms (E 42 %); M3 3xTF32 1.83 ms (E 45 %); M3 TF32 2.25 ms (E 37 %); M1 fused + L + F 19.90 ms; M1t fused, tables + L + F 28.05 ms;

#### window: n=128 N=256 kb2 c64 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 1.334 | 1.328 | 1.01 | 0.1983 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.641 | 0.621 | 1.04 | 0.01191 | pair sample |  |  |
| M0 floor | 0.027 | 0.027 | 2.46 | 0.003926 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.25 | 0.03125 | hypothesis |  |  |
| M2 cores 128x64 | 1.490 | 1.424 | 1.17 | 0.0008648 | hypothesis sample | 0 | 1.38 |
| M3 3xTF32 128x64 | 1.035 | 1.025 | 1.27 | 0.0006009 | hypothesis sample | 0 | 12.6 |
| M3 TF32 128x64 | 0.753 | 0.753 | 1.00 | 0.0004369 | hypothesis sample | 0 | 322 |
| M2 cores K/4 parts | 0.477 | 0.477 | 1.00 | 0.000277 | hypothesis sample | 0 | 0.568 |
| M3 3xTF32 K/4 parts | 0.336 | 0.334 | 1.04 | 0.000195 | hypothesis sample | 0 | 3.21 |
| M2 cores K/4 atomicAdd | 0.473 | 0.473 | 1.00 | 0.0002746 | hypothesis sample | 5468 | 0.568 |
| M3 3xTF32 K/4 atomicAdd | 0.332 | 0.330 | 1.02 | 0.0001926 | hypothesis sample | 3269 | 3.18 |
| M2 cores K/16 parts | 0.506 | 0.500 | 1.02 | 0.0002936 | hypothesis sample | 0 | 0.281 |
| M3 3xTF32 K/16 parts | 0.444 | 0.438 | 1.02 | 0.000258 | hypothesis sample | 0 | 0.885 |
| M2 cores K/16 atomicAdd | 0.539 | 0.516 | 1.05 | 0.0003126 | hypothesis sample | 16593 | 0.281 |
| M3 3xTF32 K/16 atomicAdd | 0.352 | 0.352 | 1.02 | 0.0002045 | hypothesis sample | 17190 | 0.848 |
| M2 cores K/64 parts | 0.551 | 0.547 | 1.01 | 0.0003198 | hypothesis sample | 0 | 0.187 |
| M3 3xTF32 K/64 parts | 0.528 | 0.526 | 1.01 | 0.0003067 | hypothesis sample | 0 | 0.262 |
| M2 cores K/64 atomicAdd | 0.547 | 0.547 | 1.00 | 0.0003174 | hypothesis sample | 30110 | 0.187 |
| M3 3xTF32 K/64 atomicAdd | 0.442 | 0.440 | 1.00 | 0.0002568 | hypothesis sample | 18646 | 0.298 |
| M1 fused | 21.917 | 21.800 | 1.02 | 0.01272 | hypothesis sample | 0 | 66.4 |
| M1t fused, tables | 22.427 | 22.250 | 1.02 | 0.01302 | hypothesis sample | 0 | 0.895 |

The whole, E + Q + L + P + X + F: M2 cores 2.48 ms (E 54 %); M3 3xTF32 2.34 ms (E 57 %); M3 TF32 2.76 ms (E 48 %); M1 fused + L + F 21.94 ms; M1t fused, tables + L + F 22.45 ms;

#### packing: n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.319 | 0.317 | 1.01 | 0.04747 | slice sample |  |  |
| E coarse | 0.236 | 0.231 | 1.02 | 0.035 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03116 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| P power | 0.643 | 0.641 | 1.01 | 0.01194 | pair sample |  |  |
| M0 floor | 0.029 | 0.027 | 2.39 | 0.004227 | row sample |  |  |
| F fold | 0.008 | 0.008 | 1.25 | 0.03125 | hypothesis |  |  |
| M2 cores 128x64 | 1.508 | 1.431 | 1.17 | 0.0008755 | hypothesis sample | 0 | 1.98 |
| M3 3xTF32 128x64 | 1.035 | 1.025 | 1.15 | 0.0006009 | hypothesis sample | 0 | 17.2 |
| M3 TF32 128x64 | 0.753 | 0.745 | 1.01 | 0.0004369 | hypothesis sample | 0 | 319 |
| M2 cores K/4 parts | 0.477 | 0.475 | 1.01 | 0.000277 | hypothesis sample | 0 | 0.967 |
| M3 3xTF32 K/4 parts | 0.336 | 0.332 | 1.08 | 0.000195 | hypothesis sample | 0 | 4.07 |
| M2 cores K/4 atomicAdd | 0.473 | 0.473 | 1.00 | 0.0002746 | hypothesis sample | 7967 | 0.967 |
| M3 3xTF32 K/4 atomicAdd | 0.332 | 0.330 | 1.03 | 0.0001926 | hypothesis sample | 5422 | 4.07 |
| M2 cores K/16 parts | 0.506 | 0.502 | 1.01 | 0.0002936 | hypothesis sample | 0 | 0.432 |
| M3 3xTF32 K/16 parts | 0.442 | 0.438 | 1.02 | 0.0002568 | hypothesis sample | 0 | 0.946 |
| M2 cores K/16 atomicAdd | 0.543 | 0.532 | 1.02 | 0.000315 | hypothesis sample | 37744 | 0.479 |
| M3 3xTF32 K/16 atomicAdd | 0.352 | 0.352 | 1.02 | 0.0002045 | hypothesis sample | 38709 | 0.956 |
| M2 cores K/64 parts | 0.551 | 0.547 | 1.01 | 0.0003198 | hypothesis sample | 0 | 0.157 |
| M3 3xTF32 K/64 parts | 0.528 | 0.526 | 1.01 | 0.0003067 | hypothesis sample | 0 | 0.286 |
| M2 cores K/64 atomicAdd | 0.547 | 0.545 | 1.01 | 0.0003174 | hypothesis sample | 57803 | 0.19 |
| M3 3xTF32 K/64 atomicAdd | 0.442 | 0.440 | 1.01 | 0.0002568 | hypothesis sample | 40076 | 0.286 |
| M1 fused | 4.004 | 3.985 | 1.01 | 0.002324 | hypothesis sample | 0 | 148 |
| M1t fused, tables | 4.590 | 4.567 | 1.01 | 0.002664 | hypothesis sample | 0 | 0.794 |
| M1 fused, coarse | 2.961 | 2.943 | 1.01 | 0.001719 | hypothesis sample | 0 | 3.47e+03 |

The whole, E + Q + L + P + X + F: M2 cores 1.47 ms (E 22 %); M3 3xTF32 1.33 ms (E 24 %); M3 TF32 1.75 ms (E 18 %); with E coarse and M3 3xTF32 1.25 ms (E 19 %); M1 fused + L + F 4.03 ms; M1t fused, tables + L + F 4.61 ms;

### Crossings

#### crossing: n=128 N=256 linear c64 I=1 R=5000 T=1 (K = 6572, live hypotheses = 5000)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 1.465 | 1.461 | 1.01 | 0.04459 | slice sample |  |  |
| Q image side | 0.006 | 0.006 | 1.00 | 0.4674 | row sample |  |  |
| L live lists | 0.010 | 0.010 | 1.00 | 2.048 | hypothesis |  |  |
| P power | 1.062 | 1.015 | 1.06 | 0.03232 | pair sample |  |  |
| M0 floor | 0.334 | 0.332 | 1.02 | 0.01016 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.50 | 0.8192 | hypothesis |  |  |
| M2 cores 8x128 | 0.473 | 0.469 | 1.03 | 0.0144 | hypothesis sample | 0 | 1.81 |
| M3 3xTF32 8x128 | 0.457 | 0.457 | 1.01 | 0.0139 | hypothesis sample | 0 | 14.2 |
| M3 TF32 8x128 | 0.664 | 0.655 | 1.02 | 0.02019 | hypothesis sample | 0 | 383 |
| M2 cores K/4 parts | 0.471 | 0.469 | 1.01 | 0.01433 | hypothesis sample | 0 | 0.616 |
| M3 3xTF32 K/4 parts | 0.453 | 0.449 | 1.01 | 0.01377 | hypothesis sample | 0 | 3.21 |
| M2 cores K/4 atomicAdd | 0.479 | 0.477 | 1.03 | 0.01458 | hypothesis sample | 224 | 0.595 |
| M3 3xTF32 K/4 atomicAdd | 0.455 | 0.449 | 1.02 | 0.01384 | hypothesis sample | 245 | 3.26 |
| M2 cores K/16 parts | 0.528 | 0.524 | 1.02 | 0.01608 | hypothesis sample | 0 | 0.222 |
| M3 3xTF32 K/16 parts | 0.535 | 0.526 | 1.02 | 0.01627 | hypothesis sample | 0 | 0.995 |
| M2 cores K/16 atomicAdd | 0.537 | 0.535 | 1.01 | 0.01633 | hypothesis sample | 1102 | 0.245 |
| M3 3xTF32 K/16 atomicAdd | 0.535 | 0.530 | 1.02 | 0.01627 | hypothesis sample | 1163 | 0.945 |
| M2 cores K/64 parts | 0.518 | 0.514 | 1.02 | 0.01577 | hypothesis sample | 0 | 0.127 |
| M3 3xTF32 K/64 parts | 0.520 | 0.518 | 1.01 | 0.01583 | hypothesis sample | 0 | 0.231 |
| M2 cores K/64 atomicAdd | 0.518 | 0.516 | 1.02 | 0.01577 | hypothesis sample | 1871 | 0.144 |
| M3 3xTF32 K/64 atomicAdd | 0.518 | 0.512 | 1.02 | 0.01577 | hypothesis sample | 1950 | 0.267 |
| M1 fused | 2.121 | 2.113 | 1.01 | 0.06454 | hypothesis sample | 0 | 56.7 |
| M1t fused, tables | 2.020 | 2.012 | 1.02 | 0.06148 | hypothesis sample | 0 | 0.289 |

The whole, E + Q + L + P + X + F: M2 cores 3.02 ms (E 49 %); M3 3xTF32 3.00 ms (E 49 %); M3 TF32 3.21 ms (E 46 %); M1 fused + L + F 2.14 ms; M1t fused, tables + L + F 2.03 ms;

#### crossing: n=128 N=256 linear c64 I=32 R=100 T=200 (K = 6572, live hypotheses = 640000)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.031 | 0.031 | 1.00 | 0.04674 | slice sample |  |  |
| Q image side | 0.018 | 0.018 | 1.00 | 0.01209 | row sample |  |  |
| L live lists | 0.020 | 0.018 | 1.11 | 0.032 | hypothesis |  |  |
| P power | 0.358 | 0.307 | 1.85 | 0.01704 | pair sample |  |  |
| M0 floor | 0.008 | 0.008 | 1.00 | 0.009443 | row sample |  |  |
| F fold | 0.014 | 0.014 | 1.00 | 0.0224 | hypothesis |  |  |
| M2 cores 128x64 | 2.057 | 2.055 | 1.02 | 0.0004891 | hypothesis sample | 0 | 1.5 |
| M3 3xTF32 128x64 | 1.365 | 1.336 | 1.04 | 0.0003245 | hypothesis sample | 0 | 14.4 |
| M3 TF32 128x64 | 1.138 | 1.134 | 1.01 | 0.0002705 | hypothesis sample | 0 | 316 |
| M2 cores K/4 parts | 1.623 | 1.621 | 1.01 | 0.0003859 | hypothesis sample | 0 | 0.645 |
| M3 3xTF32 K/4 parts | 1.117 | 1.105 | 1.02 | 0.0002656 | hypothesis sample | 0 | 3.05 |
| M2 cores K/4 atomicAdd | 1.623 | 1.615 | 1.01 | 0.0003859 | hypothesis sample | 0 | 0.645 |
| M3 3xTF32 K/4 atomicAdd | 1.107 | 1.093 | 1.02 | 0.0002632 | hypothesis sample | 0 | 3.05 |
| M2 cores K/16 parts | 1.428 | 1.426 | 1.01 | 0.0003396 | hypothesis sample | 0 | 0.267 |
| M3 3xTF32 K/16 parts | 1.095 | 1.093 | 1.00 | 0.0002603 | hypothesis sample | 0 | 0.833 |
| M2 cores K/16 atomicAdd | 1.418 | 1.416 | 1.00 | 0.0003372 | hypothesis sample | 1480 | 0.267 |
| M3 3xTF32 K/16 atomicAdd | 1.076 | 1.074 | 1.01 | 0.0002559 | hypothesis sample | 531 | 0.845 |
| M2 cores K/64 parts | 1.654 | 1.652 | 1.00 | 0.0003932 | hypothesis sample | 0 | 0.145 |
| M3 3xTF32 K/64 parts | 1.611 | 1.609 | 1.00 | 0.000383 | hypothesis sample | 0 | 0.267 |
| M2 cores K/64 atomicAdd | 1.617 | 1.613 | 1.01 | 0.0003844 | hypothesis sample | 2238 | 0.183 |
| M3 3xTF32 K/64 atomicAdd | 1.431 | 1.428 | 1.00 | 0.0003401 | hypothesis sample | 2404 | 0.267 |
| M1 fused | 4.248 | 4.241 | 1.00 | 0.00101 | hypothesis sample | 0 | 836 |
| M1t fused, tables | 6.411 | 6.405 | 1.00 | 0.001524 | hypothesis sample | 0 | 2.03 |

The whole, E + Q + L + P + X + F: M2 cores 1.87 ms (E 2 %); M3 3xTF32 1.54 ms (E 2 %); M3 TF32 1.58 ms (E 2 %); M1 fused + L + F 4.28 ms; M1t fused, tables + L + F 6.45 ms;

#### split: n=256 N=512 linear c64 I=1 R=128 T=9 (K = 26026, live hypotheses = 1152)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 0.496 | 0.492 | 1.02 | 0.1488 | slice sample |  |  |
| Q image side | 0.008 | 0.008 | 1.00 | 0.03148 | row sample |  |  |
| L live lists | 0.008 | 0.008 | 1.00 | 7.111 | hypothesis |  |  |
| P power | 2.360 | 2.356 | 1.00 | 0.7085 | pair sample |  |  |
| M0 floor | 0.016 | 0.016 | 2.13 | 0.00488 | row sample |  |  |
| F fold | 0.004 | 0.004 | 1.00 | 3.556 | hypothesis |  |  |
| M2 cores 32x128 | 2.348 | 2.348 | 1.27 | 0.07831 | hypothesis sample | 0 | 1.56 |
| M3 3xTF32 32x128 | 2.291 | 2.270 | 1.01 | 0.0764 | hypothesis sample | 0 | 25.9 |
| M3 TF32 32x128 | 2.153 | 2.141 | 1.01 | 0.07183 | hypothesis sample | 0 | 191 |
| M2 cores K/4 parts | 0.594 | 0.588 | 1.01 | 0.01981 | hypothesis sample | 0 | 0.544 |
| M3 3xTF32 K/4 parts | 0.588 | 0.584 | 1.01 | 0.0196 | hypothesis sample | 0 | 6.16 |
| M2 cores K/4 atomicAdd | 0.594 | 0.594 | 1.00 | 0.01981 | hypothesis sample | 0 | 0.549 |
| M3 3xTF32 K/4 atomicAdd | 0.588 | 0.584 | 1.01 | 0.0196 | hypothesis sample | 133 | 6.16 |
| M2 cores K/16 parts | 0.156 | 0.156 | 1.00 | 0.005191 | hypothesis sample | 0 | 0.212 |
| M3 3xTF32 K/16 parts | 0.156 | 0.156 | 1.01 | 0.005191 | hypothesis sample | 0 | 1.68 |
| M2 cores K/16 atomicAdd | 0.158 | 0.156 | 1.01 | 0.00526 | hypothesis sample | 242 | 0.212 |
| M3 3xTF32 K/16 atomicAdd | 0.158 | 0.156 | 1.01 | 0.00526 | hypothesis sample | 282 | 1.68 |
| M2 cores K/64 parts | 0.045 | 0.045 | 1.05 | 0.001503 | hypothesis sample | 0 | 0.109 |
| M3 3xTF32 K/64 parts | 0.047 | 0.047 | 1.00 | 0.001571 | hypothesis sample | 0 | 0.362 |
| M2 cores K/64 atomicAdd | 0.047 | 0.047 | 1.00 | 0.001571 | hypothesis sample | 447 | 0.129 |
| M3 3xTF32 K/64 atomicAdd | 0.049 | 0.049 | 1.00 | 0.001639 | hypothesis sample | 494 | 0.358 |
| M1 fused | 5.910 | 5.897 | 1.01 | 0.1971 | hypothesis sample | 0 | 169 |
| M1t fused, tables | 5.844 | 5.807 | 1.01 | 0.1949 | hypothesis sample | 0 | 0.204 |

The whole, E + Q + L + P + X + F: M2 cores 2.92 ms (E 17 %); M3 3xTF32 2.92 ms (E 17 %); M3 TF32 5.03 ms (E 10 %); M1 fused + L + F 5.92 ms; M1t fused, tables + L + F 5.86 ms;

### complex128

#### type: n=128 N=256 linear c128 I=8 R=1024 T=32 (K = 6572, live hypotheses = 262144)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 2.113 | 2.110 | 1.00 | 0.3139 | slice sample |  |  |
| Q image side | 0.014 | 0.014 | 1.00 | 0.05453 | row sample |  |  |
| L live lists | 0.014 | 0.014 | 1.14 | 0.05469 | hypothesis |  |  |
| P power | 2.045 | 2.010 | 1.02 | 0.03798 | pair sample |  |  |
| M0 floor | 0.119 | 0.115 | 1.37 | 0.01751 | row sample |  |  |
| F fold | 0.010 | 0.010 | 1.00 | 0.03906 | hypothesis |  |  |
| M2 cores 32x64 | 10.393 | 10.348 | 1.00 | 0.006032 | hypothesis sample | 0 | 2.07 |
| M3d FP64 MMA 32x64 | 11.549 | 11.424 | 1.02 | 0.006703 | hypothesis sample | 0 | 2.07 |
| M2 cores K/4 parts | 8.944 | 8.880 | 1.02 | 0.005191 | hypothesis sample | 0 | 1.7 |
| M2 cores K/4 atomicAdd | 8.978 | 8.882 | 1.02 | 0.005212 | hypothesis sample | 0 | 1.7 |
| M2 cores K/16 parts | 7.991 | 7.909 | 1.01 | 0.004639 | hypothesis sample | 0 | 1.52 |
| M2 cores K/16 atomicAdd | 8.026 | 7.909 | 1.02 | 0.004659 | hypothesis sample | 0 | 1.52 |
| M2 cores K/64 parts | 7.997 | 7.938 | 1.02 | 0.004642 | hypothesis sample | 0 | 1.54 |
| M2 cores K/64 atomicAdd | 8.018 | 7.940 | 1.01 | 0.004654 | hypothesis sample | 0 | 1.54 |
| M1 fused | 60.530 | 60.198 | 1.01 | 0.03513 | hypothesis sample | 0 | 154 |
| M1t fused, tables | 44.692 | 44.682 | 1.00 | 0.02594 | hypothesis sample | 0 | 1.57 |

The whole, E + Q + L + P + X + F: M2 cores 12.19 ms (E 17 %); M3d FP64 MMA 15.75 ms (E 13 %); M1 fused + L + F 60.55 ms; M1t fused, tables + L + F 44.72 ms;

#### type: n=256 N=512 linear c128 I=8 R=256 T=32 (K = 26026, live hypotheses = 65536)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| E exact | 2.088 | 2.086 | 1.00 | 0.3134 | slice sample |  |  |
| Q image side | 0.035 | 0.035 | 1.06 | 0.03341 | row sample |  |  |
| L live lists | 0.012 | 0.012 | 1.00 | 0.1875 | hypothesis |  |  |
| P power | 7.926 | 7.852 | 1.02 | 0.1487 | pair sample |  |  |
| M0 floor | 0.121 | 0.119 | 1.31 | 0.01759 | row sample |  |  |
| F fold | 0.006 | 0.006 | 1.00 | 0.09375 | hypothesis |  |  |
| M2 cores 32x64 | 23.713 | 23.461 | 1.02 | 0.0139 | hypothesis sample | 0 | 3.2 |
| M3d FP64 MMA 32x64 | 24.594 | 24.594 | 1.00 | 0.01442 | hypothesis sample | 0 | 3.2 |
| M2 cores K/4 parts | 10.069 | 10.061 | 1.00 | 0.005903 | hypothesis sample | 0 | 2.07 |
| M2 cores K/4 atomicAdd | 10.071 | 10.065 | 1.00 | 0.005905 | hypothesis sample | 2620 | 2.07 |
| M2 cores K/16 parts | 8.796 | 8.788 | 1.01 | 0.005157 | hypothesis sample | 0 | 1.58 |
| M2 cores K/16 atomicAdd | 8.882 | 8.796 | 1.01 | 0.005208 | hypothesis sample | 5226 | 1.58 |
| M2 cores K/64 parts | 7.832 | 7.825 | 1.00 | 0.004592 | hypothesis sample | 0 | 1.67 |
| M2 cores K/64 atomicAdd | 7.873 | 7.830 | 1.01 | 0.004616 | hypothesis sample | 10301 | 1.67 |
| M1 fused | 68.122 | 67.836 | 1.01 | 0.03994 | hypothesis sample | 0 | 664 |
| M1t fused, tables | 52.671 | 52.645 | 1.00 | 0.03088 | hypothesis sample | 0 | 1.96 |

The whole, E + Q + L + P + X + F: M2 cores 17.90 ms (E 12 %); M3d FP64 MMA 34.66 ms (E 6 %); M1 fused + L + F 68.14 ms; M1t fused, tables + L + F 52.69 ms;

### The correlation

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.137 | 0.135 | 1.03 | 0.003238 | hypothesis sample |  |  |
| K2 samples, owner | 0.160 | 0.158 | 1.01 | 0.003769 | hypothesis sample |  |  |
| shells, segments | 0.018 | 0.018 | 1.11 | 0.3506 | image sample |  |  |
| K1 whole | 0.160 | 0.158 | 1.04 | 0.003769 | hypothesis sample | 510 |  |
| K2 whole | 0.176 | 0.174 | 1.01 | 0.004156 | hypothesis sample | 0 |  |
| K3 whole | 0.933 | 0.914 | 1.09 | 0.02201 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.135 | 0.135 | 1.05 | 0.003189 | hypothesis sample |  |  |
| K2 samples, owner | 0.160 | 0.160 | 1.00 | 0.003769 | hypothesis sample |  |  |
| shells, segments | 0.121 | 0.121 | 1.00 | 2.298 | image sample |  |  |
| K1 whole | 0.317 | 0.315 | 1.02 | 0.00749 | hypothesis sample | 60 |  |
| K2 whole | 0.279 | 0.276 | 1.01 | 0.006572 | hypothesis sample | 0 |  |
| K3 whole | 0.970 | 0.949 | 1.05 | 0.02288 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=128 T=32 by-shell (K = 6572, live hypotheses = 32768)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.00 | 0.3125 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.324 | 0.307 | 1.07 | 0.001503 | hypothesis sample |  |  |
| K2 samples, owner | 0.532 | 0.532 | 1.00 | 0.002473 | hypothesis sample |  |  |
| shells, segments | 0.018 | 0.018 | 1.11 | 0.3506 | image sample |  |  |
| K1 whole | 0.348 | 0.344 | 1.02 | 0.001617 | hypothesis sample | 554 |  |
| K2 whole | 0.549 | 0.549 | 1.00 | 0.002549 | hypothesis sample | 0 |  |
| K3 whole | 1.875 | 1.869 | 1.01 | 0.008706 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.00 | 0.05469 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.137 | 0.133 | 1.13 | 0.003238 | hypothesis sample |  |  |
| K2 samples, owner | 0.160 | 0.158 | 1.01 | 0.003769 | hypothesis sample |  |  |
| shells, owner walk | 0.027 | 0.027 | 1.08 | 0.5064 | image sample |  |  |
| K1 whole | 0.164 | 0.162 | 1.04 | 0.003866 | hypothesis sample | 537 |  |
| K2 whole | 0.184 | 0.184 | 1.00 | 0.004349 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair (K = 6572, live hypotheses = 6449, live transforms = 341)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.014 | 0.014 | 1.79 | 0.05469 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.135 | 0.133 | 1.06 | 0.003189 | hypothesis sample |  |  |
| K2 samples, owner | 0.160 | 0.158 | 1.01 | 0.003769 | hypothesis sample |  |  |
| shells, owner walk | 0.039 | 0.037 | 1.06 | 0.7401 | image sample |  |  |
| K1 whole | 0.174 | 0.172 | 1.02 | 0.004107 | hypothesis sample | 58 |  |
| K2 whole | 0.195 | 0.193 | 1.01 | 0.004591 | hypothesis sample | 0 |  |

#### correlate: n=128 N=256 linear c64 I=8 R=128 T=32 (K = 6572, live hypotheses = 32768)

| Variant | Median ms | Best ms | Worst/best | ns per unit | Unit | Differing | Error (eps) |
|---|---:|---:|---:|---:|---|---:|---:|
| L live lists | 0.010 | 0.010 | 1.40 | 0.3125 | hypothesis |  |  |
| K1 samples, atomicAdd | 0.324 | 0.305 | 1.07 | 0.001503 | hypothesis sample |  |  |
| K2 samples, owner | 0.532 | 0.532 | 1.00 | 0.002473 | hypothesis sample |  |  |
| shells, owner walk | 0.027 | 0.027 | 1.08 | 0.5064 | image sample |  |  |
| K1 whole | 0.350 | 0.332 | 1.07 | 0.001626 | hypothesis sample | 551 |  |
| K2 whole | 0.557 | 0.557 | 1.00 | 0.002587 | hypothesis sample | 0 |  |

## nvidia-smi before the sweep

```

==============NVSMI LOG==============

Timestamp                                              : Wed Dec 16 14:19:50 2026
Driver Version                                         : 595.99.02
CUDA Version                                           : 13.2

Attached GPUs                                          : 1
GPU 00000000:73:00.0
    Temperature
        GPU Current Temp                               : 31 C
        GPU T.Limit Temp                               : 61 C
        GPU Shutdown T.Limit Temp                      : N/A
        GPU Slowdown T.Limit Temp                      : N/A
        GPU Max Operating T.Limit Temp                 : 0 C
        GPU Target Temperature                         : N/A
        Memory Current Temp                            : N/A
        Memory Max Operating T.Limit Temp              : N/A
    GPU Power Readings
        Average Power Draw                             : 42.01 W
        Instantaneous Power Draw                       : 48.02 W
        Current Power Limit                            : 200.00 W
        Requested Power Limit                          : 200.00 W
        Default Power Limit                            : 200.00 W
        Min Power Limit                                : 150.00 W
        Max Power Limit                                : 200.00 W
    Power Samples
        Duration                                       : 2.36 sec
        Number of Samples                              : 119
        Max                                            : 55.25 W
        Min                                            : 37.78 W
        Avg                                            : 44.29 W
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

Timestamp                                              : Wed Dec 16 14:22:38 2026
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
        SW Power Capping                               : 189389761028 us
        Sync Boost                                     : 0 us
        SW Thermal Slowdown                            : 0 us
        HW Thermal Slowdown                            : 0 us
        HW Power Braking                               : 0 us
    Sparse Operation Mode                              : N/A
    Temperature
        GPU Current Temp                               : 75 C
        GPU T.Limit Temp                               : 28 C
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
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","E exact",0.288768,0.28672,0.290816,6.72973e+06,slice sample,0.0429093,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","E coarse",0.217088,0.21504,0.219136,6.72973e+06,slice sample,0.0322581,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","Q image side",0.008192,0.00816,0.008192,262880,row sample,0.0311625,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","P power",0.636928,0.634848,0.638976,5.38378e+07,pair sample,0.0118305,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M0 floor",0.028672,0.026592,0.065504,6.7823e+06,row sample,0.00422747,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","F fold",0.008192,0.00816,0.01024,262144,hypothesis,0.03125,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","Q p into scratch",0.016352,0.016352,0.016384,1.68243e+06,row sample,0.00971926,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 8x128",1.16429,1.1561,1.17658,1.72281e+09,hypothesis sample,0.000675807,0,1.4099
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128",1.0025,0.996352,1.00864,1.72281e+09,hypothesis sample,0.000581896,0,13.7059
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 8x128",1.07213,1.06394,1.07622,1.72281e+09,hypothesis sample,0.000622313,0,311.944
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 32x128",0.60416,0.600096,0.60416,1.72281e+09,hypothesis sample,0.000350683,0,1.4099
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128",0.622592,0.620544,0.62464,1.72281e+09,hypothesis sample,0.000361382,0,13.7059
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 32x128",0.608256,0.606208,0.6144,1.72281e+09,hypothesis sample,0.00035306,0,311.944
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 64x128",1.05574,1.0537,1.05779,1.72281e+09,hypothesis sample,0.000612803,0,1.4099
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128",1.07827,1.07418,1.08032,1.72281e+09,hypothesis sample,0.00062588,0,13.7059
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 64x128",0.755712,0.751616,0.75776,1.72281e+09,hypothesis sample,0.000438651,0,311.944
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 128x64",1.34451,1.34042,1.36499,1.72281e+09,hypothesis sample,0.000780418,0,1.4099
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 128x64, Q p in scratch",1.73773,1.73158,1.75206,1.72281e+09,hypothesis sample,0.00100866,0,1.43367
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",1.38752,1.37318,1.38957,1.72281e+09,hypothesis sample,0.000805382,0,13.7059
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64, Q p in scratch",1.43872,1.43053,1.44691,1.72281e+09,hypothesis sample,0.000835101,0,13.7059
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",1.0967,1.09158,1.1008,1.72281e+09,hypothesis sample,0.000636578,0,311.944
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 128x64, Q p in scratch",1.15405,1.152,1.16019,1.72281e+09,hypothesis sample,0.000669864,0,311.944
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores 256x64",1.82784,1.80941,1.82989,1.72281e+09,hypothesis sample,0.00106096,0,1.4099
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64",1.55955,1.53907,1.58413,1.72281e+09,hypothesis sample,0.000905237,0,13.7059
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 TF32 256x64",0.9216,0.91136,1.00454,1.72281e+09,hypothesis sample,0.00053494,0,311.944
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores per 64 then double",1.92614,1.90566,1.95277,1.72281e+09,hypothesis sample,0.00111802,0,0.12438
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 64 then double",2.26611,2.25997,2.26816,1.72281e+09,hypothesis sample,0.00131536,0,0.168168
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores per 256 then double",1.68243,1.67629,1.68448,1.72281e+09,hypothesis sample,0.000976563,0,0.263002
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 256 then double",1.66605,1.64966,1.67219,1.72281e+09,hypothesis sample,0.000967052,0,0.529466
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores per 1024 then double",1.61075,1.60461,1.6128,1.72281e+09,hypothesis sample,0.000934956,0,0.409313
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 1024 then double",1.52064,1.5104,1.52883,1.72281e+09,hypothesis sample,0.000882651,0,2.02807
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores, double products",26.5124,26.3383,26.5984,1.72281e+09,hypothesis sample,0.015389,0,0.0763428
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores K/4 parts",0.466944,0.464896,0.468992,1.72281e+09,hypothesis sample,0.000271036,0,0.628924
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 parts",0.333824,0.329728,0.362496,1.72281e+09,hypothesis sample,0.000193767,0,3.45422
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",0.462848,0.4608,0.466944,1.72281e+09,hypothesis sample,0.000268659,5331,0.628924
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",0.331776,0.325632,0.33792,1.72281e+09,hypothesis sample,0.000192578,5261,3.46302
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores K/16 parts",0.499712,0.489472,0.503808,1.72281e+09,hypothesis sample,0.000290056,0,0.246934
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 parts",0.432128,0.43008,0.436224,1.72281e+09,hypothesis sample,0.000250827,0,0.817054
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",0.518144,0.497664,0.530432,1.72281e+09,hypothesis sample,0.000300755,37644,0.246934
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",0.350208,0.346112,0.360448,1.72281e+09,hypothesis sample,0.000203277,35876,0.860326
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores K/64 parts",0.544768,0.538624,0.544768,1.72281e+09,hypothesis sample,0.000316209,0,0.143488
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 parts",0.520192,0.518144,0.52224,1.72281e+09,hypothesis sample,0.000301944,0,0.21344
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",0.538624,0.534528,0.540672,1.72281e+09,hypothesis sample,0.000312643,54999,0.16915
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",0.434176,0.43008,0.436224,1.72281e+09,hypothesis sample,0.000252016,36324,0.251973
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M1 fused",3.85024,3.82771,3.86458,1.72281e+09,hypothesis sample,0.00223486,0,163.991
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M1t fused, tables",4.44208,4.4032,4.47283,1.72281e+09,hypothesis sample,0.00257839,0,0.480401
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","M1 fused, coarse",2.86822,2.8457,2.88666,1.72281e+09,hypothesis sample,0.00166485,0,3461.46
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","T' materialised",0.016352,0.016352,0.018432,1.68243e+06,row sample,0.00971926,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","cuBLAS sgemm",0.321536,0.31744,0.325632,1.72281e+09,hypothesis sample,0.000186635,-1,-1
base,"n=128 N=256 linear c64 I=8 R=1024 T=32","cuBLAS sgemm, TF32 allowed",0.081952,0.081952,0.09424,1.72281e+09,hypothesis sample,4.75688e-05,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","E exact",4.38682,4.35405,4.40934,2.66506e+07,slice sample,0.164605,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","Q image side",0.014304,0.014304,0.016384,1.04104e+06,row sample,0.0137401,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","P power",2.49344,2.47501,2.49754,2.13205e+08,pair sample,0.011695,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M0 floor",0.26624,0.26624,0.282624,2.68588e+07,row sample,0.00991257,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","F fold",0.01024,0.008192,0.01024,262144,hypothesis,0.0390625,-1,-1
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 8x128",4.77798,4.75546,4.81485,6.82256e+09,hypothesis sample,0.000700321,0,2.12849
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 8x128",4.18816,4.16358,4.20864,6.82256e+09,hypothesis sample,0.000613869,0,29.6415
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 8x128",5.02374,4.99507,5.04013,6.82256e+09,hypothesis sample,0.000736343,0,191.385
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 32x128",3.08531,3.08429,3.08531,6.82256e+09,hypothesis sample,0.000452222,0,2.12849
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 32x128",3.21741,3.21024,3.24608,6.82256e+09,hypothesis sample,0.000471584,0,29.6415
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 32x128",3.84,3.83181,3.85638,6.82256e+09,hypothesis sample,0.000562839,0,191.385
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 64x128",5.6023,5.59002,5.63712,6.82256e+09,hypothesis sample,0.000821144,0,2.12849
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 64x128",5.43027,5.42413,5.46509,6.82256e+09,hypothesis sample,0.000795929,0,29.6415
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 64x128",4.1431,4.13491,4.16768,6.82256e+09,hypothesis sample,0.000607265,0,191.385
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 128x64",7.05843,7.05638,7.11987,6.82256e+09,hypothesis sample,0.00103457,0,2.12849
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",5.62483,5.62074,5.66374,6.82256e+09,hypothesis sample,0.000824446,0,29.6415
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",4.53018,4.52813,4.55475,6.82256e+09,hypothesis sample,0.000663999,0,191.385
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores 256x64",7.41171,7.39328,7.44858,6.82256e+09,hypothesis sample,0.00108635,0,2.12849
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 256x64",7.70458,7.68614,7.72096,6.82256e+09,hypothesis sample,0.00112928,0,29.6415
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 TF32 256x64",5.12205,5.11386,5.15174,6.82256e+09,hypothesis sample,0.000750752,0,191.385
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores per 64 then double",8.00973,7.9831,8.01382,6.82256e+09,hypothesis sample,0.00117401,0,0.0553717
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 64 then double",8.97843,8.95181,9.05421,6.82256e+09,hypothesis sample,0.00131599,0,0.0969508
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores per 256 then double",6.85978,6.84544,6.91507,6.82256e+09,hypothesis sample,0.00100545,0,0.113654
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 256 then double",6.6775,6.65907,6.67955,6.82256e+09,hypothesis sample,0.000978739,0,0.302938
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores per 1024 then double",6.56896,6.56691,6.5751,6.82256e+09,hypothesis sample,0.000962829,0,0.17303
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 per 1024 then double",6.10406,6.08563,6.15936,6.82256e+09,hypothesis sample,0.000894688,0,1.14707
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores, double products",103.895,103.874,104.217,6.82256e+09,hypothesis sample,0.0152282,0,0.0275032
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores K/4 parts",1.93638,1.93229,1.94662,6.82256e+09,hypothesis sample,0.000283821,0,0.66416
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 parts",1.58822,1.58208,1.59437,6.82256e+09,hypothesis sample,0.00023279,0,8.47682
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",1.95072,1.9241,1.95891,6.82256e+09,hypothesis sample,0.000285922,118,0.66416
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",1.58003,1.57389,1.59232,6.82256e+09,hypothesis sample,0.000231589,7328,8.47271
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores K/16 parts",2.10227,2.04493,2.13709,6.82256e+09,hypothesis sample,0.000308135,0,0.294088
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 parts",1.6681,1.65786,1.68038,6.82256e+09,hypothesis sample,0.000244497,0,1.83006
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",2.11046,2.0736,2.176,6.82256e+09,hypothesis sample,0.000309336,44507,0.294088
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",1.62918,1.60051,1.64557,6.82256e+09,hypothesis sample,0.000238794,38929,1.8328
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores K/64 parts",1.76845,1.76435,1.79098,6.82256e+09,hypothesis sample,0.000259206,0,0.138823
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 parts",1.44691,1.43053,1.44896,6.82256e+09,hypothesis sample,0.000212078,0,0.416497
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",1.7664,1.74186,1.78893,6.82256e+09,hypothesis sample,0.000258906,55034,0.138823
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",1.39776,1.38752,1.39981,6.82256e+09,hypothesis sample,0.000204873,15371,0.436555
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M1 fused",32.6431,31.6406,32.8724,6.82256e+09,hypothesis sample,0.00478458,0,738.8
size,"n=256 N=512 linear c64 I=8 R=1024 T=32","M1t fused, tables",35.9823,35.284,36.7698,6.82256e+09,hypothesis sample,0.00527402,0,0.733126
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","E exact",0.147456,0.145408,0.147488,6.72973e+06,slice sample,0.0219111,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","P power",0.538624,0.477184,0.575488,5.38378e+07,pair sample,0.0100046,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M0 floor",0.026624,0.026592,0.028672,6.7823e+06,row sample,0.00392551,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","F fold",0.008192,0.008192,0.008192,262144,hypothesis,0.03125,-1,-1
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores 128x64",1.38957,1.35066,1.64147,1.72281e+09,hypothesis sample,0.00080657,0,1.6235
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",1.02502,1.01478,1.26874,1.72281e+09,hypothesis sample,0.000594972,0,13.9386
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",0.745472,0.73728,0.745472,1.72281e+09,hypothesis sample,0.000432707,0,294.878
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores K/4 parts",0.47104,0.464896,0.473088,1.72281e+09,hypothesis sample,0.000273414,0,0.615299
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 parts",0.335872,0.325632,0.33792,1.72281e+09,hypothesis sample,0.000194956,0,3.15552
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",0.466944,0.462848,0.468992,1.72281e+09,hypothesis sample,0.000271036,6023,0.641309
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",0.329728,0.32768,0.335872,1.72281e+09,hypothesis sample,0.00019139,4371,3.15552
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores K/16 parts",0.50176,0.495616,0.503808,1.72281e+09,hypothesis sample,0.000291245,0,0.251492
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 parts",0.44032,0.436224,0.442368,1.72281e+09,hypothesis sample,0.000255582,0,0.833432
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",0.505856,0.50176,0.530432,1.72281e+09,hypothesis sample,0.000293623,22710,0.251492
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",0.350208,0.350208,0.356352,1.72281e+09,hypothesis sample,0.000203277,24361,0.8135
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores K/64 parts",0.546816,0.54272,0.548864,1.72281e+09,hypothesis sample,0.000317398,0,0.147173
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 parts",0.52224,0.52224,0.524288,1.72281e+09,hypothesis sample,0.000303133,0,0.242115
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",0.540672,0.538624,0.54272,1.72281e+09,hypothesis sample,0.000313831,40343,0.2097
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",0.436224,0.434176,0.436224,1.72281e+09,hypothesis sample,0.000253205,25499,0.239796
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M1 fused",2.66138,2.65318,2.69414,1.72281e+09,hypothesis sample,0.00154479,0,98.7073
size,"n=128 N=128 linear c64 I=8 R=1024 T=32","M1t fused, tables",3.13344,3.1232,3.13958,1.72281e+09,hypothesis sample,0.0018188,0,0.727052
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","E exact",0.288768,0.28672,0.290816,6.76557e+06,slice sample,0.042682,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","Q image side",0.008192,0.006144,0.008192,264280,row sample,0.0309974,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","P power",0.647168,0.632832,0.659456,5.41245e+07,pair sample,0.011957,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M0 floor",0.026624,0.026592,0.065536,6.81842e+06,row sample,0.00390471,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","F fold",0.008192,0.008192,0.01024,262144,hypothesis,0.03125,-1,-1
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores 128x64",1.65786,1.59232,1.66605,1.73199e+09,hypothesis sample,0.0009572,0,2.07286
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 128x64",1.03117,1.0199,1.38342,1.73199e+09,hypothesis sample,0.000595368,0,13.8374
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 TF32 128x64",0.74752,0.741376,0.789504,1.73199e+09,hypothesis sample,0.000431597,0,315.424
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores K/4 parts",0.473088,0.466944,0.475136,1.73199e+09,hypothesis sample,0.000273148,0,0.986999
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 parts",0.329728,0.32768,0.333824,1.73199e+09,hypothesis sample,0.000190376,0,3.06892
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",0.468992,0.464896,0.47312,1.73199e+09,hypothesis sample,0.000270783,6028,0.986999
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",0.331776,0.323584,0.33792,1.73199e+09,hypothesis sample,0.000191558,5168,3.06892
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores K/16 parts",0.489472,0.47104,0.495616,1.73199e+09,hypothesis sample,0.000282607,0,0.263329
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 parts",0.432128,0.428032,0.438272,1.73199e+09,hypothesis sample,0.000249499,0,0.888269
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",0.49152,0.487424,0.528384,1.73199e+09,hypothesis sample,0.00028379,35563,0.281049
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",0.34816,0.346112,0.350208,1.73199e+09,hypothesis sample,0.000201018,25375,0.840561
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores K/64 parts",0.544768,0.540672,0.546816,1.73199e+09,hypothesis sample,0.000314534,0,0.140096
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 parts",0.52224,0.518144,0.524288,1.73199e+09,hypothesis sample,0.000301527,0,0.248802
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",0.538624,0.53248,0.540672,1.73199e+09,hypothesis sample,0.000310986,54594,0.152683
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",0.432128,0.43008,0.44032,1.73199e+09,hypothesis sample,0.000249499,36167,0.256849
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M1 fused",3.8912,3.87482,3.90349,1.73199e+09,hypothesis sample,0.00224667,0,151.32
size,"n=129 N=257 linear c64 I=8 R=1024 T=32","M1t fused, tables",4.46464,4.44826,4.48102,1.73199e+09,hypothesis sample,0.00257776,0,0.596358
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","E exact",0.02048,0.018432,0.02048,399360,slice sample,0.051282,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","Q image side",0.006144,0.006144,0.006144,15600,row sample,0.393846,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","P power",0.024576,0.024544,0.024576,3.19488e+06,pair sample,0.00769231,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M0 floor",0.006144,0.004096,0.006144,402480,row sample,0.0152654,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","F fold",0.008192,0.008192,0.008192,262144,hypothesis,0.03125,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores 128x64",0.100352,0.10032,0.1024,1.02236e+08,hypothesis sample,0.00098157,0,1.24927
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 128x64",0.088064,0.088064,0.088064,1.02236e+08,hypothesis sample,0.000861378,0,3.22129
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 TF32 128x64",0.077824,0.077824,0.077824,1.02236e+08,hypothesis sample,0.000761218,0,1142.59
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores K/4 parts",0.045056,0.045056,0.047104,1.02236e+08,hypothesis sample,0.000440705,0,0.601754
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 K/4 parts",0.04096,0.04096,0.045056,1.02236e+08,hypothesis sample,0.000400641,0,0.971668
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores K/4 atomicAdd",0.043008,0.043008,0.053248,1.02236e+08,hypothesis sample,0.000420673,4993,0.601754
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 K/4 atomicAdd",0.04096,0.038912,0.043008,1.02236e+08,hypothesis sample,0.000400641,973,0.971668
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores K/16 parts",0.0696,0.065536,0.069632,1.02236e+08,hypothesis sample,0.000680777,0,0.487352
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 K/16 parts",0.077824,0.075776,0.079872,1.02236e+08,hypothesis sample,0.000761218,0,0.563485
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores K/16 atomicAdd",0.063488,0.063488,0.063488,1.02236e+08,hypothesis sample,0.000620994,30413,0.487352
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 K/16 atomicAdd",0.073728,0.07168,0.073728,1.02236e+08,hypothesis sample,0.000721154,20807,0.582595
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores K/64 parts",0.151552,0.149504,0.151552,1.02236e+08,hypothesis sample,0.00148237,0,0.492013
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 K/64 parts",0.221184,0.221184,0.22528,1.02236e+08,hypothesis sample,0.00216346,0,0.529851
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M2 cores K/64 atomicAdd",0.13312,0.13312,0.135168,1.02236e+08,hypothesis sample,0.00130208,9584,0.454773
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M3 3xTF32 K/64 atomicAdd",0.186368,0.186368,0.1864,1.02236e+08,hypothesis sample,0.00182292,8274,0.567689
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M1 fused",0.23552,0.233472,0.239616,1.02236e+08,hypothesis sample,0.00230369,0,15.6016
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=15","M1t fused, tables",0.282624,0.280576,0.28672,1.02236e+08,hypothesis sample,0.00276442,0,0.410402
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","E exact",0.07168,0.071648,0.07168,1.72954e+06,slice sample,0.0414446,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","Q image side",0.006144,0.006112,0.006144,67560,row sample,0.0909414,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","P power",0.088064,0.086016,0.088064,1.38363e+07,pair sample,0.00636471,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M0 floor",0.01024,0.010208,0.01024,1.74305e+06,row sample,0.00587477,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","F fold",0.008192,0.008192,0.008192,262144,hypothesis,0.03125,-1,-1
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores 128x64",0.3584,0.356352,0.3584,4.42761e+08,hypothesis sample,0.000809466,0,1.31002
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 128x64",0.282624,0.282624,0.282624,4.42761e+08,hypothesis sample,0.000638322,0,7.37489
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 TF32 128x64",0.217088,0.21504,0.217088,4.42761e+08,hypothesis sample,0.000490305,0,623.743
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores K/4 parts",0.137216,0.137216,0.137216,4.42761e+08,hypothesis sample,0.00030991,0,0.557894
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 K/4 parts",0.100352,0.098336,0.1024,4.42761e+08,hypothesis sample,0.00022665,0,1.67356
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores K/4 atomicAdd",0.135168,0.13312,0.135168,4.42761e+08,hypothesis sample,0.000305284,1499,0.557894
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 K/4 atomicAdd",0.100352,0.098304,0.1024,4.42761e+08,hypothesis sample,0.00022665,3461,1.6468
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores K/16 parts",0.155648,0.149504,0.159744,4.42761e+08,hypothesis sample,0.000351539,0,0.258916
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 K/16 parts",0.131072,0.131072,0.13312,4.42761e+08,hypothesis sample,0.000296033,0,0.497037
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores K/16 atomicAdd",0.1536,0.1536,0.1536,4.42761e+08,hypothesis sample,0.000346914,30447,0.341395
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 K/16 atomicAdd",0.126976,0.126976,0.129024,4.42761e+08,hypothesis sample,0.000286782,14294,0.483633
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores K/64 parts",0.231424,0.229376,0.233472,4.42761e+08,hypothesis sample,0.000522684,0,0.182681
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 K/64 parts",0.284672,0.282624,0.28672,4.42761e+08,hypothesis sample,0.000642947,0,0.217232
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M2 cores K/64 atomicAdd",0.217088,0.217088,0.219136,4.42761e+08,hypothesis sample,0.000490305,63311,0.33622
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M3 3xTF32 K/64 atomicAdd",0.237568,0.237568,0.237568,4.42761e+08,hypothesis sample,0.00053656,56436,0.26826
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M1 fused",0.996352,0.990208,1.00045,4.42761e+08,hypothesis sample,0.00225031,0,43.008
shell,"n=128 N=256 linear c64 I=8 R=1024 T=32 shell<=32","M1t fused, tables",1.18477,1.17658,1.18682,4.42761e+08,hypothesis sample,0.00267586,0,0.455593
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","E exact",0.28672,0.28672,0.288768,6.72973e+06,slice sample,0.042605,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","Q image side",0.006144,0.006144,0.008192,216876,row sample,0.0283296,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","L live lists",0.01024,0.01024,0.012288,32768,hypothesis,0.3125,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","P power",0.641024,0.612352,0.657408,6.72973e+06,pair sample,0.0952526,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M0 floor",0.026592,0.026592,0.063488,6.7363e+06,row sample,0.00394757,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","F fold",0.004096,0.004064,0.006144,32768,hypothesis,0.125,-1,-1
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores 32x128",0.720896,0.598016,0.787456,2.15351e+08,hypothesis sample,0.00334754,0,1.37877
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 32x128",0.620544,0.618496,0.714752,2.15351e+08,hypothesis sample,0.00288154,0,13.835
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 TF32 32x128",0.606208,0.606208,0.610304,2.15351e+08,hypothesis sample,0.00281497,0,335.724
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/4 parts",0.157696,0.155648,0.157696,2.15351e+08,hypothesis sample,0.000732273,0,0.597043
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/4 parts",0.165888,0.16384,0.165888,2.15351e+08,hypothesis sample,0.000770313,0,3.53882
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/4 atomicAdd",0.157696,0.157696,0.18432,2.15351e+08,hypothesis sample,0.000732273,915,0.597043
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",0.165888,0.16384,0.165888,2.15351e+08,hypothesis sample,0.000770313,465,3.53882
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/16 parts",0.07376,0.073728,0.075808,2.15351e+08,hypothesis sample,0.00034251,0,0.293276
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/16 parts",0.07376,0.07168,0.07376,2.15351e+08,hypothesis sample,0.00034251,0,0.758751
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/16 atomicAdd",0.07376,0.073728,0.075808,2.15351e+08,hypothesis sample,0.00034251,7277,0.293276
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",0.073728,0.07168,0.07376,2.15351e+08,hypothesis sample,0.000342362,6700,0.758751
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/64 parts",0.081952,0.075808,0.086048,2.15351e+08,hypothesis sample,0.00038055,0,0.14336
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/64 parts",0.09424,0.092192,0.1024,2.15351e+08,hypothesis sample,0.000437611,0,0.217459
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M2 cores K/64 atomicAdd",0.086048,0.079904,0.090144,2.15351e+08,hypothesis sample,0.00039957,13270,0.144347
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",0.081952,0.077856,0.084,2.15351e+08,hypothesis sample,0.00038055,12686,0.240035
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M1 fused",1.60256,1.59642,1.60461,2.15351e+08,hypothesis sample,0.00744161,0,179.13
images,"n=128 N=256 linear c64 I=1 R=1024 T=32","M1t fused, tables",1.59232,1.58822,1.59846,2.15351e+08,hypothesis sample,0.00739406,0,0.624368
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","E exact",0.288768,0.288768,0.290816,6.72973e+06,slice sample,0.0429093,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","Q image side",0.01024,0.01024,0.01024,420608,row sample,0.0243457,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","L live lists",0.02048,0.02048,0.02048,1.04858e+06,hypothesis,0.0195312,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","P power",0.62464,0.62464,0.628736,2.15351e+08,pair sample,0.00290056,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M0 floor",0.028672,0.028672,0.067584,6.94003e+06,row sample,0.00413139,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","F fold",0.022528,0.02048,0.022528,1.04858e+06,hypothesis,0.0214844,-1,-1
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores 128x64",1.88109,1.86061,1.88314,6.89124e+09,hypothesis sample,0.000272968,0,1.75546
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 128x64",1.25235,1.24822,1.41414,6.89124e+09,hypothesis sample,0.000181731,0,16.189
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 TF32 128x64",0.98816,0.986112,0.992256,6.89124e+09,hypothesis sample,0.000143394,0,387.411
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores K/4 parts",1.88314,1.88109,1.90362,6.89124e+09,hypothesis sample,0.000273265,0,0.797887
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 K/4 parts",1.38957,1.38752,1.39366,6.89124e+09,hypothesis sample,0.000201643,0,4.27531
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores K/4 atomicAdd",1.96915,1.96096,1.98144,6.89124e+09,hypothesis sample,0.000285747,9338,0.786459
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",1.22163,1.21958,1.25645,6.89124e+09,hypothesis sample,0.000177273,0,4.26402
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores K/16 parts",1.69882,1.69677,1.70291,6.89124e+09,hypothesis sample,0.000246518,0,0.26593
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 K/16 parts",1.36909,1.35885,1.37114,6.89124e+09,hypothesis sample,0.000198671,0,0.774513
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores K/16 atomicAdd",1.71315,1.70496,1.72339,6.89124e+09,hypothesis sample,0.000248598,19593,0.26593
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",1.19706,1.19296,1.2032,6.89124e+09,hypothesis sample,0.000173707,0,0.801752
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores K/64 parts",2.03264,2.03059,2.03674,6.89124e+09,hypothesis sample,0.00029496,0,0.139014
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 K/64 parts",1.87904,1.87904,1.88109,6.89124e+09,hypothesis sample,0.000272671,0,0.275514
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M2 cores K/64 atomicAdd",1.95891,1.95686,1.96301,6.89124e+09,hypothesis sample,0.000284261,6063,0.162598
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",1.66605,1.65581,1.68451,6.89124e+09,hypothesis sample,0.000241763,0,0.275514
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M1 fused",13.5854,13.4932,13.6305,6.89124e+09,hypothesis sample,0.0019714,0,182.733
images,"n=128 N=256 linear c64 I=32 R=1024 T=32","M1t fused, tables",15.3528,15.275,15.3897,6.89124e+09,hypothesis sample,0.00222788,0,0.570808
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","E exact",0.03072,0.030688,0.03072,657200,slice sample,0.0467438,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","Q image side",0.006144,0.006144,0.006176,262880,row sample,0.0233719,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","L live lists",0.01024,0.01024,0.01024,25600,hypothesis,0.4,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","P power",0.305152,0.303104,0.415744,5.2576e+06,pair sample,0.0580402,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M0 floor",0.006144,0.006112,0.008192,709776,row sample,0.00865625,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","F fold",0.004096,0.004096,0.009216,25600,hypothesis,0.16,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores 128x64",1.34246,1.34042,1.4592,1.68243e+08,hypothesis sample,0.00797931,0,1.48585
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 128x64",1.02707,1.01683,1.02707,1.68243e+08,hypothesis sample,0.00610469,0,13.4155
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 TF32 128x64",0.745472,0.745472,0.74752,1.68243e+08,hypothesis sample,0.00443092,0,354.974
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/4 parts",0.346112,0.344064,0.34816,1.68243e+08,hypothesis sample,0.00205721,0,0.634103
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/4 parts",0.270336,0.268288,0.270336,1.68243e+08,hypothesis sample,0.00160682,0,3.46236
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/4 atomicAdd",0.34816,0.344064,0.34816,1.68243e+08,hypothesis sample,0.00206939,11,0.634103
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/4 atomicAdd",0.272384,0.268288,0.272384,1.68243e+08,hypothesis sample,0.00161899,23,3.46236
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/16 parts",0.098304,0.096256,0.098304,1.68243e+08,hypothesis sample,0.000584297,0,0.242673
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/16 parts",0.08192,0.079872,0.08192,1.68243e+08,hypothesis sample,0.000486914,0,0.862892
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/16 atomicAdd",0.098304,0.096256,0.098304,1.68243e+08,hypothesis sample,0.000584297,2298,0.242673
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/16 atomicAdd",0.079872,0.079872,0.079872,1.68243e+08,hypothesis sample,0.000474741,2330,0.821396
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/64 parts",0.079872,0.077824,0.079872,1.68243e+08,hypothesis sample,0.000474741,0,0.134866
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/64 parts",0.07168,0.069408,0.07168,1.68243e+08,hypothesis sample,0.00042605,0,0.241378
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M2 cores K/64 atomicAdd",0.077824,0.077824,0.079872,1.68243e+08,hypothesis sample,0.000462568,10191,0.165609
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M3 3xTF32 K/64 atomicAdd",0.069632,0.06752,0.07168,1.68243e+08,hypothesis sample,0.000413877,10001,0.259748
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M1 fused",1.53907,1.53907,1.58822,1.68243e+08,hypothesis sample,0.0091479,0,159.626
transforms,"n=128 N=256 linear c64 I=8 R=100 T=32","M1t fused, tables",1.44077,1.43872,1.44282,1.68243e+08,hypothesis sample,0.0085636,0,0.532715
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","E exact",1.46538,1.45309,1.48378,3.286e+07,slice sample,0.0445945,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","Q image side",0.008192,0.00816,0.008192,262880,row sample,0.0311625,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","L live lists",0.022528,0.02048,0.022528,1.28e+06,hypothesis,0.0176,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","P power",1.05574,1.04141,1.08032,2.6288e+08,pair sample,0.00401607,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M0 floor",0.333824,0.331776,0.339968,3.29126e+07,row sample,0.0101427,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","F fold",0.028672,0.024576,0.032768,1.28e+06,hypothesis,0.0224,-1,-1
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores 128x64",2.01011,1.99376,2.0183,8.41216e+09,hypothesis sample,0.000238953,0,1.66013
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 128x64",1.76026,1.75616,1.7664,8.41216e+09,hypothesis sample,0.000209251,0,12.7952
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 TF32 128x64",1.4551,1.44077,1.4633,8.41216e+09,hypothesis sample,0.000172976,0,335.081
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores K/4 parts",2.2313,2.19648,2.30502,8.41216e+09,hypothesis sample,0.000265247,0,0.560867
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 K/4 parts",1.79917,1.78278,1.80122,8.41216e+09,hypothesis sample,0.000213877,0,3.05217
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores K/4 atomicAdd",2.2825,2.24154,2.2968,8.41216e+09,hypothesis sample,0.000271333,1646,0.560867
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 K/4 atomicAdd",1.78893,1.78483,1.79302,8.41216e+09,hypothesis sample,0.00021266,2272,3.05217
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores K/16 parts",2.1391,2.13299,2.14938,8.41216e+09,hypothesis sample,0.000254287,0,0.230844
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 K/16 parts",1.71114,1.70906,1.71523,8.41216e+09,hypothesis sample,0.000203412,0,0.889837
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores K/16 atomicAdd",2.15142,2.14528,2.15552,8.41216e+09,hypothesis sample,0.000255752,0,0.230844
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 K/16 atomicAdd",1.67014,1.65581,1.67018,8.41216e+09,hypothesis sample,0.000198539,0,0.937277
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores K/64 parts",2.54669,2.52829,2.55283,8.41216e+09,hypothesis sample,0.000302739,0,0.1394
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 K/64 parts",2.33779,2.3255,2.3439,8.41216e+09,hypothesis sample,0.000277906,0,0.277095
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M2 cores K/64 atomicAdd",2.47091,2.46886,2.47501,8.41216e+09,hypothesis sample,0.000293731,0,0.144764
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M3 3xTF32 K/64 atomicAdd",2.20467,2.20467,2.21082,8.41216e+09,hypothesis sample,0.000262082,0,0.341338
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M1 fused",16.6789,16.6482,16.7363,8.41216e+09,hypothesis sample,0.00198271,0,165.153
transforms,"n=128 N=256 linear c64 I=8 R=5000 T=32","M1t fused, tables",18.8672,18.7423,18.9184,8.41216e+09,hypothesis sample,0.00224285,0,0.515678
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","E exact",0.288768,0.288768,0.288768,6.72973e+06,slice sample,0.0429093,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","Q image side",0.006144,0.006112,0.006144,59148,row sample,0.103875,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","L live lists",0.01024,0.01024,0.01024,8192,hypothesis,1.25,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","P power",0.641024,0.618496,0.64512,5.38378e+07,pair sample,0.0119066,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M0 floor",0.028672,0.026592,0.065536,6.7823e+06,row sample,0.00422747,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","F fold",0.004096,0.004096,0.004096,8192,hypothesis,0.5,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 8x128",0.32768,0.32768,0.37888,5.38378e+07,hypothesis sample,0.00608643,0,1.97163
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 8x128",0.294912,0.294912,0.29696,5.38378e+07,hypothesis sample,0.00547778,0,15.8285
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 8x128",0.319488,0.313344,0.319488,5.38378e+07,hypothesis sample,0.00593427,0,360.527
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 32x128",0.616448,0.612352,0.616448,5.38378e+07,hypothesis sample,0.0114501,0,1.97163
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 32x128",0.622592,0.618496,0.62464,5.38378e+07,hypothesis sample,0.0115642,0,15.8285
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 32x128",0.587776,0.581632,0.589824,5.38378e+07,hypothesis sample,0.0109175,0,360.527
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 64x128",1.0025,0.994304,1.00454,5.38378e+07,hypothesis sample,0.0186207,0,1.97163
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 64x128",1.04755,1.03936,1.05165,5.38378e+07,hypothesis sample,0.0194575,0,15.8285
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 64x128",0.731136,0.729088,0.733184,5.38378e+07,hypothesis sample,0.0135803,0,360.527
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 128x64",1.21958,1.21955,1.22163,5.38378e+07,hypothesis sample,0.0226529,0,1.97163
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 128x64",0.992256,0.982016,0.992256,5.38378e+07,hypothesis sample,0.0184305,0,15.8285
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 128x64",0.7168,0.708608,0.7168,5.38378e+07,hypothesis sample,0.0133141,0,360.527
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores 256x64",1.22368,1.21139,1.22573,5.38378e+07,hypothesis sample,0.022729,0,1.97163
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 256x64",1.12538,1.12538,1.12742,5.38378e+07,hypothesis sample,0.0209031,0,15.8285
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 TF32 256x64",0.733184,0.72704,0.735232,5.38378e+07,hypothesis sample,0.0136184,0,360.527
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/4 parts",0.086016,0.086016,0.088064,5.38378e+07,hypothesis sample,0.00159769,0,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/4 parts",0.079872,0.077824,0.079872,5.38378e+07,hypothesis sample,0.00148357,0,3.84966
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/4 atomicAdd",0.088064,0.088064,0.088064,5.38378e+07,hypothesis sample,0.00163573,527,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/4 atomicAdd",0.079872,0.079872,0.079872,5.38378e+07,hypothesis sample,0.00148357,541,3.84031
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/16 parts",0.043008,0.043008,0.043008,5.38378e+07,hypothesis sample,0.000798844,0,0.232291
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/16 parts",0.036864,0.034816,0.036864,5.38378e+07,hypothesis sample,0.000684723,0,0.87948
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/16 atomicAdd",0.043008,0.043008,0.053248,5.38378e+07,hypothesis sample,0.000798844,2114,0.238844
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/16 atomicAdd",0.036864,0.036864,0.036864,5.38378e+07,hypothesis sample,0.000684723,1858,0.867124
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/64 parts",0.043008,0.042976,0.045056,5.38378e+07,hypothesis sample,0.000798844,0,0.155355
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/64 parts",0.04096,0.038912,0.043008,5.38378e+07,hypothesis sample,0.000760803,0,0.26
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M2 cores K/64 atomicAdd",0.045056,0.043008,0.047104,5.38378e+07,hypothesis sample,0.000836884,3419,0.16297
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M3 3xTF32 K/64 atomicAdd",0.04096,0.040928,0.045056,5.38378e+07,hypothesis sample,0.000760803,3345,0.26
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M1 fused",3.72528,3.71098,3.75194,5.38378e+07,hypothesis sample,0.0691945,0,47.6103
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1","M1t fused, tables",3.55123,3.53075,3.57171,5.38378e+07,hypothesis sample,0.0659617,0,0.231414
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","E exact",0.288768,0.28672,0.30208,6.72973e+06,slice sample,0.0429093,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","Q image side",0.006144,0.006144,0.006144,111724,row sample,0.0549927,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","L live lists",0.01024,0.01024,0.01024,73728,hypothesis,0.138889,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","P power",0.641024,0.612352,0.643072,5.38378e+07,pair sample,0.0119066,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M0 floor",0.028672,0.026592,0.065536,6.7823e+06,row sample,0.00422747,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","F fold",0.006144,0.006144,0.006144,73728,hypothesis,0.0833333,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 8x128",0.335872,0.335872,0.38912,4.8454e+08,hypothesis sample,0.000693176,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 8x128",0.305152,0.305152,0.311296,4.8454e+08,hypothesis sample,0.000629776,0,14.6549
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 8x128",0.32768,0.323584,0.32768,4.8454e+08,hypothesis sample,0.00067627,0,304.367
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 32x128",0.606208,0.60416,0.608256,4.8454e+08,hypothesis sample,0.0012511,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 32x128",0.618496,0.616448,0.620544,4.8454e+08,hypothesis sample,0.00127646,0,14.6549
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 32x128",0.60416,0.602112,0.608256,4.8454e+08,hypothesis sample,0.00124687,0,304.367
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 64x128",1.04755,1.04752,1.0496,4.8454e+08,hypothesis sample,0.00216195,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 64x128",1.06189,1.06189,1.06598,4.8454e+08,hypothesis sample,0.00219154,0,14.6549
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 64x128",0.735232,0.733184,0.73728,4.8454e+08,hypothesis sample,0.00151738,0,304.367
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 128x64",1.29126,1.28922,1.29331,4.8454e+08,hypothesis sample,0.00266493,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 128x64",1.01478,1.00659,1.01683,4.8454e+08,hypothesis sample,0.00209432,0,14.6549
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 128x64",0.733184,0.724992,0.73728,4.8454e+08,hypothesis sample,0.00151315,0,304.367
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores 256x64",1.25235,1.24006,1.2544,4.8454e+08,hypothesis sample,0.00258462,0,1.60462
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 256x64",1.13357,1.12128,1.13766,4.8454e+08,hypothesis sample,0.00233947,0,14.6549
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 TF32 256x64",0.75568,0.751616,0.758784,4.8454e+08,hypothesis sample,0.00155958,0,304.367
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/4 parts",0.331776,0.32768,0.331776,4.8454e+08,hypothesis sample,0.000684723,0,0.635978
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/4 parts",0.26624,0.264192,0.26624,4.8454e+08,hypothesis sample,0.000549469,0,3.3793
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/4 atomicAdd",0.331776,0.331744,0.344064,4.8454e+08,hypothesis sample,0.000684723,1677,0.648731
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/4 atomicAdd",0.270336,0.270336,0.272384,4.8454e+08,hypothesis sample,0.000557923,2580,3.39215
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/16 parts",0.241664,0.239616,0.243712,4.8454e+08,hypothesis sample,0.000498749,0,0.255401
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/16 parts",0.200704,0.200704,0.2048,4.8454e+08,hypothesis sample,0.000414215,0,0.869466
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/16 atomicAdd",0.241664,0.239616,0.241664,4.8454e+08,hypothesis sample,0.000498749,14644,0.229696
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/16 atomicAdd",0.200704,0.200704,0.202752,4.8454e+08,hypothesis sample,0.000414215,12061,0.869466
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/64 parts",0.258048,0.256,0.258048,4.8454e+08,hypothesis sample,0.000532562,0,0.133747
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/64 parts",0.280576,0.278528,0.284672,4.8454e+08,hypothesis sample,0.000579056,0,0.258815
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M2 cores K/64 atomicAdd",0.274432,0.272384,0.27648,4.8454e+08,hypothesis sample,0.000566376,24297,0.215854
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M3 3xTF32 K/64 atomicAdd",0.22528,0.223232,0.22528,4.8454e+08,hypothesis sample,0.000464935,18375,0.272673
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M1 fused",3.69869,3.65363,3.72736,4.8454e+08,hypothesis sample,0.00763339,0,52.5961
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=9","M1t fused, tables",3.62906,3.61882,3.6393,4.8454e+08,hypothesis sample,0.00748969,0,0.241641
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","E exact",0.290816,0.288768,0.290816,6.72973e+06,slice sample,0.0432136,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","Q image side",0.016352,0.014336,0.016384,1.36698e+06,row sample,0.0119622,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","L live lists",0.026624,0.024576,0.026624,1.6384e+06,hypothesis,0.01625,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","P power",0.65536,0.636928,0.659456,5.38378e+07,pair sample,0.0121729,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M0 floor",0.028672,0.026592,0.069632,6.7823e+06,row sample,0.00422747,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","F fold",0.032768,0.03072,0.038912,1.6384e+06,hypothesis,0.02,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 8x128",6.00576,5.95456,6.0201,1.07676e+10,hypothesis sample,0.000557764,0,1.46552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 8x128",5.3463,5.33811,5.38522,1.07676e+10,hypothesis sample,0.000496519,0,14.215
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 8x128",5.27258,5.26438,5.2849,1.07676e+10,hypothesis sample,0.000489672,0,336.613
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 32x128",2.57741,2.55693,2.59379,1.07676e+10,hypothesis sample,0.000239368,0,1.46552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 32x128",2.95526,2.94707,2.9655,1.07676e+10,hypothesis sample,0.00027446,0,14.215
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 32x128",2.18214,2.1801,2.19034,1.07676e+10,hypothesis sample,0.000202659,0,336.613
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 64x128",3.51232,3.48979,3.53075,1.07676e+10,hypothesis sample,0.000326194,0,1.46552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 64x128",2.86925,2.85286,2.88563,1.07676e+10,hypothesis sample,0.000266471,0,14.215
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 64x128",1.4633,1.4592,1.46944,1.07676e+10,hypothesis sample,0.000135899,0,336.613
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 128x64",4.49126,4.48307,4.49741,1.07676e+10,hypothesis sample,0.00041711,0,1.46552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 128x64",3.16006,3.04947,3.20717,1.07676e+10,hypothesis sample,0.00029348,0,14.215
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 128x64",1.68038,1.64762,1.70086,1.07676e+10,hypothesis sample,0.00015606,0,336.613
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M2 cores 256x64",3.85434,3.82157,3.86048,1.07676e+10,hypothesis sample,0.000357958,0,1.46552
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 3xTF32 256x64",3.76218,3.73965,3.7888,1.07676e+10,hypothesis sample,0.000349399,0,14.215
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M3 TF32 256x64",2.46067,2.44429,2.47296,1.07676e+10,hypothesis sample,0.000228526,0,336.613
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M1 fused",9.69011,9.6,9.7024,1.07676e+10,hypothesis sample,0.000899935,0,597.841
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=200","M1t fused, tables",14.8961,14.8756,14.9842,1.07676e+10,hypothesis sample,0.00138343,0,1.72238
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","E exact",0.288768,0.288768,0.290816,6.72973e+06,slice sample,0.0429093,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","Q image side",0.006144,0.006112,0.006144,59148,row sample,0.103875,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","L live lists",0.01024,0.01024,0.01024,8192,hypothesis,1.25,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","P power",0.641024,0.618496,0.64512,5.38378e+07,pair sample,0.0119066,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M0 floor",0.028672,0.026592,0.063488,6.7823e+06,row sample,0.00422747,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","F fold",0.004096,0.004096,0.004096,8192,hypothesis,0.5,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores 8x128",0.32768,0.325632,0.372736,5.38378e+07,hypothesis sample,0.00608643,0,1.97163
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 8x128",0.29696,0.292864,0.29696,5.38378e+07,hypothesis sample,0.00551582,0,15.8285
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 TF32 8x128",0.31744,0.31744,0.321536,5.38378e+07,hypothesis sample,0.00589623,0,360.527
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores K/4 parts",0.284672,0.284672,0.284672,5.38378e+07,hypothesis sample,0.00528758,0,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 K/4 parts",0.247808,0.24576,0.249856,5.38378e+07,hypothesis sample,0.00460286,0,3.84966
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores K/4 atomicAdd",0.28672,0.28672,0.28672,5.38378e+07,hypothesis sample,0.00532562,88,0.884786
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 K/4 atomicAdd",0.249856,0.247808,0.253952,5.38378e+07,hypothesis sample,0.0046409,321,3.84031
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores K/16 parts",0.239616,0.239616,0.241664,5.38378e+07,hypothesis sample,0.0044507,0,0.232291
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 K/16 parts",0.221184,0.219136,0.223232,5.38378e+07,hypothesis sample,0.00410834,0,0.87948
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores K/16 atomicAdd",0.241664,0.239616,0.245792,5.38378e+07,hypothesis sample,0.00448874,697,0.232291
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 K/16 atomicAdd",0.221216,0.221184,0.223232,5.38378e+07,hypothesis sample,0.00410893,1010,0.891837
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores K/64 parts",0.241696,0.239616,0.241696,5.38378e+07,hypothesis sample,0.00448933,0,0.155355
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 K/64 parts",0.223264,0.221184,0.225312,5.38378e+07,hypothesis sample,0.00414697,0,0.26
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M2 cores K/64 atomicAdd",0.241696,0.239616,0.241696,5.38378e+07,hypothesis sample,0.00448933,2027,0.168259
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M3 3xTF32 K/64 atomicAdd",0.223264,0.223232,0.225312,5.38378e+07,hypothesis sample,0.00414697,2352,0.26
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M1 fused",3.7335,3.72326,3.76627,5.38378e+07,hypothesis sample,0.0693472,0,47.6103
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=1 own-lists","M1t fused, tables",3.55123,3.54509,3.59629,5.38378e+07,hypothesis sample,0.0659617,0,0.231414
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","E exact",0.288768,0.28672,0.290816,6.72973e+06,slice sample,0.0429093,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","P power",0.643072,0.622592,0.647168,5.38378e+07,pair sample,0.0119446,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M0 floor",0.028672,0.026624,0.063488,6.7823e+06,row sample,0.00422747,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","F fold",0.008192,0.00816,0.01024,262144,hypothesis,0.03125,-1,-1
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores 32x128",0.667648,0.620544,0.785408,1.72281e+09,hypothesis sample,0.000387534,0,1.4099
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 32x128",0.628736,0.622592,0.632832,1.72281e+09,hypothesis sample,0.000364948,0,13.7059
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 TF32 32x128",0.618496,0.616448,0.618496,1.72281e+09,hypothesis sample,0.000359004,0,311.944
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores K/4 parts",0.516096,0.514048,0.518144,1.72281e+09,hypothesis sample,0.000299566,0,0.628924
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 K/4 parts",0.673792,0.616448,0.685056,1.72281e+09,hypothesis sample,0.000391101,0,3.45422
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores K/4 atomicAdd",0.518144,0.516096,0.606208,1.72281e+09,hypothesis sample,0.000300755,10361,0.628924
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 K/4 atomicAdd",0.626688,0.612352,0.679936,1.72281e+09,hypothesis sample,0.000363759,9385,3.46302
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores K/16 parts",0.462848,0.458752,0.479232,1.72281e+09,hypothesis sample,0.000268659,0,0.246934
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 K/16 parts",0.536576,0.52224,0.54272,1.72281e+09,hypothesis sample,0.000311454,0,0.817054
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores K/16 atomicAdd",0.466944,0.466944,0.468992,1.72281e+09,hypothesis sample,0.000271036,28034,0.246934
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 K/16 atomicAdd",0.497664,0.495616,0.50176,1.72281e+09,hypothesis sample,0.000288868,18641,0.860326
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores K/64 parts",0.522272,0.522272,0.526368,1.72281e+09,hypothesis sample,0.000303151,0,0.143488
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 K/64 parts",0.569376,0.569376,0.571424,1.72281e+09,hypothesis sample,0.000330493,0,0.21344
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M2 cores K/64 atomicAdd",0.516128,0.51408,0.518176,1.72281e+09,hypothesis sample,0.000299585,41456,0.160978
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M3 3xTF32 K/64 atomicAdd",0.507936,0.505888,0.507936,1.72281e+09,hypothesis sample,0.00029483,14103,0.251973
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M1 fused",3.91987,3.8953,3.93011,1.72281e+09,hypothesis sample,0.00227528,0,163.991
shifts,"n=128 N=256 linear c64 I=8 R=1024 T=32 own-lists","M1t fused, tables",4.51584,4.49126,4.53837,1.72281e+09,hypothesis sample,0.00262121,0,0.480401
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","E exact",0.290816,0.290816,0.290816,6.72973e+06,slice sample,0.0432136,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","L live lists",0.01536,0.014336,0.016384,262144,hypothesis,0.0585937,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","P power",0.641024,0.620544,0.643072,5.38378e+07,pair sample,0.0119066,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M0 floor",0.028672,0.026624,0.063488,6.7823e+06,row sample,0.00422747,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","F fold",0.008192,0.00816,0.008192,262144,hypothesis,0.03125,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores 32x128",0.608256,0.60416,0.699392,8.61458e+07,hypothesis sample,0.00706078,0,1.86599
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 32x128",0.626688,0.62464,0.63488,8.61458e+07,hypothesis sample,0.00727474,0,14.1143
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 TF32 32x128",0.620544,0.618496,0.622592,8.61458e+07,hypothesis sample,0.00720342,0,322.236
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores K/4 parts",0.366592,0.364576,0.370688,8.61458e+07,hypothesis sample,0.00425548,0,0.530388
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 K/4 parts",0.387072,0.385024,0.38912,8.61458e+07,hypothesis sample,0.00449322,0,3.13802
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores K/4 atomicAdd",0.366624,0.366592,0.370688,8.61458e+07,hypothesis sample,0.00425586,518,0.530388
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 K/4 atomicAdd",0.385024,0.385024,0.38912,8.61458e+07,hypothesis sample,0.00446945,490,3.13802
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores K/16 parts",0.38096,0.374816,0.385024,8.61458e+07,hypothesis sample,0.00442227,0,0.281016
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 K/16 parts",0.415776,0.41168,0.417824,8.61458e+07,hypothesis sample,0.00482642,0,0.92861
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores K/16 atomicAdd",0.387104,0.385056,0.393216,8.61458e+07,hypothesis sample,0.00449359,2045,0.281016
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 K/16 atomicAdd",0.387104,0.387104,0.393216,8.61458e+07,hypothesis sample,0.00449359,1613,0.97824
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores K/64 parts",0.448544,0.446496,0.448544,8.61458e+07,hypothesis sample,0.0052068,0,0.158852
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 K/64 parts",0.489504,0.487456,0.491552,8.61458e+07,hypothesis sample,0.00568228,0,0.227227
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M2 cores K/64 atomicAdd",0.444448,0.4424,0.444448,8.61458e+07,hypothesis sample,0.00515925,2908,0.171312
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M3 3xTF32 K/64 atomicAdd",0.426016,0.423968,0.426016,8.61458e+07,hypothesis sample,0.00494529,1527,0.27759
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M1 fused",3.63725,3.62906,3.65158,8.61458e+07,hypothesis sample,0.042222,0,163.979
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=uniform","M1t fused, tables",4.25984,4.23731,4.29261,8.61458e+07,hypothesis sample,0.0494492,0,0.519186
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","E exact",0.100352,0.098304,0.100352,2.24105e+06,slice sample,0.044779,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","P power",0.518144,0.514048,0.520192,5.38378e+07,pair sample,0.00962416,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M0 floor",0.0512,0.0512,0.067584,6.7823e+06,row sample,0.00754906,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","F fold",0.006144,0.006144,0.006144,262144,hypothesis,0.0234375,-1,-1
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores 32x128",0.540672,0.52224,0.683008,4.23828e+07,hypothesis sample,0.0127569,0,1.69175
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 32x128",0.520192,0.518144,0.52224,4.23828e+07,hypothesis sample,0.0122737,0,13.8598
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 TF32 32x128",0.4608,0.458752,0.464896,4.23828e+07,hypothesis sample,0.0108723,0,303.764
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/4 parts",0.176128,0.137216,0.198656,4.23828e+07,hypothesis sample,0.00415565,0,0.672066
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/4 parts",0.139264,0.139264,0.141312,4.23828e+07,hypothesis sample,0.00328586,0,3.38417
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/4 atomicAdd",0.139264,0.139264,0.202752,4.23828e+07,hypothesis sample,0.00328586,247,0.672066
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/4 atomicAdd",0.141312,0.141312,0.141312,4.23828e+07,hypothesis sample,0.00333418,187,3.40771
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/16 parts",0.073728,0.07168,0.073728,4.23828e+07,hypothesis sample,0.00173957,0,0.257666
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/16 parts",0.07168,0.07168,0.073728,4.23828e+07,hypothesis sample,0.00169125,0,0.792694
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/16 atomicAdd",0.073728,0.073728,0.075776,4.23828e+07,hypothesis sample,0.00173957,1789,0.257666
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/16 atomicAdd",0.073728,0.07168,0.075776,4.23828e+07,hypothesis sample,0.00173957,1927,0.815277
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/64 parts",0.06144,0.057344,0.061472,4.23828e+07,hypothesis sample,0.00144964,0,0.157011
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/64 parts",0.06144,0.059392,0.06144,4.23828e+07,hypothesis sample,0.00144964,0,0.213051
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M2 cores K/64 atomicAdd",0.059392,0.057344,0.061472,4.23828e+07,hypothesis sample,0.00140132,2584,0.139983
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M3 3xTF32 K/64 atomicAdd",0.06144,0.059392,0.063488,4.23828e+07,hypothesis sample,0.00144964,2456,0.263752
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M1 fused",1.66195,1.62509,1.664,4.23828e+07,hypothesis sample,0.0392129,0,165.263
mask,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","M1t fused, tables",1.43462,1.43053,1.43667,4.23828e+07,hypothesis sample,0.0338492,0,0.545551
window,"n=128 N=256 box c64 I=8 R=1024 T=32","E exact",0.135168,0.13312,0.135168,6.72973e+06,slice sample,0.0200852,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","P power",0.638976,0.622592,0.641024,5.38378e+07,pair sample,0.0118685,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M0 floor",0.028672,0.026592,0.065536,6.7823e+06,row sample,0.00422747,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","F fold",0.008192,0.008192,0.01024,262144,hypothesis,0.03125,-1,-1
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores 128x64",1.39571,1.3568,1.66605,1.72281e+09,hypothesis sample,0.000810137,0,1.45549
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 128x64",1.03526,1.02093,1.22163,1.72281e+09,hypothesis sample,0.000600916,0,12.4986
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 TF32 128x64",0.75264,0.741376,0.754688,1.72281e+09,hypothesis sample,0.000436868,0,300.288
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores K/4 parts",0.477184,0.47104,0.479232,1.72281e+09,hypothesis sample,0.00027698,0,0.82922
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 K/4 parts",0.335872,0.331776,0.362496,1.72281e+09,hypothesis sample,0.000194956,0,3.35053
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",0.473088,0.473088,0.475136,1.72281e+09,hypothesis sample,0.000274602,3885,0.733837
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",0.331776,0.329728,0.333824,1.72281e+09,hypothesis sample,0.000192578,2945,3.3386
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores K/16 parts",0.503808,0.495616,0.512,1.72281e+09,hypothesis sample,0.000292434,0,0.241054
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 K/16 parts",0.44032,0.438272,0.444416,1.72281e+09,hypothesis sample,0.000255582,0,0.704935
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",0.538624,0.507904,0.544768,1.72281e+09,hypothesis sample,0.000312643,23166,0.263172
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",0.352256,0.352256,0.360448,1.72281e+09,hypothesis sample,0.000204466,22737,0.772011
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores K/64 parts",0.552928,0.548864,0.55296,1.72281e+09,hypothesis sample,0.000320945,0,0.161844
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 K/64 parts",0.528384,0.526336,0.530432,1.72281e+09,hypothesis sample,0.000306699,0,0.219614
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",0.546816,0.544768,0.548864,1.72281e+09,hypothesis sample,0.000317398,35939,0.219794
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",0.44032,0.44032,0.442368,1.72281e+09,hypothesis sample,0.000255582,24370,0.241787
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M1 fused",2.18829,2.1535,2.20877,1.72281e+09,hypothesis sample,0.00127019,0,79.8839
window,"n=128 N=256 box c64 I=8 R=1024 T=32","M1t fused, tables",2.46067,2.45043,2.4832,1.72281e+09,hypothesis sample,0.00142829,0,0.763434
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","E exact",0.821248,0.815104,0.823296,6.72973e+06,slice sample,0.122033,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","P power",0.643072,0.620544,0.647168,5.38378e+07,pair sample,0.0119446,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M0 floor",0.026624,0.026592,0.065536,6.7823e+06,row sample,0.00392551,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","F fold",0.008192,0.008192,0.01024,262144,hypothesis,0.03125,-1,-1
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores 128x64",1.51245,1.4592,1.6681,1.72281e+09,hypothesis sample,0.000877896,0,1.58703
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 128x64",1.03526,1.03526,1.23392,1.72281e+09,hypothesis sample,0.000600916,0,13.2695
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 TF32 128x64",0.75264,0.752608,0.75264,1.72281e+09,hypothesis sample,0.000436868,0,318.875
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/4 parts",0.477184,0.477184,0.479232,1.72281e+09,hypothesis sample,0.00027698,0,0.635761
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/4 parts",0.335872,0.331776,0.356352,1.72281e+09,hypothesis sample,0.000194956,0,3.28314
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",0.473088,0.473088,0.473088,1.72281e+09,hypothesis sample,0.000274602,4092,0.635761
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",0.331776,0.32768,0.333824,1.72281e+09,hypothesis sample,0.000192578,4572,3.28314
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/16 parts",0.505856,0.499712,0.507904,1.72281e+09,hypothesis sample,0.000293623,0,0.300226
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/16 parts",0.444416,0.44032,0.448512,1.72281e+09,hypothesis sample,0.00025796,0,0.800914
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",0.540672,0.503808,0.546816,1.72281e+09,hypothesis sample,0.000313831,20749,0.300226
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",0.352256,0.352256,0.362496,1.72281e+09,hypothesis sample,0.000204466,22065,0.823318
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/64 parts",0.550912,0.548864,0.55296,1.72281e+09,hypothesis sample,0.000319775,0,0.167428
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/64 parts",0.528384,0.528384,0.53248,1.72281e+09,hypothesis sample,0.000306699,0,0.270596
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",0.546816,0.544768,0.548864,1.72281e+09,hypothesis sample,0.000317398,34064,0.170657
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",0.440352,0.44032,0.442368,1.72281e+09,hypothesis sample,0.000255601,22177,0.270596
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M1 fused",19.8779,19.6813,19.9926,1.72281e+09,hypothesis sample,0.0115381,0,71.7367
window,"n=128 N=256 kb1.5 c64 I=8 R=1024 T=32","M1t fused, tables",28.0259,27.862,28.1805,1.72281e+09,hypothesis sample,0.0162675,0,0.825147
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","E exact",1.33427,1.32813,1.34045,6.72973e+06,slice sample,0.198265,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","Q image side",0.008192,0.008192,0.008192,262880,row sample,0.0311625,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","P power",0.641024,0.620544,0.643072,5.38378e+07,pair sample,0.0119066,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M0 floor",0.026624,0.026592,0.065536,6.7823e+06,row sample,0.00392551,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","F fold",0.008192,0.008192,0.01024,262144,hypothesis,0.03125,-1,-1
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores 128x64",1.48992,1.42438,1.6681,1.72281e+09,hypothesis sample,0.00086482,0,1.37759
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 128x64",1.03526,1.02502,1.29946,1.72281e+09,hypothesis sample,0.000600916,0,12.5686
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 TF32 128x64",0.75264,0.75264,0.75264,1.72281e+09,hypothesis sample,0.000436868,0,322.2
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores K/4 parts",0.477184,0.477184,0.479232,1.72281e+09,hypothesis sample,0.00027698,0,0.567546
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/4 parts",0.335872,0.333824,0.34816,1.72281e+09,hypothesis sample,0.000194956,0,3.21438
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",0.473088,0.473088,0.475136,1.72281e+09,hypothesis sample,0.000274602,5468,0.567546
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/4 atomicAdd",0.331776,0.329728,0.33792,1.72281e+09,hypothesis sample,0.000192578,3269,3.17682
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores K/16 parts",0.505856,0.499712,0.509952,1.72281e+09,hypothesis sample,0.000293623,0,0.280572
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/16 parts",0.444416,0.438272,0.448544,1.72281e+09,hypothesis sample,0.00025796,0,0.885217
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",0.538624,0.516096,0.540672,1.72281e+09,hypothesis sample,0.000312643,16593,0.280572
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/16 atomicAdd",0.352256,0.352256,0.360448,1.72281e+09,hypothesis sample,0.000204466,17190,0.84765
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores K/64 parts",0.550912,0.546816,0.55296,1.72281e+09,hypothesis sample,0.000319775,0,0.187363
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/64 parts",0.528384,0.526336,0.53248,1.72281e+09,hypothesis sample,0.000306699,0,0.262025
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",0.546816,0.546816,0.548864,1.72281e+09,hypothesis sample,0.000317398,30110,0.187363
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M3 3xTF32 K/64 atomicAdd",0.442368,0.44032,0.442368,1.72281e+09,hypothesis sample,0.000256771,18646,0.297887
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M1 fused",21.9167,21.7999,22.2751,1.72281e+09,hypothesis sample,0.0127215,0,66.4425
window,"n=128 N=256 kb2 c64 I=8 R=1024 T=32","M1t fused, tables",22.4266,22.2505,22.7953,1.72281e+09,hypothesis sample,0.0130175,0,0.895003
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","E exact",0.319488,0.31744,0.319488,6.72973e+06,slice sample,0.0474741,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","E coarse",0.23552,0.231424,0.23552,6.72973e+06,slice sample,0.034997,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","Q image side",0.008192,0.00816,0.008192,262880,row sample,0.0311625,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","P power",0.643072,0.641024,0.647168,5.38378e+07,pair sample,0.0119446,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M0 floor",0.028672,0.026592,0.063488,6.7823e+06,row sample,0.00422747,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","F fold",0.008192,0.008192,0.01024,262144,hypothesis,0.03125,-1,-1
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores 128x64",1.50835,1.43053,1.6681,1.72281e+09,hypothesis sample,0.000875518,0,1.98383
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 128x64",1.03526,1.02502,1.17862,1.72281e+09,hypothesis sample,0.000600916,0,17.202
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 TF32 128x64",0.75264,0.745472,0.75264,1.72281e+09,hypothesis sample,0.000436868,0,318.747
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores K/4 parts",0.477184,0.475136,0.479232,1.72281e+09,hypothesis sample,0.00027698,0,0.967236
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 K/4 parts",0.335872,0.331776,0.3584,1.72281e+09,hypothesis sample,0.000194956,0,4.06797
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores K/4 atomicAdd",0.473088,0.473056,0.475136,1.72281e+09,hypothesis sample,0.000274602,7967,0.967236
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 K/4 atomicAdd",0.331776,0.329728,0.339968,1.72281e+09,hypothesis sample,0.000192578,5422,4.06797
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores K/16 parts",0.505856,0.50176,0.507904,1.72281e+09,hypothesis sample,0.000293623,0,0.432143
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 K/16 parts",0.442368,0.438272,0.448512,1.72281e+09,hypothesis sample,0.000256771,0,0.94573
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores K/16 atomicAdd",0.54272,0.53248,0.544768,1.72281e+09,hypothesis sample,0.00031502,37744,0.478841
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 K/16 atomicAdd",0.352256,0.352256,0.3584,1.72281e+09,hypothesis sample,0.000204466,38709,0.956009
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores K/64 parts",0.550912,0.546816,0.55296,1.72281e+09,hypothesis sample,0.000319775,0,0.157355
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 K/64 parts",0.528384,0.526336,0.530432,1.72281e+09,hypothesis sample,0.000306699,0,0.285691
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M2 cores K/64 atomicAdd",0.546816,0.544768,0.548864,1.72281e+09,hypothesis sample,0.000317398,57803,0.189774
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M3 3xTF32 K/64 atomicAdd",0.442368,0.44032,0.444384,1.72281e+09,hypothesis sample,0.000256771,40076,0.285691
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M1 fused",4.00384,3.98541,4.03046,1.72281e+09,hypothesis sample,0.00232402,0,147.675
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M1t fused, tables",4.58957,4.56704,4.608,1.72281e+09,hypothesis sample,0.002664,0,0.79437
packing,"n=128 N=256 linear c64 I=8 R=1024 T=32 by-shell","M1 fused, coarse",2.96141,2.94298,2.97165,1.72281e+09,hypothesis sample,0.00171894,0,3473.52
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","E exact",1.46534,1.46128,1.46944,3.286e+07,slice sample,0.0445935,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","Q image side",0.006144,0.006144,0.006144,13144,row sample,0.467438,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","L live lists",0.01024,0.01024,0.01024,5000,hypothesis,2.048,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","P power",1.06189,1.01478,1.07213,3.286e+07,pair sample,0.0323155,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M0 floor",0.333824,0.331776,0.339968,3.28666e+07,row sample,0.0101569,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","F fold",0.004096,0.004096,0.006144,5000,hypothesis,0.8192,-1,-1
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores 8x128",0.473088,0.468992,0.48128,3.286e+07,hypothesis sample,0.0143971,0,1.80746
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 8x128",0.456704,0.456704,0.4608,3.286e+07,hypothesis sample,0.0138985,0,14.1779
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 TF32 8x128",0.663552,0.65536,0.667648,3.286e+07,hypothesis sample,0.0201933,0,382.914
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores K/4 parts",0.47104,0.468992,0.473088,3.286e+07,hypothesis sample,0.0143348,0,0.616407
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 K/4 parts",0.452608,0.448512,0.454656,3.286e+07,hypothesis sample,0.0137738,0,3.20848
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores K/4 atomicAdd",0.479232,0.477184,0.49152,3.286e+07,hypothesis sample,0.0145841,224,0.594751
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 K/4 atomicAdd",0.454656,0.448512,0.456704,3.286e+07,hypothesis sample,0.0138362,245,3.25852
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores K/16 parts",0.528384,0.524288,0.53248,3.286e+07,hypothesis sample,0.0160799,0,0.222158
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 K/16 parts",0.534528,0.526336,0.536576,3.286e+07,hypothesis sample,0.0162668,0,0.994782
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores K/16 atomicAdd",0.536576,0.534528,0.540672,3.286e+07,hypothesis sample,0.0163292,1102,0.245276
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 K/16 atomicAdd",0.534528,0.530432,0.540672,3.286e+07,hypothesis sample,0.0162668,1163,0.945458
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores K/64 parts",0.518144,0.514048,0.524288,3.286e+07,hypothesis sample,0.0157682,0,0.126542
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 K/64 parts",0.520192,0.518144,0.522272,3.286e+07,hypothesis sample,0.0158306,0,0.230942
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M2 cores K/64 atomicAdd",0.518144,0.516096,0.524288,3.286e+07,hypothesis sample,0.0157682,1871,0.143866
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M3 3xTF32 K/64 atomicAdd",0.518144,0.512,0.52224,3.286e+07,hypothesis sample,0.0157682,1950,0.26682
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M1 fused",2.1207,2.11251,2.13504,3.286e+07,hypothesis sample,0.0645376,0,56.6775
crossing,"n=128 N=256 linear c64 I=1 R=5000 T=1","M1t fused, tables",2.02035,2.01216,2.04288,3.286e+07,hypothesis sample,0.0614836,0,0.288936
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","E exact",0.03072,0.030688,0.03072,657200,slice sample,0.0467438,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","Q image side",0.018432,0.0184,0.018432,1.5247e+06,row sample,0.0120889,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","L live lists",0.02048,0.018432,0.02048,640000,hypothesis,0.032,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","P power",0.3584,0.3072,0.567296,2.10304e+07,pair sample,0.017042,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M0 floor",0.008192,0.008192,0.008192,867504,row sample,0.00944318,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","F fold",0.014336,0.014336,0.014336,640000,hypothesis,0.0224,-1,-1
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores 128x64",2.05722,2.05517,2.09818,4.20608e+09,hypothesis sample,0.000489105,0,1.50452
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 128x64",1.36499,1.33632,1.38957,4.20608e+09,hypothesis sample,0.000324528,0,14.3994
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 TF32 128x64",1.13766,1.13357,1.14381,4.20608e+09,hypothesis sample,0.000270481,0,316.287
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores K/4 parts",1.62304,1.62099,1.62918,4.20608e+09,hypothesis sample,0.000385879,0,0.644793
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 K/4 parts",1.11718,1.1049,1.12538,4.20608e+09,hypothesis sample,0.000265612,0,3.04511
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores K/4 atomicAdd",1.62304,1.61485,1.63123,4.20608e+09,hypothesis sample,0.000385879,0,0.644793
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 K/4 atomicAdd",1.10694,1.09261,1.11514,4.20608e+09,hypothesis sample,0.000263177,0,3.04511
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores K/16 parts",1.42848,1.42643,1.43872,4.20608e+09,hypothesis sample,0.000339623,0,0.26684
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 K/16 parts",1.09466,1.09261,1.0967,4.20608e+09,hypothesis sample,0.000260256,0,0.833237
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores K/16 atomicAdd",1.41824,1.41619,1.42234,4.20608e+09,hypothesis sample,0.000337188,1480,0.26684
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 K/16 atomicAdd",1.07622,1.07418,1.08032,4.20608e+09,hypothesis sample,0.000255873,531,0.845224
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores K/64 parts",1.65376,1.65171,1.65786,4.20608e+09,hypothesis sample,0.000393183,0,0.144613
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 K/64 parts",1.61075,1.60867,1.6128,4.20608e+09,hypothesis sample,0.000382958,0,0.266833
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M2 cores K/64 atomicAdd",1.6169,1.6128,1.62099,4.20608e+09,hypothesis sample,0.000384419,2238,0.183194
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M3 3xTF32 K/64 atomicAdd",1.43053,1.42848,1.43462,4.20608e+09,hypothesis sample,0.00034011,2404,0.266833
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M1 fused",4.24755,4.24141,4.25165,4.20608e+09,hypothesis sample,0.00100986,0,836.284
crossing,"n=128 N=256 linear c64 I=32 R=100 T=200","M1t fused, tables",6.41126,6.40512,6.4215,4.20608e+09,hypothesis sample,0.00152428,0,2.03071
split,"n=256 N=512 linear c64 I=1 R=128 T=9","E exact",0.495616,0.49152,0.499712,3.33133e+06,slice sample,0.148774,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","Q image side",0.008192,0.008192,0.008192,260260,row sample,0.0314762,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","L live lists",0.008192,0.008192,0.008192,1152,hypothesis,7.11111,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","P power",2.36032,2.35622,2.36237,3.33133e+06,pair sample,0.708522,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M0 floor",0.016384,0.016352,0.034816,3.35735e+06,row sample,0.00488003,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","F fold",0.004096,0.004096,0.004096,1152,hypothesis,3.55556,-1,-1
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores 32x128",2.34803,2.34803,2.98803,2.9982e+07,hypothesis sample,0.0783148,0,1.55968
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 32x128",2.29069,2.27021,2.30298,2.9982e+07,hypothesis sample,0.0764022,0,25.9023
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 TF32 32x128",2.15347,2.14118,2.16166,2.9982e+07,hypothesis sample,0.0718256,0,191.032
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/4 parts",0.59392,0.587776,0.59392,2.9982e+07,hypothesis sample,0.0198093,0,0.543608
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/4 parts",0.587776,0.58368,0.591872,2.9982e+07,hypothesis sample,0.0196043,0,6.15759
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/4 atomicAdd",0.59392,0.59392,0.595968,2.9982e+07,hypothesis sample,0.0198093,0,0.549308
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/4 atomicAdd",0.587776,0.58368,0.589824,2.9982e+07,hypothesis sample,0.0196043,133,6.16474
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/16 parts",0.155648,0.155648,0.155648,2.9982e+07,hypothesis sample,0.00519139,0,0.212028
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/16 parts",0.155648,0.155648,0.157696,2.9982e+07,hypothesis sample,0.00519139,0,1.68221
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/16 atomicAdd",0.157696,0.155648,0.157696,2.9982e+07,hypothesis sample,0.0052597,242,0.212028
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/16 atomicAdd",0.157696,0.155648,0.157696,2.9982e+07,hypothesis sample,0.0052597,282,1.67865
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/64 parts",0.045056,0.045024,0.047104,2.9982e+07,hypothesis sample,0.00150277,0,0.10929
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/64 parts",0.047104,0.047104,0.047104,2.9982e+07,hypothesis sample,0.00157108,0,0.361799
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M2 cores K/64 atomicAdd",0.047104,0.047104,0.047104,2.9982e+07,hypothesis sample,0.00157108,447,0.129144
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M3 3xTF32 K/64 atomicAdd",0.049152,0.049152,0.049152,2.9982e+07,hypothesis sample,0.00163939,494,0.358249
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M1 fused",5.9095,5.89722,5.93408,2.9982e+07,hypothesis sample,0.197102,0,169.376
split,"n=256 N=512 linear c64 I=1 R=128 T=9","M1t fused, tables",5.84397,5.8071,5.8583,2.9982e+07,hypothesis sample,0.194916,0,0.20392
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","E exact",2.11251,2.11046,2.11251,6.72973e+06,slice sample,0.313908,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","Q image side",0.014336,0.014304,0.014336,262880,row sample,0.0545344,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","L live lists",0.014336,0.014336,0.016384,262144,hypothesis,0.0546875,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","P power",2.04493,2.01011,2.04902,5.38378e+07,pair sample,0.0379831,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M0 floor",0.118784,0.114688,0.157696,6.7823e+06,row sample,0.0175138,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","F fold",0.01024,0.01024,0.01024,262144,hypothesis,0.0390625,-1,-1
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores 32x64",10.3926,10.3475,10.3946,1.72281e+09,hypothesis sample,0.00603234,0,2.06535
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M3d FP64 MMA 32x64",11.5487,11.4237,11.5999,1.72281e+09,hypothesis sample,0.00670339,0,2.06535
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores K/4 parts",8.94362,8.88013,9.01734,1.72281e+09,hypothesis sample,0.00519129,0,1.69661
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores K/4 atomicAdd",8.97843,8.88218,9.01734,1.72281e+09,hypothesis sample,0.0052115,0,1.69661
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores K/16 parts",7.9913,7.90938,8.02611,1.72281e+09,hypothesis sample,0.00463852,0,1.51772
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores K/16 atomicAdd",8.02611,7.90938,8.03021,1.72281e+09,hypothesis sample,0.00465873,0,1.51772
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores K/64 parts",7.99744,7.93805,8.05888,1.72281e+09,hypothesis sample,0.00464209,0,1.54143
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M2 cores K/64 atomicAdd",8.01792,7.9401,8.05888,1.72281e+09,hypothesis sample,0.00465398,0,1.54143
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M1 fused",60.5297,60.1979,60.5522,1.72281e+09,hypothesis sample,0.0351343,0,153.558
type,"n=128 N=256 linear c128 I=8 R=1024 T=32","M1t fused, tables",44.6925,44.6822,44.7662,1.72281e+09,hypothesis sample,0.0259416,0,1.56514
type,"n=256 N=512 linear c128 I=8 R=256 T=32","E exact",2.08794,2.08589,2.09408,6.66266e+06,slice sample,0.313379,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","Q image side",0.034784,0.034784,0.036864,1.04104e+06,row sample,0.0334127,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","L live lists",0.012288,0.012256,0.012288,65536,hypothesis,0.1875,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","P power",7.92576,7.85203,8.02611,5.33012e+07,pair sample,0.148697,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M0 floor",0.120832,0.118784,0.155648,6.87086e+06,row sample,0.0175861,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","F fold",0.006144,0.006144,0.006144,65536,hypothesis,0.09375,-1,-1
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores 32x64",23.7128,23.4609,23.8623,1.70564e+09,hypothesis sample,0.0139026,0,3.19953
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M3d FP64 MMA 32x64",24.5944,24.5944,24.6108,1.70564e+09,hypothesis sample,0.0144195,0,3.19953
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores K/4 parts",10.069,10.0608,10.0792,1.70564e+09,hypothesis sample,0.00590335,0,2.07293
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores K/4 atomicAdd",10.071,10.0649,10.0854,1.70564e+09,hypothesis sample,0.00590455,2620,2.07293
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores K/16 parts",8.79616,8.78797,8.84941,1.70564e+09,hypothesis sample,0.0051571,0,1.57723
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores K/16 atomicAdd",8.88218,8.79616,8.89446,1.70564e+09,hypothesis sample,0.00520753,5226,1.57723
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores K/64 parts",7.83155,7.82541,7.85408,1.70564e+09,hypothesis sample,0.00459156,0,1.66736
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M2 cores K/64 atomicAdd",7.87251,7.8295,7.94624,1.70564e+09,hypothesis sample,0.00461558,10301,1.66736
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M1 fused",68.1216,67.8359,68.1933,1.70564e+09,hypothesis sample,0.039939,0,664.109
type,"n=256 N=512 linear c128 I=8 R=256 T=32","M1t fused, tables",52.6715,52.6449,52.7124,1.70564e+09,hypothesis sample,0.0308808,0,1.96027
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","L live lists",0.014336,0.014304,0.014336,262144,hypothesis,0.0546875,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K1 samples, atomicAdd",0.137216,0.135168,0.139264,4.23828e+07,hypothesis sample,0.00323754,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K2 samples, owner",0.159744,0.157696,0.159744,4.23828e+07,hypothesis sample,0.00376907,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","shells, segments",0.018432,0.018432,0.02048,52576,image sample,0.350578,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K1 whole",0.159744,0.157696,0.16384,4.23828e+07,hypothesis sample,0.00376907,510,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K2 whole",0.176128,0.17408,0.176128,4.23828e+07,hypothesis sample,0.00415565,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine by-shell","K3 whole",0.932864,0.914432,0.9984,4.23828e+07,hypothesis sample,0.0220104,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K1 samples, atomicAdd",0.135168,0.135168,0.14128,4.23828e+07,hypothesis sample,0.00318922,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K2 samples, owner",0.159744,0.159744,0.159744,4.23828e+07,hypothesis sample,0.00376907,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","shells, segments",0.120832,0.120832,0.120832,52576,image sample,2.29824,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K1 whole",0.31744,0.315392,0.321536,4.23828e+07,hypothesis sample,0.00748983,60,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K2 whole",0.278528,0.27648,0.278528,4.23828e+07,hypothesis sample,0.00657172,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair by-shell","K3 whole",0.969728,0.949248,0.992256,4.23828e+07,hypothesis sample,0.0228802,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","L live lists",0.01024,0.01024,0.01024,32768,hypothesis,0.3125,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K1 samples, atomicAdd",0.323584,0.3072,0.32768,2.15351e+08,hypothesis sample,0.00150259,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K2 samples, owner",0.53248,0.53248,0.53248,2.15351e+08,hypothesis sample,0.00247261,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","shells, segments",0.018432,0.018432,0.02048,52576,image sample,0.350578,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K1 whole",0.34816,0.344064,0.350208,2.15351e+08,hypothesis sample,0.00161671,554,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K2 whole",0.548864,0.548864,0.550912,2.15351e+08,hypothesis sample,0.00254869,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32 by-shell","K3 whole",1.87494,1.8688,1.87904,2.15351e+08,hypothesis sample,0.00870644,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","L live lists",0.014336,0.014336,0.014336,262144,hypothesis,0.0546875,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K1 samples, atomicAdd",0.137216,0.13312,0.150528,4.23828e+07,hypothesis sample,0.00323754,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K2 samples, owner",0.159744,0.157696,0.159744,4.23828e+07,hypothesis sample,0.00376907,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","shells, owner walk",0.026624,0.026624,0.028672,52576,image sample,0.506391,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K1 whole",0.16384,0.161792,0.167936,4.23828e+07,hypothesis sample,0.00386572,537,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine","K2 whole",0.18432,0.18432,0.18432,4.23828e+07,hypothesis sample,0.00434893,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","L live lists",0.014336,0.014336,0.0256,262144,hypothesis,0.0546875,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K1 samples, atomicAdd",0.135168,0.13312,0.141312,4.23828e+07,hypothesis sample,0.00318922,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K2 samples, owner",0.159744,0.157696,0.159744,4.23828e+07,hypothesis sample,0.00376907,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","shells, owner walk",0.038912,0.036864,0.038912,52576,image sample,0.74011,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K1 whole",0.17408,0.172032,0.176128,4.23828e+07,hypothesis sample,0.00410732,58,-1
correlate,"n=128 N=256 linear c64 I=8 R=1024 T=32 mask=fine one-pair","K2 whole",0.19456,0.192512,0.19456,4.23828e+07,hypothesis sample,0.00459054,0,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","L live lists",0.01024,0.01024,0.014336,32768,hypothesis,0.3125,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K1 samples, atomicAdd",0.323584,0.305152,0.32768,2.15351e+08,hypothesis sample,0.00150259,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K2 samples, owner",0.53248,0.53248,0.53248,2.15351e+08,hypothesis sample,0.00247261,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","shells, owner walk",0.026624,0.026624,0.028672,52576,image sample,0.506391,-1,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K1 whole",0.350208,0.331776,0.354304,2.15351e+08,hypothesis sample,0.00162622,551,-1
correlate,"n=128 N=256 linear c64 I=8 R=128 T=32","K2 whole",0.557056,0.557024,0.559104,2.15351e+08,hypothesis sample,0.00258673,0,-1
```
