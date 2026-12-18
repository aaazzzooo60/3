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

//筛面积
void getContours(Mat imgDil, Mat img)
{
    vector<vector<Point>> contours;
    vector<Vec4i> hierarchy;
    findContours(imgDil, contours, hierarchy, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    for (int i = 0; i < contours.size(); i++)
    {
        double area = contourArea(contours[i]);
        cout << area << endl;
    }
}

Mat greenMask(const Mat &img) // 扣出绿色部分
{
    GaussianBlur(img, imgBlur, Size(5, 5), 0); // 高斯模糊去噪点
    cvtColor(imgBlur, imgHSV, COLOR_BGR2HSV);
    inRange(imgHSV, Scalar(24, 55, 105), Scalar(40, 255, 255), mask);
    morphologyEx(mask, mask, MORPH_OPEN, getStructuringElement(MORPH_RECT, Size(3, 3)));     // 开运算先腐蚀，再膨胀，去噪点,保持每个小球独立
    morphologyEx(mask, mask, MORPH_CLOSE, getStructuringElement(MORPH_ELLIPSE, Size(7, 7))); // 闭运算先膨胀，再腐蚀，填充小黑洞，让边缘过度更自然
    return mask;
}

//利用连通域自动量半径，让后续霍夫圆检测可以自适应不同的图片，不用手动调节参数
double findr(const Mat&mask)
{
    Mat labels,stats,centroids;
    int n = connectedComponentsWithStats(mask, labels, stats, centroids,8);
    vector<double> rs;//存储半径
    for (int i = 1; i < n; i++)//遍历
    {
         int area = stats.at<int>(i, CC_STAT_AREA);
        int w    = stats.at<int>(i, CC_STAT_WIDTH);
        int h    = stats.at<int>(i, CC_STAT_HEIGHT);

        if (area < 150 || area > 60000) continue;//筛面积，去掉瓶子和一些小的噪点
        if (min(w, h) * 1.3 < max(w, h)) continue;

        rs.push_back(sqrt(area / PI));//将半径放回到面积的数组，记录候选面积
    }
    return rs.empty() ? 0 : *max_element(rs.begin(), rs.end());//三目运算，避免空的半径
}

int main()
{
    string path = "Resources/7.jpg";
    Mat img = imread(path);
    GaussianBlur(img, imgBlur, Size(5, 5), 0, 0); // 高斯模糊
    Canny(imgBlur, imgCanny, 50, 150);            // 边缘检测器
    Mat kernel = getStructuringElement(MORPH_RECT, Size(5, 5));
    dilate(imgCanny, imgDil, kernel); // 膨胀
    cvtColor(imgBlur, imgHSV, COLOR_BGR2HSV);
    // namedWindow("Trackbars", (640, 200));
    // createTrackbar("Hue Min", "Trackbars", &hmin, 179);//调节阈值
    // createTrackbar("Hue Max", "Trackbars", &hmax, 179);
    // createTrackbar("Sat Min", "Trackbars", &smin, 255);
    // createTrackbar("Sat Max", "Trackbars", &smax, 255);
    // createTrackbar("Val Min", "Trackbars", &vmin, 255);
    // createTrackbar("Val Max", "Trackbars", &vmax, 255);
    // while (true)
    // {
    Scalar lower(hmin, smin, vmin);
    Scalar upper(hmax, smax, vmax);
    getContours(imgDil, img);
    inRange(imgHSV, lower, upper, mask);
    imshow("Image", img);
    // imshow("Image HSV", imgHSV);
    imshow("Image Mask", mask);
    waitKey(0);
    //}

    return 0;
}