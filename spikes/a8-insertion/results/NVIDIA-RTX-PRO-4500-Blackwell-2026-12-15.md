# A8 insertion spike: NVIDIA RTX PRO 4500 Blackwell, 2026-12-15

## Machine

```
name=NVIDIA RTX PRO 4500 Blackwell
compute_capability=12.0
multiprocessors=82
memory_mib=32118
l2_kib=65536
shared_per_block_optin_kib=99
pci_bus_id=0000:73:00.0
driver_api=13020
runtime=13010
driver=595.99.02
power_limit=200.00 W
toolkit=Cuda compilation tools, release 13.1, V13.1.115 Build cuda_13.1.r13.1/compiler.37061995_0 
host_compiler=c++ (Ubuntu 12.4.0-2ubuntu1~24.04.1) 12.4.0
cmake=cmake version 3.28.3
architectures=native
commit=073366b6 (with local changes)
host=Linux 7.0.0-38-generic x86_64
```

## Check

Every variant against the CPU reference in double (the contract's literal sum, over the device's own prepared slices). Units: |x - ref| / (eps sum|v|), eps the unit roundoff of the type. Threshold 32 N units (64 n for P). B = 12, K = 2, the fourth transform's weight 0, shell 5's radial weight 0. 'differing': voxels whose bits differ between two runs.

| case | variant | max units | over threshold / populated | differing | result |
|---|---|---|---|---|---|
| n=32 N=64 box c64 B=12 K=2 uniform | P | 26.6 | 0 | - | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S1 | 1.27 | 0 / 9003 | 4 | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S2 | 1.27 | 0 / 9003 | 10 | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S3 | 1.27 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S3c | 1.27 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S3/8^3/128 | 1.27 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S3/16^3/256 | 1.27 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S3c/8^3/256 | 1.27 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S3c/16^3/256 | 1.27 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | P | 214 | 0 | - | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S1 | 2.43 | 0 / 9003 | 5 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S2 | 1.92 | 0 / 9003 | 5 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S3 | 0 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S3c | 0 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S3/8^3/128 | 0 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S3/16^3/256 | 0 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S3c/8^3/256 | 0 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S3c/16^3/256 | 0 | 0 / 9003 | 0 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | P | 26.6 | 0 | - | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S1 | 49.1 | 0 / 51809 | 180 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S2 | 49.1 | 0 / 51809 | 499 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S3 | 49.1 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S3c | 49.1 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S3/8^3/128 | 49.1 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S3/16^3/256 | 49.1 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S3c/8^3/256 | 49.1 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S3c/16^3/256 | 49.1 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | P | 214 | 0 | - | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S1 | 51.5 | 0 / 51809 | 180 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S2 | 51.5 | 0 / 51809 | 636 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S3 | 51.5 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S3c | 51.5 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S3/8^3/128 | 51.5 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S3/16^3/256 | 51.5 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S3c/8^3/256 | 51.5 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S3c/16^3/256 | 51.5 | 0 / 51809 | 0 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | P | 26.6 | 0 | - | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S1 | 43.1 | 0 / 85787 | 1638 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S2 | 36.2 | 0 / 85787 | 1949 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S3 | 36.2 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S3c | 36.2 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S3/8^3/128 | 36.2 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S3/16^3/256 | 36.2 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S3c/8^3/256 | 36.2 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S3c/16^3/256 | 36.2 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | P | 214 | 0 | - | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S1 | 36.7 | 0 / 85787 | 641 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S2 | 36.7 | 0 / 85787 | 2560 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S3 | 36.7 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S3c | 36.7 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S3/8^3/128 | 36.7 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S3/16^3/256 | 36.7 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S3c/8^3/256 | 36.7 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S3c/16^3/256 | 36.7 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | P | 26.6 | 0 | - | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S1 | 29.8 | 0 / 110277 | 4837 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S2 | 22 | 0 / 110277 | 4428 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S3 | 22 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S3c | 22 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S3/8^3/128 | 22 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S3/16^3/256 | 22 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S3c/8^3/256 | 22 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S3c/16^3/256 | 22 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | P | 214 | 0 | - | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S1 | 30.3 | 0 / 110277 | 2019 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S2 | 30.3 | 0 / 110277 | 5420 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S3 | 30.3 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S3c | 30.3 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S3/8^3/128 | 30.3 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S3/16^3/256 | 30.3 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S3c/8^3/256 | 30.3 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S3c/16^3/256 | 30.3 | 0 / 110277 | 0 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | P | 26.6 | 0 | - | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S1 | 43.2 | 0 / 50595 | 138 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S2 | 43.2 | 0 / 50595 | 289 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S3 | 43.2 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S3c | 43.2 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S3/8^3/128 | 43.2 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S3/16^3/256 | 43.2 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S3c/8^3/256 | 43.2 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S3c/16^3/256 | 43.2 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | P | 214 | 0 | - | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S1 | 46.7 | 0 / 50595 | 42 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S2 | 46.7 | 0 / 50595 | 495 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S3 | 46.7 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S3c | 46.7 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S3/8^3/128 | 46.7 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S3/16^3/256 | 46.7 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S3c/8^3/256 | 46.7 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S3c/16^3/256 | 46.7 | 0 / 50595 | 0 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | P | 26.6 | 0 | - | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S1 | 24.8 | 0 / 105863 | 1900 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S2 | 21.3 | 0 / 105863 | 2574 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S3 | 21.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S3c | 21.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S3/8^3/128 | 21.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S3/16^3/256 | 21.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S3c/8^3/256 | 21.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S3c/16^3/256 | 21.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | P | 214 | 0 | - | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S1 | 23.7 | 0 / 105863 | 1385 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S2 | 25.7 | 0 / 105863 | 3948 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S3 | 25.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S3c | 25.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S3/8^3/128 | 25.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S3/16^3/256 | 25.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S3c/8^3/256 | 25.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S3c/16^3/256 | 25.3 | 0 / 105863 | 0 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | P | 28.2 | 0 | - | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S1 | 28.1 | 0 / 98321 | 5379 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S2 | 33.8 | 0 / 98321 | 2464 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S3 | 33.8 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S3c | 33.8 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S3/8^3/128 | 33.8 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S3/16^3/256 | 33.8 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S3c/8^3/256 | 33.8 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S3c/16^3/256 | 33.8 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | P | 222 | 0 | - | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S1 | 30.4 | 0 / 98321 | 2297 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S2 | 28.2 | 0 / 98321 | 3728 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S3 | 28.2 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S3c | 28.2 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S3/8^3/128 | 28.2 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S3/16^3/256 | 28.2 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S3c/8^3/256 | 28.2 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S3c/16^3/256 | 28.2 | 0 / 98321 | 0 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | P | 26.6 | 0 | - | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S1 | 3.41 | 0 / 22435 | 8292 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S2 | 3.41 | 0 / 22435 | 296 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S3 | 3.41 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S3c | 3.41 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S3/8^3/128 | 3.41 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S3/16^3/256 | 3.41 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S3c/8^3/256 | 3.41 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S3c/16^3/256 | 3.41 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | P | 214 | 0 | - | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S1 | 5.34 | 0 / 22435 | 6564 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S2 | 5.51 | 0 / 22435 | 2080 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S3 | 5.51 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S3c | 5.51 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S3/8^3/128 | 5.51 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S3/16^3/256 | 5.51 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S3c/8^3/256 | 5.51 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S3c/16^3/256 | 5.51 | 0 / 22435 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | P | 16 | 0 | - | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S1 | 8.25 | 0 / 23811 | 28984 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S2 | 8.68 | 0 / 23811 | 25445 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S3 | 8.68 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S3c | 8.68 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S3/8^3/128 | 8.68 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S3/16^3/256 | 8.68 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S3c/8^3/256 | 8.68 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S3c/16^3/256 | 8.68 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 concentrated | P | 240 | 0 | - | pass |
| n=32 N=64 kb2 c128 B=12 K=2 concentrated | S1 | 12.6 | 0 / 23811 | 26900 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 concentrated | S2 | 7.15 | 0 / 23811 | 21883 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 concentrated | S3 | 7.2 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 concentrated | S3c | 7.15 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 concentrated | S3/8^3/128 | 7.2 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 concentrated | S3/16^3/256 | 7.2 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 concentrated | S3c/8^3/256 | 7.15 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 concentrated | S3c/16^3/256 | 7.15 | 0 / 23811 | 0 | pass |

check: all pass

## compute-sanitizer

- memcheck S0: ERROR SUMMARY: 0 errors
- memcheck S1: ERROR SUMMARY: 0 errors
- memcheck S2: ERROR SUMMARY: 0 errors
- memcheck S3: ERROR SUMMARY: 0 errors
- memcheck S3c: ERROR SUMMARY: 0 errors
- memcheck S3/16^3/256: ERROR SUMMARY: 0 errors
- memcheck S3c/16^3/256: ERROR SUMMARY: 0 errors
- racecheck S3: RACECHECK SUMMARY: 0 hazards displayed (0 errors, 0 warnings)
- synccheck S3: ERROR SUMMARY: 0 errors
- racecheck S3c: RACECHECK SUMMARY: 0 hazards displayed (0 errors, 0 warnings)
- synccheck S3c: ERROR SUMMARY: 0 errors
- racecheck S3c/8^3/256: RACECHECK SUMMARY: 0 hazards displayed (0 errors, 0 warnings)
- synccheck S3c/8^3/256: ERROR SUMMARY: 0 errors

## Sweep

GPU warm-up: 20 s, 4784 pairs of runs of the quick base case (n=128 N=256 kb2 c64 B=64 K=1 uniform); S1 went from 3.02 to 2.58 ms, S3 from 22.70 to 1.40 ms.

Sweep time after it: 3.2 min. Each case runs every variant once untimed, then 5 interleaved rounds (each round starts one variant later), at least 3 for runs over 20 s.

### base

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/8^3/128 | S3/16^3/256 | S3c/8^3/256 | S3c/16^3/256 | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| n=128 N=256 kb2 c64 B=256 K=1 uniform | 0.012 (0.012) | 2.801 (2.796) d=1266038 e=1.02e+03 | 1.174 (1.170) d=44460 e=7.8 | 1.369 (1.357) e=0 | 2.338 (2.317) e=7.8 | 1.669 (1.657) e=0 | 4.026 (4.000) e=0 | 2.402 (2.390) e=7.8 | 3.745 (3.734) e=7.8 | 0.49 | 0.83 | 1.17 | 1.99 |

### window

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|
| n=128 N=256 box c64 B=256 K=1 uniform | 0.012 (0.012) w=1.05 | 0.142 (0.142) d=4118 e=3.91 | 0.299 (0.297) d=23 e=1.16 | 0.279 (0.279) e=0 | 0.509 (0.506) e=0 | 1.97 | 3.60 | 0.93 | 1.71 |
| n=128 N=256 linear c64 B=256 K=1 uniform | 0.012 (0.012) | 0.422 (0.420) d=179322 e=1.64 | 0.568 (0.566) d=7477 e=1.6 | 0.453 (0.452) e=0 | 0.691 (0.687) e=1.6 | 1.07 | 1.64 | 0.80 | 1.22 |
| n=128 N=256 kb1.5 c64 B=256 K=1 uniform | 0.012 (0.012) | 1.313 (1.310) d=590934 e=1.18e+05 | 0.782 (0.782) d=25327 e=1.81 | 0.868 (0.867) e=0 | 1.427 (1.413) e=1.81 | 0.66 | 1.09 | 1.11 | 1.82 |

### type

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|
| n=128 N=256 kb2 c128 B=256 K=1 uniform | 0.027 (0.027) | 7.611 (7.266) d=3035763 e=126 w=1.17 | 16.200 (16.184) d=13694 e=2.75 | 25.164 (25.125) e=0 | 22.199 (22.133) e=2.75 | 3.31 | 2.92 | 1.55 | 1.37 |

### size

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|
| n=256 N=512 kb2 c64 B=256 K=1 uniform | 0.010 (0.010) | 5.229 (5.228) d=4614790 e=inf | 1.768 (1.767) d=2639 e=7.8 | 1.455 (1.443) e=0 | 2.112 (2.101) e=7.8 | 0.28 | 0.40 | 0.82 | 1.19 |
| n=256 N=256 kb2 c64 B=256 K=1 uniform | 0.010 (0.010) | 2.274 (2.270) d=3765407 e=540 | 0.691 (0.689) d=49791 e=6.37 | 0.958 (0.948) e=0 w=1.14 | 1.545 (1.534) e=6.37 w=1.10 | 0.42 | 0.68 | 1.39 | 2.24 |
| n=128 N=255 kb2 c64 B=256 K=1 uniform | 0.012 (0.012) | 2.770 (2.760) d=1966443 e=1.77e+03 | 1.241 (1.236) d=44318 e=1.62 | 1.356 (1.349) e=0 | 2.216 (2.208) e=1.62 | 0.49 | 0.80 | 1.09 | 1.79 |

### batch

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|
| n=128 N=256 kb2 c64 B=1 K=1 uniform | 1.734 (1.734) | 111.947 (111.789) d=4437 e=98.6 | 3.626 (3.626) e=0 | 43.833 (43.517) e=0 | 52.820 (52.662) e=0 | 0.39 | 0.47 | 12.09 | 14.57 |
| n=128 N=256 kb2 c64 B=16 K=1 uniform | 0.126 (0.126) | 10.249 (10.228) d=50640 e=149 | 1.398 (1.388) d=843 e=0.742 | 3.448 (3.437) e=0 | 5.014 (4.982) e=0.742 | 0.34 | 0.49 | 2.47 | 3.59 |
| n=128 N=256 kb2 c64 B=4096 K=1 uniform | 0.009 (0.008) | 2.701 (2.697) d=10722058 e=143 | 1.186 (1.173) d=162941 e=12.9 | 1.388 (1.336) e=0 | 2.354 (2.294) e=13.2 | 0.51 | 0.87 | 1.17 | 1.98 |

### accumulators

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|
| n=128 N=256 kb2 c64 B=256 K=2 uniform | 0.012 (0.012) | 3.107 (3.096) d=6821190 e=1.02e+03 | 1.173 (1.171) d=81685 e=7.8 | 1.355 (1.347) e=0 w=1.07 | 2.165 (2.151) e=7.8 w=1.08 | 0.44 | 0.70 | 1.15 | 1.85 |

### concentrated

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|
| n=128 N=256 box c64 B=256 K=1 concentrated | 0.012 (0.012) | 0.044 (0.043) d=142834 e=10.6 | 0.304 (0.303) d=183 e=2.3 | 0.347 (0.343) e=0 | 0.629 (0.610) e=0 | 7.92 | 14.32 | 1.14 | 2.07 |
| n=128 N=256 box c128 B=256 K=1 concentrated | 0.027 (0.027) | 0.093 (0.092) d=117237 e=7.47 | 1.288 (1.287) d=1659 e=2.84 | 3.996 (3.960) e=0 | 2.124 (2.021) e=0 w=1.06 | 43.08 | 22.90 | 3.10 | 1.65 |
| n=128 N=256 kb2 c64 B=256 K=1 concentrated | 0.012 (0.012) w=1.05 | 1.999 (1.996) d=557872 e=150 | 0.996 (0.993) d=41987 e=4.65 | 1.512 (1.509) e=0 | 2.138 (2.068) e=4.65 | 0.76 | 1.07 | 1.52 | 2.15 |
| n=128 N=256 kb2 c128 B=256 K=1 concentrated | 0.027 (0.027) | 7.126 (7.087) d=570572 e=63.2 w=1.19 | 11.566 (11.563) d=5167 e=5 | 23.103 (22.899) e=0 | 15.077 (14.286) e=5 w=1.07 | 3.24 | 2.12 | 2.00 | 1.30 |

### large

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|
| n=256 N=512 kb2 c128 B=4096 K=1 uniform | 0.019 (0.019) | 7.553 (7.526) d=65447555 e=43.4 | 15.405 (15.400) d=1762 e=10.4 | 24.789 (24.783) e=0 | 21.730 (21.727) e=10.4 | 3.28 | 2.88 | 1.61 | 1.41 |
| n=256 N=512 kb2 c64 B=4096 K=1 uniform | 0.008 (0.008) | 5.530 (5.522) d=70147922 e=3.22e+03 | 1.822 (1.820) d=8974 e=13.2 | 1.427 (1.393) e=0 | 2.052 (2.006) e=13.2 | 0.26 | 0.37 | 0.78 | 1.13 |

### prepare

Prepared-slice stage alone: median ns per (element x image x shift), best in brackets.

| case | ns | status |
|---|---|---|
| n=128 N=256 kb2 c64 B=256 K=1 uniform | 0.0193 (0.0189) | ok |
| n=128 N=256 kb2 c64 B=256 K=1 uniform I=1 T=16 | 0.0093 (0.0093) | ok |
| n=128 N=256 kb2 c64 B=256 K=1 uniform I=4 T=16 | 0.0090 (0.0090) | ok |
| n=128 N=256 kb2 c128 B=256 K=1 uniform | 0.1479 (0.1479) | ok |
| n=128 N=256 kb2 c128 B=256 K=1 uniform I=1 T=16 | 0.1353 (0.1348) | ok |
| n=128 N=256 kb2 c128 B=256 K=1 uniform I=4 T=16 | 0.1344 (0.1342) | ok |

d = voxels whose bits differ between two runs (absent: 0); e = max error units against S3 (absent for S0); w = worst / best of the timed rounds, when over 1.05; r = timed rounds when fewer than 5.

## nvidia-smi before the sweep

```

==============NVSMI LOG==============

Timestamp                                              : Tue Dec 15 21:53:25 2026
Driver Version                                         : 595.99.02
CUDA Version                                           : 13.2

Attached GPUs                                          : 1
GPU 00000000:73:00.0
    Temperature
        GPU Current Temp                               : 30 C
        GPU T.Limit Temp                               : 62 C
        GPU Shutdown T.Limit Temp                      : N/A
        GPU Slowdown T.Limit Temp                      : N/A
        GPU Max Operating T.Limit Temp                 : 0 C
        GPU Target Temperature                         : N/A
        Memory Current Temp                            : N/A
        Memory Max Operating T.Limit Temp              : N/A
    GPU Power Readings
        Average Power Draw                             : 45.27 W
        Instantaneous Power Draw                       : 43.10 W
        Current Power Limit                            : 200.00 W
        Requested Power Limit                          : 200.00 W
        Default Power Limit                            : 200.00 W
        Min Power Limit                                : 150.00 W
        Max Power Limit                                : 200.00 W
    Power Samples
        Duration                                       : 2.36 sec
        Number of Samples                              : 119
        Max                                            : 49.23 W
        Min                                            : 37.36 W
        Avg                                            : 43.36 W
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
        Memory                                         : 14001 MHz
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

Timestamp                                              : Tue Dec 15 21:57:00 2026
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
        SW Power Capping                               : 189389552851 us
        Sync Boost                                     : 0 us
        SW Thermal Slowdown                            : 0 us
        HW Thermal Slowdown                            : 0 us
        HW Power Braking                               : 0 us
    Sparse Operation Mode                              : N/A
    Temperature
        GPU Current Temp                               : 49 C
        GPU T.Limit Temp                               : 43 C
        GPU Shutdown T.Limit Temp                      : N/A
        GPU Slowdown T.Limit Temp                      : N/A
        GPU Max Operating T.Limit Temp                 : 0 C
        GPU Target Temperature                         : N/A
        Memory Current Temp                            : N/A
        Memory Max Operating T.Limit Temp              : N/A
    Clocks
        Graphics                                       : 2805 MHz
        SM                                             : 2805 MHz
        Memory                                         : 13365 MHz
        Video                                          : 2362 MHz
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
group,n,N,window,type,B,K,orientations,I,T,variant,status,samples,taps,rounds,best_ms,median_ms,worst_ms,best_ns_per_sample,median_ns_per_sample,median_ns_per_tap,differing_voxels,max_error_units,error_reference,peak_device_mb
base,128,256,kb2,c64,256,1,uniform,1,1,S0,"ok",3312195,4,5,0.04096,0.04096,0.04096,0.0123664,0.0123664,0.000193225,-1,,,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S1,"ok",3312195,4,5,9.26208,9.27642,9.29075,2.79636,2.80069,0.0437607,1266038,1.02e+03,S3,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S2,"ok",3312195,4,5,3.8769,3.88918,3.89738,1.17049,1.1742,0.0183469,44460,7.8,S3,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S3,"ok",3312195,4,5,4.49536,4.53427,4.54554,1.35721,1.36896,0.02139,0,0,S3,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S3c,"ok",3312195,4,5,7.6759,7.74554,7.77114,2.31747,2.33849,0.0365389,0,7.8,S3,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S3/8^3/128,"ok",3312195,4,5,5.48966,5.52653,5.54701,1.65741,1.66854,0.0260709,0,0,S3,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S3/16^3/256,"ok",3312195,4,5,13.2495,13.3335,13.4339,4.00023,4.02558,0.0628997,0,0,S3,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S3c/8^3/256,"ok",3312195,4,5,7.91757,7.95443,7.9616,2.39043,2.40156,0.0375244,0,7.8,S3,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S3c/16^3/256,"ok",3312195,4,5,12.3679,12.4047,12.4088,3.73404,3.74517,0.0585183,0,7.8,S3,121.15
window,128,256,box,c64,256,1,uniform,1,1,S0,"ok",3312195,1,5,0.038912,0.04096,0.04096,0.0117481,0.0123664,0.0123664,-1,,,121.15
window,128,256,box,c64,256,1,uniform,1,1,S1,"ok",3312195,1,5,0.468992,0.468992,0.475136,0.141596,0.141596,0.141596,4118,3.91,S3,121.15
window,128,256,box,c64,256,1,uniform,1,1,S2,"ok",3312195,1,5,0.985088,0.989184,0.99328,0.297412,0.298649,0.298649,23,1.16,S3,121.15
window,128,256,box,c64,256,1,uniform,1,1,S3,"ok",3312195,1,5,0.923648,0.923648,0.925696,0.278863,0.278863,0.278863,0,0,S3,121.15
window,128,256,box,c64,256,1,uniform,1,1,S3c,"ok",3312195,1,5,1.67526,1.68755,1.72237,0.505787,0.509497,0.509497,0,0,S3,121.15
window,128,256,linear,c64,256,1,uniform,1,1,S0,"ok",3312195,2,5,0.04096,0.04096,0.04096,0.0123664,0.0123664,0.0015458,-1,,,121.15
window,128,256,linear,c64,256,1,uniform,1,1,S1,"ok",3312195,2,5,1.39059,1.39674,1.39878,0.41984,0.421695,0.0527119,179322,1.64,S3,121.15
window,128,256,linear,c64,256,1,uniform,1,1,S2,"ok",3312195,2,5,1.87392,1.88006,1.88413,0.565764,0.567619,0.0709523,7477,1.6,S3,121.15
window,128,256,linear,c64,256,1,uniform,1,1,S3,"ok",3312195,2,5,1.49709,1.49914,1.50323,0.451993,0.452611,0.0565764,0,0,S3,121.15
window,128,256,linear,c64,256,1,uniform,1,1,S3c,"ok",3312195,2,5,2.27533,2.28762,2.29581,0.686955,0.690665,0.0863331,0,1.6,S3,121.15
window,128,256,kb1.5,c64,256,1,uniform,1,1,S0,"ok",3312195,3,5,0.04096,0.04096,0.04096,0.0123664,0.0123664,0.000458016,-1,,,121.15
window,128,256,kb1.5,c64,256,1,uniform,1,1,S1,"ok",3312195,3,5,4.33869,4.34893,4.35302,1.30991,1.313,0.0486298,590934,1.18e+05,S3,121.15
window,128,256,kb1.5,c64,256,1,uniform,1,1,S2,"ok",3312195,3,5,2.58973,2.59075,2.5928,0.781877,0.782186,0.0289698,25327,1.81,S3,121.15
window,128,256,kb1.5,c64,256,1,uniform,1,1,S3,"ok",3312195,3,5,2.87235,2.87437,2.88768,0.867205,0.867814,0.0321412,0,0,S3,121.15
window,128,256,kb1.5,c64,256,1,uniform,1,1,S3c,"ok",3312195,3,5,4.67866,4.72576,4.78106,1.41255,1.42678,0.0528436,0,1.81,S3,121.15
type,128,256,kb2,c128,256,1,uniform,1,1,S0,"ok",3312195,4,5,0.090112,0.090112,0.09216,0.0272061,0.0272061,0.000425096,-1,,,242.31
type,128,256,kb2,c128,256,1,uniform,1,1,S1,"ok",3312195,4,5,24.065,25.2088,28.076,7.26558,7.61091,0.118921,3035763,126,S3,242.31
type,128,256,kb2,c128,256,1,uniform,1,1,S2,"ok",3312195,4,5,53.6033,53.6576,53.929,16.1836,16.2,0.253125,13694,2.75,S3,242.31
type,128,256,kb2,c128,256,1,uniform,1,1,S3,"ok",3312195,4,5,83.2184,83.3464,83.7427,25.1249,25.1635,0.39318,0,0,S3,242.31
type,128,256,kb2,c128,256,1,uniform,1,1,S3c,"ok",3312195,4,5,73.3092,73.5283,74.111,22.1331,22.1993,0.346864,0,2.75,S3,242.31
size,256,512,kb2,c64,256,1,uniform,1,1,S0,"ok",13201095,4,5,0.13312,0.135168,0.135168,0.010084,0.0102392,0.000159987,-1,,,867.78
size,256,512,kb2,c64,256,1,uniform,1,1,S1,"ok",13201095,4,5,69.0196,69.0237,69.1364,5.22833,5.22864,0.0816975,4614790,inf,S3,867.78
size,256,512,kb2,c64,256,1,uniform,1,1,S2,"ok",13201095,4,5,23.3236,23.3359,23.382,1.7668,1.76773,0.0276207,2639,7.8,S3,867.78
size,256,512,kb2,c64,256,1,uniform,1,1,S3,"ok",13201095,4,5,19.0515,19.2092,19.7069,1.44318,1.45512,0.0227363,0,0,S3,867.78
size,256,512,kb2,c64,256,1,uniform,1,1,S3c,"ok",13201095,4,5,27.732,27.8774,28.7611,2.10073,2.11175,0.0329961,0,7.8,S3,867.78
size,256,256,kb2,c64,256,1,uniform,1,1,S0,"ok",13201095,4,5,0.131072,0.131072,0.135168,0.00992887,0.00992887,0.000155139,-1,,,193.53
size,256,256,kb2,c64,256,1,uniform,1,1,S1,"ok",13201095,4,5,29.9633,30.0186,30.1824,2.26976,2.27394,0.0355304,3765407,540,S3,193.53
size,256,256,kb2,c64,256,1,uniform,1,1,S2,"ok",13201095,4,5,9.0921,9.12691,9.24163,0.688738,0.691375,0.0108027,49791,6.37,S3,193.53
size,256,256,kb2,c64,256,1,uniform,1,1,S3,"ok",13201095,4,5,12.5184,12.6423,14.3104,0.948285,0.957671,0.0149636,0,0,S3,193.53
size,256,256,kb2,c64,256,1,uniform,1,1,S3c,"ok",13201095,4,5,20.2516,20.3991,22.2925,1.53409,1.54526,0.0241447,0,6.37,S3,193.53
size,128,255,kb2,c64,256,1,uniform,1,1,S0,"ok",3312195,4,5,0.04096,0.04096,0.04096,0.0123664,0.0123664,0.000193225,-1,,,119.66
size,128,255,kb2,c64,256,1,uniform,1,1,S1,"ok",3312195,4,5,9.14125,9.17402,9.1945,2.75988,2.76977,0.0432776,1966443,1.77e+03,S3,119.66
size,128,255,kb2,c64,256,1,uniform,1,1,S2,"ok",3312195,4,5,4.09398,4.11139,4.11549,1.23603,1.24129,0.0193951,44318,1.62,S3,119.66
size,128,255,kb2,c64,256,1,uniform,1,1,S3,"ok",3312195,4,5,4.46976,4.49229,4.50253,1.34949,1.35629,0.021192,0,0,S3,119.66
size,128,255,kb2,c64,256,1,uniform,1,1,S3c,"ok",3312195,4,5,7.31341,7.33901,7.44346,2.20802,2.21575,0.0346211,0,1.62,S3,119.66
batch,128,256,kb2,c64,1,1,uniform,1,1,S0,"ok",12989,4,5,0.022528,0.022528,0.022528,1.73439,1.73439,0.0270999,-1,,,96.853
batch,128,256,kb2,c64,1,1,uniform,1,1,S1,"ok",12989,4,5,1.45203,1.45408,1.46227,111.789,111.947,1.74917,4437,98.6,S3,96.853
batch,128,256,kb2,c64,1,1,uniform,1,1,S2,"ok",12989,4,5,0.047104,0.047104,0.049152,3.62645,3.62645,0.0566633,0,0,S3,96.853
batch,128,256,kb2,c64,1,1,uniform,1,1,S3,"ok",12989,4,5,0.565248,0.569344,0.571392,43.5174,43.8328,0.684887,0,0,S3,96.853
batch,128,256,kb2,c64,1,1,uniform,1,1,S3c,"ok",12989,4,5,0.684032,0.68608,0.68608,52.6624,52.8201,0.825314,0,0,S3,96.853
batch,128,256,kb2,c64,16,1,uniform,1,1,S0,"ok",194835,4,5,0.024576,0.024576,0.024576,0.126138,0.126138,0.0019709,-1,,,98.283
batch,128,256,kb2,c64,16,1,uniform,1,1,S1,"ok",194835,4,5,1.9927,1.9968,2.00096,10.2276,10.2487,0.160135,50640,149,S3,98.283
batch,128,256,kb2,c64,16,1,uniform,1,1,S2,"ok",194835,4,5,0.270336,0.272416,0.27648,1.38751,1.39819,0.0218467,843,0.742,S3,98.283
batch,128,256,kb2,c64,16,1,uniform,1,1,S3,"ok",194835,4,5,0.669696,0.671744,0.673792,3.43725,3.44776,0.0538712,0,0,S3,98.283
batch,128,256,kb2,c64,16,1,uniform,1,1,S3c,"ok",194835,4,5,0.970752,0.976896,0.985088,4.98243,5.01397,0.0783432,0,0.742,S3,98.283
batch,128,256,kb2,c64,4096,1,uniform,1,1,S0,"ok",53189955,4,5,0.45056,0.452608,0.452608,0.00847077,0.00850928,0.000132957,-1,,,650.43
batch,128,256,kb2,c64,4096,1,uniform,1,1,S1,"ok",53189955,4,5,143.437,143.666,144.165,2.69669,2.701,0.0422032,10722058,143,S3,650.43
batch,128,256,kb2,c64,4096,1,uniform,1,1,S2,"ok",53189955,4,5,62.4087,63.106,63.5914,1.17332,1.18643,0.0185379,162941,12.9,S3,650.43
batch,128,256,kb2,c64,4096,1,uniform,1,1,S3,"ok",53189955,4,5,71.0451,73.8243,74.1212,1.33569,1.38794,0.0216865,0,0,S3,650.43
batch,128,256,kb2,c64,4096,1,uniform,1,1,S3c,"ok",53189955,4,5,122.017,125.225,126.001,2.29398,2.3543,0.0367859,0,13.2,S3,650.43
accumulators,128,256,kb2,c64,256,2,uniform,1,1,S0,"ok",6637379,4,5,0.079872,0.08192,0.08192,0.0120337,0.0123422,0.000192847,-1,,,242.3
accumulators,128,256,kb2,c64,256,2,uniform,1,1,S1,"ok",6637379,4,5,20.5466,20.6244,20.7544,3.09558,3.10731,0.0485517,6821190,1.02e+03,S3,242.3
accumulators,128,256,kb2,c64,256,2,uniform,1,1,S2,"ok",6637379,4,5,7.77014,7.78653,7.82134,1.17066,1.17313,0.0183302,81685,7.8,S3,242.3
accumulators,128,256,kb2,c64,256,2,uniform,1,1,S3,"ok",6637379,4,5,8.9385,8.99072,9.53142,1.34669,1.35456,0.021165,0,0,S3,242.3
accumulators,128,256,kb2,c64,256,2,uniform,1,1,S3c,"ok",6637379,4,5,14.2766,14.3729,15.4378,2.15094,2.16544,0.033835,0,7.8,S3,242.3
concentrated,128,256,box,c64,256,1,concentrated,1,1,S0,"ok",3312195,1,5,0.04096,0.04096,0.04096,0.0123664,0.0123664,0.0123664,-1,,,121.15
concentrated,128,256,box,c64,256,1,concentrated,1,1,S1,"ok",3312195,1,5,0.14336,0.145408,0.145408,0.0432825,0.0439008,0.0439008,142834,10.6,S3,121.15
concentrated,128,256,box,c64,256,1,concentrated,1,1,S2,"ok",3312195,1,5,1.00352,1.00557,1.00966,0.302977,0.303596,0.303596,183,2.3,S3,121.15
concentrated,128,256,box,c64,256,1,concentrated,1,1,S3,"ok",3312195,1,5,1.13459,1.15098,1.15917,0.34255,0.347496,0.347496,0,0,S3,121.15
concentrated,128,256,box,c64,256,1,concentrated,1,1,S3c,"ok",3312195,1,5,2.02138,2.08282,2.09306,0.610283,0.628833,0.628833,0,0,S3,121.15
concentrated,128,256,box,c128,256,1,concentrated,1,1,S0,"ok",3312195,1,5,0.090112,0.090112,0.090112,0.0272061,0.0272061,0.0272061,-1,,,242.29
concentrated,128,256,box,c128,256,1,concentrated,1,1,S1,"ok",3312195,1,5,0.305152,0.3072,0.309248,0.0921298,0.0927482,0.0927482,117237,7.47,S3,242.29
concentrated,128,256,box,c128,256,1,concentrated,1,1,S2,"ok",3312195,1,5,4.26291,4.26496,4.28134,1.28704,1.28765,1.28765,1659,2.84,S3,242.29
concentrated,128,256,box,c128,256,1,concentrated,1,1,S3,"ok",3312195,1,5,13.1174,13.2352,13.3345,3.96035,3.9959,3.9959,0,0,S3,242.29
concentrated,128,256,box,c128,256,1,concentrated,1,1,S3c,"ok",3312195,1,5,6.69389,7.03386,7.12704,2.02098,2.12362,2.12362,0,0,S3,242.29
concentrated,128,256,kb2,c64,256,1,concentrated,1,1,S0,"ok",3312195,4,5,0.038912,0.038912,0.04096,0.0117481,0.0117481,0.000183564,-1,,,121.15
concentrated,128,256,kb2,c64,256,1,concentrated,1,1,S1,"ok",3312195,4,5,6.61094,6.62118,6.7799,1.99594,1.99903,0.0312349,557872,150,S3,121.15
concentrated,128,256,kb2,c64,256,1,concentrated,1,1,S2,"ok",3312195,4,5,3.28912,3.29834,3.30755,0.993033,0.995816,0.0155596,41987,4.65,S3,121.15
concentrated,128,256,kb2,c64,256,1,concentrated,1,1,S3,"ok",3312195,4,5,4.99712,5.00941,5.06061,1.5087,1.51241,0.0236315,0,0,S3,121.15
concentrated,128,256,kb2,c64,256,1,concentrated,1,1,S3c,"ok",3312195,4,5,6.84954,7.08301,7.12397,2.06797,2.13846,0.0334135,0,4.65,S3,121.15
concentrated,128,256,kb2,c128,256,1,concentrated,1,1,S0,"ok",3312195,4,5,0.090112,0.090112,0.09216,0.0272061,0.0272061,0.000425096,-1,,,242.31
concentrated,128,256,kb2,c128,256,1,concentrated,1,1,S1,"ok",3312195,4,5,23.4732,23.6042,27.9419,7.08689,7.12646,0.111351,570572,63.2,S3,242.31
concentrated,128,256,kb2,c128,256,1,concentrated,1,1,S2,"ok",3312195,4,5,38.2976,38.3078,38.5085,11.5626,11.5657,0.180714,5167,5,S3,242.31
concentrated,128,256,kb2,c128,256,1,concentrated,1,1,S3,"ok",3312195,4,5,75.8456,76.5204,77.3243,22.8989,23.1026,0.360979,0,0,S3,242.31
concentrated,128,256,kb2,c128,256,1,concentrated,1,1,S3c,"ok",3312195,4,5,47.319,49.9374,50.5457,14.2863,15.0768,0.235576,0,5,S3,242.31
large,256,512,kb2,c128,4096,1,uniform,1,1,S0,"ok",211994055,4,5,3.95162,3.97107,3.97107,0.0186402,0.018732,0.000292687,-1,,,5160.8
large,256,512,kb2,c128,4096,1,uniform,1,1,S1,"ok",211994055,4,5,1595.52,1601.23,1602.63,7.52625,7.55319,0.118019,65447555,43.4,S3,5160.8
large,256,512,kb2,c128,4096,1,uniform,1,1,S2,"ok",211994055,4,5,3264.74,3265.71,3274.8,15.4001,15.4047,0.240699,1762,10.4,S3,5160.8
large,256,512,kb2,c128,4096,1,uniform,1,1,S3,"ok",211994055,4,5,5253.87,5255.1,5268.1,24.7831,24.7889,0.387327,0,0,S3,5160.8
large,256,512,kb2,c128,4096,1,uniform,1,1,S3c,"ok",211994055,4,5,4606.04,4606.74,4609.04,21.7272,21.7305,0.339539,0,10.4,S3,5160.8
large,256,512,kb2,c64,4096,1,uniform,1,1,S0,"ok",211994055,4,5,1.68448,1.68656,1.69069,0.00794588,0.00795569,0.000124308,-1,,,2580.4
large,256,512,kb2,c64,4096,1,uniform,1,1,S1,"ok",211994055,4,5,1170.57,1172.38,1173.39,5.52172,5.53027,0.0864105,70147922,3.22e+03,S3,2580.4
large,256,512,kb2,c64,4096,1,uniform,1,1,S2,"ok",211994055,4,5,385.892,386.339,387.7,1.8203,1.8224,0.0284751,8974,13.2,S3,2580.4
large,256,512,kb2,c64,4096,1,uniform,1,1,S3,"ok",211994055,4,5,295.298,302.542,303.45,1.39295,1.42712,0.0222988,0,0,S3,2580.4
large,256,512,kb2,c64,4096,1,uniform,1,1,S3c,"ok",211994055,4,5,425.276,434.943,435.297,2.00608,2.05168,0.0320574,0,13.2,S3,2580.4
prepare,128,256,kb2,c64,256,1,uniform,1,1,P,"ok",2129920,4,5,0.040192,0.041024,0.043392,0.0188702,0.0192608,0.0192608,-1,,,40.659
prepare,128,256,kb2,c64,256,1,uniform,1,16,P,"ok",34078720,4,5,0.315424,0.31648,0.318208,0.00925575,0.00928673,0.00928673,-1,,,40.703
prepare,128,256,kb2,c64,256,1,uniform,4,16,P,"ok",136314880,4,5,1.22694,1.22947,1.2336,0.00900081,0.00901935,0.00901935,-1,,,89.594
prepare,128,256,kb2,c128,256,1,uniform,1,1,P,"ok",2129920,4,5,0.314944,0.315104,0.317888,0.147867,0.147942,0.147942,-1,,,81.317
prepare,128,256,kb2,c128,256,1,uniform,1,16,P,"ok",34078720,4,5,4.59424,4.60922,4.63254,0.134813,0.135252,0.135252,-1,,,81.405
prepare,128,256,kb2,c128,256,1,uniform,4,16,P,"ok",136314880,4,5,18.2959,18.3268,18.3319,0.134218,0.134445,0.134445,-1,,,179.19
```
