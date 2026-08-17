#include <math.h>
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Using random values for D1 rank and D2 rank tags.
const int D1_RANK = 1000;
const int D2_RANK = 2000;

int rank, P;
int D1 = 2;
int D2 = 4;
int M = 262144;
unsigned int seed = 1000;
int T = 10;

// Generating random data to begin communication
void rand_fill(double *array, int M, unsigned int seed, unsigned int myrank) {
  srand(seed);
  for (int i = 0; i < M; i++) {
    array[i] = (double)rand()*(myrank + 1)/ 10000;
  }
}

// Computation for D1 rank
void square_data(double *array, int M) {
  for (int i = 0; i < M; i++) {
    array[i] = array[i] * array[i];
  }
}

// Computation for D2 rank
void log_data(double *array, int M) {
  for (int i = 0; i < M; i++) {
    array[i] = log(array[i]);
  }
}

// Redundant now that problem has been updated. 
void add_arrays(double *a, double *b, int M) {
  for (int i = 0; i < M; i++) {
    a[i] = a[i] + b[i];
  }
}

// Print the final result. 
void print_array(double *array, int M) {
  for (int i = 0; i < M; i++) {
    printf("%lf ", array[i]);
  }
  printf("\n");
}

// Return the maximum element from array[m]
double max_from_array(double *array, int M) {
  double max = 0.0;
  for (int i = 0; i < M; i++) {
	  if (array[i] > max) max = array[i];
  }
  return max;
}

// Update the data recieved from D1 for next iteration communication. 
void update_D1_send(double *data_send_D1, double *data_recv_D1, int M) {
  for (int i = 0; i < M; i++) {
	  data_send_D1[i] = (unsigned long long)data_recv_D1[i] % 100000;
  }
}

// Update data recieved from D2 for next iteration communication.
void update_D2_send(double *data_send_D2, double *data_recv_D2, int M) {
  for (int i = 0; i < M; i++) {
	  data_send_D2[i] = data_recv_D2[i] * 100000;
  }
}

void calc_and_return(int rank, int D1, int D2, int M, int t) {
    if (rank >= D1) {
	double *data_recv_D1 = malloc(M * sizeof(double));
      MPI_Recv(data_recv_D1, M, MPI_DOUBLE, rank - D1, t, MPI_COMM_WORLD,
               MPI_STATUS_IGNORE);
      square_data(data_recv_D1, M);
      MPI_Send(data_recv_D1, M, MPI_DOUBLE, rank - D1, t + T, MPI_COMM_WORLD);
      free(data_recv_D1);
    }
    if (rank >= D2) {
	double *data_recv_D2 = malloc(M * sizeof(double));
      MPI_Recv(data_recv_D2, M, MPI_DOUBLE, rank - D2, t, MPI_COMM_WORLD,
               MPI_STATUS_IGNORE);
      log_data(data_recv_D2, M);
      MPI_Send(data_recv_D2, M, MPI_DOUBLE, rank - D2, t + T, MPI_COMM_WORLD);
      free(data_recv_D2);
  }
}

int main(int argc, char* argv[]) {
	// Initialize MPI environment
	MPI_Init(&argc, &argv);

	// Take CLI arguments
	M = atoi(argv[1]);
	D1 = atoi(argv[2]);
	D2 = atoi(argv[3]);
	T = atoi(argv[4]);
	seed = (unsigned int) atoi(argv[5]);

	MPI_Comm_size(MPI_COMM_WORLD, &P);
	MPI_Comm_rank(MPI_COMM_WORLD, &rank);

	double maxTime;
	// Two different arrays for D1 and D2 as per the updated problem. 
	double *data_send_D1 = malloc(M * sizeof(double));
	double *data_send_D2 = malloc(M * sizeof(double));

	double *data_recv_D1 = malloc(M * sizeof(double));
	double *data_recv_D2 = malloc(M * sizeof(double));

	rand_fill(data_send_D1, M, seed, rank);
	rand_fill(data_send_D2, M, seed, rank);
	
	memset(data_recv_D1, 0, M * sizeof(double));
	memset(data_recv_D2, 0, M * sizeof(double));
	//Start Timing the code
	double sTime = MPI_Wtime();
	for (int t = 0; t < T; t++) {
		if (rank + D1 < P) {
			MPI_Send(data_send_D1, M, MPI_DOUBLE, rank + D1, t, MPI_COMM_WORLD);
			MPI_Recv(data_recv_D1, M, MPI_DOUBLE, rank + D1, t + T, MPI_COMM_WORLD,
			 MPI_STATUS_IGNORE);
			update_D1_send(data_send_D1, data_recv_D1, M);
	      }
	      if (rank + D2 < P) {
		MPI_Send(data_send_D2, M, MPI_DOUBLE, rank + D2, t, MPI_COMM_WORLD);
		MPI_Recv(data_recv_D2, M, MPI_DOUBLE, rank + D2, t + T, MPI_COMM_WORLD,
			 MPI_STATUS_IGNORE);
		update_D2_send(data_send_D2, data_recv_D2, M);
	      }

      calc_and_return(rank, D1, D2, M, t);
  }
// TODO: Check this communication modification if this could have some invalid sends. 
	
  if (rank == 0) {
	// Arrays to store the maximum values returned from all other ranks. 
	double *max_D1 = malloc((P-D1)* sizeof(double));
	memset(max_D1, 0, (P-D1) * sizeof(double));
	
	double *max_D2 = malloc((P-D2)* sizeof(double));
	memset(max_D2, 0, (P-D2) * sizeof(double));

	MPI_Status status;
      // Recieve max elements from P-D2 process 
	if (P-D2 > 1){
		for (int p = 1; p < P-D2; p++) {
			MPI_Recv(&max_D1[p], 1, MPI_DOUBLE, MPI_ANY_SOURCE, D1_RANK, MPI_COMM_WORLD,
				 &status);
		
			 MPI_Recv(&max_D2[p], 1, MPI_DOUBLE, MPI_ANY_SOURCE, D2_RANK, MPI_COMM_WORLD,
			       &status);
		 }
	}

    // Recieve max elements from remaining P-D1 process
    for (int p = P-D2; p < P-D1; p++){
	MPI_Recv(&max_D1[p], 1, MPI_DOUBLE, MPI_ANY_SOURCE, D1_RANK, MPI_COMM_WORLD,
	         &status);
    }
    double maximum_D1 = max_from_array(max_D1, P-D1);
    double maximum_D2 = max_from_array(max_D2, P-D2);

    free(max_D1);
    free(max_D2);
    printf("%lf %lf ", maximum_D1, maximum_D2);
  } else if (rank < P - D2) {
    double max_elem_D2 = max_from_array(data_send_D2, M);
    double max_elem_D1 = max_from_array(data_send_D1, M);

    MPI_Send(&max_elem_D1, 1, MPI_DOUBLE, 0, D1_RANK, MPI_COMM_WORLD);

    MPI_Send(&max_elem_D2, 1, MPI_DOUBLE, 0, D2_RANK, MPI_COMM_WORLD);
  } else if (rank < P - D1 && rank >= P- D2) {
    double max_elem_D1 = max_from_array(data_send_D1, M);
    MPI_Send(&max_elem_D1, 1, MPI_DOUBLE, 0, D1_RANK, MPI_COMM_WORLD);
  }
  	// End Timing the code
	double eTime = MPI_Wtime();
	double time = eTime - sTime;
	//Reduce all time to single max value
	MPI_Reduce(&time, &maxTime, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
	if (!rank) printf("%lf\n",maxTime);
  // Finalize the MPI environment
  MPI_Finalize();
  return 0;
}
