#include <iostream>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <msclr\marshal_cppstd.h>
#include <ctime>
#include <omp.h>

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
	int ImageWidth = 4, ImageHeight = 4;

	int start_s, stop_s, TotalTime = 0;

	System::String^ imagePath;
	std::string img = (argc >= 4) ? argv[3] : "data//input//lena.png";

	imagePath = marshal_as<System::String^>(img);
	int* imageData = inputImage(&ImageWidth, &ImageHeight, imagePath);

	// Read kernel size from CLI arg (argv[1]), default to 3 if not provided.
	int kernelSize = (argc >= 2) ? atoi(argv[1]) : 3;
	if (kernelSize < 3 || kernelSize % 2 == 0)
	{
		cout << "Kernel size must be an odd number >= 3" << endl;
		return 1;
	}

	// Read number of threads from CLI arg (argv[2]), default to 4 if not provided.
	int numThreads = (argc >= 3) ? atoi(argv[2]) : 4;
	if (numThreads < 1)
	{
		cout << "Number of threads must be a positive integer" << endl;
		return 1;
	}
	omp_set_num_threads(numThreads);

	int offset = kernelSize / 2;
	int kernelElements = kernelSize * kernelSize;
	int* output = new int[ImageWidth * ImageHeight];
	omp_set_num_threads(8);
	start_s = clock();
#pragma omp parallel shared(imageData, output, ImageWidth, ImageHeight, kernelSize, offset)
	{
		//only one thread should execute this
#pragma omp single
		{
			//print number of threads executing the parallel region
			cout << "Number of threads executing the parallel region: "
				<< omp_get_num_threads() << endl;
		}
#pragma omp for schedule(static) collapse(2)
			for (int i = 0; i < ImageHeight; i++)
			{
				for (int j = 0; j < ImageWidth; j++)
				{
					int sum = 0;

					// get the kernelSize x kernelSize neighbors
					// make the indeces of kernel from -offset to offset rows and columns

					for (int ki = -offset; ki <= offset; ki++)
					{
						for (int kj = -offset; kj <= offset; kj++)
						{
							int ni = i + ki;
							int nj = j + kj;

							// Check if the neighbor is inside the image
							if (ni >= 0 && ni < ImageHeight &&
								nj >= 0 && nj < ImageWidth)
							{
								sum += imageData[ni * ImageWidth + nj];
							}

							// Otherwise, its value is zero no need to add anything to the sum
						}
					}

					// Calculate the average of the kernelSize x kernelSize values
					output[i * ImageWidth + j] = sum / kernelElements;
				}
			}
		}

	stop_s = clock();
	TotalTime += (stop_s - start_s) / double(CLOCKS_PER_SEC) * 1000;
	createImage(output, ImageWidth, ImageHeight, 2);
	cout << "Kernel Size: " << kernelSize << "x" << kernelSize << endl;
	cout << "Number of Threads: " << numThreads << endl;
	cout << "Execution Time: " << TotalTime << " milliseconds" << endl;

	delete[] output;
	delete[] imageData;
	return 0;
}
