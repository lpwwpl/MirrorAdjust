#include "calculator.h"

#include <cmath>

namespace
{
constexpr double PI = 3.14159265358979323846;
constexpr double EPS = 1e-12;

double normalize360(double angle)
{
    double value = std::fmod(angle, 360.0);
    if (value < 0.0)
        value += 360.0;
    if (std::abs(value - 360.0) < EPS || std::abs(value) < EPS)
        value = 0.0;
    return value;
}
}

double Calculator::degToRad(double degree)
{
    return degree * PI / 180.0;
}

double Calculator::radToDeg(double radian)
{
    return radian * 180.0 / PI;
}

bool Calculator::calculateDelta(double zA, double zB, double zC, double zD,
                                double &delta, CRotateDirection &direction,
                                QString &error)
{
    // C轴方向：ZD >= ZC -> 逆时针；ZD < ZC -> 顺时针
    direction = (zD >= zC)
            ? CRotateDirection::CounterClockwise
            : CRotateDirection::Clockwise;

    const double dc = zD - zC;

    // CD 已完全相等时无需继续修 C 轴。
    if (std::abs(dc) < EPS)
    {
        delta = 0.0;
        return true;
    }

    // 按用户给定公式：
    // D > C: delta = 90 - atan((A-B)/(D-C))
    // D < C: delta = 90 + atan((A-B)/(D-C))
    ////const double ratio = (zA - zB) / dc;
    ////const double atanDegree = radToDeg(std::atan(ratio));

    ////if (zD > zC)
    ////    delta = 90.0 - atanDegree;
    ////else
    ////    delta = 90.0 + atanDegree;

	delta = radToDeg(std::atan2( dc, (zA - zB)));

    if (!std::isfinite(delta))
    {
        error = QString::fromUtf8("δ计算失败，请检查 ABCD Z 值");
        return false;
    }

    return true;
}

ResultData Calculator::calculateFinal(const InputData &in)
{
    ResultData out;

    if (std::abs(in.R) < EPS)
    {
        out.error = QString::fromUtf8("圆镜半径 R 不能为 0");
        return out;
    }

    // theta 取最后一次测量的 AB：theta = asin((ZA-ZB)/(2R))
    const double thetaValue = (in.zA - in.zB) / (2.0 * in.R);
    if (thetaValue < -1.0 || thetaValue > 1.0)
    {
        out.error = QString::fromUtf8("θ计算失败：(ZA-ZB)/(2R) 超出 arcsin 有效范围 [-1,1]");
        return out;
    }
    out.theta = radToDeg(std::asin(thetaValue));

    // δ 符号约定：逆时针为 -，顺时针为 +。
    // 因此累计 δ = δ1 + δ2 + ... 是带符号累加值。
    out.delta = in.delta;
    out.cDirection = (in.delta >= 0.0)
            ? CRotateDirection::Clockwise
            : CRotateDirection::CounterClockwise;

    // C = C0 + 最终δ，并在 0~360° 之间循环。
    out.C1 = normalize360(in.C0 + in.delta);
    out.A1 = in.A0 + out.theta;

    out.Y1 = in.Y1Input;

    // 直径偏心
    out.Y2 = (in.diameterB - in.diameterA) / 4.0;
    out.X1 = (in.diameterC - in.diameterD) / 4.0;

    const double halfE = in.E / 2.0;

    // Y3 直接使用最终累计 δ：Y3=(E/2)*cos(δ)。
    out.Y3 = halfE * std::cos(degToRad(out.delta));

    // X2 由步骤1最终累计 δ 的方向决定：
    // 顺时针（δ>0）： +(E/2)*sin(|δ|)
    // 逆时针（δ<0）： -(E/2)*sin(|δ|)
    // 按“逆- / 顺+”的带符号 δ，等价于 (E/2)*sin(δ)。
    out.X2 = halfE * std::sin(degToRad(out.delta));

    // C/D 法向偏心补偿：用户直接输入 C偏移量、D偏移量（实测值）。
    // 定义 E' = (C - D) / 2。
    // C > D 时 E' > 0，圆心向 C 方向补偿；D > C 时 E' < 0，自动向 D 方向补偿。
    // δ 符号约定：顺时针 +，逆时针 -。
    // C方向单位向量（顺时针δ定义下）为 (-cosδ, +sinδ)，因此：
    // X3 = -E' * cosδ
    // Y4 =  E' * sinδ
    const double deltaRad = degToRad(out.delta);
    const double normalOffset = (in.cOffset - in.dOffset) / 2.0; // E'
    out.X3 = normalOffset * std::cos(deltaRad);
    out.Y4 =  -normalOffset * std::sin(deltaRad);

    out.Y = out.Y1 + out.Y2 + out.Y3 + out.Y4;
    out.X = out.X1 + out.X2 + out.X3;

    out.valid = true;
    return out;
}
