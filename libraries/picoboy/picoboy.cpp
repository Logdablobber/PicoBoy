#include "picoboy.hpp"
#include "glm/glm/mat3x3.hpp"
#include "glm/glm/vec2.hpp"
#define GLM_ENABLE_EXPERIMENTAL
#include "glm/glm/gtx/matrix_transform_2d.hpp"
#include "glm/ext/matrix_transform.hpp"

namespace picoboy
{
	void TextureBlock::dispose()
	{
		delete[] this->data;
	}

	void TileGrid::draw_sprite_transf(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, Sprite sprite, glm::mat3 transformation)
	{
		draw_tile_transf(graphics, dx, dy, sprite.quads[0], transformation);

		glm::mat3 top_right_transf = transformation * glm::translate(glm::identity<glm::mat3>(), glm::vec2(this->tile_width, 0));
		draw_tile_transf(graphics, dx, dy, sprite.quads[1], top_right_transf);

		glm::mat3 bottom_left_transf = transformation * glm::translate(glm::identity<glm::mat3>(), glm::vec2(0, this->tile_height));
		draw_tile_transf(graphics, dx, dy, sprite.quads[2], bottom_left_transf);

		glm::mat3 bottom_right_transf = transformation * glm::translate(glm::identity<glm::mat3>(), glm::vec2(this->tile_width, this->tile_height));
		draw_tile_transf(graphics, dx, dy, sprite.quads[3], bottom_right_transf);
	}

	void TileGrid::draw_sprite(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, Sprite sprite)
	{
		// top left
		draw_tile(graphics, dx, dy, sprite.quads[0]);

		// top right
		draw_tile(graphics, dx + tile_width, dy, sprite.quads[1]);

		// bottom_left
		draw_tile(graphics, dx, dy + tile_height, sprite.quads[2]);

		draw_tile(graphics, dx + tile_width, dy + tile_height, sprite.quads[3]);
	}

	void TileGrid::draw_group_transf(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, const TilePos *tiles, const uint16_t width, const uint16_t height, glm::mat3 transformation)
	{
		TilePos *tile_ptr = (TilePos *)tiles;

		for (uint16_t y = 0; y < height; y++)
		{
			for (uint16_t x = 0; x < width; x++)
			{
				glm::mat3 transf = transformation * glm::translate(glm::identity<glm::mat3>(), glm::vec2(tile_width * x, tile_height * y));
				draw_tile_transf(graphics, dx, dy, *(tile_ptr++), transf);
			}
		}
	}

	void TileGrid::draw_group(pimoroni::Picoboy_Pen graphics, const int dx, const int dy, const TilePos *tiles, const uint16_t width, const uint16_t height)
	{
		TilePos *tile_ptr = (TilePos *)tiles;

		for (uint16_t y = 0; y < height; y++)
		{
			for (uint16_t x = 0; x < width; x++)
			{
				draw_tile(graphics, dx + tile_width * x, dy + tile_height * y, *(tile_ptr++));
			}
		}
	}

	inline void TileGrid::dispose()
	{
		texture.dispose();
	}
}