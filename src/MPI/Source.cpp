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
	int* Red = new int[BM.Height * BM.Width];
	int* Green = new int[BM.Height * BM.Width];
	int* Blue = new int[BM.Height * BM.Width];
	input = new int[BM.Height * BM.Width];
	for (int i = 0; i < BM.Height; i++)
	{
		for (int j = 0; j < BM.Width; j++)
		{
			System::Drawing::Color c = BM.GetPixel(j, i);

			Red[i * BM.Width + j] = c.R;
			Blue[i * BM.Width + j] = c.B;
			Green[i * BM.Width + j] = c.G;

			input[i * BM.Width + j] = ((c.R + c.B + c.G) / 3); //gray scale value equals the average of RGB values
		}
	}
	return input;
}

void createImage(int* image, int width, int height, int index)
{
	System::Drawing::Bitmap MyNewImage(width, height);

	for (int i = 0; i < MyNewImage.Height; i++)
	{
		for (int j = 0; j < MyNewImage.Width; j++)
		{
			if (image[i * width + j] < 0)
			{
				image[i * width + j] = 0;
			}
			if (image[i * width + j] > 255)
			{
				image[i * width + j] = 255;
			}
			System::Drawing::Color c = System::Drawing::Color::FromArgb(image[i * MyNewImage.Width + j], image[i * MyNewImage.Width + j], image[i * MyNewImage.Width + j]);
			MyNewImage.SetPixel(j, i, c);
		}
	}
	MyNewImage.Save("data//output//outputRes" + index + ".png");
	cout << "result Image Saved " << index << endl;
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
	int* imageData = nullptr;
	int* outputData = nullptr;

	// Rank 0 loads the input image
	if (rank == 0)
	{
		std::string img = (argc >= 3) ? argv[2] : "data//input//lena.png";
		System::String^ imagePath = marshal_as<System::String^>(img);
		imageData = inputImage(&ImageWidth, &ImageHeight, imagePath);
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
	int* localInput = new int[(myInCount > 0) ? myInCount : 1];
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
	double startTime = MPI_Wtime();
	// Distribute image pixels (including halo rows) from Rank 0 to all processes
	// Each process receives its assigned pixels in localInput
	// sendCounts and sendDispls specify how much data to send and where it starts
	MPI_Scatterv(imageData, sendCounts, sendDispls, MPI_INT,
		localInput, myInCount, MPI_INT, 0, MPI_COMM_WORLD);
	
	delete[] localInput;
	delete[] localOutput;
	MPI_Finalize();
	return 0;
}