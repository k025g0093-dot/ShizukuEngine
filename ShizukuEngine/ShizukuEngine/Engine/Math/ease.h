#pragma once
#include<cmath>
#define pi 3.1415928535f

float EaseInSine(float x) {
	return 1 - cosf((x * pi) / 2);
}

float EaseOutSine(float x) {
	return sinf((x * pi) / 2);
}

float EaseOutElastic(float x) {
	float  c4 = (2 * pi) / 3;

	return x == 0
		? 0
		: x == 1
		? 1
		: pow(2, -10 * x) * sinf((x * 10 - 0.75) * c4) + 1;
}

float EaseInOutElastic(float x) {
	float  c5 = (2 * pi) / 4.5;

	return x == 0
		? 0
		: x == 1
		? 1
		: x < 0.5
		? -(pow(2, 20 * x - 10) * sinf((20 * x - 11.125) * c5)) / 2
		: (pow(2, -20 * x + 10) * sinf((20 * x - 11.125) * c5)) / 2 + 1;
}

float EaseOutBounce(float x) {
	float n1 = 7.5625;
	float d1 = 2.75;

	if (x < 1 / d1) {
		return n1 * x * x;
	}
	else if (x < 2 / d1) {
		return n1 * (x -= 1.5 / d1) * x + 0.75;
	}
	else if (x < 2.5 / d1) {
		return n1 * (x -= 2.25 / d1) * x + 0.9375;
	}
	else {
		return n1 * (x -= 2.625 / d1) * x + 0.984375;
	}
}