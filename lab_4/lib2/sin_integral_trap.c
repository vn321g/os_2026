#include <math.h>

float sin_integral(float a, float b, float e) {
    if (e <= 0)
        return NAN;

    if (a == b)
        return 0.0f;

    float sign = 1.0f;

    if (a > b) {
        float temp = a;
        a = b;
        b = temp;
        sign = -1.0f;
    }

    double result = 0.0;

    while (a < b) {
        float h = (b - a < e) ? b - a : e;

        result += (sin(a) + sin(a + h)) * h / 2.0;

        a += h;
    }

    return (float)(sign * result);
}
