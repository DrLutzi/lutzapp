#ifndef TEXSYN_IMAGE_VECTOR_H
#define TEXSYN_IMAGE_VECTOR_H

#include <functional>
#include "image_scalar.h"

#ifndef TEXSYN_REMOVE_ASSERTS
#define TEXSYN_ASSERT_DIMENSIONS(dim)						DEV_ASSERT(is_initialized() && (dim)<get_nbDimensions())
#define TEXSYN_ASSERT_DIMENSIONS_AND_IN_BOUNDS(x, y, dim)	DEV_ASSERT(is_initialized() && (dim)<get_nbDimensions()\
															&& (x) < get_width() && (y)<get_width())
#define TEXSYN_ASSERT_SAME_DIMENSIONS(other)				DEV_ASSERT(is_initialized() && (other).is_initialized()\
															&& (other).get_nbDimensions() == get_nbDimensions()\
															&& (other).get_width() == get_width()\
															&& (other).get_height() == get_height())
#else
#define TEXSYN_ASSERT_DIMENSIONS(dim)
#define TEXSYN_ASSERT_DIMENSIONS_AND_IN_BOUNDS(x, y, dim)
#define TEXSYN_ASSERT_SAME_DIMENSIONS(other)
#endif

namespace TexSyn
{

template<typename T>
class ImageVector
{
public:
	using ImageScalarType=ImageScalar<T>;
	using IndexType=typename ImageScalarType::IndexType;
	using ValueType=typename ImageScalarType::ValueType;
	using VectorType=Eigen::Matrix<ValueType, Eigen::Dynamic, 1>;
	using ImageArrayType=std::vector<ImageScalarType>;

	ImageVector();
	ImageVector(const ImageScalarType &imageScalar);

	void init(	unsigned int width, unsigned int height,
				unsigned int nbDimensions, bool initToZero=false);
	bool isInitialized() const;
	bool isPixelValid(int x, int y) const;
	bool isPixelValid(IndexType index) const;

	ValueType pixelInterp(double x, double y, int d) const;

	ValueType pixel(int x, int y, int d) const;
	VectorType pixel(int x, int y) const;
	VectorType pixel(IndexType index) const;
	const ValueType &pixelRef(int x, int y, int d) const;
	ValueType &pixelRef(int x, int y, int d);

	ImageScalarType &imageScalar(int d);
	const ImageScalarType &imageScalar(int d) const;

	ImageArrayType &imageScalarArray();
	const ImageArrayType &imageScalarArray() const;

	int width() const;
	int height() const;
	unsigned int nbDimensions() const;

	void setPixel(int x, int y, int d, ValueType value);
	void setPixel(int x, int y, const VectorType &v);
	void setRect(const ImageVector<T> &rect, int x, int y);

	//Operators: between images
	ImageVector<T> &operator+=(const ImageVector<T> &other);
	ImageVector<T> &operator-=(const ImageVector<T> &other);
	ImageVector<T> &operator*=(const ImageVector<T> &other);
	ImageVector<T> &operator/=(const ImageVector<T> &other);
	ImageVector<T> &operator^=(const ImageScalar<T> &kernel);

	ImageVector<T> operator+(const ImageVector<T> &other) const;
	ImageVector<T> operator-(const ImageVector<T> &other) const;
	ImageVector<T> operator*(const ImageVector<T> &other) const;
	ImageVector<T> operator/(const ImageVector<T> &other) const;
	ImageVector<T> operator^(const ImageScalar<T> &kernel) const;

	//Operators: with a scalar
	ImageVector<T> &operator+=(const ValueType &s);
	ImageVector<T> &operator-=(const ValueType &s);
	ImageVector<T> &operator*=(const ValueType &s);
	ImageVector<T> &operator/=(const ValueType &s);

	ImageVector<T> operator+(const ValueType &s) const;
	ImageVector<T> operator-(const ValueType &s) const;
	ImageVector<T> operator*(const ValueType &s) const;
	ImageVector<T> operator/(const ValueType &s) const;

	//Operators: random access
	ImageScalar<T> &operator[](unsigned int d);
	const ImageScalar<T> &operator[](unsigned int d) const;

	void forAllPixels(const std::function<void (VectorType &)>& f);
	void forAllPixels(const std::function<void (VectorType &, int, int)>& f);

	void forAllPixels(const std::function<void (const VectorType &)>& f) const;
	void forAllPixels(const std::function<void (const VectorType &, int, int)>& f) const;

	void forAllImages(const std::function<void (ImageScalarType &)> &f);
	void forAllImages(const std::function<void (const ImageScalarType &)> &f) const;

	void forAllImages(const std::function<void (ImageScalarType &, unsigned int)> &f);
	void forAllImages(const std::function<void (const ImageScalarType &, unsigned int)> &f) const;

	void forAllImagesParallel(const std::function<void (ImageScalarType &)> &f);
	void forAllImagesParallel(const std::function<void (const ImageScalarType &)> &f) const;

	void forAllImagesParallel(const std::function<void (ImageScalarType &, unsigned int)> &f);
	void forAllImagesParallel(const std::function<void (const ImageScalarType &, unsigned int)> &f) const;

	void forAllPixelsParallel(const std::function<void (VectorType &)>& f);
	void forAllPixelsParallel(const std::function<void (VectorType &, int, int)>& f);

	void forAllPixelsParallel(const std::function<void (const VectorType &)>& f) const;
	void forAllPixelsParallel(const std::function<void (const VectorType &, int, int)>& f) const;

	//Did I make this?
	void forAllPixelsParallel(const std::function<void(ValueType &)>& f);
	void forAllPixelsParallel(const std::function<void(ValueType &, int, int)>& f);

	void forAllPixelsParallel(const std::function<void(const ValueType &)>& f) const;
	void forAllPixelsParallel(const std::function<void(const ValueType &, int, int)>& f) const;
	
	bool pixelIsValid(int x, int y) const;

protected:

	void forAllPixelsParallelThreadInfos(unsigned int &nbThreads, unsigned int &batchSize, unsigned int &batchRemainder) const;
	void forAllImagesParallelThreadInfos(unsigned int &nbThreads, unsigned int &batchSize, unsigned int &batchRemainder) const;

private:

	template <typename Operation>
	ImageVector<T> applyOperation(const ValueType& s, Operation op) const;
	// template <typename Operation> //Does not work, but I think about it a lot.
	// ImageVector<T> &applyOperation(const ValueType& s, Operation op);
	template <typename Operation>
	ImageVector<T> applyOperation(const ImageVector<T> &other, Operation op) const;
	// template <typename Operation>
	// ImageVector<T> &applyOperation(const ImageVector<T> &other, Operation op);

	struct SubImage
	{
		SubImage(ImageVector<T> &image, int startIndex, int endIndex) :
			image(image),
			startIndex(startIndex),
			endIndex(endIndex)
		{}

		ImageVector<T> &image;
		int startIndex;
		int endIndex;
	};

	struct SubImageConst
	{
		SubImageConst(const ImageVector<T> &image, int startIndex, int endIndex) :
			image(image),
			startIndex(startIndex),
			endIndex(endIndex)
		{}

		const ImageVector<T> &image;
		int startIndex;
		int endIndex;
	};

	void forAllSubImagesParallel(const std::function<void (SubImageConst)> &f);
	void forAllSubImagesParallel(const std::function<void (SubImage)> &f);
	void forAllSubImagesParallel(const std::function<void (SubImage, SubImageConst)> &f,
								 const ImageVector<T> &other1);
	void forAllSubImagesParallel(const std::function<void (SubImage, SubImageConst, SubImageConst)> &f,
								 const ImageVector<T> &other1, const ImageVector<T> &other2);

	unsigned int m_width;
	unsigned int m_height;
	ImageArrayType m_images;
};

template<typename T>
ImageVector<T>::ImageVector():
	m_width(0),
	m_height(0),
	m_images()
{}

template<typename T>
ImageVector<T>::ImageVector(const ImageScalarType &imageScalar) :
	m_width(imageScalar.width()),
	m_height(imageScalar.height()),
	m_images(1)
{
	m_images[0] = imageScalar;
}

template<typename T>
void ImageVector<T>::init(	unsigned int width, unsigned int height,
							unsigned int nbDimensions, bool initToZero)
{
	m_width = width;
	m_height = height;
	m_images.resize(nbDimensions);
	for(unsigned int i=0; i<m_images.size(); ++i)
	{
		m_images[i].init(m_width, m_height, initToZero);
	}
}

template<typename T>
bool ImageVector<T>::isInitialized() const
{
	return m_images.size() > 0;
}

template<typename T>
bool ImageVector<T>::isPixelValid(int x, int y) const
{
	return (x >= 0 && x < int(m_width) && y >= 0 && y < int(m_height));
}

template<typename T>
bool ImageVector<T>::isPixelValid(IndexType index) const
{
	return isPixelValid(index[0], index[1]);
}

template<typename T>
typename ImageVector<T>::ValueType ImageVector<T>::pixelInterp(double x, double y, int d) const
{
	TEXSYN_ASSERT_DIMENSIONS_AND_IN_BOUNDS(x, y, d);
	return m_images[d].pixelInterp(x, y);
}

template<typename T>
typename ImageVector<T>::ValueType ImageVector<T>::pixel(int x, int y, int d) const
{
	TEXSYN_ASSERT_DIMENSIONS_AND_IN_BOUNDS(x, y, d);
	return m_images[d].pixel(x, y);
}

template<typename T>
typename ImageVector<T>::VectorType ImageVector<T>::pixel(int x, int y) const
{
	TEXSYN_ASSERT_IN_BOUNDS(x, y);
	VectorType v;
	v.resize(nbDimensions());
	for(unsigned int d=0; d<nbDimensions(); ++d)
	{
		v[d]=pixel(x, y, d);
	}
	return v;
}

template<typename T>
typename ImageVector<T>::VectorType ImageVector<T>::pixel(IndexType index) const
{
	return pixel(index[0], index[1]);
}

template<typename T>
const typename ImageVector<T>::ValueType &ImageVector<T>::pixelRef(int x, int y, int d) const
{
	TEXSYN_ASSERT_DIMENSIONS_AND_IN_BOUNDS(x, y, d);
	return m_images[d].get_pixelRef(x, y);
}

template<typename T>
typename ImageVector<T>::ValueType &ImageVector<T>::pixelRef(int x, int y, int d)
{
	TEXSYN_ASSERT_DIMENSIONS_AND_IN_BOUNDS(x, y, d);
	return m_images[d].get_pixelRef(x, y);
}

template<typename T>
typename ImageVector<T>::ImageScalarType &ImageVector<T>::imageScalar(int d)
{
	TEXSYN_ASSERT_DIMENSIONS(d);
	return m_images[d];
}

template<typename T>
const typename ImageVector<T>::ImageScalarType &ImageVector<T>::imageScalar(int d) const
{
	TEXSYN_ASSERT_DIMENSIONS(d);
	return m_images[d];
}

template<typename T>
typename ImageVector<T>::ImageArrayType &ImageVector<T>::imageScalarArray()
{
	return m_images;
}

template<typename T>
const typename ImageVector<T>::ImageArrayType &ImageVector<T>::imageScalarArray() const
{
	return m_images;
}

template<typename T>
int ImageVector<T>::width() const
{
	return m_width;
}

template<typename T>
int ImageVector<T>::height() const
{
	return m_height;
}

template<typename T>
unsigned int ImageVector<T>::nbDimensions() const
{
	return m_images.size();
}

template<typename T>
void ImageVector<T>::setPixel(int x, int y, int d, ValueType value)
{
	TEXSYN_ASSERT_DIMENSIONS_AND_IN_BOUNDS(x, y, d);
	m_images[d].setPixel(x, y, value);
	return;
}

template<typename T>
void ImageVector<T>::setPixel(int x, int y, const VectorType &v)
{
	TEXSYN_ASSERT_IN_BOUNDS(x, y);
	for(unsigned int i=0; i<v.size(); ++i)
	{
		setPixel(x, y, i, v[i]);
	}
	return;
}

template <typename T>
void ImageVector<T>::setRect(const ImageVector<T> &rect, int x, int y)
{
	TEXSYN_ASSERT_RECT_IN_BOUNDS(rect, x, y);

	forAllImages
	(
		[&](ImageScalar<T> &img, int d) { img.setRect(rect.imageScalar(d), x, y); }
	);
}

template<typename T>
ImageVector<T> &ImageVector<T>::operator+=(const ImageVector<T> &other)
{
	auto for_image_range = [](SubImage subImage, SubImageConst subImageOther)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			subImage.image[i] += subImageOther.image[i];
		}
	};

	forAllSubImagesParallel(for_image_range, other);
	return *this;
}

template<typename T>
ImageVector<T> &ImageVector<T>::operator-=(const ImageVector<T> &other)
{
	auto for_image_range = [](SubImage subImage, SubImageConst subImageOther)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			subImage.image[i] -= subImageOther.image[i];
		}
	};

	forAllSubImagesParallel(for_image_range, other);
	return *this;
}

template<typename T>
ImageVector<T> &ImageVector<T>::operator*=(const ImageVector<T> &other)
{
	auto for_image_range = [](SubImage subImage, SubImageConst subImageOther)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			subImage.image[i] *= subImageOther.image[i];
		}
	};

	forAllSubImagesParallel(for_image_range, other);
	return *this;
}

template<typename T>
ImageVector<T> &ImageVector<T>::operator/=(const ImageVector<T> &other)
{
	auto for_image_range = [](SubImage subImage, SubImageConst subImageOther)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			subImage.image[i] /= subImageOther.image[i];
		}
	};

	forAllSubImagesParallel(for_image_range, other);
	return *this;
}

template<typename T>
ImageVector<T> &ImageVector<T>::operator^=(const ImageScalar<T> &kernel)
{
	auto for_image_range = [kernel](SubImage subImage)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			subImage.image[i] ^= kernel;
		}
	};

	forAllSubImagesParallel(for_image_range);
	return *this;
}

template<typename T>
ImageVector<T> ImageVector<T>::operator+(const ImageVector<T> &other) const
{
	return applyOperation(other, std::plus());
}

template<typename T>
ImageVector<T> ImageVector<T>::operator-(const ImageVector<T> &other) const
{
	return applyOperation(other, std::minus());
}

template<typename T>
ImageVector<T> ImageVector<T>::operator*(const ImageVector<T> &other) const
{
	return applyOperation(other, std::multiplies());
}

template<typename T>
ImageVector<T> ImageVector<T>::operator/(const ImageVector<T> &other) const
{
	return applyOperation(other, std::divides());
}

template<typename T>
ImageVector<T> ImageVector<T>::operator^(const ImageScalar<T> &kernel) const
{
	auto for_image_range = [kernel](SubImage subImage)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			subImage.image[i] ^= kernel;
		}
	};

	ImageVector<T> output = *this;
	output.forAllSubImagesParallel(for_image_range);
	return output;
}

//Operators: with a scalar
template<typename T>
ImageVector<T> &ImageVector<T>::operator+=(const ValueType &s)
{
	auto for_image_range = [s](SubImage subImage)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			subImage.image[i] += s;
		}
	};

	forAllSubImagesParallel(for_image_range);
	return *this;
}

template<typename T>
ImageVector<T> &ImageVector<T>::operator-=(const ValueType &s)
{
	auto for_image_range = [s](SubImage subImage)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			subImage.image[i] -= s;
		}
	};

	forAllSubImagesParallel(for_image_range);
	return *this;
}

template<typename T>
ImageVector<T> &ImageVector<T>::operator*=(const ValueType &s)
{
	auto for_image_range = [s](SubImage subImage)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			subImage.image[i] *= s;
		}
	};

	forAllSubImagesParallel(for_image_range);
	return *this;
}

template<typename T>
ImageVector<T> &ImageVector<T>::operator/=(const ValueType &s)
{
	auto for_image_range = [s](SubImage subImage)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			subImage.image[i] /= s;
		}
	};

	forAllSubImagesParallel(for_image_range);
	return *this;
}

template<typename T>
ImageVector<T> ImageVector<T>::operator+(const ValueType &s) const
{
	return applyOperation(s, std::plus());
}

template<typename T>
ImageVector<T> ImageVector<T>::operator-(const ValueType &s) const
{
	return applyOperation(s, std::minus());
}

template<typename T>
ImageVector<T> ImageVector<T>::operator*(const ValueType &s) const
{
	return applyOperation(s, std::multiplies());
}

template<typename T>
ImageVector<T> ImageVector<T>::operator/(const ValueType &s) const
{
	return applyOperation(s, std::divides());
}

template<typename T>
ImageScalar<T> &ImageVector<T>::operator[](unsigned int d)
{
	TEXSYN_ASSERT_DIMENSIONS(d);
	return imageScalar(d);
}

template<typename T>
const ImageScalar<T> &ImageVector<T>::operator[](unsigned int d) const
{
	TEXSYN_ASSERT_DIMENSIONS(d);
	return imageScalar(d);
}

template<typename T>
void ImageVector<T>::forAllPixels(const std::function<void (VectorType &)>& f)
{
	VectorType v;
	v.resize(nbDimensions());
	for(int y=0; y<m_height; ++y)
	{
		for(int x=0; x<m_width; ++x)
		{
			v = pixel(x, y);
			f(v);
			setPixel(x, y, v);
		}
	}
}

template<typename T>
void ImageVector<T>::forAllPixels(const std::function<void (VectorType &, int, int)>& f)
{
	VectorType v;
	v.resize(nbDimensions());
	for(int y=0; unsigned(y)<m_height; ++y)
	{
		for(int x=0; unsigned(x)<m_width; ++x)
		{
			v = pixel(x, y);
			f(v, x, y);
			setPixel(x, y, v);
		}
	}
}

template<typename T>
void ImageVector<T>::forAllPixels(const std::function<void (const VectorType &)>& f) const
{
	VectorType v;
	v.resize(nbDimensions());
	for(int y=0; unsigned(y)<m_height; ++y)
	{
		for(int x=0; unsigned(x)<m_width; ++x)
		{
			v = pixel(x, y);
			f(v);
		}
	}
}

template<typename T>
void ImageVector<T>::forAllPixels(const std::function<void (const VectorType &, int, int)>& f) const
{
	VectorType v;
	v.resize(nbDimensions());
	for(int y=0; unsigned(y)<m_height; ++y)
	{
		for(int x=0; unsigned(x)<m_width; ++x)
		{
			v = pixel(x, y);
			f(v, x, y);
		}
	}
}

template<typename T>
void ImageVector<T>::forAllImages(const std::function<void (ImageScalarType &)> &f)
{
	for(unsigned int i=0; i<nbDimensions(); ++i)
	{
		f((*this)[i]);
	}
}

template<typename T>
void ImageVector<T>::forAllImages(const std::function<void (const ImageScalarType &)> &f) const
{
	for(unsigned int i=0; i<nbDimensions(); ++i)
	{
		f((*this)[i]);
	}
}

template<typename T>
void ImageVector<T>::forAllImages(const std::function<void (ImageScalarType &, unsigned int)> &f)
{
	for(unsigned int i=0; i<nbDimensions(); ++i)
	{
		f((*this)[i], i);
	}
}

template<typename T>
void ImageVector<T>::forAllImages(const std::function<void (const ImageScalarType &, unsigned int)> &f) const
{
	for(unsigned int i=0; i<nbDimensions(); ++i)
	{
		f((*this)[i], i);
	}
}

template<typename T>
void ImageVector<T>::forAllImagesParallel(const std::function<void (ImageScalarType &)> &f)
{
	TEXSYN_ASSERT_INITIALIZED();
	forAllSubImagesParallel([&] (SubImage subImage)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			f(subImage.image[i]);
		}
	});
}

template<typename T>
void ImageVector<T>::forAllImagesParallel(const std::function<void (const ImageScalarType &)> &f) const
{
	TEXSYN_ASSERT_INITIALIZED();
	forAllSubImagesParallel([&] (SubImageConst subImage)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			f(subImage.image[i]);
		}
	});
}

template<typename T>
void ImageVector<T>::forAllImagesParallel(const std::function<void (ImageScalarType &, unsigned int)> &f)
{
	TEXSYN_ASSERT_INITIALIZED();
	forAllSubImagesParallel([&] (SubImage subImage)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			f(subImage.image[i], i);
		}
	});
}

template<typename T>
void ImageVector<T>::forAllImagesParallel(const std::function<void (const ImageScalarType &, unsigned int)> &f) const
{
	TEXSYN_ASSERT_INITIALIZED();
	forAllSubImagesParallel([&] (SubImageConst subImage)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			f(subImage.image[i], i);
		}
	});
}

template<typename T>
void ImageVector<T>::forAllPixelsParallel(const std::function<void (VectorType &)>& f)
{
#ifdef NO_THREADS
	forAllPixels(f);
#else
	TEXSYN_ASSERT_INITIALIZED();
	unsigned int nbThreads, batchSize, batchRemainder;
	forAllPixelsParallelThreadInfos(nbThreads, batchSize, batchRemainder);

	std::vector<std::thread> threads;
	threads.reserve(nbThreads);

	auto func_apply_range = [this, f] (int startIndex, int nbElements)
	{
		int startX = startIndex%width();
		int startY = startIndex/width();
		int count = 0;
		for(int y=startY; y<m_height; ++y)
		{
			for(int x=startX; x<m_width; ++x)
			{
				VectorType v = pixel(x, y);
				f(v);
				setPixel(x, y, v);
				++count;
				if(count >= nbElements)
				{
					return;
				}
			}
		}
	};

	//Apply f on contiguous sections of the vector
	for(unsigned i=0; i<nbThreads; ++i)
	{
		int startIndex = i * batchSize;
		threads.push_back(std::thread(func_apply_range, startIndex, batchSize));
	}

	// Apply f to the rest of the elements
	int startIndex = nbThreads * batchSize;
	func_apply_range(startIndex, batchRemainder);

	//Barrier to finish all threads
	for(unsigned i=0; i<nbThreads; ++i)
	{
		threads[i].join();
	}
#endif
}

template<typename T>
void ImageVector<T>::forAllPixelsParallel(const std::function<void (VectorType &, int, int)>& f)
{
#ifdef NO_THREADS
	forAllPixels(f);
#else
	TEXSYN_ASSERT_INITIALIZED();
	unsigned int nbThreads, batchSize, batchRemainder;
	forAllPixelsParallelThreadInfos(nbThreads, batchSize, batchRemainder);

	std::vector<std::thread> threads;
	threads.reserve(nbThreads);

	auto func_apply_range = [this, f] (int startIndex, int nbElements)
	{
		int startX = startIndex%width();
		int startY = startIndex/width();
		int count = 0;
		for(int y=startY; y<m_height; ++y)
		{
			for(int x=startX; x<m_width; ++x)
			{
				VectorType v = pixel(x, y);
				f(v, x, y);
				setPixel(x, y, v);
				++count;
				if(count >= nbElements)
				{
					return;
				}
			}
		}
	};

	//Apply f on contiguous sections of the vector
	for(unsigned i=0; i<nbThreads; ++i)
	{
		int startIndex = i * batchSize;
		threads.push_back(std::thread(func_apply_range, startIndex, batchSize));
	}

	// Apply f to the rest of the elements
	int startIndex = nbThreads * batchSize;
	func_apply_range(startIndex, batchRemainder);

	//Barrier to finish all threads
	for(unsigned i=0; i<nbThreads; ++i)
	{
		threads[i].join();
	}
#endif
}

template<typename T>
void ImageVector<T>::forAllPixelsParallel(const std::function<void (const VectorType &)>& f) const
{
#ifdef NO_THREADS
	forAllPixels(f);
#else
	TEXSYN_ASSERT_INITIALIZED();
	unsigned int nbThreads, batchSize, batchRemainder;
	forAllPixelsParallelThreadInfos(nbThreads, batchSize, batchRemainder);

	std::vector<std::thread> threads;
	threads.reserve(nbThreads);

	auto func_apply_range = [this, f] (int startIndex, int nbElements)
	{
		int startX = startIndex%width();
		int startY = startIndex/width();
		int count = 0;
		for(int y=startY; y<m_height; ++y)
		{
			for(int x=startX; x<m_width; ++x)
			{
				VectorType v = pixel(x, y);
				f(v);
				++count;
				if(count >= nbElements)
				{
					return;
				}
			}
		}
	};

	//Apply f on contiguous sections of the vector
	for(unsigned i=0; i<nbThreads; ++i)
	{
		int startIndex = i * batchSize;
		threads.push_back(std::thread(func_apply_range, startIndex, batchSize));
	}

	// Apply f to the rest of the elements
	int startIndex = nbThreads * batchSize;
	func_apply_range(startIndex, batchRemainder);

	//Barrier to finish all threads
	for(unsigned i=0; i<nbThreads; ++i)
	{
		threads[i].join();
	}
#endif
}

template<typename T>
void ImageVector<T>::forAllPixelsParallel(const std::function<void (const VectorType &, int, int)>& f) const
{
#ifdef NO_THREADS
	forAllPixels(f);
#else
	TEXSYN_ASSERT_INITIALIZED();
	unsigned int nbThreads, batchSize, batchRemainder;
	forAllPixelsParallelThreadInfos(nbThreads, batchSize, batchRemainder);

	std::vector<std::thread> threads;
	threads.reserve(nbThreads);

	auto func_apply_range = [this, f] (int startIndex, int nbElements)
	{
		int startX = startIndex%width();
		int startY = startIndex/width();
		int count = 0;
		for(int y=startY; y<m_height; ++y)
		{
			for(int x=startX; x<m_width; ++x)
			{
				VectorType v = pixel(x, y);
				f(v, x, y);
				++count;
				if(count >= nbElements)
				{
					return;
				}
			}
		}
	};

	//Apply f on contiguous sections of the vector
	for(unsigned i=0; i<nbThreads; ++i)
	{
		int startIndex = i * batchSize;
		threads.push_back(std::thread(func_apply_range, startIndex, batchSize));
	}

	// Apply f to the rest of the elements
	int startIndex = nbThreads * batchSize;
	func_apply_range(startIndex, batchRemainder);

	//Barrier to finish all threads
	for(unsigned i=0; i<nbThreads; ++i)
	{
		threads[i].join();
	}
#endif
}

template <typename T>
void ImageVector<T>::forAllPixelsParallel(const std::function<void(ValueType &)> &f)
{
	forAllSubImagesParallel([&f](ImageScalar<T> &image) { image.forAllPixelsParallel(f); });
}

template <typename T>
void ImageVector<T>::forAllPixelsParallel(const std::function<void(ValueType &, int, int)> &f)
{
	forAllSubImagesParallel([&f](ImageScalar<T> &image) { image.forAllPixelsParallel(f); });
}

template <typename T>
void ImageVector<T>::forAllPixelsParallel(const std::function<void(const ValueType &)> &f) const
{
	forAllSubImagesParallel([&f](const ImageScalar<T> &image) { image.forAllPixelsParallel(f); });
}

template <typename T>
void ImageVector<T>::forAllPixelsParallel(const std::function<void(const ValueType &, int, int)> &f) const
{
	forAllSubImagesParallel([&f](const ImageScalar<T> &image) { image.forAllPixelsParallel(f); });
}

template<typename T>
bool ImageVector<T>::pixelIsValid(int x, int y) const
{
	return x>=0 && x<m_width && y>=0 && y<m_height;
}

template<typename T>
inline void ImageVector<T>::forAllPixelsParallelThreadInfos(unsigned int &nbThreads, unsigned int &batchSize, unsigned int &batchRemainder) const
{
	unsigned int nbThreadsHint = std::thread::hardware_concurrency();
	nbThreads = nbThreadsHint == 0 ? 8 : (nbThreadsHint);
	batchSize = (width() * height()) / nbThreads;
	batchRemainder = (width() * height()) % nbThreads;
}

template<typename T>
inline void ImageVector<T>::forAllImagesParallelThreadInfos(unsigned int &nbThreads, unsigned int &batchSize, unsigned int &batchRemainder) const
{
	unsigned int nbThreadsHint = std::thread::hardware_concurrency();
	nbThreads = nbThreadsHint == 0 ? 8 : (nbThreadsHint);
	batchSize = m_images.size() / nbThreads;
	batchRemainder = m_images.size() % nbThreads;
}

template<typename T>
void ImageVector<T>::forAllSubImagesParallel(const std::function<void (SubImageConst)> &f)
{
	TEXSYN_ASSERT_INITIALIZED();
	unsigned int nbThreads, batchSize, batchRemainder;
	forAllImagesParallelThreadInfos(nbThreads, batchSize, batchRemainder);

	std::vector<std::thread> threads;
	threads.reserve(nbThreads);

	//Apply f on contiguous sections of the vector
	for(unsigned i=0; i<nbThreads; ++i)
	{
		int startIndex = i * batchSize;
		int endIndex = startIndex + batchSize;
		SubImageConst subImage(*this, startIndex, endIndex);
		threads.push_back(std::thread(f, subImage));
	}

	// Apply f to the rest of the elements
	int startIndex = nbThreads * batchSize;
	int endIndex = startIndex + batchRemainder;
	SubImageConst subImage(*this, startIndex, endIndex);
	f(subImage);

	//Barrier to finish all threads
	for(unsigned i=0; i<nbThreads; ++i)
	{
		threads[i].join();
	}
}

template<typename T>
void ImageVector<T>::forAllSubImagesParallel(const std::function<void (SubImage)> &f)
{
	TEXSYN_ASSERT_INITIALIZED();
	unsigned int nbThreads, batchSize, batchRemainder;
	forAllImagesParallelThreadInfos(nbThreads, batchSize, batchRemainder);

	std::vector<std::thread> threads;
	threads.reserve(nbThreads);

	//Apply f on contiguous sections of the vector
	for(unsigned i=0; i<nbThreads; ++i)
	{
		int startIndex = i * batchSize;
		int endIndex = startIndex + batchSize;
		SubImage subImage(*this, startIndex, endIndex);
		threads.push_back(std::thread(f, subImage));
	}

	// Apply f to the rest of the elements
	int startIndex = nbThreads * batchSize;
	int endIndex = startIndex + batchRemainder;
	SubImage subImage(*this, startIndex, endIndex);
	f(subImage);

	//Barrier to finish all threads
	for(unsigned i=0; i<nbThreads; ++i)
	{
		threads[i].join();
	}
}

template<typename T>
void ImageVector<T>::forAllSubImagesParallel(	const std::function<void (SubImage, SubImageConst)> &f,
												const ImageVector<T> &other1)
{
	TEXSYN_ASSERT_SAME_DIMENSIONS(other1);
	unsigned int nbThreads, batchSize, batchRemainder;
	forAllImagesParallelThreadInfos(nbThreads, batchSize, batchRemainder);

	std::vector<std::thread> threads;
	threads.reserve(nbThreads);

	//Apply f on contiguous sections of the vector
	for(unsigned i=0; i<nbThreads; ++i)
	{
		int startIndex = i * batchSize;
		int endIndex = startIndex + batchSize;
		SubImage subImage(*this, startIndex, endIndex);
		SubImageConst subImageOther1(other1, startIndex, endIndex);
		threads.push_back(std::thread(f, subImage, subImageOther1));
	}

	// Apply f to the rest of the elements
	int startIndex = nbThreads * batchSize;
	int endIndex = startIndex + batchRemainder;
	SubImage subImage(*this, startIndex, endIndex);
	SubImageConst subImageOther1(other1, startIndex, endIndex);
	f(subImage, subImageOther1);

	//Barrier to finish all threads
	for(unsigned i=0; i<nbThreads; ++i)
	{
		threads[i].join();
	}
}

template<typename T>
void ImageVector<T>::forAllSubImagesParallel(	const std::function<void (SubImage, SubImageConst, SubImageConst)> &f,
												const ImageVector<T> &other1, const ImageVector<T> &other2)
{
	TEXSYN_ASSERT_SAME_DIMENSIONS(other1);
	TEXSYN_ASSERT_SAME_DIMENSIONS(other2);
	unsigned int nbThreads, batchSize, batchRemainder;
	forAllImagesParallelThreadInfos(nbThreads, batchSize, batchRemainder);

	std::vector<std::thread> threads;
	threads.reserve(nbThreads);

	//Apply f on contiguous sections of the vector
	for(unsigned i=0; i<nbThreads; ++i)
	{
		int startIndex = i * batchSize;
		int endIndex = startIndex + batchSize;
		SubImage subImage(*this, startIndex, endIndex);
		SubImageConst subImageOther1(other1, startIndex, endIndex);
		SubImageConst subImageOther2(other2, startIndex, endIndex);
		threads.push_back(std::thread(f, subImage, subImageOther1, subImageOther2));
	}

	// Apply f to the rest of the elements
	int startIndex = nbThreads * batchSize;
	int endIndex = startIndex + batchRemainder;
	SubImage subImage(*this, startIndex, endIndex);
	SubImageConst subImageOther1(other1, startIndex, endIndex);
	SubImageConst subImageOther2(other2, startIndex, endIndex);
	f(subImage, subImageOther1, subImageOther2);

	//Barrier to finish all threads
	for(unsigned i=0; i<nbThreads; ++i)
	{
		threads[i].join();
	}
}

template<typename T>
template<typename Operation>
ImageVector<T> ImageVector<T>::applyOperation(const ValueType &s, Operation op) const
{
	auto for_image_range = [op, s](SubImage subImage, SubImageConst subImageOther)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			subImage.image[i] = op(subImageOther.image[i], s);
		}
	};

	ImageVector<T> output;
	output.init(width(), height(), nbDimensions());
	output.forAllSubImagesParallel(for_image_range, *this);
	return output;
}

template<typename T>
template<typename Operation>
ImageVector<T> ImageVector<T>::applyOperation(const ImageVector<T> &other, Operation op) const
{
	auto for_image_range = [op](SubImage subImage, SubImageConst subImageOther1, SubImageConst subImageOther2)
	{
		for(int i=subImage.startIndex; i<subImage.endIndex; ++i)
		{
			subImage.image[i] = op(subImageOther1.image[i], subImageOther2.image[i]);
		}
	};

	ImageVector<T> output;
	output.init(width(), height(), nbDimensions());
	output.forAllSubImagesParallel(for_image_range, *this, other);
	return output;
}

}

#endif // TEXSYN_IMAGE_VECTOR_H
