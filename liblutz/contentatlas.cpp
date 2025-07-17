#include "contentatlas.h"

ContentAtlas::ContentAtlas() :
m_contents(),
m_contributions(),
m_regionMap(),
m_origins(),
m_atlasVector(),
m_occupationMap(),
m_emplacePlan()
{}

void ContentAtlas::setContributions(const std::vector<MipmapType> &contributions)
{
	m_contributions = contributions;
}

void ContentAtlas::setRegionMap(const ImageMultiIDType &region, unsigned int nbRegions)
{
	m_nbRegions = nbRegions;
	m_regionMap.setIDMap(region);
	m_regionMap.computeMipmap();
}

void ContentAtlas::setContentsFromAllVersions(const std::vector<ImageVectorType> &contents)
{
	assert(m_nbRegions != 0 && "please call setRegionMap first.");
	m_contents.resize(m_nbRegions);
	for(unsigned int i=0; i<m_nbRegions; ++i)
	{
		std::vector<MipmapType> &vec = m_contents[i];
		vec.resize(m_nbRegions);
		for(unsigned int j=0; j<m_nbRegions; ++j)
		{
			MipmapType &mipmapContent = vec[j];
			mipmapContent.setTexture(contents[i]);
			ImageVectorType &mipmapTexture = mipmapContent.mipmap(0);
			m_regionMap.mipmap(0).forAllPixels([&] (const ImageMultiIDType::ValueType &pix, int x, int y)
			{
				if(!(pix & j).toBool())
				{
					for(unsigned int d=0; d<mipmapTexture.nbDimensions(); ++d)
					{
						mipmapTexture.setPixel(x, y, d, 0.);
					}
				}
			});
			mipmapContent.computeMipmap();
		}
	}
}

const std::vector<ContentAtlas::ImageVectorType> &ContentAtlas::atlasVector() const
{
	return m_atlasVector;
}

ContentAtlas::ImageVectorType ContentAtlas::originTexture() const
{
	ImageVectorType origins;
	origins.init(m_origins.size(), m_origins[0].size(), 2, true);
	origins.imageScalar(0).forAllPixels([&] (ImageVectorType::ValueType &pix, int x, int y)
	{
		const IndexType &origin = m_origins[x][y];
		pix = double(origin.x())/m_atlasVector[0].width();
	});
	origins.imageScalar(1).forAllPixels([&] (ImageVectorType::ValueType &pix, int x, int y)
	{
		const IndexType &origin = m_origins[x][y];
		pix = double(origin.y())/m_atlasVector[0].height();
	});
	return origins;
}

void ContentAtlas::computeAllAtlases()
{
	m_atlasVector.resize(m_nbRegions);
	computeOriginsAndEmplacePlan();
	assert(m_emplacePlan.size() != 0 && "an emplace plan must be computed before computing atlases.");
	for(unsigned int i=0; i<m_atlasVector.size(); ++i)
	{
		ImageVectorType &atlas = m_atlasVector[i];
		computeOneAtlas(atlas, i);
	}
}

void ContentAtlas::computeOneAtlas(ImageVectorType &atlas, int contentID)
{
	for(unsigned int i=0; i<m_nbRegions; ++i)
	{
		for(int j=1; j<m_regionMap.nbMaps(); ++j)
		{
			//We want to emplace the piece of content that corresponds to the transfer of contentID in the region number i and mipmap j.
			const std::vector<MipmapType> &mipmapContentVector = m_contents[contentID];
			const MipmapType &mipmapContent = mipmapContentVector[i];
			const ImageVectorType &content = mipmapContent.mipmap(j);
			const ImageScalarType &contribution = m_contributions[i].mipmap(j).imageScalar(0);

			AtlasIndexType atlasIndex(i, j);
			std::map<AtlasIndexType, IndexType>::const_iterator cit1 = m_emplacePlan.find(atlasIndex);
			assert(cit1 != m_emplacePlan.end() && "an emplace plan is missing for computing an atlas.");
			IndexType origin = cit1->second;

			std::map<AtlasIndexType, BoundingBox>::const_iterator cit2 = m_boundingBoxes.find(atlasIndex);
			assert(cit2 != m_boundingBoxes.end() && "a bounding box is missing for computing an atlas.");
			BoundingBox boundingBox = cit2->second;

			for(int x=0; x<boundingBox.width; ++x)
			{
				for(int y=0; y<boundingBox.height; ++y)
				{
					int xMod = (boundingBox.origin.x() + x) % content.width();
					int yMod = (boundingBox.origin.y() + y) % content.height();

					ImageScalarType::ValueType contribPix = contribution.pixel(xMod, yMod);
					if(contribPix > 0.0)
					{
						for(unsigned int d=0; d<content.nbDimensions(); ++d)
						{
							atlas.setPixel(origin.x()+x, origin.y()+y, d, content.pixel(xMod, yMod, d));
						}
					}
				}
			}
		}
	}
}

void ContentAtlas::computeOriginsAndEmplacePlan()
{
	//allocation 1
	int width = m_regionMap.mipmap(0).width();
	int height =  m_regionMap.mipmap(0).height();
	unsigned int nbDimensions = m_contents[0][0].mipmap(0).nbDimensions();
	m_occupationMap.init(width, height, true);
	m_origins.resize(m_nbRegions);
	for(unsigned int i=0; i<m_origins.size(); ++i)
	{
		std::vector<IndexType> &vector = m_origins[i];
		vector.resize(m_regionMap.nbMaps());

		ImageVectorType &atlas = m_atlasVector[i];
		atlas.init(width, height, nbDimensions);
	}

	for(unsigned int i=0; i<m_nbRegions; ++i)
	{
		m_origins[i][0] = IndexType(0, 0);
		for(int j=1; j<m_regionMap.nbMaps(); ++j)
		{
			ReducedContent reducedContent = findReducedContentOfRegionAtResolution(i, j);
			m_reducedContentQueue.emplace(reducedContent);
		}
	}
	computeEmplacePlan();
}

ContentAtlas::ReducedContent ContentAtlas::findReducedContentOfRegionAtResolution(int region, int mipmapLevel)
{
	const ImageMultiIDType &regions = m_regionMap.mipmap(mipmapLevel);
	int xMin=regions.width()-1, xMax=0, yMin=regions.height()-1, yMax=0;
	regions.forAllPixels([&] (const ImageMultiIDType::ValueType &regionPix, int x, int y)
	{
		if((regionPix & region).toBool())
		{
			xMin = std::min(x, xMin);
			xMax = std::max(x, xMax);
			yMin = std::min(y, yMin);
			yMax = std::max(y, yMax);
		}
	});

	//curate x positions to take periodicity in account
	if(xMin == 0 && xMax == regions.width()-1)
	{
		//curation of xMin
		xMin=regions.width()-1;
		bool b = true;
		while(b)
		{
			--xMin;
			b = false;
			if(xMin>0)
			{
				for(int y=yMin; y<=yMax && !b; ++y)
				{
					ImageMultiIDType::ValueType regionPix = regions.pixel(xMin, y);
					if((regionPix & region).toBool())
					{
						b = true;
					}
				}
			}
			if(!b)
			{
				++xMin;
			}
		}

		//curation of xMax
		xMax=0;
		b = true;
		while(b)
		{
			++xMax;
			b = false;
			if(xMax < regions.width())
			{
				for(int y=yMin; y<=yMax && !b; ++y)
				{
					ImageMultiIDType::ValueType regionPix = regions.pixel(xMax, y);
					if((regionPix & region).toBool())
					{
						b = true;
					}
				}
			}
			if(!b)
			{
				--xMax;
			}
		}
	}

	//curate y positions
	if(yMin == 0 && yMax == regions.height()-1)
	{
		//curation of yMin
		yMin=regions.height()-1;
		bool b = true;
		while(b)
		{
			--yMin;
			b = false;
			if(yMin>0)
			{
				for(int x=xMin; x<=xMax && !b; ++x)
				{
					ImageMultiIDType::ValueType regionPix = regions.pixel(x, yMin);
					if((regionPix & region).toBool())
					{
						b = true;
					}
				}
			}
			if(!b)
			{
				++yMin;
			}
		}

		//curation of yMax
		yMax=0;
		b = true;
		while(b)
		{
			++yMax;
			b = false;
			if(yMax < regions.height())
			{
				for(int x=xMin; x<=xMax && !b; ++x)
				{
					ImageMultiIDType::ValueType regionPix = regions.pixel(x, yMax);
					if((regionPix & region).toBool())
					{
						b = true;
					}
				}
			}
			if(!b)
			{
				--yMax;
			}
		}
	}

	//Origin and size are now found, allowing us to create a hitbox
	BoundingBox bbox;
	if(xMin>xMax)
		xMax += regions.width();
	if(yMin>yMax)
		yMax += regions.height();
	bbox.origin = IndexType(xMin, yMin);
	bbox.width = xMax - xMin + 1;
	bbox.height = yMax - yMin + 1;

	ReducedContent reducedContent;
	reducedContent.bbox = bbox;
	reducedContent.region = region;
	reducedContent.mipmapLevel = mipmapLevel;

	//not needed?
	reducedContent.hitbox.init(bbox.width, bbox.height);
	const ImageScalarType &contribution = m_contributions[region].mipmap(mipmapLevel).imageScalar(0);
	reducedContent.hitbox.forAllPixels([&] (ImageVectorType::ValueType &pix, int x, int y)
	{
		pix = contribution.pixel((xMin + x) % contribution.width(), (yMin + y) % contribution.height());
	});
	return reducedContent;
}

void ContentAtlas::computeEmplacePlan()
{
	m_emplacePlan.clear();
	m_boundingBoxes.clear();
	while(m_reducedContentQueue.size() > 0)
	{
		const ReducedContent &reducedContent = m_reducedContentQueue.top();
		int x = 0, y =0;
		//find a position x,y where the content could possibly be placed for each atlas.
		emplacePlan_findEmplace(reducedContent, x, y);
		assert(y<m_occupationMap.height() && "Atlas does not seem to be big enough.");
		AtlasIndexType atlasIndex(reducedContent.region, reducedContent.mipmapLevel);
		IndexType pos(x, y);
		m_emplacePlan.insert(std::make_pair(atlasIndex, pos));
		m_boundingBoxes.insert(std::make_pair(atlasIndex, reducedContent.bbox));
		m_origins[reducedContent.region][reducedContent.mipmapLevel] = pos;
		emplacePlan_doEmplace(reducedContent, x, y);
		m_reducedContentQueue.pop();
	}
}

bool ContentAtlas::emplacePlan_checkEmplace(const ReducedContent &reducedContent, int x, int y)
{
	if(x + reducedContent.hitbox.width() > m_occupationMap.width())
		return false;
	if(y + reducedContent.hitbox.height() > m_occupationMap.height())
		return false;

	int x1, y1;
	bool occupied=false;
	for(x1=0; x1<reducedContent.hitbox.width() && !occupied; ++x1)
	{
		for(y1=0; y1<reducedContent.hitbox.height() && !occupied; ++y1)
		{
			occupied = m_occupationMap.pixel(x+x1, y+y1)>0.0 && reducedContent.hitbox.pixel(x1, y1)>0.0;
		}
	}
	return !occupied;
}

void ContentAtlas::emplacePlan_findEmplace(const ReducedContent &reducedContent, int &x, int &y)
{
	//precondition: width and height of images are large enough
	while(!emplacePlan_checkEmplace(reducedContent, x, y) && (y<m_occupationMap.height()))
	{
		if(++y >= m_occupationMap.height())
		{
			y=0;
			++x;
		}
	}
}

void ContentAtlas::emplacePlan_doEmplace(const ReducedContent &reducedContent, int x, int y)
{
	reducedContent.hitbox.forAllPixels([&] (const ImageScalarType::ValueType &pix, int x1, int y1)
	{
		if(pix > 0.0)
		{
			m_occupationMap.setPixel(x+x1, y+y1, pix);
		}
	});
}
