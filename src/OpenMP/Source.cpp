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

// Visual Studio may start the program from a different folder (for example src\OpenMP),
// so move to the repository root: the first folder above the .exe that contains data\input.
void goToProjectRoot()
{
	System::String^ dir = System::AppDomain::CurrentDomain->BaseDirectory;
	while (dir != nullptr)
	{
		if (System::IO::Directory::Exists(System::IO::Path::Combine(dir, "data\\input")))
		{
			System::IO::Directory::SetCurrentDirectory(dir);
			return;
		}
		System::IO::DirectoryInfo^ parent = System::IO::Directory::GetParent(dir);
		dir = (parent == nullptr) ? nullptr : parent->FullName;
	}
	cout << "Warning: could not find the data\\input folder" << endl;
}

int main()
{
	goToProjectRoot();

	int ImageWidth = 4, ImageHeight = 4;

	int start_s, stop_s, TotalTime = 0;

	System::String^ imagePath;
	std::string img;
	img = "data//input//lena.png";

	imagePath = marshal_as<System::String^>(img);
	int* imageData = inputImage(&ImageWidth, &ImageHeight, imagePath);

	start_s = clock();
	///////////
	int* output = new int[ImageWidth * ImageHeight];
	#pragma omp parallel
		{
	#pragma omp for schedule(static)
			for (int i = 0; i < ImageHeight; i++)
			{
				for (int j = 0; j < ImageWidth; j++)
				{
					int sum = 0;

					// get the 3x3 neighbors
					// make the indeces of kernel from -1 to 1 rows and columns 

					for (int ki = -1; ki <= 1; ki++)
					{
						for (int kj = -1; kj <= 1; kj++)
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

					// Calculate the average of the 9 values
					output[i * ImageWidth + j] = sum / 9;
				}
			}
		}

	stop_s = clock();
	TotalTime += (stop_s - start_s) / double(CLOCKS_PER_SEC) * 1000;
	createImage(output, ImageWidth, ImageHeight, 2);
	cout << "time: " << TotalTime << endl;

	delete[] output;
	delete[] imageData;
	return 0;
}
