#ifndef TEXSYN_IMAGE_EIGEN_H
#define TEXSYN_IMAGE_EIGEN_H

#include "image_vector.h"
#include "eigen3/Eigen/Dense"
#include "mipmaps.h"
#include <map>
#include "utils.h"

namespace TexSyn
{

///
/// \brief fromImageVectorToMatrix fills an eigen matrix of size (nb of texels, nb of dimensions) from an image
/// \param image the image to base the matrix on
/// \param matrix the matrix to fill
///
template<typename T>
void fromImageVectorToMatrix(const ImageVector<T> &image, Eigen::MatrixXd &matrix)
{
	//Assuming image has the correct dimensions
	int i=0;
	image.forAllImages([&] (const typename ImageVector<T>::ImageScalarType &scalar)
	{
		int j=0;
		scalar.forAllPixels([&] (const typename ImageVector<T>::DataType &pix)
		{
			matrix(j, i) = pix;
			++j;
		});
		++i;
	});
}

template<typename T>
void fromMatrixToImageVector(const Eigen::MatrixXd &matrix, ImageVector<T> &image)
{
	//Assuming image has the correct dimensions
	int i=0;
	image.forAllImages([&] (typename ImageVector<T>::ImageScalarType &scalar)
	{
		int j=0;
		scalar.forAllPixels([&] (typename ImageVector<T>::DataType &pix)
		{
			pix = matrix(j, i);
			++j;
		});
		++i;
	});
}

///
/// \brief fromImageVectorToMatrixWithRegionID fills an eigen matrix of size (nb of texels, nb of dimensions) from an image, but only if the region of that texel is id.
/// \param image the image to base the matrix on
/// \param matrix the matrix to fill
/// \param regionIDMap the map giving all ids
/// \param id the id to use
/// \return the number of regions with this ID
///
template<typename T>
int fromImageVectorToMatrixWithRegionID(const ImageVector<T> &image, Eigen::MatrixXd &matrix, const ImageScalar<BitVector> &regionIDMap, uint64_t id, bool inverseSelection=false)
{
	//Assuming image has the correct dimensions
	int nbTexels = 0;
	int i=0;
	image.forAllImages([&] (const typename ImageVector<T>::ImageScalarType &scalar)
	{
		int j=0;
		scalar.forAllPixels([&] (const typename ImageVector<T>::DataType &pix, int x, int y)
		{
			ImageScalar<BitVector>::ValueType region = regionIDMap.pixel(x, y);
			bool b = (region & id).toBool();
			if(inverseSelection)
			{
				b = !b;
			}
			if(b)
			{
				matrix(j, i) = pix;
				++j;
				if(i == 0)
				{
					++nbTexels;
				}
			}
		});
		++i;
	});
	return nbTexels;
}

template<typename T>
int fromMatrixToImageVectorWithRegionID(const Eigen::MatrixXd &matrix, ImageVector<T> &image, const ImageScalar<BitVector> &regionIDMap, uint64_t id, bool inverseSelection=false)
{
	//Assuming image has the correct dimensions
	int nbTexels = 0;
	int i=0;
	image.forAllImages([&] (typename ImageVector<T>::ImageScalarType &scalar)
	{
		int j=0;
		scalar.forAllPixels([&] (typename ImageVector<T>::DataType &pix, int x, int y)
		{
			ImageScalar<BitVector>::ValueType region = regionIDMap.pixel(x, y);
			bool b = (region & id).toBool();
			if(inverseSelection)
			{
				b = !b;
			}
			if(b)
			{
				pix = matrix(j, i);
				++j;
				if(i == 0)
				{
					++nbTexels;
				}
			}
		});
		++i;
	});
	return nbTexels;
}

template<typename T>
void fromImageVectorToIDMap(const ImageVector<T> &image, ImageScalar<int> &idMap)
{
	using VectorType = typename ImageVector<T>::VectorType;

	idMap.init(image.width(), image.height(), false);
	std::map<VectorType, int, CompareEigenVectors> map;
	int id = 1;
	VectorType backgroundOne;
	backgroundOne.resize(image.nbDimensions());
	for(unsigned int d=0; d<image.nbDimensions(); ++d)
	{
		backgroundOne[d] = 1.0;
	}
	VectorType backgroundZero;
	backgroundZero.resize(image.nbDimensions());
	for(unsigned int d=0; d<image.nbDimensions(); ++d)
	{
		backgroundZero[d] = 0.0;
	}
	image[0].forAllPixels([&] (const typename ImageVector<T>::ValueType &pix, int x, int y)
	{
		VectorType v = image.pixel(x, y);
		if(v == backgroundOne || v == backgroundZero)
		{
			idMap.setPixel(x, y, 0);
		}
		else
		{
			auto it = map.find(v);
			if(it == map.end())
			{
				map[v] = id;
				idMap.setPixel(x, y, id);
				++id;
			}
			else
			{
				idMap.setPixel(x, y, it->second);
			}
		}
	});
}

}

#endif
