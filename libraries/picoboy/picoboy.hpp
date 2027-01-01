#pragma once
#include <cstdint>
#include "pico/stdlib.h"
#include "pico_graphics.hpp"

namespace picoboy
{
	class TextureBlock
	{
	private:
		uint16_t *data;

	public:
		uint16_t width;
		uint16_t height;

		TextureBlock()
		{
			data = nullptr;
			width = 0;
			height = 0;
		}

		TextureBlock(uint16_t *data, uint16_t width, uint16_t height)
		{
			this->data = data;
			this->width = width;
			this->height = height;
		}

		inline uint16_t get_pixel(uint16_t x, uint16_t y);
		inline uint16_t *get()
		{
			return data;
		}

		inline void dispose();
	};

	struct TilePos
	{
	private:
		uint32_t pos;

	public:
		TilePos()
		{
			pos = 0;
		}

		TilePos(uint16_t x, uint16_t y)
		{
			pos = ((uint32_t)x << 16) | y;
		}

		inline uint16_t x()
		{
			return pos >> 16;
		}

		inline void set_x(uint16_t x)
		{
			pos = (pos & 0xFFFF) | (x << 16);
		}

		inline uint16_t y()
		{
			return pos & 0xFFFF;
		}

		inline void set_y(uint16_t y)
		{
			pos = (pos & 0xFFFF0000) | y;
		}
	};

	struct Sprite
	{
		TilePos quads[4];

		Sprite(TilePos top_left, TilePos top_right, TilePos bottom_left, TilePos bottom_right)
		{
			quads[0] = top_left;
			quads[1] = top_right;
			quads[2] = bottom_left;
			quads[3] = bottom_right;
		}
	};

	struct Background
	{
		TilePos *tiles;
		uint16_t width;
		uint16_t height;

		Background(TilePos *tiles, uint16_t width, uint16_t height)
		{
			this->tiles = tiles;
			this->width = width;
			this->height = height;
		}
	};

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
		inline void draw_tile_transf(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, TilePos tile, glm::mat3 transformation)
		{
			graphics.draw_transf_block(texture.get(), dx, dy, tile.x() * tile_width, tile.y() * tile_height, texture.width, tile_width, tile_height, transformation);
		}

		/// @brief
		/// Draws a tile without any transformations
		/// @param graphics
		/// @param dx
		// Destination x
		/// @param dy
		/// Destination y
		/// @param tile
		/// The position of the tile
		inline void draw_tile(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, TilePos tile)
		{
			graphics.draw_block(texture.get(), dx, dy, tile.x() * tile_width, tile.y() * tile_height, texture.width, tile_width, tile_height);
		}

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
		void draw_sprite_transf(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, Sprite sprite, glm::mat3 transformation);

		/// @brief
		/// Draws a group of 4 tiles without transformations
		/// @param graphics
		/// @param dx
		// Destination x
		/// @param dy
		/// Destination y
		/// @param sprite
		/// The sprite to draw
		void draw_sprite(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, Sprite sprite);

		/// @brief
		/// Draws a rectangular group of tiles with affine transformations applied
		/// @param graphics
		/// @param dx
		// Destination x
		/// @param dy
		/// Destination y
		/// @param tiles
		/// The tiles to draw
		/// @param width
		/// the width (in tiles) of the group to draw
		/// @param height
		/// the height (in tiles) of the group to draw
		/// @param transformation
		/// The transformation matrix
		void draw_group_transf(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, const TilePos *tiles, const uint16_t width, const uint16_t height, glm::mat3 transformation);

		/// @brief
		/// Draws a rectangular group of tiles
		/// @param graphics
		/// @param dx
		// Destination x
		/// @param dy
		/// Destination y
		/// @param tiles
		/// The tiles to draw
		/// @param width
		/// the width (in tiles) of the group to draw
		/// @param height
		/// the height (in tiles) of the group to draw
		void draw_group(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, const TilePos *tiles, const uint16_t width, const uint16_t height);

		inline void draw_background_transf(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, const Background background, glm::mat3 transformation)
		{
			draw_group_transf(graphics, dx, dy, background.tiles, background.width, background.height, transformation);
		}

		inline void draw_background(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, const Background background)
		{
			draw_group(graphics, dx, dy, background.tiles, background.width, background.height);
		}

		inline void dispose();
	};
}