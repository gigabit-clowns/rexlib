# A8 insertion spike: NVIDIA RTX A500 Laptop GPU, 2026-12-15

## Machine

```
name=NVIDIA RTX A500 Laptop GPU
compute_capability=8.6
multiprocessors=16
memory_mib=3904
l2_kib=1024
shared_per_block_optin_kib=99
pci_bus_id=0000:03:00.0
driver_api=12020
runtime=12090
driver=535.309.01
power_limit=[N/A]
toolkit=Cuda compilation tools, release 12.9, V12.9.86 Build cuda_12.9.r12.9/compiler.36037853_0 
host_compiler=g++-12 (Debian 12.2.0-14+deb12u1) 12.2.0
cmake=cmake version 3.25.1
architectures=native
commit=de7f1645a (with local changes)
host=Linux 6.1.0-58-amd64 x86_64
```

## Check

Every variant against the CPU reference in double (the contract's literal sum, over the device's own prepared slices). Units: |x - ref| / (eps sum|v|), eps the unit roundoff of the type. Threshold 32 N units (64 n for P). B = 12, K = 2, the fourth transform's weight 0, shell 5's radial weight 0. 'differing': voxels whose bits differ between two runs.

| case | variant | max units | over threshold / populated | differing | result |
|---|---|---|---|---|---|
| n=32 N=64 box c64 B=12 K=2 uniform | P | 26.6 | 0 | - | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S1 | 1.07 | 0 / 9003 | 3 | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S2 | 1.27 | 0 / 9003 | 4 | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S3 | 1.27 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S3c | 1.27 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S3/8^3/128 | 1.27 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S3/16^3/256 | 1.27 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S3c/8^3/256 | 1.27 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c64 B=12 K=2 uniform | S3c/16^3/256 | 1.27 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | P | 215 | 0 | - | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S1 | 1.53 | 0 / 9003 | 3 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S2 | 2.43 | 0 / 9003 | 1 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S3 | 0 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S3c | 0 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S3/8^3/128 | 0 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S3/16^3/256 | 0 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S3c/8^3/256 | 0 | 0 / 9003 | 0 | pass |
| n=32 N=64 box c128 B=12 K=2 uniform | S3c/16^3/256 | 0 | 0 / 9003 | 0 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | P | 26.6 | 0 | - | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S1 | 49.1 | 0 / 51809 | 533 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S2 | 49.1 | 0 / 51809 | 394 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S3 | 49.1 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S3c | 49.1 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S3/8^3/128 | 49.1 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S3/16^3/256 | 49.1 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S3c/8^3/256 | 49.1 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c64 B=12 K=2 uniform | S3c/16^3/256 | 49.1 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | P | 215 | 0 | - | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S1 | 51.5 | 0 / 51809 | 361 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S2 | 51.5 | 0 / 51809 | 269 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S3 | 51.5 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S3c | 51.5 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S3/8^3/128 | 51.5 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S3/16^3/256 | 51.5 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S3c/8^3/256 | 51.5 | 0 / 51809 | 0 | pass |
| n=32 N=64 linear c128 B=12 K=2 uniform | S3c/16^3/256 | 51.5 | 0 / 51809 | 0 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | P | 26.6 | 0 | - | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S1 | 36.2 | 0 / 85787 | 4409 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S2 | 36.2 | 0 / 85787 | 1599 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S3 | 36.2 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S3c | 36.2 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S3/8^3/128 | 36.2 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S3/16^3/256 | 36.2 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S3c/8^3/256 | 36.2 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c64 B=12 K=2 uniform | S3c/16^3/256 | 36.2 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | P | 215 | 0 | - | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S1 | 37.5 | 0 / 85787 | 2710 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S2 | 37.5 | 0 / 85787 | 1608 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S3 | 37.5 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S3c | 37.5 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S3/8^3/128 | 37.5 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S3/16^3/256 | 37.5 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S3c/8^3/256 | 37.5 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb1.5 c128 B=12 K=2 uniform | S3c/16^3/256 | 37.5 | 0 / 85787 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | P | 26.6 | 0 | - | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S1 | 22 | 0 / 110277 | 10198 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S2 | 22 | 0 / 110277 | 3683 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S3 | 22 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S3c | 22 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S3/8^3/128 | 22 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S3/16^3/256 | 22 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S3c/8^3/256 | 22 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 uniform | S3c/16^3/256 | 22 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | P | 215 | 0 | - | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S1 | 30.3 | 0 / 110277 | 9226 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S2 | 30.3 | 0 / 110277 | 3502 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S3 | 30.3 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S3c | 30.3 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S3/8^3/128 | 30.3 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S3/16^3/256 | 30.3 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S3c/8^3/256 | 30.3 | 0 / 110277 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 uniform | S3c/16^3/256 | 30.3 | 0 / 110277 | 0 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | P | 26.6 | 0 | - | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S1 | 43.2 | 0 / 50595 | 385 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S2 | 43.2 | 0 / 50595 | 446 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S3 | 43.2 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S3c | 43.2 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S3/8^3/128 | 43.2 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S3/16^3/256 | 43.2 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S3c/8^3/256 | 43.2 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c64 B=12 K=2 uniform | S3c/16^3/256 | 43.2 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | P | 215 | 0 | - | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S1 | 46.7 | 0 / 50595 | 56 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S2 | 46.7 | 0 / 50595 | 297 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S3 | 46.7 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S3c | 46.7 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S3/8^3/128 | 46.7 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S3/16^3/256 | 46.7 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S3c/8^3/256 | 46.7 | 0 / 50595 | 0 | pass |
| n=32 N=63 linear c128 B=12 K=2 uniform | S3c/16^3/256 | 46.7 | 0 / 50595 | 0 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | P | 26.6 | 0 | - | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S1 | 21.3 | 0 / 105863 | 10076 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S2 | 21.3 | 0 / 105863 | 3367 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S3 | 21.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S3c | 21.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S3/8^3/128 | 21.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S3/16^3/256 | 21.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S3c/8^3/256 | 21.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c64 B=12 K=2 uniform | S3c/16^3/256 | 21.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | P | 215 | 0 | - | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S1 | 24.2 | 0 / 105863 | 1361 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S2 | 25.7 | 0 / 105863 | 2799 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S3 | 25.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S3c | 25.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S3/8^3/128 | 25.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S3/16^3/256 | 25.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S3c/8^3/256 | 25.3 | 0 / 105863 | 0 | pass |
| n=32 N=63 kb2 c128 B=12 K=2 uniform | S3c/16^3/256 | 25.3 | 0 / 105863 | 0 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | P | 28.2 | 0 | - | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S1 | 33.8 | 0 / 98321 | 8235 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S2 | 33.8 | 0 / 98321 | 3498 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S3 | 33.8 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S3c | 33.8 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S3/8^3/128 | 33.8 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S3/16^3/256 | 33.8 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S3c/8^3/256 | 33.8 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c64 B=12 K=2 uniform | S3c/16^3/256 | 33.8 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | P | 222 | 0 | - | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S1 | 28.2 | 0 / 98321 | 8681 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S2 | 28.2 | 0 / 98321 | 3312 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S3 | 28.2 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S3c | 28.2 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S3/8^3/128 | 28.2 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S3/16^3/256 | 28.2 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S3c/8^3/256 | 28.2 | 0 / 98321 | 0 | pass |
| n=31 N=62 kb2 c128 B=12 K=2 uniform | S3c/16^3/256 | 28.2 | 0 / 98321 | 0 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | P | 26.6 | 0 | - | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S1 | 3.41 | 0 / 22435 | 15585 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S2 | 3.41 | 0 / 22435 | 3840 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S3 | 3.41 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S3c | 3.41 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S3/8^3/128 | 3.41 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S3/16^3/256 | 3.41 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S3c/8^3/256 | 3.41 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c64 B=12 K=2 uniform | S3c/16^3/256 | 3.41 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | P | 215 | 0 | - | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S1 | 5.34 | 0 / 22435 | 9236 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S2 | 5.51 | 0 / 22435 | 4407 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S3 | 5.51 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S3c | 5.51 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S3/8^3/128 | 5.51 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S3/16^3/256 | 5.51 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S3c/8^3/256 | 5.51 | 0 / 22435 | 0 | pass |
| n=32 N=32 kb2 c128 B=12 K=2 uniform | S3c/16^3/256 | 5.51 | 0 / 22435 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | P | 16 | 0 | - | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S1 | 8.68 | 0 / 23811 | 28331 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S2 | 8.68 | 0 / 23811 | 13620 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S3 | 8.68 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S3c | 8.68 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S3/8^3/128 | 8.68 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S3/16^3/256 | 8.68 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S3c/8^3/256 | 8.68 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c64 B=12 K=2 concentrated | S3c/16^3/256 | 8.68 | 0 / 23811 | 0 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 concentrated | P | 240 | 0 | - | pass |
| n=32 N=64 kb2 c128 B=12 K=2 concentrated | S1 | 7.2 | 0 / 23811 | 22026 | pass |
| n=32 N=64 kb2 c128 B=12 K=2 concentrated | S2 | 7.15 | 0 / 23811 | 16820 | pass |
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

GPU warm-up: 20 s, 176 pairs of runs of the quick base case (n=128 N=256 kb2 c64 B=64 K=1 uniform); S1 went from 91.28 to 90.73 ms, S3 from 36.13 to 21.41 ms.

Sweep time after it: 7.3 min. Each case runs every variant once untimed, then 5 interleaved rounds (each round starts one variant later), at least 3 for runs over 20 s.

### base

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/8^3/128 | S3/16^3/256 | S3c/8^3/256 | S3c/16^3/256 | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| n=128 N=256 kb2 c64 B=256 K=1 uniform | 0.073 (0.072) | 122.456 (122.351) d=2607422 e=1.51 | 32.240 (31.327) d=82 e=7.8 w=1.06 | 27.569 (19.474) e=0 w=1.54 | 30.576 (24.910) e=7.8 w=1.24 | 26.547 (19.814) e=0 w=1.37 | 139.916 (135.581) e=0 | 38.149 (37.766) e=7.8 | 38.155 (33.312) e=7.8 w=1.15 | 0.23 | 0.25 | 0.86 | 0.95 |

### window

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|
| n=128 N=256 box c64 B=256 K=1 uniform | 0.074 (0.072) | 2.242 (2.218) d=1573 e=3.91 | 7.854 (7.835) e=0 | 4.339 (3.193) e=0 w=1.38 | 12.651 (12.629) e=0 | 1.94 | 5.64 | 0.55 | 1.61 |
| n=128 N=256 linear c64 B=256 K=1 uniform | 0.075 (0.073) | 14.507 (14.249) d=141529 e=1.6 | 14.609 (14.522) d=5 e=1.6 | 8.568 (5.843) e=0 w=1.56 | 14.074 (14.062) e=1.6 | 0.59 | 0.97 | 0.59 | 0.96 |
| n=128 N=256 kb1.5 c64 B=256 K=1 uniform | 0.083 (0.072) w=1.27 | 51.443 (50.171) d=1171898 e=1.81 | 22.742 (22.631) d=24 e=1.81 w=1.09 | 16.335 (11.623) e=0 w=1.43 | 19.100 (16.259) e=1.81 w=1.24 | 0.32 | 0.37 | 0.72 | 0.84 |

### type

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|
| n=128 N=256 kb2 c128 B=256 K=1 uniform | 0.184 (0.171) w=1.09 | 124.524 (123.922) d=3275267 e=1.47 | 153.441 (149.062) d=89 e=2.75 | 215.816 (214.551) e=0 | 197.326 (195.871) e=2.75 | 1.73 | 1.58 | 1.41 | 1.29 |

### size

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|
| n=256 N=512 kb2 c64 B=256 K=1 uniform | 0.071 (0.068) w=1.07 | 135.939 (135.766) d=7805025 e=1.46 | 35.771 (33.969) d=8 e=7.8 w=1.06 | 23.947 (22.946) e=0 w=1.05 | 29.007 (27.589) e=7.8 w=1.17 | 0.18 | 0.21 | 0.67 | 0.81 |
| n=256 N=256 kb2 c64 B=256 K=1 uniform | 0.069 (0.068) | 111.076 (110.854) d=4904760 e=3.87 | 14.121 (12.254) d=531 e=6.37 w=1.21 | 16.754 (14.795) e=0 w=1.16 | 15.585 (14.840) e=6.37 w=1.11 | 0.15 | 0.14 | 1.19 | 1.10 |
| n=128 N=255 kb2 c64 B=256 K=1 uniform | 0.076 (0.073) w=1.06 | 125.066 (124.673) d=2275676 e=1.78 | 33.819 (31.755) d=179 e=1.62 w=1.11 | 26.870 (21.300) e=0 w=1.40 | 26.398 (23.834) e=1.62 w=1.30 | 0.21 | 0.21 | 0.79 | 0.78 |

### batch

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|
| n=128 N=256 kb2 c64 B=1 K=1 uniform | 2.129 (1.971) w=1.24 | 144.664 (126.611) d=5028 e=1.03 w=1.34 | 19.788 (18.763) e=0 w=1.09 | 355.314 (342.542) e=0 w=1.08 | 476.642 (474.218) e=0 | 2.46 | 3.29 | 17.96 | 24.09 |
| n=128 N=256 kb2 c64 B=16 K=1 uniform | 0.189 (0.152) w=1.28 | 61.649 (59.216) d=137111 e=1.42 | 32.118 (31.329) e=0.742 w=1.05 | 47.265 (33.863) e=0 w=1.44 | 49.583 (47.254) e=0.742 w=1.07 | 0.77 | 0.80 | 1.47 | 1.54 |
| n=128 N=256 kb2 c64 B=4096 K=1 uniform | 0.070 (0.069) | 128.027 (127.904) d=7944038 e=1.32 | 34.641 (34.554) d=865 e=13.2 | 22.475 (22.130) e=0 | 28.710 (27.976) e=13.2 | 0.18 | 0.22 | 0.65 | 0.83 |

### accumulators

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|
| n=128 N=256 kb2 c64 B=256 K=2 uniform | 0.073 (0.071) w=1.13 | 125.484 (125.036) d=5896186 e=1.95 | 35.355 (32.548) d=485 e=7.8 w=1.14 | 23.805 (20.596) e=0 w=1.26 | 29.505 (26.589) e=7.8 w=1.24 | 0.19 | 0.24 | 0.67 | 0.83 |

### concentrated

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | S0 | S1 | S2 | S3 | S3c | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|
| n=128 N=256 box c64 B=256 K=1 concentrated | 0.074 (0.072) | 1.812 (1.802) d=57930 e=5.26 | 8.231 (8.188) e=0 | 4.836 (3.580) e=0 w=1.36 | 10.885 (10.844) e=0 | 2.67 | 6.01 | 0.59 | 1.32 |
| n=128 N=256 box c128 B=256 K=1 concentrated | 0.242 (0.173) w=1.45 | 1.872 (1.838) d=53671 e=6.01 | 18.935 (17.537) e=0 w=1.09 | 39.216 (35.020) e=0 w=1.14 | 20.917 (20.242) e=0 w=1.12 | 20.95 | 11.17 | 2.07 | 1.10 |
| n=128 N=256 kb2 c64 B=256 K=1 concentrated | 0.083 (0.072) w=1.27 | 91.529 (91.168) d=568596 e=4.96 | 41.028 (40.331) d=23 e=4.65 w=1.07 | 22.344 (17.434) e=0 w=1.43 | 19.805 (18.693) e=4.65 w=1.31 | 0.24 | 0.22 | 0.54 | 0.48 |
| n=128 N=256 kb2 c128 B=256 K=1 concentrated | 0.193 (0.171) w=1.20 | 94.936 (91.892) d=612083 e=3.05 | 117.428 (113.917) d=13 e=5 w=1.06 | 189.921 (187.002) e=0 | 117.790 (115.579) e=5 | 2.00 | 1.24 | 1.62 | 1.00 |

### large

Median ns per inserted sample (best in brackets); ratios of medians; differing voxels between two runs; max error in units of eps sum|v| against S3.

| case | all | S0 | S1 | S2 | S3 | S3c | S3/S1 | S3c/S1 | S3/S2 | S3c/S2 |
|---|---|---|---|---|---|---|---|---|---|---|
| n=256 N=512 kb2 c128 B=4096 K=1 uniform | skipped: needs 5224 MiB, 3826 free | | | | | | - | - | - | - |
| n=256 N=512 kb2 c64 B=4096 K=1 uniform | | 0.068 (0.067) | 140.516 (140.464) d=38387876 e=1.32 r=3 | 35.934 (35.894) d=126 e=13.2 | 22.036 (22.030) e=0 | 28.420 (28.154) e=13.2 | 0.16 | 0.20 | 0.61 | 0.79 |

### prepare

Prepared-slice stage alone: median ns per (element x image x shift), best in brackets.

| case | ns | status |
|---|---|---|
| n=128 N=256 kb2 c64 B=256 K=1 uniform | 0.2101 (0.2095) | ok |
| n=128 N=256 kb2 c64 B=256 K=1 uniform I=1 T=16 | 0.0760 (0.0759) | ok |
| n=128 N=256 kb2 c64 B=256 K=1 uniform I=4 T=16 | 0.1015 (0.0806) | ok |
| n=128 N=256 kb2 c128 B=256 K=1 uniform | 1.2192 (1.2192) | ok |
| n=128 N=256 kb2 c128 B=256 K=1 uniform I=1 T=16 | 1.1271 (1.1268) | ok |
| n=128 N=256 kb2 c128 B=256 K=1 uniform I=4 T=16 | 1.1225 (1.1222) | ok |

d = voxels whose bits differ between two runs (absent: 0); e = max error units against S3 (absent for S0); w = worst / best of the timed rounds, when over 1.05; r = timed rounds when fewer than 5.

## nvidia-smi before the sweep

```

==============NVSMI LOG==============

Timestamp                                 : Tue Dec 15 21:35:10 2026
Driver Version                            : 535.309.01
CUDA Version                              : 12.2

Attached GPUs                             : 1
GPU 00000000:03:00.0
    Temperature
        GPU Current Temp                  : 53 C
        GPU T.Limit Temp                  : N/A
        GPU Shutdown Temp                 : 100 C
        GPU Slowdown Temp                 : 97 C
        GPU Max Operating Temp            : 105 C
        GPU Target Temperature            : 85 C
        Memory Current Temp               : N/A
        Memory Max Operating Temp         : N/A
    GPU Power Readings
        Power Draw                        : 14.54 W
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

Timestamp                                 : Tue Dec 15 21:42:47 2026
Driver Version                            : 535.309.01
CUDA Version                              : 12.2

Attached GPUs                             : 1
GPU 00000000:03:00.0
    Performance State                     : P0
    Clocks Event Reasons
        Idle                              : Not Active
        Applications Clocks Setting       : Not Active
        SW Power Cap                      : Not Active
        HW Slowdown                       : Not Active
            HW Thermal Slowdown           : Not Active
            HW Power Brake Slowdown       : Not Active
        Sync Boost                        : Not Active
        SW Thermal Slowdown               : Not Active
        Display Clock Setting             : Not Active
    Sparse Operation Mode                 : N/A
    Temperature
        GPU Current Temp                  : 60 C
        GPU T.Limit Temp                  : N/A
        GPU Shutdown Temp                 : 100 C
        GPU Slowdown Temp                 : 97 C
        GPU Max Operating Temp            : 105 C
        GPU Target Temperature            : 85 C
        Memory Current Temp               : N/A
        Memory Max Operating Temp         : N/A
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

## CSV

```csv
group,n,N,window,type,B,K,orientations,I,T,variant,status,samples,taps,rounds,best_ms,median_ms,worst_ms,best_ns_per_sample,median_ns_per_sample,median_ns_per_tap,differing_voxels,max_error_units,error_reference,peak_device_mb
base,128,256,kb2,c64,256,1,uniform,1,1,S0,"ok",3312195,4,5,0.239616,0.241664,0.242688,0.0723436,0.0729619,0.00114003,-1,,,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S1,"ok",3312195,4,5,405.252,405.599,405.646,122.351,122.456,1.91338,2607422,1.51,S3,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S2,"ok",3312195,4,5,103.761,106.786,109.683,31.3269,32.2402,0.503753,82,7.8,S3,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S3,"ok",3312195,4,5,64.5004,91.3151,99.1068,19.4736,27.5694,0.430771,0,0,S3,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S3c,"ok",3312195,4,5,82.5078,101.275,102.06,24.9103,30.5763,0.477754,0,7.8,S3,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S3/8^3/128,"ok",3312195,4,5,65.6292,87.9288,90.0168,19.8144,26.547,0.414797,0,0,S3,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S3/16^3/256,"ok",3312195,4,5,449.072,463.431,463.545,135.581,139.916,2.18619,0,0,S3,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S3c/8^3/256,"ok",3312195,4,5,125.089,126.359,127.116,37.7661,38.1495,0.596086,0,7.8,S3,121.15
base,128,256,kb2,c64,256,1,uniform,1,1,S3c/16^3/256,"ok",3312195,4,5,110.337,126.378,126.601,33.3123,38.1554,0.596177,0,7.8,S3,121.15
window,128,256,box,c64,256,1,uniform,1,1,S0,"ok",3312195,1,5,0.239616,0.243712,0.24496,0.0723436,0.0735802,0.0735802,-1,,,121.15
window,128,256,box,c64,256,1,uniform,1,1,S1,"ok",3312195,1,5,7.3472,7.42707,7.45267,2.21823,2.24234,2.24234,1573,3.91,S3,121.15
window,128,256,box,c64,256,1,uniform,1,1,S2,"ok",3312195,1,5,25.9502,26.0147,26.0782,7.83475,7.85422,7.85422,0,0,S3,121.15
window,128,256,box,c64,256,1,uniform,1,1,S3,"ok",3312195,1,5,10.5761,14.3718,14.5969,3.19308,4.33907,4.33907,0,0,S3,121.15
window,128,256,box,c64,256,1,uniform,1,1,S3c,"ok",3312195,1,5,41.831,41.9031,41.9164,12.6294,12.6512,12.6512,0,0,S3,121.15
window,128,256,linear,c64,256,1,uniform,1,1,S0,"ok",3312195,2,5,0.24064,0.246784,0.248832,0.0726527,0.0745077,0.00931346,-1,,,121.15
window,128,256,linear,c64,256,1,uniform,1,1,S1,"ok",3312195,2,5,47.1951,48.0502,48.6359,14.2489,14.507,1.81338,141529,1.6,S3,121.15
window,128,256,linear,c64,256,1,uniform,1,1,S2,"ok",3312195,2,5,48.0993,48.3881,50.2876,14.5219,14.6091,1.82613,5,1.6,S3,121.15
window,128,256,linear,c64,256,1,uniform,1,1,S3,"ok",3312195,2,5,19.3526,28.3802,30.1496,5.84282,8.56838,1.07105,0,0,S3,121.15
window,128,256,linear,c64,256,1,uniform,1,1,S3c,"ok",3312195,2,5,46.5756,46.6156,46.6237,14.0619,14.0739,1.75924,0,1.6,S3,121.15
window,128,256,kb1.5,c64,256,1,uniform,1,1,S0,"ok",3312195,3,5,0.239616,0.273408,0.305152,0.0723436,0.0825459,0.00305725,-1,,,121.15
window,128,256,kb1.5,c64,256,1,uniform,1,1,S1,"ok",3312195,3,5,166.175,170.39,172.591,50.1706,51.4431,1.9053,1171898,1.81,S3,121.15
window,128,256,kb1.5,c64,256,1,uniform,1,1,S2,"ok",3312195,3,5,74.9588,75.3265,81.8504,22.6312,22.7422,0.842302,24,1.81,S3,121.15
window,128,256,kb1.5,c64,256,1,uniform,1,1,S3,"ok",3312195,3,5,38.4983,54.1061,55.2417,11.6232,16.3354,0.605016,0,0,S3,121.15
window,128,256,kb1.5,c64,256,1,uniform,1,1,S3c,"ok",3312195,3,5,53.8522,63.2617,66.6153,16.2588,19.0996,0.707394,0,1.81,S3,121.15
type,128,256,kb2,c128,256,1,uniform,1,1,S0,"ok",3312195,4,5,0.566272,0.60928,0.618496,0.170966,0.183951,0.00287423,-1,,,242.31
type,128,256,kb2,c128,256,1,uniform,1,1,S1,"ok",3312195,4,5,410.455,412.448,417.673,123.922,124.524,1.94569,3275267,1.47,S3,242.31
type,128,256,kb2,c128,256,1,uniform,1,1,S2,"ok",3312195,4,5,493.721,508.227,510.535,149.062,153.441,2.39752,89,2.75,S3,242.31
type,128,256,kb2,c128,256,1,uniform,1,1,S3,"ok",3312195,4,5,710.635,714.824,722.055,214.551,215.816,3.37212,0,0,S3,242.31
type,128,256,kb2,c128,256,1,uniform,1,1,S3c,"ok",3312195,4,5,648.762,653.582,664.748,195.871,197.326,3.08322,0,2.75,S3,242.31
size,256,512,kb2,c64,256,1,uniform,1,1,S0,"ok",13201095,4,5,0.892928,0.937984,0.951296,0.0676404,0.0710535,0.00111021,-1,,,867.78
size,256,512,kb2,c64,256,1,uniform,1,1,S1,"ok",13201095,4,5,1792.26,1794.55,1804.71,135.766,135.939,2.12405,7805025,1.46,S3,867.78
size,256,512,kb2,c64,256,1,uniform,1,1,S2,"ok",13201095,4,5,448.428,472.216,474.831,33.969,35.7709,0.558921,8,7.8,S3,867.78
size,256,512,kb2,c64,256,1,uniform,1,1,S3,"ok",13201095,4,5,302.909,316.124,318.482,22.9458,23.9468,0.374169,0,0,S3,867.78
size,256,512,kb2,c64,256,1,uniform,1,1,S3c,"ok",13201095,4,5,364.207,382.918,425.358,27.5892,29.0065,0.453227,0,7.8,S3,867.78
size,256,256,kb2,c64,256,1,uniform,1,1,S0,"ok",13201095,4,5,0.894816,0.910304,0.923648,0.0677835,0.0689567,0.00107745,-1,,,193.53
size,256,256,kb2,c64,256,1,uniform,1,1,S1,"ok",13201095,4,5,1463.4,1466.32,1467.74,110.854,111.076,1.73556,4904760,3.87,S3,193.53
size,256,256,kb2,c64,256,1,uniform,1,1,S2,"ok",13201095,4,5,161.764,186.41,195.5,12.2539,14.1208,0.220637,531,6.37,S3,193.53
size,256,256,kb2,c64,256,1,uniform,1,1,S3,"ok",13201095,4,5,195.317,221.172,226.167,14.7955,16.754,0.261782,0,0,S3,193.53
size,256,256,kb2,c64,256,1,uniform,1,1,S3c,"ok",13201095,4,5,195.907,205.735,217.793,14.8402,15.5847,0.243511,0,6.37,S3,193.53
size,128,255,kb2,c64,256,1,uniform,1,1,S0,"ok",3312195,4,5,0.24064,0.25088,0.256,0.0726527,0.0757443,0.00118351,-1,,,119.66
size,128,255,kb2,c64,256,1,uniform,1,1,S1,"ok",3312195,4,5,412.94,414.243,417.648,124.673,125.066,1.95416,2275676,1.78,S3,119.66
size,128,255,kb2,c64,256,1,uniform,1,1,S2,"ok",3312195,4,5,105.179,112.014,116.387,31.7551,33.8188,0.528418,179,1.62,S3,119.66
size,128,255,kb2,c64,256,1,uniform,1,1,S3,"ok",3312195,4,5,70.5485,88.9979,98.5098,21.2996,26.8698,0.41984,0,0,S3,119.66
size,128,255,kb2,c64,256,1,uniform,1,1,S3c,"ok",3312195,4,5,78.9443,87.4363,102.647,23.8344,26.3983,0.412473,0,1.62,S3,119.66
batch,128,256,kb2,c64,1,1,uniform,1,1,S0,"ok",12989,4,5,0.0256,0.027648,0.031744,1.9709,2.12857,0.0332589,-1,,,96.853
batch,128,256,kb2,c64,1,1,uniform,1,1,S1,"ok",12989,4,5,1.64454,1.87904,2.19853,126.611,144.664,2.26037,5028,1.03,S3,96.853
batch,128,256,kb2,c64,1,1,uniform,1,1,S2,"ok",12989,4,5,0.243712,0.257024,0.26624,18.763,19.7878,0.309185,0,0,S3,96.853
batch,128,256,kb2,c64,1,1,uniform,1,1,S3,"ok",12989,4,5,4.44928,4.61517,4.79539,342.542,355.314,5.55177,0,0,S3,96.853
batch,128,256,kb2,c64,1,1,uniform,1,1,S3c,"ok",12989,4,5,6.15962,6.1911,6.26586,474.218,476.642,7.44753,0,0,S3,96.853
batch,128,256,kb2,c64,16,1,uniform,1,1,S0,"ok",194835,4,5,0.029696,0.036864,0.037888,0.152416,0.189206,0.00295635,-1,,,98.283
batch,128,256,kb2,c64,16,1,uniform,1,1,S1,"ok",194835,4,5,11.5374,12.0113,12.0975,59.2163,61.6486,0.963259,137111,1.42,S3,98.283
batch,128,256,kb2,c64,16,1,uniform,1,1,S2,"ok",194835,4,5,6.10406,6.25766,6.43462,31.3294,32.1178,0.50184,0,0.742,S3,98.283
batch,128,256,kb2,c64,16,1,uniform,1,1,S3,"ok",194835,4,5,6.59763,9.20883,9.47302,33.8627,47.2648,0.738512,0,0,S3,98.283
batch,128,256,kb2,c64,16,1,uniform,1,1,S3c,"ok",194835,4,5,9.20678,9.66042,9.86214,47.2543,49.5825,0.774727,0,0.742,S3,98.283
batch,128,256,kb2,c64,4096,1,uniform,1,1,S0,"ok",53189955,4,5,3.68538,3.70278,3.71712,0.0692871,0.0696143,0.00108772,-1,,,650.43
batch,128,256,kb2,c64,4096,1,uniform,1,1,S1,"ok",53189955,4,5,6803.23,6809.74,6819.93,127.904,128.027,2.00042,7944038,1.32,S3,650.43
batch,128,256,kb2,c64,4096,1,uniform,1,1,S2,"ok",53189955,4,5,1837.9,1842.57,1844.45,34.5535,34.6412,0.541269,865,13.2,S3,650.43
batch,128,256,kb2,c64,4096,1,uniform,1,1,S3,"ok",53189955,4,5,1177.09,1195.44,1200.24,22.1299,22.4748,0.351169,0,0,S3,650.43
batch,128,256,kb2,c64,4096,1,uniform,1,1,S3c,"ok",53189955,4,5,1488.03,1527.11,1536.21,27.9757,28.7104,0.4486,0,13.2,S3,650.43
accumulators,128,256,kb2,c64,256,2,uniform,1,1,S0,"ok",6637379,4,5,0.472064,0.485248,0.533504,0.071122,0.0731084,0.00114232,-1,,,242.3
accumulators,128,256,kb2,c64,256,2,uniform,1,1,S1,"ok",6637379,4,5,829.91,832.882,834.667,125.036,125.484,1.96068,5896186,1.95,S3,242.3
accumulators,128,256,kb2,c64,256,2,uniform,1,1,S2,"ok",6637379,4,5,216.031,234.665,245.61,32.5477,35.3551,0.552423,485,7.8,S3,242.3
accumulators,128,256,kb2,c64,256,2,uniform,1,1,S3,"ok",6637379,4,5,136.704,158.002,172.377,20.5961,23.8049,0.371952,0,0,S3,242.3
accumulators,128,256,kb2,c64,256,2,uniform,1,1,S3c,"ok",6637379,4,5,176.484,195.836,218.545,26.5895,29.505,0.461016,0,7.8,S3,242.3
concentrated,128,256,box,c64,256,1,concentrated,1,1,S0,"ok",3312195,1,5,0.239744,0.243712,0.244736,0.0723822,0.0735802,0.0735802,-1,,,121.15
concentrated,128,256,box,c64,256,1,concentrated,1,1,S1,"ok",3312195,1,5,5.96992,6.00064,6.04467,1.80241,1.81168,1.81168,57930,5.26,S3,121.15
concentrated,128,256,box,c64,256,1,concentrated,1,1,S2,"ok",3312195,1,5,27.1217,27.262,27.2988,8.18843,8.23078,8.23078,0,0,S3,121.15
concentrated,128,256,box,c64,256,1,concentrated,1,1,S3,"ok",3312195,1,5,11.8579,16.0164,16.1116,3.58008,4.83558,4.83558,0,0,S3,121.15
concentrated,128,256,box,c64,256,1,concentrated,1,1,S3c,"ok",3312195,1,5,35.9168,36.052,36.1298,10.8438,10.8846,10.8846,0,0,S3,121.15
concentrated,128,256,box,c128,256,1,concentrated,1,1,S0,"ok",3312195,1,5,0.571392,0.800768,0.827392,0.172512,0.241764,0.241764,-1,,,242.29
concentrated,128,256,box,c128,256,1,concentrated,1,1,S1,"ok",3312195,1,5,6.08666,6.20134,6.25869,1.83765,1.87228,1.87228,53671,6.01,S3,242.29
concentrated,128,256,box,c128,256,1,concentrated,1,1,S2,"ok",3312195,1,5,58.0864,62.7159,63.1183,17.5371,18.9348,18.9348,0,0,S3,242.29
concentrated,128,256,box,c128,256,1,concentrated,1,1,S3,"ok",3312195,1,5,115.994,129.891,132.182,35.0202,39.2161,39.2161,0,0,S3,242.29
concentrated,128,256,box,c128,256,1,concentrated,1,1,S3c,"ok",3312195,1,5,67.0454,69.2797,75.1411,20.242,20.9166,20.9166,0,0,S3,242.29
concentrated,128,256,kb2,c64,256,1,concentrated,1,1,S0,"ok",3312195,4,5,0.239616,0.274432,0.304128,0.0723436,0.082855,0.00129461,-1,,,121.15
concentrated,128,256,kb2,c64,256,1,concentrated,1,1,S1,"ok",3312195,4,5,301.965,303.162,308.41,91.1677,91.5291,1.43014,568596,4.96,S3,121.15
concentrated,128,256,kb2,c64,256,1,concentrated,1,1,S2,"ok",3312195,4,5,133.584,135.893,142.546,40.3309,41.0281,0.641064,23,4.65,S3,121.15
concentrated,128,256,kb2,c64,256,1,concentrated,1,1,S3,"ok",3312195,4,5,57.7444,74.0076,82.3726,17.4339,22.344,0.349124,0,0,S3,121.15
concentrated,128,256,kb2,c64,256,1,concentrated,1,1,S3c,"ok",3312195,4,5,61.9162,65.5995,80.8796,18.6934,19.8054,0.30946,0,4.65,S3,121.15
concentrated,128,256,kb2,c128,256,1,concentrated,1,1,S0,"ok",3312195,4,5,0.567296,0.637952,0.681984,0.171275,0.192607,0.00300948,-1,,,242.31
concentrated,128,256,kb2,c128,256,1,concentrated,1,1,S1,"ok",3312195,4,5,304.366,314.446,319.361,91.8924,94.9358,1.48337,612083,3.05,S3,242.31
concentrated,128,256,kb2,c128,256,1,concentrated,1,1,S2,"ok",3312195,4,5,377.314,388.944,398.525,113.917,117.428,1.83481,13,5,S3,242.31
concentrated,128,256,kb2,c128,256,1,concentrated,1,1,S3,"ok",3312195,4,5,619.386,629.055,636.059,187.002,189.921,2.96752,0,0,S3,242.31
concentrated,128,256,kb2,c128,256,1,concentrated,1,1,S3c,"ok",3312195,4,5,382.821,390.144,390.611,115.579,117.79,1.84047,0,5,S3,242.31
large,256,512,kb2,c128,4096,1,uniform,1,1,all,"skipped: needs 5224 MiB, 3826 free",0,4,0,0,0,0,0,0,0,-1,,,0
large,256,512,kb2,c64,4096,1,uniform,1,1,S0,"ok",211994055,4,5,14.1558,14.3565,14.6299,0.0667744,0.0677211,0.00105814,-1,,,2580.4
large,256,512,kb2,c64,4096,1,uniform,1,1,S1,"ok, long runs",211994055,4,3,29777.5,29788.6,29793.2,140.464,140.516,2.19557,38387876,1.32,S3,2580.4
large,256,512,kb2,c64,4096,1,uniform,1,1,S2,"ok",211994055,4,5,7609.22,7617.71,7622.11,35.8935,35.9336,0.561463,126,13.2,S3,2580.4
large,256,512,kb2,c64,4096,1,uniform,1,1,S3,"ok",211994055,4,5,4670.22,4671.42,4679.82,22.03,22.0356,0.344306,0,0,S3,2580.4
large,256,512,kb2,c64,4096,1,uniform,1,1,S3c,"ok",211994055,4,5,5968.49,6024.81,6039.87,28.154,28.4197,0.444058,0,13.2,S3,2580.4
prepare,128,256,kb2,c64,256,1,uniform,1,1,P,"ok",2129920,4,5,0.446176,0.447488,0.449536,0.20948,0.210096,0.210096,-1,,,40.659
prepare,128,256,kb2,c64,256,1,uniform,1,16,P,"ok",34078720,4,5,2.5856,2.58867,2.5935,0.0758714,0.0759615,0.0759615,-1,,,40.703
prepare,128,256,kb2,c64,256,1,uniform,4,16,P,"ok",136314880,4,5,10.9804,13.8302,14.4535,0.0805514,0.101458,0.101458,-1,,,89.594
prepare,128,256,kb2,c128,256,1,uniform,1,1,P,"ok",2129920,4,5,2.59683,2.59686,2.59789,1.21922,1.21923,1.21923,-1,,,81.317
prepare,128,256,kb2,c128,256,1,uniform,1,16,P,"ok",34078720,4,5,38.399,38.4103,38.4164,1.12677,1.1271,1.1271,-1,,,81.405
prepare,128,256,kb2,c128,256,1,uniform,4,16,P,"ok",136314880,4,5,152.969,153.014,153.047,1.12218,1.12251,1.12251,-1,,,179.19
```
