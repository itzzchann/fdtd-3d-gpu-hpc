#pragma once
// Per-cell FDTD operations shared by the CPU, OpenMP and CUDA backends.

#include "fdtd/types.hpp"

#include <cmath>
#include <cstddef>

#ifdef __CUDACC__
#define FDTD_HD __host__ __device__
#else
#define FDTD_HD
#endif

namespace fdtd {

// Non-owning view of the fields and update coefficients (host or device memory).
// ce = dt / (eps0 * eps_r), ch = dt / (mu0 * mu_r), one value per cell.
struct View {
    Real *ex, *ey, *ez, *hx, *hy, *hz;
    const Real *ce, *ch;
    int nx, ny, nz;
    Real idx, idy, idz;
};

// Valid for i < nx-1, j < ny-1, k < nz-1.
FDTD_HD inline void update_h_cell(const View& v, std::size_t p) {
    const std::size_t px = p + static_cast<std::size_t>(v.ny) * v.nz, py = p + v.nz, pz = p + 1;
    v.hx[p] -= v.ch[p] * ((v.ez[py] - v.ez[p]) * v.idy - (v.ey[pz] - v.ey[p]) * v.idz);
    v.hy[p] -= v.ch[p] * ((v.ex[pz] - v.ex[p]) * v.idz - (v.ez[px] - v.ez[p]) * v.idx);
    v.hz[p] -= v.ch[p] * ((v.ey[px] - v.ey[p]) * v.idx - (v.ex[py] - v.ex[p]) * v.idy);
}

// Valid for i < nx-1, j < ny-1, k < nz-1. Tangential E on the walls is left to
// the boundary condition, so each component skips its two transverse zero faces.
FDTD_HD inline void update_e_cell(const View& v, int i, int j, int k, std::size_t p) {
    const std::size_t mx = static_cast<std::size_t>(v.ny) * v.nz, my = v.nz, mz = 1;
    if (j > 0 && k > 0)
        v.ex[p] += v.ce[p] * ((v.hz[p] - v.hz[p - my]) * v.idy - (v.hy[p] - v.hy[p - mz]) * v.idz);
    if (i > 0 && k > 0)
        v.ey[p] += v.ce[p] * ((v.hx[p] - v.hx[p - mz]) * v.idz - (v.hz[p] - v.hz[p - mx]) * v.idx);
    if (i > 0 && j > 0)
        v.ez[p] += v.ce[p] * ((v.hy[p] - v.hy[p - mx]) * v.idx - (v.hx[p] - v.hx[p - my]) * v.idy);
}

// One tangential E component lying on a wall normal to transverse axis a or b.
// First-order Mur: E0(n+1) = E1(n) + k * (E1(n+1) - E0(n)), k = (c dt - d)/(c dt + d).
// It is split in two passes so no history arrays are needed:
//   before the E update: E0 <- E1(n) - k * E0(n)
//   after the E update:  E0 <- E0 + k * E1(n+1)
FDTD_HD inline void wall_value(const View& v, Real* e, std::size_t p,
                               int a, int na, std::size_t sa, Real ida,
                               int b, int nb, std::size_t sb, Real idb,
                               BoundaryType boundary, bool after) {
    const bool on_a = a == 0 || a == na - 1, on_b = b == 0 || b == nb - 1;
    if (!on_a && !on_b) return;
    if (boundary == BoundaryType::Pec) {
        if (after) e[p] = 0;
        return;
    }
    // Wall edges are not read by any interior stencil; under Mur they stay zero.
    if (boundary != BoundaryType::Mur || (on_a && on_b)) return;
    const std::size_t q = on_a ? (a == 0 ? p + sa : p - sa) : (b == 0 ? p + sb : p - sb);
    const Real courant = sqrt(v.ce[p] * v.ch[p]) * (on_a ? ida : idb);
    const Real coefficient = (courant - 1) / (courant + 1);
    if (after) e[p] += coefficient * e[q];
    else e[p] = e[q] - coefficient * e[p];
}

FDTD_HD inline void boundary_cell(const View& v, int i, int j, int k, std::size_t p,
                                  BoundaryType boundary, bool after) {
    const std::size_t sx = static_cast<std::size_t>(v.ny) * v.nz, sy = v.nz, sz = 1;
    if (i < v.nx - 1) wall_value(v, v.ex, p, j, v.ny, sy, v.idy, k, v.nz, sz, v.idz, boundary, after);
    if (j < v.ny - 1) wall_value(v, v.ey, p, i, v.nx, sx, v.idx, k, v.nz, sz, v.idz, boundary, after);
    if (k < v.nz - 1) wall_value(v, v.ez, p, i, v.nx, sx, v.idx, j, v.ny, sy, v.idy, boundary, after);
}

}  // namespace fdtd
