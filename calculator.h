#ifndef CALCULATOR_H
#define CALCULATOR_H

#include <QString>

enum class CRotateDirection
{
    Clockwise,
    CounterClockwise
};

struct InputData
{
    // 最后一轮平面圆镜四点 Z 值：收敛后用 AB 计算 theta
    double zA = 0.0;
    double zB = 0.0;
    double zC = 0.0;
    double zD = 0.0;

    // ABCD 四点直径测量值（用于偏心 Y2、X1）
    double diameterA = 0.0;
    double diameterB = 0.0;
    double diameterC = 0.0;
    double diameterD = 0.0;

    double C0 = 0.0;
    double A0 = 0.0;
    double R = 0.0;
    double Y1Input = 0.0;   // 界面先用 H*sin(theta) 自动给值，用户可再人工修改
    double E = 0.151;
    double cOffset = 0.0;   // C侧实测偏移量
    double dOffset = 0.0;   // D侧实测偏移量

    // 最终使用的累计 δ，由 C 轴迭代记录自动得到。
    // 符号约定：逆时针为负，顺时针为正。
    double delta = 0.0;
};

struct ResultData
{
    double delta = 0.0;          // 最终使用的带符号累计 δ（逆时针-，顺时针+）
    double C1 = 0.0;
    CRotateDirection cDirection = CRotateDirection::Clockwise;

    double theta = 0.0;
    double A1 = 0.0;

    double Y1 = 0.0;
    double Y2 = 0.0;
    double Y3 = 0.0;
    double X1 = 0.0;
    double X2 = 0.0;
    double X3 = 0.0;
    double Y4 = 0.0;
    double Y = 0.0;
    double X = 0.0;

    bool valid = false;
    QString error;
};

class Calculator
{
public:
    // 单轮 delta：由本轮 ABCD Z 计算，并自动判断方向
    static bool calculateDelta(double zA, double zB, double zC, double zD,
                               double &delta, CRotateDirection &direction,
                               QString &error);

    // 收敛后计算最终 theta / C1 / A1 / X/Y 偏差
    static ResultData calculateFinal(const InputData &in);

private:
    static double degToRad(double degree);
    static double radToDeg(double radian);
};

#endif // CALCULATOR_H
