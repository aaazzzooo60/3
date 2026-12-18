#include <opencv2/opencv.hpp>
#include <opencv2/geometry.hpp>   
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>

using namespace cv;
using namespace std;

static const double PI = 3.141592653589793;
 Mat imgHSV, mask, imgBlur, imgCanny, imgDil;
int hmin = 24, smin = 55, vmin = 105;
int hmax = 40, smax = 255, vmax = 255;

int main()
{
    string path = "Resources/6.jpg";
    Mat img = imread(path);
    GaussianBlur(img, imgBlur, Size(5, 5), 0, 0); // 高斯模糊
    cvtColor(imgBlur, imgHSV, COLOR_BGR2HSV);
    namedWindow("Trackbars", (640, 200));
    createTrackbar("Hue Min", "Trackbars", &hmin, 179);//调节阈值
    createTrackbar("Hue Max", "Trackbars", &hmax, 179);
    createTrackbar("Sat Min", "Trackbars", &smin, 255);
    createTrackbar("Sat Max", "Trackbars", &smax, 255);
    createTrackbar("Val Min", "Trackbars", &vmin, 255);
    createTrackbar("Val Max", "Trackbars", &vmax, 255);
    while (true)
    {
        Scalar lower(hmin, smin, vmin);
        Scalar upper(hmax, smax, vmax);
        inRange(imgHSV, lower, upper, mask);
        imshow("Image", img);
         imshow("Image HSV", imgHSV);
        imshow("Image Mask", mask);
        waitKey(0);
    }

    return 0;