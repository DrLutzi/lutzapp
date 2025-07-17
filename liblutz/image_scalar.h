#ifndef TEXSYN_IMAGE_SCALAR_H
#define TEXSYN_IMAGE_SCALAR_H

#include <functional>
#include <vector>
#include <thread>
#include <iostream>
#include <vector>
#include <eigen3/Eigen/Core>

#define TEXSYN_REMOVE_ASSERTS
#ifndef TEXSYN_REMOVE_ASSERTS
#define TEXSYN_ASSERT_INITIALIZED()		assert(is_initialized())
#define TEXSYN_ASSERT_SAME_SIZE(other) 	assert(is_initialized() && other.is_initialized()\
										&& get_width() == other.get_width()\
										&& get_height() == other.get_height())
#define TEXSYN_ASSERT_IN_BOUNDS(x, y)	assert(is_initialized() && (x)<get_width() && (y)<get_height())
#define TEXSYN_ASSERT_RECT_IN_BOUNDS(rect, x, y)   assert(is_initialized() && (rect).is_initialized()\
                                                  && (x)<get_width() && (x)+(rect).get_width()<get_width()\
                                                  && (y)<get_height() && (y)+(rect).get_height()<get_height())
#define TEXSYN_ASSERT_KERNEL_SUITABLE(kernel) assert((kernel).is_initialized() \
											  && (kernel).get_width() == (kernel).get_height() \
											  && (kernel).get_width() % 2 == 1)
#else
#define TEXSYN_ASSERT_INITIALIZED()
#define TEXSYN_ASSERT_SAME_SIZE(other)
#define TEXSYN_ASSERT_IN_BOUNDS(x, y)
#define TEXSYN_ASSERT_RECT_IN_BOUNDS(rect, x, y)
#define TEXSYN_ASSERT_KERNEL_SUITABLE(kernel)
#endif

namespace TexSyn
{

template<typename T>
class ImageScalar
{
public:
	using ValueType=T;
    using ArrayType=std::vector<T>;
    using IndexType=Eigen::Vector2i;

	ImageScalar();

	void init(unsigned int width, unsigned int height, bool initToZero=false);
	bool isInitialized() const;
	ValueType pixel(int x, int y) const;
	ValueType pixel(IndexType index) const;

	ValueType pixelInterp(double x, double y) const;

	const ValueType &pixelRef(IndexType index) const;
	ValueType &pixelRef(IndexType index);
	const ValueType &pixelRef(int x, int y) const;
	ValueType &pixelRef(int x, int y);

	int width() const;
	int height() const;

	void setPixel(int x, int y, ValueType value);
	void setRect(const ImageScalar &subImage, int size, int y);

	const ArrayType &array() const;
	ArrayType &array();
	
	bool isPixelValid(int x, int y) const;
	bool isPixelValid(IndexType index) const;

	//Iterators
	using Iterator = typename ArrayType::iterator;
	using ConstIterator = typename ArrayType::const_iterator;


	Iterator begin() {return m_data.begin();}
	ConstIterator begin() const {return m_data.begin();}
	Iterator end() {return m_data.end();}
	ConstIterator end() const {return m_data.end();}

	//Lambda traversal

	/// @brief iterates through the image, width first, and applies f to all of its values
	/// @param f function that takes a DataType reference/value and returns nothing
	void forAllPixels(const std::function<void(ValueType &)>& f);

	/// @brief iterates through the image, width first, and applies f to all of its values
	/// @param f function that takes a DataType reference/value and the x and y coordinates, and returns nothing
	void forAllPixels(const std::function<void(ValueType &, int, int)>& f);

	//Lambda traversal (const)
	void forAllPixels(const std::function<void(const ValueType &)>& f) const;
	void forAllPixels(const std::function<void(const ValueType &, int, int)>& f) const;

	//Lambda traversal (parallel)
	/// @brief iterates through the image in parallel and applies f to all of its values
	/// @param f function that takes a DataType reference/value and returns nothing
	void forAllPixelsParallel(const std::function<void(ValueType &)>& f);

	/// @brief iterates through the image in parallel and applies f to all of its values
	/// @param f function that takes a DataType reference/value and the x and y coordinates, and returns nothing
	void forAllPixelsParallel(const std::function<void(ValueType &, int, int)>& f);

	//Lambda traversal (parallel const)
	void forAllPixelsParallel(const std::function<void(const ValueType &)>& f) const;
	void forAllPixelsParallel(const std::function<void(const ValueType &, int, int)>& f) const;

	//Operators: between images
	ImageScalar<T> &operator+=(const ImageScalar<T> &other);
	ImageScalar<T> &operator-=(const ImageScalar<T> &other);
	ImageScalar<T> &operator*=(const ImageScalar<T> &other);
	ImageScalar<T> &operator/=(const ImageScalar<T> &other);
	ImageScalar<T> &operator^=(const ImageScalar<T> &kernel);

	ImageScalar<T> operator+(const ImageScalar<T> &other) const;
	ImageScalar<T> operator-(const ImageScalar<T> &other) const;
	ImageScalar<T> operator*(const ImageScalar<T> &other) const;
	ImageScalar<T> operator/(const ImageScalar<T> &other) const;
	ImageScalar<T> operator^(const ImageScalar<T> &kernel) const;

	//Operators: with a scalar
	ImageScalar<T> &operator+=(const ValueType &s);
	ImageScalar<T> &operator-=(const ValueType &s);
	ImageScalar<T> &operator*=(const ValueType &s);
	ImageScalar<T> &operator/=(const ValueType &s);

	ImageScalar<T> operator+(const ValueType &s) const;
	ImageScalar<T> operator-(const ValueType &s) const;
	ImageScalar<T> operator*(const ValueType &s) const;
	ImageScalar<T> operator/(const ValueType &s) const;

protected:
	void forAllPixelsParallelThreadInfos(unsigned int &nbThreads, unsigned int &batchSize, unsigned int &batchRemainder) const;

private:

	void inline toXYFromI(int i, int &x, int &y) const {x = i%m_width; y=i/m_width;}
	void inline toIFromXY(int &i, int x, int y) const {i = y*m_width + x;}

	template <typename Operation>
	ImageScalar<T> applyOperation(const ValueType& s, Operation op) const;
	template <typename Operation>
	ImageScalar<T> &applyOperation(const ValueType& s, Operation op);
	template <typename Operation>
	ImageScalar<T> applyOperation(const ImageScalar<T> &other, Operation op) const;
	template <typename Operation>
	ImageScalar<T> &applyOperation(const ImageScalar<T> &other, Operation op);

	unsigned int m_width;
	unsigned int m_height;
	ArrayType m_data;
};

template<typename T>
ImageScalar<T>::ImageScalar():
	m_width(0),
	m_height(0),
	m_data()
{}

template<typename T>
void ImageScalar<T>::init(unsigned int width, unsigned int height, bool initToZero)
{
	m_width = width;
    m_height = height;
    m_data.resize(m_width * m_height);

    if (initToZero)
    {
        std::fill(m_data.begin(), m_data.end(), ValueType{});
    }
}

template<typename T>
bool ImageScalar<T>::isInitialized() const
{
	return m_data.size() > 0;
}

template<typename T>
typename ImageScalar<T>::ValueType ImageScalar<T>::pixel(IndexType pos) const
{
	return pixel(pos[0], pos[1]);
}

template<typename T>
typename ImageScalar<T>::ValueType ImageScalar<T>::pixel(int x, int y) const
{
	TEXSYN_ASSERT_IN_BOUNDS(x, y);
	int i;
	toIFromXY(i, x, y);
	return m_data[i];
}

template<typename T>
typename ImageScalar<T>::ValueType ImageScalar<T>::pixelInterp(double x, double y) const
{
	x = std::clamp(x, 0.0, 1.0);
	y = std::clamp(y, 0.0, 1.0);
	ValueType pix00, pix01, pix10, pix11;
	IndexType p00, p01, p10, p11;
	double fracX, fracY;
	unsigned int w = width()-1, h = height()-1;
	double xImage = x*w, yImage = y*h;
	p00[0] = floor(xImage);
	p00[1] = floor(yImage);
	p01[0] = p00[0];
	p01[1] = ceil(yImage);
	p10[0] = ceil(xImage);
	p10[1] = p00[1];
	p11[0] = p10[0];
	p11[1] = p01[1];
	pix00 = pixel(p00);
	pix01 = pixel(p01);
	pix10 = pixel(p10);
	pix11 = pixel(p11);
	fracX = xImage - double(p00[0]);
	fracY = yImage - double(p00[1]);
	return		pix00 * (1.0-fracX)*(1.0-fracY)
			+	pix01 * (1.0-fracX)*fracY
			+	pix10 * fracX*(1.0-fracY)
			+	pix11 * fracX*fracY;
}

template<typename T>
const typename ImageScalar<T>::ValueType &ImageScalar<T>::pixelRef(IndexType pos) const
{
	return pixelRef(pos[0], pos[1]);
}

template<typename T>
typename ImageScalar<T>::ValueType &ImageScalar<T>::pixelRef(IndexType pos)
{
	return pixelRef(pos[0], pos[1]);
}

template<typename T>
const typename ImageScalar<T>::ValueType &ImageScalar<T>::pixelRef(int x, int y) const
{
	TEXSYN_ASSERT_IN_BOUNDS(x, y);
	int i;
	toIFromXY(i, x, y);
	return m_data[i];
}

template<typename T>
typename ImageScalar<T>::ValueType &ImageScalar<T>::pixelRef(int x, int y)
{
	TEXSYN_ASSERT_IN_BOUNDS(x, y);
	int i;
	toIFromXY(i, x, y);
	return m_data[i];
}

template<typename T>
int ImageScalar<T>::width() const
{
	return m_width;
}

template<typename T>
int ImageScalar<T>::height() const
{
	return m_height;
}

template<typename T>
void ImageScalar<T>::setPixel(int x, int y, ValueType value)
{
	TEXSYN_ASSERT_IN_BOUNDS(x, y);
	int i;
	toIFromXY(i, x, y);
	m_data[i] = value;
	return;
}

template <typename T>
void ImageScalar<T>::setRect(const ImageScalar<T> &subImage, int x, int y)
{
	TEXSYN_ASSERT_RECT_IN_BOUNDS(subImage, x, y);

	const int hardware_threads = std::thread::hardware_concurrency();
	const int n_threads = std::min(subImage.height(), hardware_threads == 0 ? 8 : hardware_threads);
	const int block_size = subImage.height() / n_threads;
	const int remaining_size = subImage.height() % n_threads;

	std::vector<std::thread> threads(n_threads);

	auto handle_line_block= [&] (const int start, const int size)
	{
		ConstIterator r_it = subImage.begin() + start*subImage.width();
		int i;
		toIFromXY(i, x, y+start);
		Iterator it = this->begin() + i;
		Iterator it_end = it + size*this->width();

		for (; it != it_end; it+=static_cast<typename Iterator::difference_type>(width() - subImage.width()))
			for (const Iterator it_line_end = it+subImage.width(); it != it_line_end; ++it, ++r_it)
				*it = *r_it;
	};

	int block_start = 0;
	for (int i = 0; i < n_threads; ++i)
	{
		threads[i] = std::thread(handle_line_block, block_start, block_size);
		block_start += block_size;
	}

	handle_line_block(block_start, remaining_size);

	for (int i = 0; i < n_threads; ++i)
		threads[i].join();
}

template<typename T>
typename ImageScalar<T>::ArrayType &ImageScalar<T>::array()
{
	return m_data;
}

template<typename T>
const typename ImageScalar<T>::ArrayType &ImageScalar<T>::array() const
{
	return m_data;
}

template<typename T>
bool ImageScalar<T>::isPixelValid(int x, int y) const
{
	return x>=0 && x<int(m_width) && y>=0 && y<int(m_height);
}

template<typename T>
bool ImageScalar<T>::isPixelValid(IndexType index) const
{
	return isPixelValid(index[0], index[1]);
}

//Traversal functions

template<typename T>
void ImageScalar<T>::forAllPixels(const std::function<void(ValueType &)>& f)
{
	TEXSYN_ASSERT_INITIALIZED();
	for (Iterator it = begin(); it != end(); ++it)
		f(*it);
}

template<typename T>
void ImageScalar<T>::forAllPixels(const std::function<void(ValueType &, int, int)>& f)
{
	TEXSYN_ASSERT_INITIALIZED();
	int x, y;
	Iterator b = begin();
	for (Iterator it = b; it != end(); ++it)
	{
		toXYFromI(it-b, x, y);
		f(*it, x, y);
	}
}

//Lambda traversal (const)

template<typename T>
void ImageScalar<T>::forAllPixels(const std::function<void(const ValueType &)>& f) const
{
	TEXSYN_ASSERT_INITIALIZED();
	for (ConstIterator it = begin(); it != end(); ++it)
		f(*it);
}

template<typename T>
void ImageScalar<T>::forAllPixels(const std::function<void(const ValueType &, int, int)>& f) const
{
	TEXSYN_ASSERT_INITIALIZED();
	int x, y;
	ConstIterator b = begin();
	for (ConstIterator it = b; it != end(); ++it)
	{
		toXYFromI(it-b, x, y);
		f(*it, x, y);
	}
}

//Lambda traversal (parallel)
template<typename T>
void ImageScalar<T>::forAllPixelsParallel(const std::function<void(ValueType &)>& f)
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
		Iterator start = begin() + startIndex;
		Iterator end = start + nbElements;
		for (Iterator it = start; it != end; ++it)
		{
			f(*it);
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
void ImageScalar<T>::forAllPixelsParallel(const std::function<void(ValueType &, int, int)>& f)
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
		Iterator b = begin();
		Iterator start = b + startIndex;
		Iterator end = start + nbElements;
		int x, y;
		for (Iterator it = start; it != end; ++it)
		{
			toXYFromI(it-b, x, y);
			f(*it, x, y);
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
void ImageScalar<T>::forAllPixelsParallel(const std::function<void(const ValueType &)>& f) const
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
		ConstIterator start = begin() + startIndex;
		ConstIterator end = start + nbElements;
		for (ConstIterator it = start; it != end; ++it)
		{
			f(*it);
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
void ImageScalar<T>::forAllPixelsParallel(const std::function<void(const ValueType &, int, int)>& f) const
{
#ifdef NO_THREADS
	forAllPixels(f);
#else
	TEXSYN_ASSERT_INITIALIZED();
	unsigned int nbThreads, batchSize, batchRemainder;
	forAllPixelsParallelThreadInfos(nbThreads, batchSize, batchRemainder);

	//Note 1: I have not figured how to easily use the Thread class of godot,
	//I would like to avoid cluttering the class with new structs and functions though.
	//Note 2: Compile error when using LocalVector instead of std::vector, something about copied threads
	std::vector<std::thread> threads;
	threads.reserve(nbThreads);

	auto func_apply_range = [this, f] (int startIndex, int nbElements)
	{
		ConstIterator b = begin();
		ConstIterator start = b + startIndex;
		ConstIterator end = start + nbElements;
		int x, y;
		for (ConstIterator it = start; it != end; ++it)
		{
			toXYFromI(it-b);
			f(*it, x, y);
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
ImageScalar<T> &ImageScalar<T>::operator+=(const ImageScalar<T> &other)
{
	return applyOperation(other, std::plus());
}

template<typename T>
ImageScalar<T> &ImageScalar<T>::operator-=(const ImageScalar<T> &other)
{
	return applyOperation(other, std::minus());
}

template<typename T>
ImageScalar<T> &ImageScalar<T>::operator*=(const ImageScalar<T> &other)
{
	return applyOperation(other, std::multiplies());
}

template<typename T>
ImageScalar<T> &ImageScalar<T>::operator/=(const ImageScalar<T> &other)
{
	return applyOperation(other, std::divides());
}

template<typename T>
ImageScalar<T> &ImageScalar<T>::operator^=(const ImageScalar<T> &kernel)
{
	TEXSYN_ASSERT_KERNEL_SUITABLE(kernel);

	ImageScalar<ValueType> tmp(*this);
	int k_range = kernel.width() / 2,
	x_max = width(),
	y_max = height();

	forAllPixels
	(
		[k_range, kernel, x_max, y_max, tmp](ValueType &pix, int x_pix, int y_pix)->void
		{
			ValueType n_pix = static_cast<ValueType>(0), clamped = static_cast<ValueType>(0);
			for (int x=-k_range; x<=k_range; ++x)
			for (int y=-k_range; y<=k_range; ++y)
			{
				clamped =	x_pix+x >= 0 && y_pix+y >= 0 && x_pix+x < x_max && y_pix+y < y_max ?
							tmp.pixel(x_pix + x, y_pix + y) :
							pix; // This works for gaussian blur kernel, but what about other convolutions ?
				n_pix += kernel.pixel(x+k_range, y+k_range) * clamped;
			}

			pix = n_pix;
		}
	);

	return *this;
}

template<typename T>
ImageScalar<T> ImageScalar<T>::operator+(const ImageScalar<T> &other) const
{
	return applyOperation(other, std::plus());
}

template<typename T>
ImageScalar<T> ImageScalar<T>::operator-(const ImageScalar<T> &other) const
{
	return applyOperation(other, std::minus());
}

template<typename T>
ImageScalar<T> ImageScalar<T>::operator*(const ImageScalar<T> &other) const
{
	return applyOperation(other, std::multiplies());
}

template<typename T>
ImageScalar<T> ImageScalar<T>::operator/(const ImageScalar<T> &other) const
{
	return applyOperation(other, std::divides());
}

template<typename T>
void ImageScalar<T>::forAllPixelsParallelThreadInfos(unsigned int &nbThreads, unsigned int &batchSize, unsigned int &batchRemainder) const
{
	unsigned int nbThreadsHint = std::thread::hardware_concurrency();
	nbThreads = nbThreadsHint == 0 ? 8 : (nbThreadsHint);
	batchSize = m_data.size() / nbThreads;
	batchRemainder = m_data.size() % nbThreads;
}

template<typename T>
ImageScalar<T> ImageScalar<T>::operator^(const ImageScalar<T> &kernel) const
{
	TEXSYN_ASSERT_KERNEL_SUITABLE(kernel);

	ImageScalar<T> output;
	output.init(width(), height());
	int k_range = kernel.width() / 2,
		x_max = width(),
		y_max = height();

	output.forAllPixels
	(
		[k_range, kernel, x_max, y_max, this](ValueType &pix, int x_pix, int y_pix)->void
		{
			ValueType n_pix = static_cast<ValueType>(0), clamped = static_cast<ValueType>(0);
			for (int x=-k_range; x<=k_range; ++x)
				for (int y=-k_range; y<=k_range; ++y)
				{
					clamped = x_pix+x >= 0 && y_pix+y >= 0 && x_pix+x < x_max && y_pix+y < y_max ?
					pixel(x_pix + x, y_pix + y) :
					static_cast<ValueType>(0);
					n_pix += kernel.pixel(x, y) * clamped;
				}

			pix = n_pix;
		}
	);

	return output;
}

//Operators: with a scalar
template<typename T>
ImageScalar<T> &ImageScalar<T>::operator+=(const ValueType &s)
{
	return applyOperation(s, std::plus());
}

template<typename T>
ImageScalar<T> &ImageScalar<T>::operator-=(const ValueType &s)
{
	return applyOperation(s, std::minus());
}

template<typename T>
ImageScalar<T> &ImageScalar<T>::operator*=(const ValueType &s)
{
	return applyOperation(s, std::multiplies());
}

template<typename T>
ImageScalar<T> &ImageScalar<T>::operator/=(const ValueType &s)
{
	return applyOperation(s, std::divides());
}

template<typename T>
ImageScalar<T> ImageScalar<T>::operator+(const ValueType &s) const
{
	return applyOperation(s, std::plus());
}

template<typename T>
ImageScalar<T> ImageScalar<T>::operator-(const ValueType &s) const
{
	return applyOperation(s, std::minus());
}

template<typename T>
ImageScalar<T> ImageScalar<T>::operator*(const ValueType &s) const
{
	return applyOperation(s, std::multiplies());
}

template<typename T>
ImageScalar<T> ImageScalar<T>::operator/(const ValueType &s) const
{
	return applyOperation(s, std::divides());
}

template<typename T>
template <typename Operation>
ImageScalar<T> ImageScalar<T>::applyOperation(const ValueType& s, Operation op) const
{
	TEXSYN_ASSERT_INITIALIZED();
	ImageScalar<T> output;
	output.init(width(), height());
	ConstIterator localIt = begin();
	for (Iterator it = output.begin(); it != output.end(); ++it, ++localIt)
	{
		*it = op(*localIt, s);
	}
	return output;
}

template<typename T>
template <typename Operation>
ImageScalar<T> &ImageScalar<T>::applyOperation(const ValueType& s, Operation op)
{
	TEXSYN_ASSERT_INITIALIZED();
	for (Iterator it = begin(); it != end(); ++it)
	{
		*it = op(*it, s);
	}
	return *this;
}

template<typename T>
template <typename Operation>
ImageScalar<T> ImageScalar<T>::applyOperation(const ImageScalar<T> &other, Operation op) const
{
	TEXSYN_ASSERT_SAME_SIZE(other);
	ImageScalar<T> output;
	output.init(width(), height());
	ConstIterator localIt=begin(), otherIt=other.begin();
	for(Iterator it=output.begin(); it!=output.end(); ++it, ++localIt, ++otherIt)
	{
		*it = op(*localIt, *otherIt);
	}
	return output;
}

template<typename T>
template <typename Operation>
ImageScalar<T> &ImageScalar<T>::applyOperation(const ImageScalar<T> &other, Operation op)
{
	TEXSYN_ASSERT_SAME_SIZE(other);
	Iterator localIt = begin();
	for(ConstIterator otherIt = other.begin(); localIt!=end(); ++localIt, ++otherIt)
	{
		(*localIt) = op(*localIt, *otherIt);
	}
	return *this;
}

}

#endif // TEXSYN_IMAGE_SCALAR_H
