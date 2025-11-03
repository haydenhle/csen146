// COEN 146L : Lab 2 - template to use for creating multiple thread to make file transfers (step 1)

#include <stdio.h>   // fprintf(), fread(), fwrite(), fopen(), fclose()
#include <stdlib.h>  // malloc(), free()
#include <pthread.h> // pthread_create()
#include <unistd.h>  // read(), write()
#include <fcntl.h>   // open(), close()
#include <errno.h>   // errno
#include <time.h>    // clock()

#include <pthread.h>
#include <math.h>

#define BUF_SIZE 2048 //buffer size

// data structure to hold copy
struct copy_struct {
	int thread_id; 
	char* src_filename;
	char* dst_filename; 
};

// copies a files from src_filename to dst_filename using functions fopen(), fread(), fwrite(), fclose()
int func_copy(char* src_filename, char* dst_filename) {
	
	FILE *src = fopen(src_filename, "r");	// opens a file for reading
	if (src == NULL) { // fopen() error checking
		fprintf(stderr, "unable to open %s for reading: %i\n", src_filename, errno);
		exit(0);
	}
	FILE *dst = fopen(dst_filename, "w");	// opens a file for writing; erases old file/creates a new file
	if (dst == NULL) { // fopen() error checking
		fprintf(stderr, "unable to open/create %s for writing: %i\n", dst_filename, errno);
		fclose(src);
		exit(0);
	}

	char *buf = malloc((size_t)BUF_SIZE);  // allocate a buffer to store read data
	
	// reads content of file is loop iterations until end of file
	// writes bytes_read to dst_filename 
	size_t bytes_read;
    while ((bytes_read = fread(buf, 1, BUF_SIZE, src)) > 0) 
	{
        fwrite(buf, 1, bytes_read, dst);
    }

	fclose(src); // closes src file pointer
	fclose(dst); // closes dst file pointer
	free(buf); // frees memory used for buf
	return 0;
}

// thread function to copy one file
void* copy_thread(void* arg) {
	struct copy_struct params = *(struct copy_struct*)arg;  // cast/dereference void* to copy_struct
	printf("thread[%i] - copying %s to %s\n", params.thread_id, params.src_filename, params.dst_filename);
	
	//call file copy function
	func_copy(params.src_filename, params.dst_filename);

	// debug
	//printf("Thread[%i] - finished copying %s to %s\n", params.thread_id, params.src_filename, params.dst_filename);
	
	pthread_exit(NULL);
}

int main(int argc, char* argv[]) {
	 // check correct usage of arguments in command line
	if (argc != 7) {  
		fprintf(stderr, "usage: %s <n connections> ........\n", argv[0]);
		exit(1);
	}
	char* src_filename;
	char* dst_filename;

	int num_threads = (argc -1) / 2; // number of threads to create
	char* src_filenames[num_threads]; // array of source files
	char* dst_filenames[num_threads]; // array of desintation files
	
	pthread_t threads[num_threads]; //initialize threads
	struct copy_struct thread_params[num_threads]; // structure for each thread
	int i;
	for (i = 0; i < num_threads; i++) {
		src_filenames[i] = argv[2 * i + 1];  // get src_filename from terminal
        dst_filenames[i] = argv[2 * i + 2];  // get dst_filename from terminal

		thread_params[i].thread_id = i; // initialize thread parameters

		// create each copy thread
		thread_params[i].src_filename = src_filenames[i];
		thread_params[i].dst_filename = dst_filenames[i];

		// use pthread_create(.....);
		if (pthread_create(&threads[i], NULL, copy_thread, &thread_params[i]) != 0) 
		{
			fprintf(stderr, "Error creating thread %d\n", i);
			exit(1);
		}
	}

	// wait for all threads to finish
	for (i = 0; i < num_threads; i++) {
		pthread_join(threads[i], NULL);
	}
	pthread_exit(NULL);
}