#ifndef DDS_EXPORTER_H
#define DDS_EXPORTER_H

#include <fstream>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include "mipmaps.h"

namespace TexSyn
{

#pragma pack(push, 1)
struct DDS_PIXELFORMAT {
	uint32_t dwSize = 32;
	uint32_t dwFlags = 0x41; // DDPF_RGB | DDPF_ALPHAPIXELS
	uint32_t dwFourCC = 0;
	uint32_t dwRGBBitCount = 32;
	uint32_t dwRBitMask = 0x00FF0000;
	uint32_t dwGBitMask = 0x0000FF00;
	uint32_t dwBBitMask = 0x000000FF;
	uint32_t dwABitMask = 0xFF000000;
};

struct DDS_HEADER {
	uint32_t dwSize = 124;
	uint32_t dwFlags = 0x0002100F;
	uint32_t dwHeight;
	uint32_t dwWidth;
	uint32_t dwPitchOrLinearSize;
	uint32_t dwDepth = 0;
	uint32_t dwMipMapCount;
	uint32_t dwReserved1[11] = {0};
	DDS_PIXELFORMAT ddpf;
	uint32_t dwCaps = 0x1000 | 0x400000; // DDSCAPS_TEXTURE | DDSCAPS_MIPMAP
	uint32_t dwCaps2 = 0;
	uint32_t dwCaps3 = 0;
	uint32_t dwCaps4 = 0;
	uint32_t dwReserved2 = 0;
};
#pragma pack(pop)

void save_dds(const std::string& filename, const TexSyn::Mipmap& mipmap)
{
	std::ofstream file(filename, std::ios::binary);
	if (!file)
	{
		throw std::runtime_error("Failed to open file for writing.");
	}

	const auto& base = mipmap.mipmap(0);
	int width = base.width();
	int height = base.height();
	int mip_count = mipmap.nbMaps();

	DDS_HEADER header;
	header.dwWidth = width;
	header.dwHeight = height;
	header.dwMipMapCount = mip_count;
	header.dwPitchOrLinearSize = width * 4;

	file.write("DDS ", 4);
	file.write(reinterpret_cast<const char*>(&header), sizeof(header));

	for (int level = 0; level < mip_count; ++level)
	{
		const auto& img = mipmap.mipmap(level);
		int w = img.width();
		int h = img.height();

		for (int y = 0; y < h; ++y)
		{
			for (int x = 0; x < w; ++x)
			{
				Eigen::VectorXd pixel = img.pixel(x, y);
				uint8_t r = static_cast<uint8_t>(std::clamp(pixel(0), 0.0, 1.0) * 255);
				uint8_t g = static_cast<uint8_t>(std::clamp(pixel(1), 0.0, 1.0) * 255);
				uint8_t b = static_cast<uint8_t>(std::clamp(pixel(2), 0.0, 1.0) * 255);
				uint8_t a = pixel.size() > 3 ? static_cast<uint8_t>(std::clamp(pixel(3), 0.0, 1.0) * 255) : 255;

				file.put(b);
				file.put(g);
				file.put(r);
				file.put(a);
			}
		}
	}
	file.close();
}

}

#endif // DDS_EXPORTER_H
