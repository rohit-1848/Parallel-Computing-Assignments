#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>
#include <time.h>
#include <math.h>


// Helper Functions to pack and unpack non continuous data to flat and vice versa for 
// different dimension send-recv

void pack_x(double **grid, double *buf, int F, int nx, int ny, int nz, int w, int is_left) {
    int p = 0;
    int stride_x = nx + 2 * w;
    int stride_y = stride_x * (ny + 2 * w);
    int x_start = is_left ? w : nx;
    for (int i = 0; i < F; i++) {
        for (int z = w; z < w + nz; z++) {
            for (int y = w; y < w + ny; y++) {
                for (int x = x_start; x < x_start + w; x++) {
                    buf[p++] = grid[i][z * stride_y + y * stride_x + x];
                }
            }
        }
    }
}

void unpack_x(double **grid, double *buf, int F, int nx, int ny, int nz, int w, int is_left) {
    int p = 0;
    int stride_x = nx + 2 * w;
    int stride_y = stride_x * (ny + 2 * w);
    int x_start = is_left ? 0 : nx + w;
    for (int i = 0; i < F; i++) {
        for (int z = w; z < w + nz; z++) {
            for (int y = w; y < w + ny; y++) {
                for (int x = x_start; x < x_start + w; x++) {
                    grid[i][z * stride_y + y * stride_x + x] = buf[p++];
                }
            }
        }
    }
}

void pack_y(double **grid, double *buf, int F, int nx, int ny, int nz, int w, int is_left) {
    int p = 0;
    int stride_x = nx + 2 * w;
    int stride_y = stride_x * (ny + 2 * w);
    int y_start = is_left ? w : ny;
    for (int i = 0; i < F; i++) {
        for (int z = w; z < w + nz; z++) {
            for (int y = y_start; y < y_start + w; y++) {
                for (int x = w; x < w + nx; x++) {
                    buf[p++] = grid[i][z * stride_y + y * stride_x + x];
                }
            }
        }
    }
}

void unpack_y(double **grid, double *buf, int F, int nx, int ny, int nz, int w, int is_left) {
    int p = 0;
    int stride_x = nx + 2 * w;
    int stride_y = stride_x * (ny + 2 * w);
    int y_start = is_left ? 0 : ny + w;
    for (int i = 0; i < F; i++) {
        for (int z = w; z < w + nz; z++) {
            for (int y = y_start; y < y_start + w; y++) {
                for (int x = w; x < w + nx; x++) {
                    grid[i][z * stride_y + y * stride_x + x] = buf[p++];
                }
            }
        }
    }
}

void pack_z(double **grid, double *buf, int F, int nx, int ny, int nz, int w, int is_left) {
    int p = 0;
    int stride_x = nx + 2 * w;
    int stride_y = stride_x * (ny + 2 * w);
    int z_start = is_left ? w : nz;
    for (int i = 0; i < F; i++) {
        for (int z = z_start; z < z_start + w; z++) {
            for (int y = w; y < w + ny; y++) {
                for (int x = w; x < w + nx; x++) {
                    buf[p++] = grid[i][z * stride_y + y * stride_x + x];
                }
            }
        }
    }
}

void unpack_z(double **grid, double *buf, int F, int nx, int ny, int nz, int w, int is_left) {
    int p = 0;
    int stride_x = nx + 2 * w;
    int stride_y = stride_x * (ny + 2 * w);
    int z_start = is_left ? 0 : nz + w;
    for (int i = 0; i < F; i++) {
        for (int z = z_start; z < z_start + w; z++) {
            for (int y = w; y < w + ny; y++) {
                for (int x = w; x < w + nx; x++) {
                    grid[i][z * stride_y + y * stride_x + x] = buf[p++];
                }
            }
        }
    }
}

int main(int argc, char **argv) {
	// Initializing
    MPI_Init(&argc, &argv);

    int myrank, nprocs;
    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Comm_size(MPI_COMM_WORLD, &nprocs);

    // Check correct CLI Usage
    if (argc < 13) {
        if (myrank == 0) printf("Usage: %s d ppn px py pz nx ny nz T seed F isovalue\n", argv[0]);
        MPI_Finalize();
        return 1;
    }

    // Take CLI arguments
    int d = atoi(argv[1]);
    int ppn = atoi(argv[2]); 
    int px = atoi(argv[3]);
    int py = atoi(argv[4]);
    int pz = atoi(argv[5]);
    int nx = atoi(argv[6]);
    int ny = atoi(argv[7]);
    int nz = atoi(argv[8]);
    int T = atoi(argv[9]);
    int seed = atoi(argv[10]);
    int F = atoi(argv[11]);
    double isovalue = atof(argv[12]);

	// Width of halo exchange calculation
    int w = (d - 1) / 6;

    // checking input validity
    if ((d-1)%6){// We are checking for all 6 sides in a 3D domain so it needs to be divisible by 6
	    printf("%d point stencil can't be computed for 3D domain", d);
	    MPI_Finalize();
	    return 1;
    }

	// Sanity check for number of proceses
    if (px * py * pz != nprocs) {
        if (myrank == 0) printf("Error: px*py*pz (%d*%d*%d) != nprocs (%d)\n", px, py, pz, nprocs);
        MPI_Finalize();
        return 1;
    }

    // 3D rank calculation
    int rank_x = myrank % px;
    int rank_y = (myrank / px) % py;
    int rank_z = myrank / (px * py);

    // check for global boundaries 
    int left_x = (rank_x > 0) ? myrank - 1 : MPI_PROC_NULL;
    int right_x = (rank_x < px - 1) ? myrank + 1 : MPI_PROC_NULL;
    int left_y = (rank_y > 0) ? myrank - px : MPI_PROC_NULL;
    int right_y = (rank_y < py - 1) ? myrank + px : MPI_PROC_NULL;
    int left_z = (rank_z > 0) ? myrank - px * py : MPI_PROC_NULL;
    int right_z = (rank_z < pz - 1) ? myrank + px * py : MPI_PROC_NULL;


    // Calculate size with spacing for halo exchange
    int stride_x = nx + 2 * w;
    int stride_y = stride_x * (ny + 2 * w);
    int total_nodes = stride_y * (nz + 2 * w);

    // Buffer for holding data for stencil computation 
    double **cur_data = malloc(F * sizeof(double*));
    double **next_data = malloc(F * sizeof(double*));
    for (int i = 0; i < F; i++) {
        cur_data[i] = calloc(total_nodes, sizeof(double));
        next_data[i] = calloc(total_nodes, sizeof(double));
    }

    // Allocate send recieve buffers if w > 0
    double *s_x_l = NULL, *s_x_r = NULL, *r_x_l = NULL, *r_x_r = NULL;
    double *s_y_l = NULL, *s_y_r = NULL, *r_y_l = NULL, *r_y_r = NULL;
    double *s_z_l = NULL, *s_z_r = NULL, *r_z_l = NULL, *r_z_r = NULL;

	// we only need to send and recieve when we w>1 else we just use the value at the point itself
    if (w > 0) {
        s_x_l = malloc(F * w * ny * nz * sizeof(double));
        s_x_r = malloc(F * w * ny * nz * sizeof(double));
        r_x_l = malloc(F * w * ny * nz * sizeof(double));
        r_x_r = malloc(F * w * ny * nz * sizeof(double));
        s_y_l = malloc(F * nx * w * nz * sizeof(double));
        s_y_r = malloc(F * nx * w * nz * sizeof(double));
        r_y_l = malloc(F * nx * w * nz * sizeof(double));
        r_y_r = malloc(F * nx * w * nz * sizeof(double));
        s_z_l = malloc(F * nx * ny * w * sizeof(double));
        s_z_r = malloc(F * nx * ny * w * sizeof(double));
        r_z_l = malloc(F * nx * ny * w * sizeof(double));
        r_z_r = malloc(F * nx * ny * w * sizeof(double));
    }

    // initialize random data
    srand(seed);
    long arrSize = (long)nx * ny * nz;
    for (int i = 0; i < F; i++) {
        for (long j = 0; j < arrSize; j++) {
            int lx = j % nx;
            int ly = (j / nx) % ny;
            int lz = j / ((long)nx * ny);
            long pt = (lz + w) * stride_y + (ly + w) * stride_x + (lx + w);
            cur_data[i][pt] = (double)rand() * (myrank + 1) / (110426.0 + i + j);
        }
    }

    double start_time = MPI_Wtime();

    for (int t = 0; t < T; t++) {
        MPI_Request reqs[12];
        int nreq = 0;

        if (w > 0) {
	// pack all non continuous data to flat arrays
            pack_x(cur_data, s_x_l, F, nx, ny, nz, w, 1);
            pack_x(cur_data, s_x_r, F, nx, ny, nz, w, 0);
            pack_y(cur_data, s_y_l, F, nx, ny, nz, w, 1);
            pack_y(cur_data, s_y_r, F, nx, ny, nz, w, 0);
            pack_z(cur_data, s_z_l, F, nx, ny, nz, w, 1);
            pack_z(cur_data, s_z_r, F, nx, ny, nz, w, 0);

	// Non blocking communication to east, west, north, south, front, back 
            MPI_Isend(s_x_l, F * w * ny * nz, MPI_DOUBLE, left_x, 0, MPI_COMM_WORLD, &reqs[nreq++]);
            MPI_Isend(s_x_r, F * w * ny * nz, MPI_DOUBLE, right_x, 1, MPI_COMM_WORLD, &reqs[nreq++]);
            MPI_Irecv(r_x_r, F * w * ny * nz, MPI_DOUBLE, right_x, 0, MPI_COMM_WORLD, &reqs[nreq++]);
            MPI_Irecv(r_x_l, F * w * ny * nz, MPI_DOUBLE, left_x, 1, MPI_COMM_WORLD, &reqs[nreq++]);

            MPI_Isend(s_y_l, F * nx * w * nz, MPI_DOUBLE, left_y, 2, MPI_COMM_WORLD, &reqs[nreq++]);
            MPI_Isend(s_y_r, F * nx * w * nz, MPI_DOUBLE, right_y, 3, MPI_COMM_WORLD, &reqs[nreq++]);
            MPI_Irecv(r_y_r, F * nx * w * nz, MPI_DOUBLE, right_y, 2, MPI_COMM_WORLD, &reqs[nreq++]);
            MPI_Irecv(r_y_l, F * nx * w * nz, MPI_DOUBLE, left_y, 3, MPI_COMM_WORLD, &reqs[nreq++]);

            MPI_Isend(s_z_l, F * nx * ny * w, MPI_DOUBLE, left_z, 4, MPI_COMM_WORLD, &reqs[nreq++]);
            MPI_Isend(s_z_r, F * nx * ny * w, MPI_DOUBLE, right_z, 5, MPI_COMM_WORLD, &reqs[nreq++]);
            MPI_Irecv(r_z_r, F * nx * ny * w, MPI_DOUBLE, right_z, 4, MPI_COMM_WORLD, &reqs[nreq++]);
            MPI_Irecv(r_z_l, F * nx * ny * w, MPI_DOUBLE, left_z, 5, MPI_COMM_WORLD, &reqs[nreq++]);
        
            MPI_Waitall(nreq, reqs, MPI_STATUSES_IGNORE); 

	// Unpack flat data for stencil computation
            unpack_x(cur_data, r_x_l, F, nx, ny, nz, w, 1);
            unpack_x(cur_data, r_x_r, F, nx, ny, nz, w, 0);
            unpack_y(cur_data, r_y_l, F, nx, ny, nz, w, 1);
            unpack_y(cur_data, r_y_r, F, nx, ny, nz, w, 0);
            unpack_z(cur_data, r_z_l, F, nx, ny, nz, w, 1);
            unpack_z(cur_data, r_z_r, F, nx, ny, nz, w, 0);
        }

        // Stencil computation
        for (int i = 0; i < F; i++) {
            for (int lz = 0; lz < nz; lz++) {
                for (int ly = 0; ly < ny; ly++) {
                    for (int lx = 0; lx < nx; lx++) {
			// global ranks 
                        long gx = rank_x * nx + lx;
                        long gy = rank_y * ny + ly;
                        long gz = rank_z * nz + lz;
			
			// grid point
                        long pt = (lz + w) * stride_y + (ly + w) * stride_x + (lx + w);
                        double sum = cur_data[i][pt];
                        double count = 1.0;

                        // X
                        for (int dist = 1; dist <= w; dist++) {
                            if (gx - dist >= 0) {
                                sum += cur_data[i][pt - dist];
                                count++;
                            }
                            if (gx + dist < px * nx) {
                                sum += cur_data[i][pt + dist];
                                count++;
                            }
                        }
                        // Y
                        for (int dist = 1; dist <= w; dist++) {
                            if (gy - dist >= 0) {
                                sum += cur_data[i][pt - dist * stride_x];
                                count++;
                            }
                            if (gy + dist < py * ny) {
                                sum += cur_data[i][pt + dist * stride_x];
                                count++;
                            }
                        }
                        // Z
                        for (int dist = 1; dist <= w; dist++) {
                            if (gz - dist >= 0) {
                                sum += cur_data[i][pt - dist * stride_y];
                                count++;
                            }
                            if (gz + dist < pz * nz) {
                                sum += cur_data[i][pt + dist * stride_y];
                                count++;
                            }
                        }

                        next_data[i][pt] = sum / count;
                    }
                }
            }
        }

        // Isovalue counting
        long long local_counts[F];
        for (int i = 0; i < F; i++) local_counts[i] = 0;

        for (int i = 0; i < F; i++) {
            for (int lz = 0; lz < nz; lz++) {
                for (int ly = 0; ly < ny; ly++) {
                    for (int lx = 0; lx < nx; lx++) {
                        long gx = rank_x * nx + lx;
                        long gy = rank_y * ny + ly;
                        long gz = rank_z * nz + lz;

                        long pt = (lz + w) * stride_y + (ly + w) * stride_x + (lx + w);
                        double val_curr = next_data[i][pt];

						// X
                        if (gx + 1 < px * nx) {
                            double val_dx = next_data[i][pt + 1];
                            if ((val_curr <= isovalue && val_dx > isovalue) || (val_curr > isovalue && val_dx <= isovalue)) {
                                local_counts[i]++;
                            }
                        }

						//Y
                        if (gy + 1 < py * ny) {
                            double val_dy = next_data[i][pt + stride_x];
                            if ((val_curr <= isovalue && val_dy > isovalue) || (val_curr > isovalue && val_dy <= isovalue)) {
                                local_counts[i]++;
                            }
                        }

						//Z
                        if (gz + 1 < pz * nz) {
                            double val_dz = next_data[i][pt + stride_y];
                            if ((val_curr <= isovalue && val_dz > isovalue) || (val_curr > isovalue && val_dz <= isovalue)) {
                                local_counts[i]++;
                            }
                        }
                    }
                }
            }
        }

		// Getting total counts
        long long global_counts[F];
        MPI_Reduce(local_counts, global_counts, F, MPI_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);

        if (myrank == 0) {
            for (int i = 0; i < F; i++) {
                if (i > 0) printf(" ");
                printf("%lld", global_counts[i]);
            }
            printf("\n");
        }

        // Swap next to cur
        double **temp = cur_data;
        cur_data = next_data;
        next_data = temp;

    }

    double end_time = MPI_Wtime();
    double time = end_time - start_time;
    double total_time;
    MPI_Reduce(&time, &total_time, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    if (myrank == 0) {
        printf("%lf\n", total_time);
    }
// We are not calling free for all the malloc to avoid clutter as the lifetime of their data is till the end of the program
// So they are freed automatically at the end of the program by the OS
    MPI_Finalize();
    return 0;
}
