// SPDX-License-Identifier: GPL-3.0-only
//
// Whether the toolkit assembles the FP64 MMA for the architecture.

__global__ void probe(double *out, const double *in)
{
	const double a = in[threadIdx.x];
	const double zero = 0.0;
	double d0;
	double d1;
	asm volatile(
		"mma.sync.aligned.m8n8k4.row.col.f64.f64.f64.f64 "
		"{%0, %1}, {%2}, {%3}, {%4, %5};\n"
		: "=d"(d0), "=d"(d1)
		: "d"(a), "d"(a), "d"(zero), "d"(zero)
	);
	out[threadIdx.x] = d0 + d1;
}

int main()
{
	return 0;
}
