#pragma once
#include <cstdint>
#include "pico/stdlib.h"
#include "pico_graphics.hpp"

namespace picoboy
{
	struct TextureBlock
	{
	private:
		uint16_t *data;

	public:
		uint16_t width;
		uint16_t height;

		TextureBlock(uint16_t *data, uint16_t width, uint16_t height)
		{
			this->data;
			this->width = width;
			this->height = height;
		}

		inline uint16_t get_pixel(uint16_t x, uint16_t y);
		inline uint16_t *get();

		inline void dispose();
	};

	struct TilePos
	{
	private:
		uint32_t pos;

	public:
		TilePos(uint16_t x, uint16_t y)
		{
			pos = x << 16 + y;
		}

		inline uint16_t x()
		{
			return pos >> 16;
		}

		inline int16_t set_x(uint16_t x)
		{
			pos = (pos & 0xFFFF) | (x << 16);
		}

		inline uint16_t y()
		{
			return pos & 0xFFFF;
		}

		inline uint16_t set_y(uint16_t y)
		{
			pos = (pos & 0xFFFF0000) | y;
		}
	}

	/// @brief
	/// Grid of tiles holding a reference to a texture
	class TileGrid
	{
	private:
		TextureBlock texture;

	public:
		uint16_t tile_width;
		uint16_t tile_height;

		TileGrid(TextureBlock texture, uint16_t tile_width, uint16_t tile_height)
		{
			this->texture = texture;
			this->tile_width = tile_width;
			this->tile_height = tile_height;
		}

		/// @brief
		/// Draws a tile with affine transformations applied
		/// @param graphics
		/// @param dx
		// Destination x
		/// @param dy
		/// Destination y
		/// @param tile
		/// The position of the tile
		/// @param transformation
		/// The transformation matrix
		inline void draw_tile_transf(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, const TilePos tile, glm::mat3 transformation);

		/// @brief
		/// Draws a tile without any transformations
		/// @param graphics
		/// @param dx
		// Destination x
		/// @param dy
		/// Destination y
		/// @param tile
		/// The position of the tile
		inline void draw_tile(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, const TilePos tile);

		/// @brief
		/// Draws a group of 4 tiles with transformations applied
		/// @param graphics
		/// @param dx
		// Destination x
		/// @param dy
		/// Destination y
		/// @param sprite
		/// The sprite to draw
		/// @param transformation
		/// The transformation matrix
		inline void draw_sprite_transf(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, const Sprite sprite, glm::mat3 transformation);

		/// @brief
		/// Draws a group of 4 tiles without transformations
		/// @param graphics
		/// @param dx
		// Destination x
		/// @param dy
		/// Destination y
		/// @param sprite
		/// The sprite to draw
		void draw_sprite(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, const Sprite sprite);

		inline void dispose();
	}

	struct Sprite
	{
		TilePos quads[4];

		Sprite(TilePos top_left, TilePos top_right, TilePos bottom_left, TilePos bottom_right) {
			quads = [top_left, top_right, bottom_left, bottom_right];
		}
	}

	/// @brief
	/// Represents a bitmap of arbitrary pixels
	class BitmapFull
	{
	private:
		RGB555 *data;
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
	class BitmapHalf
	{
	private:
		RGB332 *data;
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