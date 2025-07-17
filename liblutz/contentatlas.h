#ifndef CONTENTATLAS_H
#define CONTENTATLAS_H

#include "mipmaps.h"
#include <queue>
#include <map>

class ContentAtlas
{
public:

	using MipmapType = TexSyn::Mipmap;
	using MipmapMultiIDType = TexSyn::MipmapMultiIDMap;
	using ImageMultiIDType = MipmapMultiIDType::ImageMultiIDMapType;
	using ImageVectorType = MipmapType::ImageType;
	using ImageScalarType = ImageVectorType::ImageScalarType;
	using IndexType = ImageScalarType::IndexType;
	using AtlasIndexType = IndexType;

	struct BoundingBox
	{
		IndexType origin;
		int width, height;
	};

	struct ReducedContent
	{
		BoundingBox bbox;
		ImageScalarType hitbox;
		unsigned int region;
		unsigned int mipmapLevel;
	};

	class CompareAtlasIndexType
	{
	public:
		CompareAtlasIndexType(){}
		bool operator()(const AtlasIndexType &object, const AtlasIndexType &other) const
		{
			if(object.x() < other.x())
				return true;
			if(object.x() == other.x() && object.y() < other.y())
				return true;
			return false;
		}
	};

	class CompareReducedContents
	{
	public:
		CompareReducedContents(){}
		bool operator()(const ReducedContent &object, const ReducedContent &other)
		{
			return object.bbox.height < other.bbox.height;
		}
	};

	ContentAtlas();

	void setContributions(const std::vector<MipmapType> &contributions);
	void setRegionMap(const ImageMultiIDType &region, unsigned int nbRegions);
	void setContentsFromAllVersions(const std::vector<ImageVectorType> &contents);

	void computeAllAtlases();

	const std::vector<ImageVectorType> &atlasVector() const;
	ImageVectorType originTexture() const; //< constructs and returns a compact representation of m_origins.

private:

	void computeOriginsAndEmplacePlan();
	void computeOneAtlas(ImageVectorType &atlas, int contentID);

	ReducedContent findReducedContentOfRegionAtResolution(int region, int mipmapLevel);
	void computeEmplacePlan();

	bool emplacePlan_checkEmplace(const ReducedContent &reducedContent, int x, int y);
	void emplacePlan_findEmplace(const ReducedContent &reducedContent, int &x, int &y);
	void emplacePlan_doEmplace(const ReducedContent &reducedContent, int x, int y);

	std::vector<std::vector<MipmapType>> m_contents; //< stores the contents, isolated, and mipmapped. First dimension: id. Second dimension: version of the content.
	std::vector<MipmapType> m_contributions; //< stores the contributions of each region, mipmapped.
	MipmapMultiIDType m_regionMap; //< all regions
	unsigned int m_nbRegions;
	std::vector<std::vector<IndexType>> m_origins; //< origins in the atlas
	std::vector<ImageVectorType> m_atlasVector; //< final image vectors
	ImageScalarType m_occupationMap; //< occupation map

	std::priority_queue<ReducedContent, std::vector<ReducedContent>, CompareReducedContents> m_reducedContentQueue;
	std::map<AtlasIndexType, IndexType, CompareAtlasIndexType> m_emplacePlan; //< plan to know which content to put where in the atlas.
	std::map<AtlasIndexType, BoundingBox, CompareAtlasIndexType> m_boundingBoxes; //< remembers bounding boxes after the emplace plan is computed.

};

#endif // CONTENTATLAS_H
