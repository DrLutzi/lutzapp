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
	uint32_t dwSize;
	uint32_t dwFlags; // DDPF_RGB | DDPF_ALPHAPIXELS
	uint32_t dwFourCC;
	uint32_t dwRGBBitCount;
	uint32_t dwRBitMask;
	uint32_t dwGBitMask;
	uint32_t dwBBitMask;
	uint32_t dwABitMask;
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

struct DDS_HEADER_DXT10 {
	uint32_t dxgiFormat = 2; // DXGI_FORMAT_R32G32B32A32_FLOAT
	uint32_t resourceDimension = 3; // DDS_DIMENSION_TEXTURE2D
	uint32_t miscFlag = 0;
	uint32_t arraySize = 1;
	uint32_t miscFlags2 = 0;
};

#pragma pack(pop)

DDS_PIXELFORMAT getDDSPixelFormatU8()
{
	DDS_PIXELFORMAT pixelFormat;
	pixelFormat.dwSize = 32;
	pixelFormat.dwFlags = 0x41; // DDPF_RGB | DDPF_ALPHAPIXELS
	pixelFormat.dwFourCC = 0;
	pixelFormat.dwRGBBitCount = 32;
	pixelFormat.dwRBitMask = 0x00FF0000;
	pixelFormat.dwGBitMask = 0x0000FF00;
	pixelFormat.dwBBitMask = 0x000000FF;
	pixelFormat.dwABitMask = 0xFF000000;
	return pixelFormat;
}

DDS_PIXELFORMAT getDDSPixelFormatFloat()
{
	DDS_PIXELFORMAT pixelFormat;
	pixelFormat.dwSize = 32;
	pixelFormat.dwFlags = 0x4; // DDPF_FOURCC
	pixelFormat.dwFourCC = 0x30315844; // 'DX10'
	pixelFormat.dwRGBBitCount = 0;
	pixelFormat.dwRBitMask = 0;
	pixelFormat.dwGBitMask = 0;
	pixelFormat.dwBBitMask = 0;
	pixelFormat.dwABitMask = 0;
	return pixelFormat;
}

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
	header.ddpf = getDDSPixelFormatU8();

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

void save_dds_float(const std::string& filename, const Mipmap& mipmap)
{
	std::ofstream file(filename, std::ios::binary);
	if (!file) throw std::runtime_error("Failed to open file for writing.");

	const auto& base = mipmap.mipmap(0);
	int width = base.width();
	int height = base.height();
	int mip_count = mipmap.nbMaps();

	DDS_HEADER header;
	header.dwWidth = width;
	header.dwHeight = height;
	header.dwMipMapCount = mip_count;
	header.dwPitchOrLinearSize = width * 16; // 4 channels * 4 bytes
	header.ddpf = getDDSPixelFormatFloat(); // uses DX10

	DDS_HEADER_DXT10 dx10;
	dx10.dxgiFormat = 2; // DXGI_FORMAT_R32G32B32A32_FLOAT

	file.write("DDS ", 4);
	file.write(reinterpret_cast<const char*>(&header), sizeof(header));
	file.write(reinterpret_cast<const char*>(&dx10), sizeof(dx10));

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
				float r = pixel.size() > 0 ? float(pixel(0)) : 0.0f;
				float g = pixel.size() > 1 ? float(pixel(1)) : r;
				float b = pixel.size() > 2 ? float(pixel(2)) : r;
				float a = pixel.size() > 3 ? float(pixel(3)) : 1.0f;

				file.write(reinterpret_cast<const char*>(&r), 4);
				file.write(reinterpret_cast<const char*>(&g), 4);
				file.write(reinterpret_cast<const char*>(&b), 4);
				file.write(reinterpret_cast<const char*>(&a), 4);
			}
		}
	}
	file.close();
}

}

#endif // DDS_EXPORTER_H
