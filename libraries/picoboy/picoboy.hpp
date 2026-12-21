#pragma once
#include <cstdint>
#include "pico/stdlib.h"
#include "pico_graphics.hpp"

namespace pimoroni {
	class TileGrid {
		private: 
			/// @brief
			/// 16 KB block of data
			/// this is split into either 4 or 8 bit indices depending on `is4bpp`
			/// 
			/// Tiles are then 8x8 grids of pixels, so this is split into chunks of 64 color indices
			/// 
			/// If `is4bpp`, each grid can store 512 4 bpp tiles, otherwise only 256 8 bpp tiles can be stored
			uint8_t data[16384];

			/// @brief 
			/// If this is `true`, then `data` will be split into 4 bit chunks
			/// and therefore corresponds to a 16 color palette
			///
			/// otherwise, each pixel will use 8 bits for a 256 color palette
			bool is4bpp;

		public:
			TileGrid(bool is4bpp);

			void set_tile(uint8_t index, uint8_t tile[]);
			uint8_t* get_tile(uint8_t index);
	};

	/// @brief 
	/// Block of background tiles
	///
	/// These are then combined to form background layers
	class Screenblock {
		private:
			/// Each index references a tile in a `TileGrid`
			uint16_t data[1024];

		public:
			Screenblock();

			uint16_t get_tile(uint16_t index);
			uint16_t get_tile(uint8_t x, uint8_t y);

			void set_tile(uint16_t index, uint16_t tile);
			void set_tile(uint8_t x, uint8_t y, uint16_t tile);
	};

	/// @brief
	/// Represents an affine transformation
	struct Transformation {
		private:
			/// @brief 
			/// The 3x3 `Transformation` Matrix
			float data[9];

		public:
			Transformation();

			Transformation Translate(float x, float y);
			Transformation Scale(float x, float y);
			Transformation Rotate(float rad);
			Transformation RotateDeg(float deg);
			Transformation Shear(float x, float y);
			Transformation Mirror(bool x, bool y);
	};

	/// @brief 
	/// A 32x32 sprite block
	///
	/// these are combined to make 64x64 sprites
	struct SpriteBlock {
		private:
			/// @brief 
			/// See `TileGrid::data` for an explanation of 4 vs 8 bits per pixel blocks
			/// 
			/// Either way, these are always 32x32 blocks
			uint8_t* data;
			bool is4bpp;

		public:
			SpriteBlock(bool is4bpp);

			void set_pixel(uint16_t index, uint8_t color);
			void set_pixel(uint8_t x, uint8_t y, uint8_t color);

			uint8_t get_pixel(uint16_t index);
			uint8_t get_pixel(uint8_t x, uint8_t y);
	};

	/// @brief 
	/// 4 `SpriteBlock`s with affine transformations
	struct Sprite {
		private:
			/// @brief 
			/// a list of the 4 `SpriteBlock` indices 
			///
			/// Arranged in left to right then top to bottom order
			uint16_t data[4];
			Transformation transformation;

		public:
			Sprite(uint16_t data[4], Transformation transformation);

			void set_transformation(Transformation transformation);
			void set_block(uint8_t index, uint16_t data);
			uint16_t get_block(uint8_t index);
	};

	/// @brief 
	/// Represents a bitmap of arbitrary pixels
	class BitmapFull {
		private:
			RGB555* data;
			uint16_t width;
			uint16_t height;

		public:
			BitmapFull(uint16_t width, uint16_t height);

			void set_pixel(uint32_t index, RGB555 color);
			void set_pixel(uint16_t x, uint16_t y, RGB555 color);

			RGB555 get_pixel(uint32_t index);
			RGB555 get_pixel(uint16_t x, uint16_t y);
	};

	/// @brief 
	/// Represents a bitmap of arbitrary pixels with half the color depth
	class BitmapHalf {
		private:
			RGB332* data;
			uint16_t width;
			uint16_t height;

		public:
			BitmapHalf(uint16_t width, uint16_t height);

			void set_pixel(uint32_t index, RGB332 color);
			void set_pixel(uint16_t x, uint16_t y, RGB332 color);

			RGB332 get_pixel(uint32_t index);
			RGB332 get_pixel(uint16_t x, uint16_t y);
	};
}