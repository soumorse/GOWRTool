#include "pch.h"
#include "gnf.h"

namespace Gnf
{
	namespace Ps4
	{

		GnfImage::GnfImage()
		{
			imageData = std::make_shared<byte[]>(0x100);
		}
		void GnfImage::ReadImage(const byte* file)
		{
			memcpy(&header, file, sizeof(Header));
			imageData = std::make_shared<byte[]>(header.dataSize);
			memcpy(imageData.get(), file + sizeof(Header), header.dataSize);

			return;
		}
		void GnfImage::WriteImage(byte*& file)
		{
			file = new byte[this->header.fileSize];
			memcpy(file, &(this->header), sizeof(this->header));
			memcpy(file + sizeof(this->header), imageData.get(), this->header.dataSize);

			return;
		}
		void GnfImage::UnSwizzle(const byte* src, byte* dst, const uint16_t& w, const uint16_t& h, const uint16_t& bpp, const uint16_t& pixbl)
		{
			size_t min = pixbl * pixbl * bpp / 8;
			uint32_t num2 = w * h * bpp / 8;
			if (num2 <= min)
			{
				memcpy(dst, src, min);
				return;
			}

			uint32_t num4 = pixbl; // sub to change
			uint32_t num5 = bpp * 2;
			if (num4 == 1)
			{
				num5 = bpp / 8;
			}
			byte* array1 = new byte[num2 * 2];
			byte* array2 = new byte[16];
			int num6 = h / num4;
			int num7 = w / num4;
			int roff = 0;
			for (int i = 0; i < (num6 + 7) / 8; i++)
			{
				for (int j = 0; j < (num7 + 7) / 8; j++)
				{
					for (int k = 0; k < 64; k++)
					{
						int num8 = morton(k, 8, 8);
						int num9 = num8 / 8;
						int num10 = num8 % 8;
						memcpy(array2, src + roff, num5);
						roff += num5;
						if (j * 8 + num10 < num7 && i * 8 + num9 < num6)
						{
							int destinationIndex = num5 * ((i * 8 + num9) * num7 + j * 8 + num10);
							memcpy(array1 + destinationIndex, array2, num5);
						}
					}
				}
			}

			memcpy(dst, array1, num2);

			delete[] array1;
			delete[] array2;
			return;
		}
		void GnfImage::Swizzle(const byte* src, byte* dst, const uint16_t& w, const uint16_t& h, const uint16_t& bpp, const uint16_t& pixbl)
		{
			size_t min = pixbl * pixbl * bpp / 8;
			uint32_t num2 = w * h * bpp / 8;
			if (num2 <= min)
			{
				memcpy(dst, src, min);
				return;
			}

			uint32_t num4 = pixbl; // sub to change
			uint32_t num5 = bpp * 2;
			if (num4 == 1)
			{
				num5 = bpp / 8;
			}
			byte* array1 = new byte[num2 * 2];
			int num6 = h / num4;
			int num7 = w / num4;
			int roff = 0;
			for (int i = 0; i < (num6 + 7) / 8; i++)
			{
				for (int j = 0; j < (num7 + 7) / 8; j++)
				{
					for (int k = 0; k < 64; k++)
					{
						int num8 = morton(k, 8, 8);
						int num9 = num8 / 8;
						int num10 = num8 % 8;
						if (j * 8 + num10 < num7 && i * 8 + num9 < num6)
						{
							int destinationIndex = num5 * ((i * 8 + num9) * num7 + j * 8 + num10);
							memcpy(array1 + roff, src + destinationIndex, num5);
							roff += num5;
						}
					}
				}
			}
			memcpy(dst, array1, num2);

			delete[] array1;
			return;
		}
		int GnfImage::morton(int t, int sx, int sy)
		{
			int num = 0;
			int num2 = 0;
			int num3;
			int num4 = (num3 = 1);
			int num5 = t;
			int num6 = sx;
			int num7 = sy;
			num = 0;
			num2 = 0;
			while (num6 > 1 || num7 > 1)
			{
				if (num6 > 1)
				{
					num += num4 * (num5 & 1);
					num5 >>= 1;
					num4 *= 2;
					num6 >>= 1;
				}
				if (num7 > 1)
				{
					num2 += num3 * (num5 & 1);
					num5 >>= 1;
					num3 *= 2;
					num7 >>= 1;
				}
			}
			return num2 * sx + num;
		}
	}

	namespace Ps5
	{
		GnfImage::GnfImage()
		{
			imageData = std::make_shared<byte[]>(0x100);
		}
		void GnfImage::ReadImage(const byte* file)
		{
			memcpy(&header, file, sizeof(Header));
			imageData = std::make_shared<byte[]>(header.dataSize);
			memcpy(imageData.get(), file + sizeof(Header), header.dataSize);

			return;
		}

		// God of War Ragnarok (PS5) tiling. The surface is split into row-major
		// tiles of 16x16 compression blocks (64x64 px for BC formats) and the
		// blocks inside each tile are stored in Morton/Z-order. Tiled bytes are
		// packed tightly, so partial edge tiles only consume their in-bounds
		// blocks (sourceIndex only advances for blocks that exist).
		// swizzleFlag == false un-tiles (src is tiled), true re-tiles (src is linear).
		static void ConvertMortonPs5(const byte* src, byte* dst, uint32_t width, uint32_t height,
			uint32_t blockWidth, uint32_t blockHeight, uint32_t blockDataSize, bool swizzleFlag)
		{
			uint32_t imgWidth = width / blockWidth;
			uint32_t imgHeight = height / blockHeight;
			uint32_t sourceIndex = 0;

			const uint32_t tile = 16;
			for (uint32_t ty = 0; ty < (imgHeight + tile - 1) / tile; ty++)
			{
				for (uint32_t tx = 0; tx < (imgWidth + tile - 1) / tile; tx++)
				{
					for (uint32_t k = 0; k < tile * tile; k++)
					{
						int mortonIndex = Ps4::GnfImage::morton(k, tile, tile);
						uint32_t localX = tx * tile + mortonIndex % tile;
						uint32_t localY = ty * tile + mortonIndex / tile;
						if (localX < imgWidth && localY < imgHeight)
						{
							uint32_t destinationIndex = blockDataSize * (localY * imgWidth + localX);
							if (!swizzleFlag)
								memcpy(dst + destinationIndex, src + sourceIndex, blockDataSize);
							else
								memcpy(dst + sourceIndex, src + destinationIndex, blockDataSize);
							sourceIndex += blockDataSize;
						}
					}
				}
			}
		}
		void GnfImage::UnSwizzle(const byte* src, byte* dst, const uint32_t& width, const uint32_t& height,
			const uint32_t& blockWidth, const uint32_t& blockHeight, const uint32_t& blockDataSize)
		{
			ConvertMortonPs5(src, dst, width, height, blockWidth, blockHeight, blockDataSize, false);
		}
		void GnfImage::Swizzle(const byte* src, byte* dst, const uint32_t& width, const uint32_t& height,
			const uint32_t& blockWidth, const uint32_t& blockHeight, const uint32_t& blockDataSize)
		{
			ConvertMortonPs5(src, dst, width, height, blockWidth, blockHeight, blockDataSize, true);
		}
	}
}