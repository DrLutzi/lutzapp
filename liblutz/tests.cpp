#include "tests.h"
#include "image_vector.h"

bool imageVectorTests()
{
	bool b = true;

	TexSyn::ImageScalar<size_t> imageScalar, imageScalar2;
	imageScalar.init(256, 512, true);
	imageScalar2.init(256, 512, true);
	imageScalar.setPixel(255, 511, 3);

	imageScalar *= 3.0;
	assert(b &= imageScalar.pixel(255, 511) == 9.0);

	TexSyn::ImageScalar<size_t> imageScalar3 = imageScalar + imageScalar2;
	assert(b &= imageScalar3.pixel(255, 511) == 9.0);

	TexSyn::ImageVector<double> imageVector;
	imageVector.init(512, 512, 5, true);
	assert(b &= imageVector.pixel(511, 511, 4) == 0.0);
	imageVector.setPixel(0, 0, 0, 5.0);
	assert(b &= imageVector.pixel(0, 0, 0) == 5.0);

	TexSyn::ImageVector<double> imageVector2;
	imageVector2.init(512, 512, 5, true);
	imageVector2.setPixel(0, 0, 0, 2.0);

	imageVector *= 3.0;
	assert(b &= imageVector.pixel(0, 0, 0) == 15.0);
	imageVector /= 3.0;
	assert(b &= imageVector.pixel(0, 0, 0) == 5.0);
	imageVector += 3.0;
	assert(b &= imageVector.pixel(0, 0, 0) == 8.0);
	imageVector -= 3.0;
	assert(b &= imageVector.pixel(0, 0, 0) == 5.0);

	imageVector.setPixel(511, 0, 2, 8.0);

	imageVector.operator=(imageVector*2.0);
	assert(b &= imageVector.pixel(511, 0, 2) == 16.0);

	imageVector.operator=(imageVector/2.0);
	assert(b &= imageVector.pixel(511, 0, 2) == 8.0);

	imageVector.operator=(imageVector+2.0);
	assert(b &= imageVector.pixel(511, 0, 2) == 10.0);

	imageVector.operator=(imageVector-2.0);
	assert(b &= imageVector.pixel(511, 0, 2) == 8.0);

	assert(b &= imageVector.pixel(0, 0, 0) == 5.0);

	imageVector.setPixel(0, 0, 1, 4.0);
	imageVector2.setPixel(0, 0, 1, 4.0);
	assert(b &= (imageVector *= imageVector2).pixel(0, 0, 1) == 16.0);
	assert(b &= (imageVector += imageVector2).pixel(0, 0, 1) == 20.0);
	assert(b &= (imageVector /= imageVector2).pixel(0, 0, 1) == 5.0);
	assert(b &= (imageVector -= imageVector2).pixel(0, 0, 1) == 1.0);

	assert(b &= (imageVector * imageVector2).pixel(0, 0, 1) == 4.0);
	assert(b &= (imageVector + imageVector2).pixel(0, 0, 1) == 5.0);
	assert(b &= (imageVector - imageVector2).pixel(0, 0, 1) == -3.0);
	assert(b &= (imageVector / imageVector2).pixel(0, 0, 1) == 0.25);

	return b;
}
