#include "picoboy.hpp"
#define GLM_ENABLE_EXPERIMENTAL
#include "glm/glm/gtx/matrix_transform_2d.hpp"

namespace picoboy
{
	inline uint16_t TextureBlock::get_pixel(uint16_t x, uint16_t y)
	{
		return data[y * this->width + x];
	}

	inline uint16_t *TextureBlock::get()
	{
		return data;
	}

	void TextureBlock::dispose()
	{
		delete[] this->data;
	}

	inline void TileGrid::draw_tile_transf(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, const TilePos tile, helper::Transform transformation)
	{
		graphics.draw_transf_block(texture.get(), dx, dy, tile.x() * tile_width, tile.y() * tile_height, texture.width, tile_width, tile_height, transformation);
	}

	inline void TileGrid::draw_tile(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, const TilePos tile)
	{
		graphics.draw_block(texture.get(), dx, dy, tile.x() * tile_width, tile.y() * tile_height, texture.width, tile_width, tile_height);
	}

	void TileGrid::draw_sprite_transf(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, const Sprite sprite, helper::Transform transformation)
	{
		draw_tile_transf(graphics, dx, dy, sprite.quads[0], transformation);

		glm::mat3 top_right_transf = transformation * glm::translate(glm::identity<glm::mat3>(), glm::vec2(this->tile_width, 0));
		draw_tile_transf(graphics, dx, dy, sprite.quads[1], top_right_transf);

		glm::mat3 bottom_left_transf = transformation * glm::translate(glm::identity<glm::mat3>(), glm::vec2(0, this->tile_height));
		draw_tile_transf(graphics, dx, dy, sprite.quads[2], bottom_left_transf);

		glm::mat3 bottom_right_transf = transformation * glm::translate(glm::identity<glm::mat3>(), glm::vec2(this->tile_width, this->tile_height));
		draw_tile_transf(graphics, dx, dy, sprite.quads[3], bottom_right_transf);
	}

	void TileGrid::draw_sprite(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, const Sprite sprite)
	{
		// top left
		draw_tile(graphics, dx, dy, sprite.quads[0]);

		// top right
		draw_tile(graphics, dx + tile_width, dy, sprite.quads[1]);

		// bottom_left
		draw_tile(graphics, dx, dy + tile_height, sprite.quads[2]);

		draw_tile(graphics, dx + tile_width, dy + tile_height, sprite.quads[3]);
	}

	inline void TileGrid::dispose()
	{
		texture.dispose();
	}
}