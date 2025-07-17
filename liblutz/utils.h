#ifndef TEXSYN_UTILS_H
#define TEXSYN_UTILS_H

#include "image_vector.h"
#include <eigen3/Eigen/Dense>
#include <map>

namespace TexSyn
{

class CompareEigenVectors
{
public:

	CompareEigenVectors() {}

	bool operator()(const Eigen::VectorXd &v1, const Eigen::VectorXd &v2) const
	{
		for(unsigned int d=0; d<v1.size() && d<v2.size(); ++d)
		{
			if(v1(d) < v2(d))
				return true;
			else if(v1(d) > v2(d))
				return false;
		}
		return false;
	}
};

template<typename T>
void cleanIDMap(ImageVector<T> &idMap, int minCount)
{
	using VectorType = typename ImageVector<T>::VectorType;
	using MapType = std::map<VectorType, int>;
	MapType histogramRegions;
	ImageVector<T> idMapCopy(idMap);
	idMapCopy.init(idMap.width(), idMap.height(), true);
	idMapCopy.forAllPixels([&] (VectorType &pix)
	{
		auto it = histogramRegions.find(pix);
		if(it != histogramRegions.end())
		{
			it->second++;
		}
		else
		{
			histogramRegions[pix] = 1;
		}
	});
	idMap.forAllPixels([&] (VectorType &pix)
	{
		auto it = histogramRegions.find(pix);
		if(it != histogramRegions.end() && it->second < minCount)
		{
			pix.setZero();
		}
	});
}

}

#endif // UTILS_H
