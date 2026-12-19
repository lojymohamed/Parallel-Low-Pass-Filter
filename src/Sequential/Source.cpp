#include <iostream>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <msclr\marshal_cppstd.h>
#include <ctime>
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
	std::string img = (argc >= 3) ? argv[2] : "data//input//lena.png";

	imagePath = marshal_as<System::String^>(img);
	int* imageData = inputImage(&ImageWidth, &ImageHeight, imagePath);
	int* imageOutput = new int[ImageHeight * ImageWidth];


	// Read kernel size from CLI arg (argv[1]), default to 3 if not provided.
	int K = (argc >= 2) ? atoi(argv[1]) : 3;
	if (K < 3 || K % 2 == 0)
	{
		cout << "Kernel size must be an odd number >= 3" << endl;
		return 1;
	}
	
	int kernelSize = K * K;
	int radius = K / 2;
	int x, y, sum;

	// Start timer
	start_s = clock();
	
	for (int i = 0; i < ImageHeight; i++)
	{
		for (int j = 0; j < ImageWidth; j++)
		{
			sum = 0;
			// get the kernelSize x kernelSize neighbors
			// make the indices of kernel from -offset to offset rows and columns
			for (int dj = -radius; dj <= radius; dj++)
			{
				for (int di = -radius; di <= radius; di++)
				{
					x = j + dj;
					y = i + di;
					// Handle image borders using zero padding (so no addition needed then)
					if (0 <= x && x < ImageWidth && 0 <= y && y < ImageHeight)
					{
						sum += imageData[y * ImageWidth + x];
					}
				}
			}
			// Calculate the average of the kernelSize x kernelSize values
			imageOutput[i * ImageWidth + j] = sum / kernelSize;
		}
	}

	stop_s = clock();
	TotalTime += (stop_s - start_s) / double(CLOCKS_PER_SEC) * 1000;
	createImage(imageOutput, ImageWidth, ImageHeight, 1);
	cout << "Kernel Size: " << K << "x" << K << endl;
	cout << "Execution Time: " << TotalTime << " milliseconds" << endl;

	delete[] imageData;
	delete[] imageOutput;
	return 0;
}
