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
Mat imgHSV, mask, imgBlur, imgCanny, imgDil,imgGray;
int hmin = 22, smin = 55, vmin = 100;
int hmax = 40, smax = 240, vmax = 255;


//取出面积，筛出合适的面积
// void getContours(Mat imgDil, Mat img)
// {
//     vector<vector<Point>> contours;
//     vector<Vec4i> hierarchy;
//     findContours(imgDil, contours, hierarchy, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

//     for (int i = 0; i < contours.size(); i++)
//     {
//         double area = contourArea(contours[i]);
//         cout << area << endl;
//     }
//}

Mat greenMask(const Mat &img) // 扣出绿色部分
{
    Mat ImgBlur,ImgHSV;
    GaussianBlur(img, ImgBlur, Size(5, 5), 0); // 高斯模糊去噪点
    cvtColor(ImgBlur, ImgHSV, COLOR_BGR2HSV);
    inRange(ImgHSV, Scalar(hmin, smin, vmin), Scalar(hmax, smax, vmax), mask);
    morphologyEx(mask, mask, MORPH_OPEN, getStructuringElement(MORPH_RECT, Size(3, 3)));     // 开运算先腐蚀，再膨胀，去噪点,保持每个小球独立
    morphologyEx(mask, mask, MORPH_CLOSE, getStructuringElement(MORPH_ELLIPSE, Size(7, 7))); // 闭运算先膨胀，再腐蚀，填充小黑洞，让边缘过度更自然
    return mask;
}

//最后一张图·检测率低，检测不到亮度较亮的小球
//复检，新增函数把较亮和的阈值调出
 Mat greenMaskWide(const Mat &img)  
{
    Mat blur, hsv,mask2;
    GaussianBlur(img, blur, Size(5, 5), 0);
    cvtColor(blur, hsv, COLOR_BGR2HSV);
    inRange(hsv, Scalar(22, 35, 90), Scalar(42, 240, 255), mask2); // 亮绿色
    morphologyEx(mask2, mask2, MORPH_OPEN, getStructuringElement(MORPH_RECT, Size(3, 3)));
    morphologyEx(mask2, mask2, MORPH_CLOSE, getStructuringElement(MORPH_ELLIPSE, Size(7, 7)));
    return mask2;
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
    if (rs.empty()) return 0;
    sort(rs.begin(), rs.end());
    return rs[rs.size() / 2];//取中位数，避免个别大的绿色区域把半径带偏
}

int K(Mat&img)
{
    Mat Gray,Blur;
    mask =  greenMask(img);
    double deep =findr(mask);
     cvtColor(img,Gray, COLOR_BGR2GRAY);
    GaussianBlur(Gray,Blur, Size(7, 7), 1.5);
     vector<Vec3f> circles;
    HoughCircles(Blur, circles, HOUGH_GRADIENT,
                 1.0,        // dp：分辨率比例，1.0 就是原图分辨率
                 deep,   // 两个圆心最小距离
                 80,         // param1：内部 Canny 的高阈值
                 24,     // param2：越小越灵敏
                 (int)(deep * 0.7), (int)(deep * 1.4));
                  int count = 0;
    for (size_t i = 0; i < circles.size(); i++)//遍历框住圆
    {
        Point c(cvRound(circles[i][0]), cvRound(circles[i][1]));
        int r = cvRound(circles[i][2]);

        Mat one = Mat::zeros(img.size(), CV_8U);
        circle(one, c, r, Scalar(255), -1);
        if (mean(mask, one)[0] / 255.0 < 0.30)
            continue; // 圆里不够绿 → 不是球

        count++;
        circle(img, c, r, Scalar(255, 0, 255), 2);
        circle(img, c, 2, Scalar(0, 0, 255), -1);
        putText(img, "Circle", Point(c.x - r, c.y - r - 6),
                FONT_HERSHEY_SIMPLEX, 0.5 * deep / 30.0 + 0.4, Scalar(0, 200, 0), 2);
    }
    return count;
}

 int main()
{
    string path = "Resources/9.jpg";   
    Mat img = imread(path);        
    if (img.empty())
    {
        cout << "cannot read: " << path << endl;
        return -1;
    }
    // GaussianBlur(img, imgBlur, Size(5, 5), 0, 0); // 高斯模糊
    // Canny(imgBlur, imgCanny, 50, 150);            // 边缘检测器
    // Mat kernel = getStructuringElement(MORPH_RECT, Size(5, 5));
    // erode(imgCanny, imgDil, kernel); // 腐蚀
    // getContours(imgDil , img);
    // double r = findr(mask);
    // cout << "radius = " << r << endl;
    int n = K(img);
    cout << "小球个数 = " << n << endl;

    imshow("Image", img);                     
    waitKey(0);                               
    return 0;
}