#include <iostream>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <msclr\marshal_cppstd.h>
#include <ctime>
#include <mpi.h>
#pragma once

#using <mscorlib.dll>
#using <System.dll>
#using <System.Drawing.dll>
#using <System.Windows.Forms.dll>
using namespace std;
using namespace msclr::interop;

int* inputImage(int* w, int* h, System::String^ imagePath) //put the size of image in w & h
{
	int* input;

	int OriginalImageWidth, OriginalImageHeight;

	//*********************************************************Read Image and save it to local arrays*************************
	System::Drawing::Bitmap BM(imagePath);

	OriginalImageWidth = BM.Width;
	OriginalImageHeight = BM.Height;
	*w = BM.Width;
	*h = BM.Height;
	input = new int[BM.Height * BM.Width];
	for (int i = 0; i < BM.Height; i++)
	{
		for (int j = 0; j < BM.Width; j++)
		{
			System::Drawing::Color c = BM.GetPixel(j, i);

			input[i * BM.Width + j] = ((c.R + c.B + c.G) / 3); //gray scale value equals the average of RGB values
		}
	}
	return input;
}

void createImage(int* image, int width, int height, System::String^ outputPath)
{
	System::Drawing::Bitmap MyNewImage(width, height);

	for (int i = 0; i < MyNewImage.Height; i++)
	{
		for (int j = 0; j < MyNewImage.Width; j++)
		{
			if (image[i * width + j] < 0)
				image[i * width + j] = 0;

			if (image[i * width + j] > 255)
				image[i * width + j] = 255;

			System::Drawing::Color c =
				System::Drawing::Color::FromArgb(
					image[i * width + j],
					image[i * width + j],
					image[i * width + j]);

			MyNewImage.SetPixel(j, i, c);
		}
	}

	MyNewImage.Save(outputPath);
	cout << "Output image saved successfully!" << endl;
}

int main(int argc, char** argv)
{
	MPI_Init(&argc, &argv);

	int rank = 0, size = 1;
	MPI_Comm_rank(MPI_COMM_WORLD, &rank);
	MPI_Comm_size(MPI_COMM_WORLD, &size);

	// Read kernel size from CLI arg (argv[1]), default to 3 if not provided.
	int kernelSize = (argc >= 2) ? atoi(argv[1]) : 3;
	if (kernelSize < 3 || kernelSize % 2 == 0)
	{
		if (rank == 0)
			cout << "Kernel size must be an odd number >= 3" << endl;
		MPI_Finalize();
		return 1;
	}
	int ImageWidth = 0, ImageHeight = 0;
	int start_s, stop_s, TotalTime = 0;

	int* imageData = nullptr;
	int* outputData = nullptr;

	// Rank 0 loads the input image
	if (rank == 0)
	{
		std::string img = (argc >= 3) ? argv[2] : "data//input//lena.png";
		System::String^ imagePath = marshal_as<System::String^>(img);
		imageData = inputImage(&ImageWidth, &ImageHeight, imagePath); //give a pixel array of the image and its width and height
		outputData = new int[ImageWidth * ImageHeight];
	}

	// Broadcast image dimensions and kernel size to all processes
	MPI_Bcast(&ImageWidth, 1, MPI_INT, 0, MPI_COMM_WORLD);
	MPI_Bcast(&ImageHeight, 1, MPI_INT, 0, MPI_COMM_WORLD);
	MPI_Bcast(&kernelSize, 1, MPI_INT, 0, MPI_COMM_WORLD);

	// Calculate how many neighboring rows the kernel needs
	int radius = kernelSize / 2;

	int baseRows = ImageHeight / size;

	// Calculate how many rows remain after equal division
	int remRows = ImageHeight % size;

	// The first remRows processes receive one extra rownd)
	int myRows = baseRows + (rank < remRows ? 1 : 0);
	int myStart = rank * baseRows + (rank < remRows ? rank : remRows);
	int myEnd = myStart + myRows;
	// Include extra rows above its assigned rows (top halo)
	int myInStart = (myStart - radius > 0) ? (myStart - radius) : 0;
	// Include extra rows below its assigned rows (bottom halo)
	int myInEnd = (myEnd + radius < ImageHeight) ? (myEnd + radius) : ImageHeight;
	int myInCount = (myRows > 0) ? (myInEnd - myInStart) * ImageWidth : 0;
	// Calculate the number of output pixels this process will produce
	int myOutCount = myRows * ImageWidth;
	int* localInput = new int[(myInCount > 0) ? myInCount : 1]; //give process 1 element to avoid passing nullptr to MPI_Scatterv when myInCount is 0
	int* localOutput = new int[(myOutCount > 0) ? myOutCount : 1];

	// Arrays that store how many pixels each process sends or receives
	int* sendCounts = nullptr;
	int* sendDispls = nullptr;
	int* recvCounts = nullptr;
	int* recvDispls = nullptr;

	if (rank == 0)
	{
		sendCounts = new int[size];
		sendDispls = new int[size];
		recvCounts = new int[size];
		recvDispls = new int[size];
		for (int p = 0; p < size; p++)
		{
			int pRows = baseRows + (p < remRows ? 1 : 0);
			int pStart = p * baseRows + (p < remRows ? p : remRows);
			int pEnd = pStart + pRows;
			int inStart = (pStart - radius > 0) ? (pStart - radius) : 0;
			int inEnd = (pEnd + radius < ImageHeight) ? (pEnd + radius) : ImageHeight;
			sendCounts[p] = (pRows > 0) ? (inEnd - inStart) * ImageWidth : 0;
			// Calculate where this process's input data starts in the original image
			sendDispls[p] = (pRows > 0) ? inStart * ImageWidth : 0;
			recvCounts[p] = pRows * ImageWidth;
			// Calculate where this process's output should be placed in the final image
			recvDispls[p] = pStart * ImageWidth;
		}
	}
	// Start timing across all processes
	MPI_Barrier(MPI_COMM_WORLD);
	start_s = clock();

	// Distribute image pixels (including halo rows) from Rank 0 to all processes
	// Each process receives its assigned pixels in localInput
	// sendCounts and sendDispls specify how much data to send and where it starts
	MPI_Scatterv(imageData, sendCounts, sendDispls, MPI_INT,
		localInput, myInCount, MPI_INT, 0, MPI_COMM_WORLD);

	// Calculate the total number of elements in the kernel
	int kernelArea = kernelSize * kernelSize;

	// Apply the low pass filter on the assigned rows
	// Process only the rows assigned to this process.
	// Halo rows are used only to access neighboring pixels.
	for (int i = 0; i < myRows; i++)
	{
		for (int j = 0; j < ImageWidth; j++)
		{
			// Initialize the sum of neighboring pixels
			long long sum = 0;

			// Get the global position of the current pixel
			int globalY = myStart + i;
			int globalX = j;

			// Move through all elements of the kernel
			for (int ki = -radius; ki <= radius; ki++)
			{
				for (int kj = -radius; kj <= radius; kj++)
				{
					// Calculate the position of the neighboring pixel
					int neighborY = globalY + ki;
					int neighborX = globalX + kj;

					//// Handle image borders using border replication
					//if (neighborY < 0)
					//	neighborY = 0;

					//if (neighborY >= ImageHeight)
					//	neighborY = ImageHeight - 1;

					//if (neighborX < 0)
					//	neighborX = 0;

					//if (neighborX >= ImageWidth)
					//	neighborX = ImageWidth - 1;

					// Handle image borders using zero padding
					if (neighborY >= 0 && neighborY < ImageHeight &&
						neighborX >= 0 && neighborX < ImageWidth)
					{
						// Convert the global row position to local row position
						int localY = neighborY - myInStart;

						// Get the neighboring pixel from the local input array
						int pixel = localInput[localY * ImageWidth + neighborX];

						// Add the pixel value to the sum
						sum += pixel;
					}
				}
			}

			// Divide the sum by the kernel area to get the average
			// Store the filtered pixel in the local output array
			localOutput[i * ImageWidth + j] = (int)(sum / kernelArea);
		}
	}

	// Gather the filtered pixels from all processes to Rank 0
	// Each process sends its output rows to their correct positions
	MPI_Gatherv(localOutput, myOutCount, MPI_INT,
		outputData, recvCounts, recvDispls, MPI_INT,
		0, MPI_COMM_WORLD);

	// Wait until all processes finish their work
	MPI_Barrier(MPI_COMM_WORLD);

	// Calculate the total execution time
	stop_s = clock();
	TotalTime += (stop_s - start_s) / double(CLOCKS_PER_SEC) * 1000;

	if (rank == 0)
	{
		std::string output = (argc >= 4)
			? argv[3]
			: "docs/images/5x5_kernel_mpi/output.png";

		System::String^ outputPath = marshal_as<System::String^>(output);

		createImage(outputData, ImageWidth, ImageHeight, outputPath);

		cout << "Kernel Size: " << kernelSize << "x" << kernelSize << endl;
		cout << "Number of Processes: " << size << endl;
		cout << "Execution Time: " << TotalTime << " milliseconds" << endl;
	}

	// Free the memory allocated by each process
	delete[] localInput;
	delete[] localOutput;

	// Free the memory allocated by Rank 0
	if (rank == 0)
	{
		delete[] imageData;
		delete[] outputData;

		delete[] sendCounts;
		delete[] sendDispls;
		delete[] recvCounts;
		delete[] recvDispls;
	}

	MPI_Finalize();
	return 0;
}