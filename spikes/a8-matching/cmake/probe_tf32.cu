// SPDX-License-Identifier: GPL-3.0-only
//
// Whether the toolkit assembles the TF32 MMA and ldmatrix for the
// architecture.

__global__ void probe(float *out, const float *in)
{
	__shared__ float rows[64];
	rows[threadIdx.x] = in[threadIdx.x];
	__syncthreads();
	unsigned a0;
	unsigned a1;
	unsigned a2;
	unsigned a3;
	const auto address = static_cast<unsigned>(
		__cvta_generic_to_shared(rows + (threadIdx.x & 7) * 4)
	);
	asm volatile(
		"ldmatrix.sync.aligned.m8n8.x4.shared.b16 {%0, %1, %2, %3}, [%4];\n"
		: "=r"(a0), "=r"(a1), "=r"(a2), "=r"(a3)
		: "r"(address)
	);
	float d0;
	float d1;
	float d2;
	float d3;
	const float zero = 0.0F;
	asm volatile(
		"mma.sync.aligned.m16n8k8.row.col.f32.tf32.tf32.f32 "
		"{%0, %1, %2, %3}, {%4, %5, %6, %7}, {%8, %9}, "
		"{%10, %11, %12, %13};\n"
		: "=f"(d0), "=f"(d1), "=f"(d2), "=f"(d3)
		: "r"(a0), "r"(a1), "r"(a2), "r"(a3), "r"(a0), "r"(a1),
			"f"(zero), "f"(zero), "f"(zero), "f"(zero)
	);
	out[threadIdx.x] = d0 + d1 + d2 + d3;
}

int main()
{
	return 0;
}
