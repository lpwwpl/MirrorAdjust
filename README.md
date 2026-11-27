# MirrorAdjust

Qt 5.12.11 + CMake + C++ Widgets 示例工程。

## 当前公式

- theta = asin((A-B)/(2R))
- A1 = A0 + theta
- D > C: delta = 90° - atan((A-B)/(D-C))
- D < C: delta = 90° + atan((A-B)/(D-C))
- 顺时针：C1 = C0 + delta
- 逆时针：C1 = C0 - delta
- Y1 = H*sin(theta)
- Y2 = (B-A)/4
- X1 = (C-D)/4
- Y3 = E*cos(beta)
- X2 = E*sin(beta)
- Y = Y1 + Y2 + Y3
- X = X1 + X2

## 编译

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

若 CMake 找不到 Qt5，请在 CMakeLists.txt 中设置 CMAKE_PREFIX_PATH。
# MirrorAdjust
